// MCP Apps (SEP-1865): JSON-RPC 2.0 with the host over window.parent.postMessage. Modelled on
// escurel-ui's McpAppTransport.
import { isObject, type JsonObject } from '../models/values';
import { McpCatalogTransport, unwrapToolResult } from './catalog';
import { CatalogError, rpcError, toCatalogError } from './errors';

/** How long the host may take to answer a request (or to bring a tool result) before we give up. */
export const HOST_TIMEOUT_MS = 15_000;

export interface McpAppWindowLike {
  parent: { postMessage(message: unknown, targetOrigin: string): void };
  addEventListener(type: 'message', listener: (event: MessageEvent) => void): void;
  removeEventListener(type: 'message', listener: (event: MessageEvent) => void): void;
}

export interface McpAppTransportOptions {
  targetWindow?: McpAppWindowLike;
  /** The host's origin is not known inside the sandbox. */
  targetOrigin?: string;
  /** Default: HOST_TIMEOUT_MS. */
  timeoutMs?: number;
}

export interface McpAppInitResult {
  protocolVersion?: string;
  hostInfo?: JsonObject;
  hostCapabilities?: JsonObject;
  hostContext?: JsonObject;
}

/** What the host's tool call returned: its data, or the error it reported. */
export type McpAppToolResult =
  | { data: JsonObject; error?: undefined }
  | { error: CatalogError; data?: undefined };

/** A tools/call of the app that did not bring data. */
export interface McpAppCallFailure {
  name: string;
  args: JsonObject;
  message: string;
}

interface Pending {
  resolve(value: unknown): void;
  reject(error: CatalogError): void;
}

/** How many answers are kept, and for how long: the catalog may change under an open app. */
const ANSWERS = 100;
const ANSWER_TTL_MS = 30_000;

export class McpAppTransport extends McpCatalogTransport {
  readonly timeoutMs: number;
  /** The host context of ui/initialize, with every later change merged in. */
  hostContext: JsonObject = {};
  private readonly win: McpAppWindowLike;
  private readonly targetOrigin: string;
  private readonly pending = new Map<number, Pending>();
  private readonly inputListeners = new Set<(params: JsonObject) => void>();
  private readonly resultListeners = new Set<(result: McpAppToolResult) => void>();
  private readonly cancelListeners = new Set<(params: JsonObject) => void>();
  private readonly contextListeners = new Set<(context: JsonObject) => void>();
  private readonly failureListeners = new Set<(failure: McpAppCallFailure) => void>();
  /** Recent answers by tool and arguments, least recently used first: the views of one app ask alike. */
  private readonly answers = new Map<string, { answer: Promise<unknown>; at: number }>();
  private nextId = 1;
  private disposed = false;

  constructor(options: McpAppTransportOptions = {}) {
    super();
    this.win = options.targetWindow ?? (window as unknown as McpAppWindowLike);
    this.targetOrigin = options.targetOrigin ?? '*';
    this.timeoutMs = options.timeoutMs ?? HOST_TIMEOUT_MS;
    this.win.addEventListener('message', this.onMessage);
  }

  /** The ui/initialize handshake. Listen for the tool input and result before calling it. */
  async initialize(appInfo: { name: string; version: string }): Promise<McpAppInitResult> {
    const result = await this.request('ui/initialize', {
      protocolVersion: '2025-11-21',
      appInfo,
      appCapabilities: {},
    });
    const init = (result ?? {}) as McpAppInitResult;
    // Before "initialized": the listeners see the theme before the host sends anything else.
    this.changeContext(init.hostContext ?? {});
    this.post({ method: 'ui/notifications/initialized', params: {} });
    return init;
  }

  /** Called with the whole host context after the handshake and after every change. */
  onHostContext(listener: (context: JsonObject) => void): () => void {
    this.contextListeners.add(listener);
    return () => this.contextListeners.delete(listener);
  }

  /** The tool call the app was opened for will bring no result. */
  onToolCancelled(listener: (params: JsonObject) => void): () => void {
    this.cancelListeners.add(listener);
    return () => this.cancelListeners.delete(listener);
  }

  onCallFailure(listener: (failure: McpAppCallFailure) => void): () => void {
    this.failureListeners.add(listener);
    return () => this.failureListeners.delete(listener);
  }

  /** What the user is looking at, for the model's next turn; each call replaces the last. */
  async updateModelContext(text: string, structuredContent: JsonObject): Promise<void> {
    await this.request('ui/update-model-context', {
      content: [{ type: 'text', text }],
      structuredContent,
    });
  }

  /** The arguments of the tool call this app shows. */
  onToolInput(listener: (params: JsonObject) => void): () => void {
    this.inputListeners.add(listener);
    return () => this.inputListeners.delete(listener);
  }

  onToolResult(listener: (result: McpAppToolResult) => void): () => void {
    this.resultListeners.add(listener);
    return () => this.resultListeners.delete(listener);
  }

  notifySizeChange(width: number, height: number): void {
    this.post({ method: 'ui/notifications/size-changed', params: { width, height } });
  }

  dispose(): void {
    this.disposed = true;
    this.win.removeEventListener('message', this.onMessage);
    for (const call of this.pending.values()) call.reject(disposedError());
    this.pending.clear();
    this.inputListeners.clear();
    this.resultListeners.clear();
    this.cancelListeners.clear();
    this.contextListeners.clear();
    this.failureListeners.clear();
  }

  protected toolsCall(name: string, args: JsonObject): Promise<unknown> {
    // A write is sent every time, and makes what was read old.
    if (name === 'catalog_annotate') {
      return this.request('tools/call', { name, arguments: args }).finally(() => this.answers.clear());
    }
    const key = `${name} ${JSON.stringify(args)}`;
    const known = this.answers.get(key);
    this.answers.delete(key);
    if (known && Date.now() - known.at < ANSWER_TTL_MS) {
      this.answers.set(key, known);
      return known.answer;
    }
    const answer = this.request('tools/call', { name, arguments: args });
    this.answers.set(key, { answer, at: Date.now() });
    if (this.answers.size > ANSWERS) this.answers.delete(this.answers.keys().next().value!);
    const failed = (message: string) => {
      // A retry has to ask again.
      this.answers.delete(key);
      for (const listener of this.failureListeners) listener({ name, args, message });
    };
    answer.then(
      (result) => {
        try {
          unwrapToolResult(result);
        } catch (error) {
          failed(toCatalogError(error).message);
        }
      },
      (error: unknown) => failed(toCatalogError(error).message),
    );
    return answer;
  }

  private post(message: JsonObject): void {
    this.win.parent.postMessage({ jsonrpc: '2.0', ...message }, this.targetOrigin);
  }

  private request(method: string, params: JsonObject): Promise<unknown> {
    if (this.disposed) return Promise.reject(disposedError());
    const id = this.nextId++;
    return new Promise((resolve, reject) => {
      const timer = setTimeout(() => {
        this.pending.delete(id);
        const seconds = Math.round(this.timeoutMs / 1000);
        reject(new CatalogError('transport', `The host did not answer within ${seconds} s`));
      }, this.timeoutMs);
      this.pending.set(id, {
        resolve: (value) => (clearTimeout(timer), resolve(value)),
        reject: (error) => (clearTimeout(timer), reject(error)),
      });
      this.post({ id, method, params });
    });
  }

  private changeContext(change: JsonObject): void {
    this.hostContext = { ...this.hostContext, ...change };
    for (const listener of this.contextListeners) listener(this.hostContext);
  }

  private readonly onMessage = (event: MessageEvent): void => {
    // Only the host frame: any other window can post here.
    if (event.source !== (this.win.parent as unknown)) return;
    const message: unknown = event.data;
    if (!isObject(message) || message.jsonrpc !== '2.0') return;
    const { id, method, params } = message;

    if (method === undefined) {
      const call = typeof id === 'number' ? this.pending.get(id) : undefined;
      if (!call) return;
      this.pending.delete(id as number);
      if (message.error) call.reject(rpcError(message.error));
      else call.resolve(message.result);
    } else if (id !== undefined) {
      // A request of the host; its ids are counted apart from ours.
      if (method === 'ping' || method === 'ui/resource-teardown') this.post({ id, result: {} });
      else this.post({ id, error: { code: -32601, message: `Method not found: ${String(method)}` } });
    } else if (method === 'ui/notifications/tool-input' && isObject(params)) {
      for (const listener of this.inputListeners) listener(params);
    } else if (method === 'ui/notifications/tool-result' && isObject(params)) {
      const result = readToolResult(params);
      for (const listener of this.resultListeners) listener(result);
    } else if (method === 'ui/notifications/tool-cancelled') {
      for (const listener of this.cancelListeners) listener(isObject(params) ? params : {});
    } else if (method === 'ui/notifications/host-context-changed' && isObject(params)) {
      this.changeContext(params);
    }
  };
}

const disposedError = () => new CatalogError('transport', 'McpAppTransport disposed');

function readToolResult(params: JsonObject): McpAppToolResult {
  try {
    return { data: unwrapToolResult(params) };
  } catch (error) {
    return { error: toCatalogError(error) };
  }
}

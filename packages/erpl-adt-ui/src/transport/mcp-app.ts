// MCP Apps (SEP-1865): JSON-RPC 2.0 with the host over window.parent.postMessage. Modelled on
// escurel-ui's McpAppTransport.
import { isObject, type JsonObject } from '../models/values';
import { McpCatalogTransport, unwrapToolResult } from './catalog';
import { CatalogError, rpcError, toCatalogError } from './errors';

export interface McpAppWindowLike {
  parent: { postMessage(message: unknown, targetOrigin: string): void };
  addEventListener(type: 'message', listener: (event: MessageEvent) => void): void;
  removeEventListener(type: 'message', listener: (event: MessageEvent) => void): void;
}

export interface McpAppTransportOptions {
  targetWindow?: McpAppWindowLike;
  /** The host's origin is not known inside the sandbox. */
  targetOrigin?: string;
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

interface Pending {
  resolve(value: unknown): void;
  reject(error: CatalogError): void;
}

export class McpAppTransport extends McpCatalogTransport {
  private readonly win: McpAppWindowLike;
  private readonly targetOrigin: string;
  private readonly pending = new Map<number, Pending>();
  private readonly inputListeners = new Set<(params: JsonObject) => void>();
  private readonly resultListeners = new Set<(result: McpAppToolResult) => void>();
  private nextId = 1;
  private disposed = false;

  constructor(options: McpAppTransportOptions = {}) {
    super();
    this.win = options.targetWindow ?? (window as unknown as McpAppWindowLike);
    this.targetOrigin = options.targetOrigin ?? '*';
    this.win.addEventListener('message', this.onMessage);
  }

  /** The ui/initialize handshake. Listen for the tool input and result before calling it. */
  async initialize(appInfo: { name: string; version: string }): Promise<McpAppInitResult> {
    const result = await this.request('ui/initialize', {
      protocolVersion: '2025-11-21',
      appInfo,
      appCapabilities: {},
    });
    this.post({ method: 'ui/notifications/initialized', params: {} });
    return (result ?? {}) as McpAppInitResult;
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
  }

  protected toolsCall(name: string, args: JsonObject): Promise<unknown> {
    return this.request('tools/call', { name, arguments: args });
  }

  private post(message: JsonObject): void {
    this.win.parent.postMessage({ jsonrpc: '2.0', ...message }, this.targetOrigin);
  }

  private request(method: string, params: JsonObject): Promise<unknown> {
    if (this.disposed) return Promise.reject(disposedError());
    const id = this.nextId++;
    return new Promise((resolve, reject) => {
      this.pending.set(id, { resolve, reject });
      this.post({ id, method, params });
    });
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
    } else if (method === 'ui/resource-teardown' && id !== undefined) {
      // A request of the host; its ids are counted apart from ours.
      this.post({ id, result: {} });
    } else if (method === 'ui/notifications/tool-input' && isObject(params)) {
      for (const listener of this.inputListeners) listener(params);
    } else if (method === 'ui/notifications/tool-result' && isObject(params)) {
      const result = readToolResult(params);
      for (const listener of this.resultListeners) listener(result);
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

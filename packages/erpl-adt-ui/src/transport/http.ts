// The web UI: JSON-RPC over HTTP to the /mcp of the server that served the page.
import type { JsonObject } from '../models/values';
import { McpCatalogTransport } from './catalog';
import { CatalogError, rpcError, toCatalogError } from './errors';

export interface HttpTransportOptions {
  /** Empty: the page's own origin. */
  baseUrl?: string;
  fetch?: typeof fetch;
  timeoutMs?: number;
}

export class HttpTransport extends McpCatalogTransport {
  private readonly url: string;
  private readonly fetch: typeof fetch;
  private readonly timeoutMs: number;
  private nextId = 1;

  constructor(options: HttpTransportOptions = {}) {
    super();
    this.url = `${(options.baseUrl ?? '').replace(/\/+$/, '')}/mcp`;
    this.fetch = options.fetch ?? ((input, init) => fetch(input, init));
    this.timeoutMs = options.timeoutMs ?? 30_000;
  }

  protected async toolsCall(name: string, args: JsonObject): Promise<unknown> {
    let response: Response;
    let body: string;
    try {
      response = await this.fetch(this.url, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({
          jsonrpc: '2.0',
          id: this.nextId++,
          method: 'tools/call',
          params: { name, arguments: args },
        }),
        signal: AbortSignal.timeout(this.timeoutMs),
      });
      body = await response.text();
    } catch (error) {
      throw toCatalogError(error);
    }
    let answer: { result?: unknown; error?: unknown } | undefined;
    try {
      answer = JSON.parse(body) as typeof answer;
    } catch {
      // reported below
    }
    if (answer?.error) throw rpcError(answer.error);
    if (!response.ok) {
      throw new CatalogError('transport', `The catalog server answered HTTP ${response.status}`);
    }
    if (!answer) throw new CatalogError('protocol', 'The catalog server did not answer with JSON');
    return answer.result;
  }
}

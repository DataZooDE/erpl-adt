// The web UI: JSON-RPC over HTTP to the /mcp of the server that served the page.
import type { JsonObject } from '../models/values';
import { McpCatalogTransport } from './catalog';
import { CatalogError, rpcError, toCatalogError } from './errors';
import { PageTokenSource, type TokenSource } from './token';

export interface HttpTransportOptions {
  /** Empty: the page's own origin. */
  baseUrl?: string;
  fetch?: typeof fetch;
  timeoutMs?: number;
  /** Where the bearer token comes from. Default in a page on the server's own origin: the
   * address (#token=…), sessionStorage, or a question to the reader. */
  tokens?: TokenSource;
}

export class HttpTransport extends McpCatalogTransport {
  private readonly url: string;
  private readonly fetch: typeof fetch;
  private readonly timeoutMs: number;
  private readonly tokens: TokenSource | undefined;
  private nextId = 1;

  constructor(options: HttpTransportOptions = {}) {
    super();
    this.url = `${(options.baseUrl ?? '').replace(/\/+$/, '')}/mcp`;
    this.fetch = options.fetch ?? ((input, init) => fetch(input, init));
    this.timeoutMs = options.timeoutMs ?? 30_000;
    this.tokens =
      options.tokens ??
      (!options.baseUrl && !options.fetch && typeof window !== 'undefined' ? new PageTokenSource() : undefined);
  }

  private async post(name: string, args: JsonObject, token: string) {
    try {
      const response = await this.fetch(this.url, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
          ...(token ? { Authorization: `Bearer ${token}` } : {}),
        },
        body: JSON.stringify({
          jsonrpc: '2.0',
          id: this.nextId++,
          method: 'tools/call',
          params: { name, arguments: args },
        }),
        signal: AbortSignal.timeout(this.timeoutMs),
      });
      return { response, body: await response.text() };
    } catch (error) {
      throw toCatalogError(error);
    }
  }

  protected async toolsCall(name: string, args: JsonObject): Promise<unknown> {
    let token = this.tokens?.get() ?? '';
    let { response, body } = await this.post(name, args, token);
    while (response.status === 401 && this.tokens) {
      const next = await this.tokens.ask(token);
      if (next === null) break;
      token = next;
      ({ response, body } = await this.post(name, args, token));
    }
    if (response.status === 401 && this.tokens) {
      throw new CatalogError('transport', 'The catalog server needs an access token');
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

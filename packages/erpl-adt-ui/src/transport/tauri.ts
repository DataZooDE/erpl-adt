// The desktop app: every call goes through the Rust command mcp_call_cmd, which adds the bearer
// token, so no credential ever reaches page code. It resolves to the JSON-RPC result and rejects
// with a message.
import type { JsonObject } from '../models/values';
import { McpCatalogTransport } from './catalog';
import { CatalogError, toCatalogError } from './errors';

export type TauriInvoke = (command: string, args?: Record<string, unknown>) => Promise<unknown>;

export interface TauriTransportOptions {
  invoke?: TauriInvoke;
}

function windowInvoke(): TauriInvoke {
  const g = globalThis as unknown as {
    __TAURI__?: { core?: { invoke?: TauriInvoke } };
    /** Set by browser tests, which run the desktop bundle outside Tauri. */
    __ERPL_MOCK_TAURI__?: { invoke?: TauriInvoke };
  };
  const invoke = g.__TAURI__?.core?.invoke ?? g.__ERPL_MOCK_TAURI__?.invoke;
  if (!invoke) throw new CatalogError('transport', 'window.__TAURI__.core.invoke is not available');
  return invoke;
}

export class TauriTransport extends McpCatalogTransport {
  private readonly invoke: TauriInvoke;

  constructor(options: TauriTransportOptions = {}) {
    super();
    this.invoke = options.invoke ?? windowInvoke();
  }

  protected toolsCall(name: string, args: JsonObject): Promise<unknown> {
    // The server takes a client without an Origin header for an agent; this is the reader.
    const sent = name === 'catalog_annotate' ? { ...args, curated_by: 'web' } : args;
    return this.rpc('tools/call', { name, arguments: sent });
  }

  protected override async rpc(method: string, params: JsonObject): Promise<unknown> {
    try {
      return await this.invoke('mcp_call_cmd', { method, params });
    } catch (error) {
      throw toCatalogError(error);
    }
  }

  /** The webview cancels downloads, so the app writes the file. */
  async saveFile(name: string, text: string): Promise<string | null> {
    try {
      return (await this.invoke('save_export_cmd', { name, text })) as string | null;
    } catch (error) {
      throw toCatalogError(error);
    }
  }
}

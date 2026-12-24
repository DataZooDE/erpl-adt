/**
 * - tool: the tool answered with isError
 * - rpc: the server or host answered with a JSON-RPC error
 * - transport: no answer (network, HTTP status, Tauri command, disposed)
 * - protocol: an answer that is not what MCP says
 */
export type CatalogErrorKind = 'tool' | 'rpc' | 'transport' | 'protocol';

export class CatalogError extends Error {
  override readonly name = 'CatalogError';
  readonly code: number | undefined;

  constructor(
    readonly kind: CatalogErrorKind,
    message: string,
    code?: number,
  ) {
    super(message);
    this.code = code;
  }
}

/** The error of a JSON-RPC response. */
export function rpcError(error: unknown): CatalogError {
  const { code, message } = (error ?? {}) as { code?: unknown; message?: unknown };
  return new CatalogError(
    'rpc',
    typeof message === 'string' ? message : 'Unknown MCP error',
    typeof code === 'number' ? code : undefined,
  );
}

/** Whatever was thrown, as a CatalogError. */
export function toCatalogError(error: unknown): CatalogError {
  if (error instanceof CatalogError) return error;
  const message = error instanceof Error ? error.message : String(error);
  return new CatalogError('transport', message);
}

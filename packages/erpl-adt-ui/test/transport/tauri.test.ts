import { afterEach, describe, expect, it, vi } from 'vitest';

import { TauriTransport } from '../../src/transport/tauri';
import { ok } from './fake-server';

const globals = globalThis as unknown as { __TAURI__?: unknown; __ERPL_MOCK_TAURI__?: unknown };
const invoker = () => vi.fn(async () => ok({ entity_count: 3 }) as unknown);

afterEach(() => {
  delete globals.__TAURI__;
  delete globals.__ERPL_MOCK_TAURI__;
});

describe('TauriTransport', () => {
  it('forwards tools/call through mcp_call_cmd, without any credential', async () => {
    const invoke = invoker();
    const stats = await new TauriTransport({ invoke }).stats();
    expect(stats.entityCount).toBe(3);
    expect(invoke.mock.calls).toEqual([
      ['mcp_call_cmd', { method: 'tools/call', params: { name: 'catalog_stats', arguments: {} } }],
    ]);
  });

  it('uses the invoke of the Tauri window, else the mock one of a browser test', async () => {
    const mock = invoker();
    globals.__ERPL_MOCK_TAURI__ = { invoke: mock };
    await new TauriTransport().stats();
    expect(mock).toHaveBeenCalledOnce();

    const real = invoker();
    globals.__TAURI__ = { core: { invoke: real } };
    await new TauriTransport().stats();
    expect(real).toHaveBeenCalledOnce();
    expect(mock).toHaveBeenCalledOnce();
  });

  it('fails outside a desktop app', () => {
    expect(() => new TauriTransport()).toThrow(/__TAURI__/);
  });

  it('keeps the message Rust rejects with', async () => {
    const transport = new TauriTransport({
      invoke: async () => {
        throw 'No catalog is open';
      },
    });
    await expect(transport.stats()).rejects.toMatchObject({
      name: 'CatalogError',
      kind: 'transport',
      message: 'No catalog is open',
    });
  });
});

describe('curating from the desktop app', () => {
  it('is attributed to the web UI, not to an agent', async () => {
    const invoke = vi.fn(async () => ({ structuredContent: {} }));
    await new TauriTransport({ invoke }).annotate('x', { owner: 'o' });
    expect(invoke).toHaveBeenCalledWith('mcp_call_cmd', {
      method: 'tools/call',
      params: { name: 'catalog_annotate', arguments: { id: 'x', owner: 'o', curated_by: 'web' } },
    });
  });
});

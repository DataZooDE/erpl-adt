import { describe, expect, it, vi } from 'vitest';

import { HttpTransport } from '../../src/transport/http';
import { ok } from './fake-server';

const respond = (body: unknown, status = 200) =>
  vi.fn(async (_url: string | URL | Request, _init?: RequestInit) =>
    new Response(typeof body === 'string' ? body : JSON.stringify(body), { status }),
  );

describe('HttpTransport', () => {
  it('posts JSON-RPC tools/call to /mcp of its own origin', async () => {
    const fetch = respond({ jsonrpc: '2.0', id: 1, result: ok({ entity_count: 1 }) });
    await new HttpTransport({ fetch }).callTool('catalog_stats');
    const [url, init] = fetch.mock.calls[0]!;
    expect(url).toBe('/mcp');
    expect(init!.method).toBe('POST');
    expect(init!.headers).toMatchObject({ 'Content-Type': 'application/json' });
    expect(JSON.parse(String(init!.body))).toEqual({
      jsonrpc: '2.0',
      id: expect.any(Number),
      method: 'tools/call',
      params: { name: 'catalog_stats', arguments: {} },
    });
  });

  it('takes a base url', async () => {
    const fetch = respond({ result: ok({}) });
    await new HttpTransport({ baseUrl: 'http://127.0.0.1:9/', fetch }).stats();
    expect(fetch.mock.calls[0]![0]).toBe('http://127.0.0.1:9/mcp');
  });

  it('maps a JSON-RPC error, also one with an HTTP error status', async () => {
    const error = { jsonrpc: '2.0', id: 1, error: { code: -32602, message: 'bad id' } };
    for (const status of [200, 401]) {
      const transport = new HttpTransport({ fetch: respond(error, status) });
      await expect(transport.stats()).rejects.toMatchObject({
        kind: 'rpc',
        code: -32602,
        message: 'bad id',
      });
    }
  });

  it('maps HTTP errors, non-JSON answers and a failing network', async () => {
    await expect(new HttpTransport({ fetch: respond('nope', 502) }).stats()).rejects.toMatchObject({
      kind: 'transport',
      message: 'The catalog server answered HTTP 502',
    });
    await expect(new HttpTransport({ fetch: respond('<html>') }).stats()).rejects.toMatchObject({
      kind: 'protocol',
    });
    const down = new HttpTransport({
      fetch: async () => {
        throw new TypeError('fetch failed');
      },
    });
    await expect(down.stats()).rejects.toMatchObject({ kind: 'transport' });
  });
});

describe('HttpTransport for export', () => {
  it('gives catalog_export far longer than a read, and lists the arguments of a tool', async () => {
    const timeout = vi.spyOn(AbortSignal, 'timeout');
    const fetch = respond({ result: ok({}) });
    const transport = new HttpTransport({ fetch });
    await transport.callTool('catalog_stats');
    await transport.callTool('catalog_export', {});
    expect(timeout.mock.calls.map(([ms]) => ms)).toEqual([30_000, 300_000]);
    timeout.mockRestore();

    const tools = [{ name: 'catalog_export', inputSchema: { properties: { format: {}, system_sid: {} } } }];
    const listing = respond({ result: { tools } });
    expect(await new HttpTransport({ fetch: listing }).toolArguments('catalog_export')).toEqual(['format', 'system_sid']);
    expect(JSON.parse(String(listing.mock.calls[0]![1]!.body)).method).toBe('tools/list');
  });
});

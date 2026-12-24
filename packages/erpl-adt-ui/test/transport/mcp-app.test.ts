import { describe, expect, it, vi } from 'vitest';

import { McpAppTransport, type McpAppWindowLike } from '../../src/transport/mcp-app';
import { ok, toolError } from './fake-server';

interface Sent {
  jsonrpc: string;
  id?: number | string;
  method?: string;
  params?: Record<string, unknown>;
  result?: unknown;
}

/** An app window in a frame; `host.say` posts as the parent, or as another source. */
function frame() {
  const sent: Sent[] = [];
  const listeners = new Set<(event: MessageEvent) => void>();
  const parent = { postMessage: (message: unknown) => void sent.push(message as Sent) };
  const win: McpAppWindowLike = {
    parent,
    addEventListener: (_type, listener) => void listeners.add(listener),
    removeEventListener: (_type, listener) => void listeners.delete(listener),
  };
  const say = (data: unknown, source: unknown = parent) => {
    for (const listener of listeners) listener({ data, source } as MessageEvent);
  };
  return { win, sent, say };
}

const reply = (id: number | string, result: unknown) => ({ jsonrpc: '2.0', id, result });

describe('McpAppTransport', () => {
  it('does the ui/initialize handshake', async () => {
    const { win, sent, say } = frame();
    const transport = new McpAppTransport({ targetWindow: win });
    const ready = transport.initialize({ name: 'erpl-adt-entity', version: '1' });
    expect(sent[0]).toMatchObject({
      jsonrpc: '2.0',
      method: 'ui/initialize',
      params: { appInfo: { name: 'erpl-adt-entity', version: '1' } },
    });
    say(reply(sent[0]!.id!, { hostContext: { theme: 'dark' } }));
    expect(await ready).toEqual({ hostContext: { theme: 'dark' } });
    expect(sent[1]).toMatchObject({ method: 'ui/notifications/initialized' });
    expect(sent[1]!.id).toBeUndefined();
  });

  it('calls tools through the host', async () => {
    const { win, sent, say } = frame();
    const stats = new McpAppTransport({ targetWindow: win }).stats();
    expect(sent[0]).toMatchObject({
      method: 'tools/call',
      params: { name: 'catalog_stats', arguments: {} },
    });
    say(reply(sent[0]!.id!, ok({ entity_count: 9 })));
    expect((await stats).entityCount).toBe(9);
  });

  it('maps a JSON-RPC error of the host', async () => {
    const { win, sent, say } = frame();
    const stats = new McpAppTransport({ targetWindow: win }).stats();
    say({ jsonrpc: '2.0', id: sent[0]!.id, error: { code: -32601, message: 'not allowed' } });
    await expect(stats).rejects.toMatchObject({ kind: 'rpc', code: -32601, message: 'not allowed' });
  });

  it('hands over the tool input and result the host pushes', () => {
    const { win, say } = frame();
    const transport = new McpAppTransport({ targetWindow: win });
    const inputs: unknown[] = [];
    const results: unknown[] = [];
    transport.onToolInput((params) => inputs.push(params));
    const stop = transport.onToolResult((result) => results.push(result));
    say({ jsonrpc: '2.0', method: 'ui/notifications/tool-input', params: { arguments: { id: 'a' } } });
    say({ jsonrpc: '2.0', method: 'ui/notifications/tool-result', params: ok({ id: 'a' }) });
    say({ jsonrpc: '2.0', method: 'ui/notifications/tool-result', params: toolError('boom') });
    stop();
    say({ jsonrpc: '2.0', method: 'ui/notifications/tool-result', params: ok({}) });
    expect(inputs).toEqual([{ arguments: { id: 'a' } }]);
    expect(results).toMatchObject([{ data: { id: 'a' } }, { error: { message: 'boom' } }]);
    expect(results).toHaveLength(2);
  });

  it('ignores messages that are not from the host frame', async () => {
    const { win, sent, say } = frame();
    const transport = new McpAppTransport({ targetWindow: win });
    const inputs: unknown[] = [];
    transport.onToolInput((params) => inputs.push(params));
    let settled = false;
    const stats = transport.stats().finally(() => (settled = true));
    say(reply(sent[0]!.id!, ok({ entity_count: 666 })), {});
    say({ jsonrpc: '2.0', method: 'ui/notifications/tool-input', params: {} }, null);
    await new Promise((resolve) => setTimeout(resolve, 0));
    expect([settled, inputs]).toEqual([false, []]);
    say(reply(sent[0]!.id!, ok({ entity_count: 1 })));
    expect((await stats).entityCount).toBe(1);
  });

  it('answers resource-teardown and reports its size', () => {
    const { win, sent, say } = frame();
    const transport = new McpAppTransport({ targetWindow: win });
    say({ jsonrpc: '2.0', id: 'host-1', method: 'ui/resource-teardown', params: {} });
    transport.notifySizeChange(300, 400);
    expect(sent).toEqual([
      { jsonrpc: '2.0', id: 'host-1', result: {} },
      {
        jsonrpc: '2.0',
        method: 'ui/notifications/size-changed',
        params: { width: 300, height: 400 },
      },
    ]);
  });

  it('rejects what is pending, and what comes after, once disposed', async () => {
    const { win } = frame();
    const transport = new McpAppTransport({ targetWindow: win });
    const pending = transport.stats();
    transport.dispose();
    await expect(pending).rejects.toMatchObject({ kind: 'transport' });
    await expect(transport.stats()).rejects.toMatchObject({ kind: 'transport' });
  });
});

describe('the answers an app keeps', () => {
  it('are few and short-lived', async () => {
    vi.useFakeTimers();
    const { win, sent, say } = frame();
    const transport = new McpAppTransport({ targetWindow: win });
    const ask = async (id: string) => {
      const before = sent.length;
      const answer = transport.callTool('catalog_get', { id });
      const request = sent[before] as { id: number } | undefined;
      if (request) say({ jsonrpc: '2.0', id: request.id, result: { structuredContent: { id } } });
      await answer;
      return sent.length - before;
    };
    expect(await ask('a')).toBe(1);
    expect(await ask('a')).toBe(0);
    vi.advanceTimersByTime(31_000);
    expect(await ask('a')).toBe(1);
    for (let i = 0; i < 100; i++) await ask(`n${i}`);
    expect(await ask('a')).toBe(1);
    transport.dispose();
    vi.useRealTimers();
  });
});

// The four apps as citizens of the host (SEP-1865): theme and height, ping, silence, cancellation,
// model context, one message per failure, one call per question.
import { afterEach, describe, expect, it } from 'vitest';

import { startApp } from '../../src/mcp-apps/app';
import { startLineageApp } from '../../src/mcp-apps/lineage-app';
import { startSyncApp } from '../../src/mcp-apps/sync-app';
import { HOST_TIMEOUT_MS, McpAppTransport } from '../../src/transport/mcp-app';
import { deepQueryAll, visibleText } from '../support/mount';
import { expected, replay } from '../support/replay';
import { fakeHost } from './fake-host';
import { follow, idle, one, title } from './support';

afterEach(() => {
  document.body.replaceChildren();
  delete document.documentElement.dataset.theme;
});

type Options = Parameters<typeof fakeHost>[1];
const wait = (ms: number) => new Promise((resolve) => setTimeout(resolve, ms));
const TIMEOUT = 30;

async function open(app: 'search' | 'entity' | 'lineage' | 'sync', cases: string[], options: Options = {}) {
  const host = fakeHost(replay(...cases), options);
  const transport = { targetWindow: host.window, timeoutMs: TIMEOUT };
  let view: HTMLElement;
  if (app === 'search' || app === 'entity') view = await startApp(app, transport);
  else {
    view = document.createElement('div');
    document.body.append(view);
    const start = app === 'lineage' ? startLineageApp : startSyncApp;
    void start(new McpAppTransport(transport), view);
  }
  await idle(view);
  return { view, host };
}

const APPS = [
  ['search', ['m1_search']],
  ['entity', ['m2_0d_fc_price']],
  ['lineage', ['m3_used_by']],
  ['sync', ['m4_sync']],
] as const;

const alerts = (view: Element) => deepQueryAll(view, '[role="alert"]').map(visibleText);
const statuses = (view: Element) => deepQueryAll(view, '[role="status"]').map(visibleText);
const button = (view: Element, label: string) =>
  deepQueryAll<HTMLButtonElement>(view, 'button').find((b) => visibleText(b) === label);
const contexts = (host: ReturnType<typeof fakeHost>) =>
  host.sent.filter((m) => m.method === 'ui/update-model-context').map((m) => m.params!.structuredContent);

describe.each(APPS)('%s app and its host', (app, cases) => {
  it('takes the theme of the handshake and of every change', async () => {
    const { view, host } = await open(app, [...cases], { theme: 'dark' });
    expect(document.documentElement.dataset.theme).toBe('dark');
    host.send({ method: 'ui/notifications/host-context-changed', params: { theme: 'light' } });
    await idle(view);
    expect(document.documentElement.dataset.theme).toBe('light');
    expect(document.documentElement.style.colorScheme).toBe('light');
  });

  it('answers ping and teardown', async () => {
    const { view, host } = await open(app, [...cases]);
    host.send({ id: 'p1', method: 'ping' });
    host.send({ id: 'p2', method: 'ui/resource-teardown', params: { reason: 'closed' } });
    host.send({ id: 'p3', method: 'sampling/createMessage', params: {} });
    await idle(view);
    const answer = (id: string) => host.sent.find((m) => (m.id as unknown) === id) as Record<string, any>;
    expect(answer('p1').result).toEqual({});
    expect(answer('p2').result).toEqual({});
    expect(answer('p3').error.code).toBe(-32601);
  });

  it('says so when the host does not answer the handshake, and tries again', async () => {
    const hang = ['ui/initialize'];
    const { view, host } = await open(app, [...cases], { hang });
    await wait(TIMEOUT * 2);
    await idle(view);
    expect(alerts(view)).toEqual(['The host did not answer within 0 s']);
    hang.length = 0;
    button(view, 'Retry')!.click();
    await idle(view);
    expect(alerts(view).join()).not.toContain('did not answer');
    expect(host.sent.filter((m) => m.method === 'ui/initialize')).toHaveLength(2);
  });

  it('shows that the call was cancelled', async () => {
    const { view, host } = await open(app, [...cases]);
    host.send({ method: 'ui/notifications/tool-cancelled', params: { reason: 'user' } });
    await idle(view);
    expect(statuses(view)).toEqual(['The tool call was cancelled.']);
  });

  it('limits itself to the height the host gives', async () => {
    const { view } = await open(app, [...cases], { context: { containerDimensions: { maxHeight: 500 } } });
    expect(view.style.maxHeight).toBe('500px');
  });
});

describe('a host that stays silent', () => {
  it('waits fifteen seconds by default', () => expect(HOST_TIMEOUT_MS).toBe(15_000));

  it.each([
    ['search', 'm1_search', { query: 'price', max_results: 50 }],
    ['lineage', 'm3_used_by', { id: expected('m3_used_by').id }],
  ] as const)('%s: no result, then Retry asks for it', async (app, name, input) => {
    const { view, host } = await open(app, [name], { input });
    await wait(TIMEOUT * 2);
    await idle(view);
    expect(alerts(view)).toEqual(['No result came from the host.']);
    button(view, 'Retry')!.click();
    await idle(view);
    expect(alerts(view)).toEqual([]);
    expect(host.calls.length).toBeGreaterThan(0);
  });

  it.each([
    ['entity', 'm2_0d_fc_price', { id: expected('m2_0d_fc_price').id }],
    ['sync', 'm4_sync', {}],
  ] as const)('%s: an unanswered tools/call is one message with Retry', async (app, name, input) => {
    const hang = ['tools/call'];
    const { view } = await open(app, [name], { input, hang });
    await wait(TIMEOUT * 2);
    await idle(view);
    expect(alerts(view)).toHaveLength(1);
    expect(alerts(view)[0]).toContain('The host did not answer');
    hang.length = 0;
    button(view, 'Retry')!.click();
    await idle(view);
    expect(alerts(view)).toEqual([]);
  });
});

describe('errors', () => {
  it('search: a failed tool call is one message with Retry', async () => {
    const { view } = await open('search', ['m1_search'], {
      input: { query: 'price', max_results: 50 },
      result: { isError: true, content: [{ type: 'text', text: 'catalog is locked' }] },
    });
    expect(alerts(view)).toEqual(['Could not load this: catalog is locked']);
    button(view, 'Retry')!.click();
    await idle(view);
    expect(alerts(view)).toEqual([]);
    expect(deepQueryAll(view, 'a[data-item]').length).toBeGreaterThan(0);
  });

  it('entity: an unknown id is one message and no empty panels', async () => {
    const { view } = await open('entity', ['m2_0d_fc_price'], {
      input: { id: 'nope' },
      result: { isError: true, content: [{ type: 'text', text: 'No entity with id: nope' }] },
    });
    await idle(view);
    expect(deepQueryAll(view, '[data-section]')).toEqual([]);
    expect([...alerts(view), ...statuses(view)]).toHaveLength(1);
    expect(button(view, 'Show lineage')).toBeUndefined();
  });
});

describe('one question, one call', () => {
  it('asks for an entity once, in full', async () => {
    const { id } = expected('m2_0d_fc_price');
    const { host } = await open('entity', ['m2_0d_fc_price'], { input: { id } });
    const asked = host.calls.map((c) => `${c.name} ${JSON.stringify(c.arguments)}`);
    expect(new Set(asked).size).toBe(asked.length);
    expect(host.calls.filter((c) => c.name === 'catalog_get')).toEqual([
      { name: 'catalog_get', arguments: { id, sections: ['all'] } },
    ]);
  });
});

describe('the chat hears what the user does', () => {
  it('a hit, then its lineage', async () => {
    const calday = expected('m2_0calday');
    const price = expected('m2_0d_fc_price');
    const { view, host } = await open('entity', ['m2_0calday', 'm2_0d_fc_price'], { input: { id: calday.id } });
    expect(contexts(host)).toEqual([]);
    await follow(view, 'used-by', '0D_FC_PRICE');
    const about = { technical_name: '0D_FC_PRICE', object_type: 'IOBJ', id: price.id };
    expect(contexts(host)).toEqual([{ ...about, view: 'entity' }]);

    button(view, 'Show lineage')!.click();
    await idle(view);
    expect(one(view, 'erpl-relationships')).toBeDefined();
    expect(contexts(host).at(-1)).toEqual({ ...about, view: 'lineage' });
    button(view, '← Back')!.click();
    await idle(view);
    expect(one(view, 'erpl-relationships')).toBeUndefined();
    expect(title(view)).toEqual([price.header[0].display_name]);
  });

  it('a change of lens and a click on a row', async () => {
    const want = expected('m3_used_by');
    const { view, host } = await open('lineage', ['m3_used_by'], {
      tool: 'catalog_where_used',
      input: { id: want.id },
    });
    deepQueryAll<HTMLElement>(view, '[role="tab"]').find((t) => visibleText(t) === 'Depends on')!.click();
    await idle(view);
    expect(contexts(host).at(-1)).toMatchObject({ id: want.id, view: 'depends-on' });
  });
});

describe('long sections', () => {
  it('show their first rows and the rest on demand', async () => {
    const { id } = expected('m2_zsdc01');
    const { view } = await open('entity', ['m2_zsdc01'], { input: { id } });
    await idle(view);
    const hidden = () => deepQueryAll(view, '.item[hidden], li[hidden]').length;
    expect(hidden()).toBeGreaterThan(0);
    for (const more of deepQueryAll<HTMLButtonElement>(view, 'button[data-more]')) {
      expect(more.textContent).toMatch(/^Show \d+ more$/);
      more.click();
    }
    await idle(view);
    expect(hidden()).toBe(0);
  });
});

// M1: the search app shows what SQL says (L2), from a tool call of the host to the entity of a hit.
import { afterEach, describe, expect, it } from 'vitest';

import { startApp } from '../../src/mcp-apps/app';
import { click, items, labels, rowLabel, searchInput } from '../components/discover/support';
import { visibleText } from '../support/mount';
import { expected, replay } from '../support/replay';
import { fakeHost } from './fake-host';
import { idle, one, railNames, title } from './support';

const want = expected('m1_search');
const hit = want.top[0];

afterEach(() => document.body.replaceChildren());

async function start(options: Parameters<typeof fakeHost>[1] = {}) {
  const host = fakeHost(replay('m1_search'), options);
  const view = await startApp('search', { targetWindow: host.window });
  await idle(view);
  return { view, host };
}

describe('search app', () => {
  it('searches what the tool was called with (price)', async () => {
    const { view } = await start({ input: { query: 'price' } });
    expect(searchInput(view).value).toBe('price');
    expect(labels(view)).toEqual(want.hits.map(rowLabel));
    expect(labels(view)).toContain(rowLabel(hit));
  });

  it('shows the tree when the tool had no query', async () => {
    const { view } = await start({ input: {} });
    const domains = [...new Set(want.types.map((t: { domain: string }) => t.domain))];
    expect(labels(view)).toEqual(domains.flatMap((domain) => {
      const own = want.types.filter((t: { domain: string }) => t.domain === domain);
      return [`${domain} ${own.reduce((sum: number, t: { n: number }) => sum + t.n, 0)}`,
        ...own.map((t: { object_type: string; n: number }) => `${t.object_type} ${t.n}`)];
    }));
    await click(view, `HCPR ${want.rows_HCPR.length}`);
    for (const row of want.rows_HCPR) expect(labels(view)).toContain(rowLabel(row));
  });

  it('has no sidebar and no rail until a hit is opened', async () => {
    const { view } = await start({ input: { query: 'price' } });
    expect(one(view, 'erpl-sidebar')).toBeUndefined();
    expect(one(view, 'erpl-entity-rail')).toBeUndefined();
    expect(one(view, 'button.back')).toBeUndefined();
  });

  it('opens a hit in the app, asking the host for it, and comes back to the hits', async () => {
    const { view, host } = await start({ input: { query: 'price' } });
    items(view).find((item) => visibleText(item) === rowLabel(hit))!.click();
    await idle(view);
    expect(host.calls).toContainEqual({ name: 'catalog_get', arguments: { id: hit.id } });
    expect(title(view)).toEqual([hit.display_name]);
    expect(railNames(view, 'depends-on').length).toBeGreaterThan(0);

    one(view, 'button.back')!.click();
    await idle(view);
    expect(title(view)).toEqual([]);
    expect(labels(view)).toEqual(want.hits.map(rowLabel));
  });

  it('follows the theme of the host', async () => {
    await start({ theme: 'dark' });
    expect(document.documentElement.dataset.theme).toBe('dark');
  });
});

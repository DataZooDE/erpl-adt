// M1: the search app shows what SQL says (L2), from a tool call of the host to the entity of a hit.
import { afterEach, describe, expect, it } from 'vitest';

import { startApp } from '../../src/mcp-apps/app';
import { rowLabel } from '../components/discover/support';
import { deepQueryAll, visibleText } from '../support/mount';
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

/** The search of a tool call, answered by the host as the server answered it. */
const searched = { tool: 'catalog_search', input: { query: 'price', max_results: 50 } };

const rows = (view: Element) =>
  deepQueryAll(view, 'erpl-mcp-results:not([hidden]) a[data-item]').map((a) =>
    visibleText(a).replace(/ (BW|DDIC|CDS|ABAP) · .*$/, ''));
const input = (view: Element) => deepQueryAll<HTMLInputElement>(view, 'erpl-mcp-results input')[0]!;
const types = (view: Element) => deepQueryAll<HTMLElement>(view, 'erpl-mcp-types:not([hidden]) button.type');

describe('search app', () => {
  it('shows the hits the tool answered, without asking again', async () => {
    const { view, host } = await start(searched);
    expect(input(view).value).toBe('price');
    expect(rows(view)).toEqual(want.hits.map(rowLabel));
    expect(rows(view)).toContain(rowLabel(hit));
    expect(host.calls).toEqual([]);
  });

  it('lists the types of catalog_object_types with their counts, and a type opens its entities', async () => {
    const { view, host } = await start({ tool: 'catalog_object_types', input: {} });
    expect(types(view).map(visibleText)).toEqual(
      want.types.map((t: { object_type: string; n: number }) => `${t.object_type} ${t.n}`),
    );
    expect(deepQueryAll(view, 'a[data-item]')).toEqual([]);
    expect(host.calls).toEqual([]);

    types(view).find((b) => visibleText(b) === `HCPR ${want.rows_HCPR.length}`)!.click();
    await idle(view);
    expect(host.calls).toEqual([
      { name: 'catalog_search', arguments: { query: '', domain: 'BW', object_type: 'HCPR' } },
    ]);
  });

  it('marks the hits the server says are curated', async () => {
    const found = { id: 'a', technical_name: 'ZA', domain: 'BW', object_type: 'ELEM', object_subtype: 'REP', curated: true };
    const { view } = await start({ input: { query: 'za' }, result: { structuredContent: { hits: [found] } } });
    expect(deepQueryAll(view, 'a[data-item]').map(visibleText)).toEqual(['ZA BW · ELEM · REP · curated']);
  });

  it('has no sidebar and no rail until a hit is opened', async () => {
    const { view } = await start(searched);
    expect(one(view, 'erpl-sidebar')).toBeUndefined();
    expect(one(view, 'erpl-entity-rail')).toBeUndefined();
    expect(one(view, 'button.back')).toBeUndefined();
  });

  it('opens a hit in the app, asking the host for it, and comes back to the hits', async () => {
    const { view, host } = await start(searched);
    deepQueryAll<HTMLElement>(view, 'a[data-item]').find((a) => visibleText(a).startsWith(rowLabel(hit)))!.click();
    await idle(view);
    expect(host.calls).toContainEqual({ name: 'catalog_get', arguments: { id: hit.id, sections: ['all'] } });
    expect(title(view)).toEqual([hit.display_name]);
    expect(railNames(view, 'depends-on').length).toBeGreaterThan(0);

    one(view, 'button.back')!.click();
    await idle(view);
    expect(title(view)).toEqual([]);
    expect(rows(view)).toEqual(want.hits.map(rowLabel));
  });

  it('follows the theme of the host', async () => {
    await start({ theme: 'dark' });
    expect(document.documentElement.dataset.theme).toBe('dark');
  });
});

import { describe, expect, it } from 'vitest';

import '../../../src/components/discover';
import { NAVIGATE_EVENT, type NavigateEvent } from '../../../src/components/shared';
import type { RecordedCall } from '../../../src/transport/replay';
import { ReplayTransport } from '../../../src/transport/replay';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';
import { expected, replay } from '../../support/replay';
import { click, explorer, items, labels, search, searchInput } from './support';

const want = expected('v2_discover');
const top = want.top[0] as { id: string; technical_name: string };

const open = (props: Record<string, unknown> = {}) => mount('erpl-discover', props, replay('v2_discover'));

const parts = (view: Element) => ({
  page: deepQueryAll<HTMLElement & { entityId: string }>(view, 'erpl-entity-page')[0],
  rail: deepQueryAll<HTMLElement & { entityId: string }>(view, 'erpl-entity-rail')[0],
});

function routes(view: Element): unknown[] {
  const seen: unknown[] = [];
  view.addEventListener(NAVIGATE_EVENT, (event) => seen.push((event as NavigateEvent).detail.route));
  return seen;
}

const press = async (view: Element, target: Element, key: string) => {
  target.dispatchEvent(new KeyboardEvent('keydown', { key, bubbles: true, composed: true, cancelable: true }));
  await settle(view);
};

const focused = (view: Element) =>
  (explorer(view).shadowRoot!.activeElement as HTMLElement | null) ?? undefined;

describe('erpl-discover', () => {
  it('has explorer, entity page and rail for the selected entity', async () => {
    const view = await open({ selectedId: top.id });
    expect(explorer(view)).toBeDefined();
    const { page, rail } = parts(view);
    expect(page!.entityId).toBe(top.id);
    expect(rail!.entityId).toBe(top.id);
  });

  it('asks to pick an object while none is selected', async () => {
    const view = await open();
    expect(parts(view)).toEqual({ page: undefined, rail: undefined });
    expect(visibleText(view)).toContain('Select an object');
  });

  it('has the search box and no chips, cards or smart match', async () => {
    const view = await open();
    expect(searchInput(view).placeholder).toBe('Search catalog…');
    expect(visibleText(view)).not.toMatch(/Smart match|All domains|Curated only/);
  });

  it('routes to the entity on a row click and marks the selected row', async () => {
    const view = await open();
    const seen = routes(view);
    await search(view, top.technical_name);
    items(view)[0]!.click();
    expect(seen).toEqual([{ name: 'entity', id: top.id }]);
    expect(items(view)[0]!.getAttribute('href')).toBe(`/entity/${encodeURIComponent(top.id)}`);

    (view as HTMLElement & { selectedId: string }).selectedId = top.id;
    await settle(view);
    expect(items(view)[0]!.getAttribute('aria-current')).toBe('page');
  });

  it('moves with the arrow keys from the search box through the results', async () => {
    const view = await open();
    await search(view, top.technical_name);
    searchInput(view).focus();
    await press(view, searchInput(view), 'ArrowDown');
    expect(focused(view)).toBe(items(view)[0]);
    await press(view, items(view)[0]!, 'ArrowDown');
    expect(focused(view)).toBe(items(view)[1]);
    await press(view, items(view)[1]!, 'ArrowUp');
    await press(view, items(view)[0]!, 'ArrowUp');
    expect(focused(view)).toBe(searchInput(view));
  });

  it('opens the first result on Enter in the search box', async () => {
    const view = await open();
    const seen = routes(view);
    await search(view, top.technical_name);
    await press(view, searchInput(view), 'Enter');
    expect(seen).toEqual([{ name: 'entity', id: top.id }]);
  });

  it('opens and closes a tree node with the keyboard', async () => {
    const view = await open();
    const hcpr = () => items(view).find((item) => visibleText(item).startsWith('HCPR'))!;
    await press(view, hcpr(), 'ArrowRight');
    expect(labels(view).join('|')).toContain('ZSDC01');
    expect(hcpr().getAttribute('aria-expanded')).toBe('true');
    await press(view, hcpr(), 'ArrowLeft');
    expect(labels(view).join('|')).not.toContain('ZSDC01');
  });

  it('goes back to the tree when the search is cleared', async () => {
    const view = await open();
    const tree = labels(view);
    await search(view, top.technical_name);
    await search(view, '');
    expect(labels(view)).toEqual(tree);
  });

  it('keeps to the domain the shell asks for', async () => {
    const view = await open({ domain: 'BW' });
    const transport = (view as unknown as { transport: ReplayTransport }).transport;
    await search(view, top.technical_name);
    expect(transport.requests.at(-1)!.arguments).toMatchObject({ domain: 'BW' });
    const other = await open({ domain: 'ABAP' });
    expect(labels(other)).toEqual([]);
    expect(visibleText(other)).toContain('No ABAP objects');
  });

  it('shows everything again when the shell drops the domain attribute', async () => {
    const view = await open();
    const tree = labels(view);
    view.setAttribute('domain', 'ABAP');
    await settle(view);
    expect(labels(view)).toEqual([]);
    view.removeAttribute('domain');
    await settle(view);
    expect(labels(view)).toEqual(tree);
    expect(visibleText(view)).not.toContain('All domains');
  });

  it('shows more rows of a long type on request', async () => {
    const hit = (name: string) => ({ id: name, technical_name: name, display_name: name, domain: 'BW', object_type: 'IOBJ' });
    const page = (cursor: number | undefined, name: string, more: boolean): RecordedCall => ({
      tool: 'catalog_search',
      arguments: { query: '', domain: 'BW', object_type: 'IOBJ', max_results: 100, ...(cursor ? { cursor } : {}) },
      structuredContent: { hits: [hit(name)], has_more: more, next_cursor: more ? 1 : null },
    });
    const transport = new ReplayTransport({
      calls: [
        { tool: 'catalog_object_types', arguments: {}, structuredContent: { types: [{ domain: 'BW', object_type: 'IOBJ', count: 2 }] } },
        { tool: 'catalog_object_subtypes', arguments: {}, structuredContent: { subtypes: [] } },
        page(undefined, 'ZFIRST', true),
        page(1, 'ZSECOND', false),
      ],
    });
    const view = await mount('erpl-discover', {}, transport);
    await click(view, 'IOBJ 2');
    await click(view, 'Show more');
    expect(labels(view)).toEqual(['BW 2', 'IOBJ 2', 'ZFIRST', 'ZSECOND']);
  });

  it('searches for a query it is given', async () => {
    const view = await mount('erpl-catalog-explorer', { query: '0D_FC_PRICE' }, replay('v2_discover'));
    const box = deepQueryAll<HTMLInputElement>(view, 'input')[0]!;
    expect(box.value).toBe('0D_FC_PRICE');
    expect(visibleText(deepQueryAll(view, '[data-item]')[0]!)).toContain(top.technical_name);
  });

  it('says what failed', async () => {
    const view = await mount('erpl-discover', {}, new ReplayTransport({ calls: [] }));
    expect(visibleText(explorer(view))).toContain('no recorded call');
  });
});

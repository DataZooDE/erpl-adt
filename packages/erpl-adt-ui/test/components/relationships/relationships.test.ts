// Behaviour of the Relationships view. Unresolved edges, formulas and paging are synthetic: the
// fixture catalog has none of them.
import { describe, expect, it } from 'vitest';

import '../../../src/components/relationships';
import { NAVIGATE_EVENT, type NavigateEvent } from '../../../src/components/shared';
import { ReplayTransport, type RecordedCall } from '../../../src/transport/replay';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';

type View = HTMLElement & { entityId: string; lens: string };

const get: RecordedCall = {
  tool: 'catalog_get',
  arguments: { id: 'e1' },
  structuredContent: {
    id: 'e1', domain: 'BW', object_type: 'IOBJ', technical_name: 'ZSYN', display_name: 'Synthetic',
  },
};

const edge = (n: number, extra: Record<string, unknown> = {}) => ({
  id: `edge${n}`,
  from_id: `f${n}`,
  to_id: 'e1',
  kind: 'uses_iobj',
  resolution: 'resolved',
  from_technical_name: `ZOBJ${n}`,
  from_object_type: 'ADSO',
  from_display_name: `Object ${n}`,
  ...extra,
});

const usedBy = (edges: unknown[], next: number | null = null, cursor?: number): RecordedCall => ({
  tool: 'catalog_edges',
  arguments: { id: 'e1', direction: 'in', ...(cursor === undefined ? {} : { cursor }) },
  structuredContent: { edges, has_more: next !== null, next_cursor: next },
});

/** The entity's own edges (catalog_edges). */
const outgoing = (edges: unknown[], next: number | null = null, cursor?: number): RecordedCall => ({
  ...usedBy(edges, next, cursor),
  arguments: cursor === undefined ? { id: 'e1' } : { id: 'e1', cursor },
});

// A lens reads both directions: unless a test says otherwise, the entity has no edges of its own.
const transport = (...calls: RecordedCall[]) => new ReplayTransport({ calls: [get, outgoing([]), ...calls] });

const open = (lens: string, replayed: ReplayTransport) =>
  mount<View>('erpl-relationships', { entityId: 'e1', lens }, replayed);

const rows = (view: Element) => deepQueryAll<HTMLElement>(view, '.row');
const tabs = (view: Element) => deepQueryAll<HTMLElement>(view, '[role="tab"]');
const button = (view: Element, label: string) =>
  deepQueryAll<HTMLButtonElement>(view, 'button').find((b) => visibleText(b) === label);

async function routes(run: () => unknown): Promise<unknown[]> {
  const seen: unknown[] = [];
  const listen = (event: Event) => seen.push((event as NavigateEvent).detail.route);
  document.body.addEventListener(NAVIGATE_EVENT, listen);
  await run();
  document.body.removeEventListener(NAVIGATE_EVENT, listen);
  return seen;
}

describe('erpl-relationships', () => {
  it('has the seven lenses as toolbar tabs and marks the current one', async () => {
    const view = await open('used-by', transport(usedBy([])));
    expect(tabs(view).map(visibleText)).toEqual(['Used by', 'Depends on', 'Upstream', 'Downstream', 'Lineage', 'Field lineage', 'Drivers']);
    expect(tabs(view).map((t) => t.getAttribute('aria-selected'))).toEqual(['true', 'false', 'false', 'false', 'false', 'false', 'false']);
  });

  it('switches the lens, asks the router for its address and loads it', async () => {
    const replayed = transport(usedBy([edge(1)]), {
      tool: 'catalog_driver_tree',
      arguments: { id: 'e1' },
      structuredContent: { fields: [{ name: 'MARGIN', formula: 'REVENUE - COST' }] },
    });
    const view = await open('used-by', replayed);
    const seen = await routes(async () => {
      tabs(view)[6]!.click();
      await settle(view);
    });
    expect(seen).toEqual([{ name: 'relate', id: 'e1', lens: 'drivers' }]);
    expect(rows(view).map(visibleText)).toEqual(['MARGIN REVENUE - COST']);
    expect(tabs(view)[6]!.getAttribute('aria-selected')).toBe('true');
  });

  it('moves between the tabs with the arrow keys', async () => {
    const view = await open('used-by', transport(usedBy([])));
    const seen = await routes(() =>
      tabs(view)[0]!.dispatchEvent(new KeyboardEvent('keydown', { key: 'ArrowLeft', bubbles: true })),
    );
    expect(seen).toEqual([{ name: 'relate', id: 'e1', lens: 'drivers' }]);
  });

  it('opens the entity at the other end, and the entity of the view from its subtitle', async () => {
    const view = await open('used-by', transport(usedBy([edge(1)])));
    const seen = await routes(() => {
      rows(view)[0]!.click();
      deepQueryAll<HTMLAnchorElement>(view, 'a')[0]!.click();
    });
    expect(seen).toEqual([
      { name: 'entity', id: 'f1' },
      { name: 'entity', id: 'e1' },
    ]);
  });

  it('writes unresolved edges in muted italic, without a box or a banner', async () => {
    const gone = {
      resolution: 'unresolved',
      from_technical_name: null,
      from_object_type: null,
      from_display_name: null,
    };
    const view = await open('used-by', transport(usedBy([edge(1), edge(2, gone)])));
    // The end without a type sorts before the ADSO.
    const [unresolved, resolved] = rows(view);
    expect(visibleText(unresolved!)).toBe('f2 Not in the catalog uses · unresolved');
    const spans = [...unresolved!.querySelectorAll<HTMLElement>('.cell > *')];
    expect(spans.length).toBeGreaterThan(0);
    for (const span of spans) {
      expect(span.classList.contains('muted')).toBe(true);
      expect(span.getAttribute('style')).toContain('italic');
    }
    expect(resolved!.querySelector('[style*="italic"]')).toBeNull();
    expect(unresolved!.hasAttribute('tabindex')).toBe(false); // there is nothing to open
    expect(deepQueryAll(view, '[role="alert"]')).toEqual([]);
  });

  it('keeps the name of an ambiguous edge, muted and marked', async () => {
    const view = await open('used-by', transport(usedBy([edge(1, { resolution: 'ambiguous' })])));
    expect(visibleText(rows(view)[0]!)).toBe('ZOBJ1 ADSO Object 1 uses · ambiguous');
    expect(rows(view)[0]!.querySelector('[style*="italic"]')).not.toBeNull();
  });

  it('pages with next_cursor until there is no more', async () => {
    const view = await open(
      'used-by',
      transport(usedBy([edge(1), edge(2)], 2), usedBy([edge(3)], null, 2)),
    );
    expect(rows(view)).toHaveLength(2);
    button(view, 'Load more')!.click();
    await settle(view);
    expect(rows(view)).toHaveLength(3);
    expect(button(view, 'Load more')).toBeUndefined();
  });

  it('keeps the rows when the next page fails, and offers it again', async () => {
    const view = await open('used-by', transport(usedBy([edge(1)], 1)));
    button(view, 'Load more')!.click();
    await settle(view);
    expect(rows(view)).toHaveLength(1);
    expect(visibleText(view)).toContain('Could not load more');
    expect(button(view, 'Load more')).toBeDefined();
  });

  it('puts a data flow edge on the side that depends: the CompositeProvider on its input', async () => {
    const input = edge(1, { kind: 'hcpr_input' });
    const consumer = edge(2, { kind: 'xref', from_id: 'e1', to_id: 't2', to_technical_name: 'ZQUERY' });
    const replayed = () => new ReplayTransport({ calls: [get, usedBy([input]), outgoing([consumer])] });
    const depends = await open('depends-on', replayed());
    expect(rows(depends).map(visibleText)).toEqual(['ZOBJ1 ADSO Object 1 Input']);
    const used = await open('used-by', replayed());
    expect(rows(used).map(visibleText)).toEqual(['ZQUERY Cross-reference']);
    const seen = await routes(() => rows(used)[0]!.click());
    expect(seen).toEqual([{ name: 'entity', id: 't2' }]);
  });

  it('keeps the rows in type and name order, also when they arrive with a later page', async () => {
    const mine = edge(1, { from_id: 'e1', to_id: 't1', to_technical_name: 'ZUSED' });
    const view = await open(
      'depends-on',
      new ReplayTransport({
        calls: [
          get,
          outgoing([mine]),
          usedBy([edge(9)], 1),
          usedBy([edge(2, { kind: 'hcpr_input' })], null, 1),
        ],
      }),
    );
    const names = () => rows(view).map((row) => visibleText(row).split(' ')[0]);
    expect(names()).toEqual(['ZUSED']);
    button(view, 'Load more')!.click();
    await settle(view);
    // By type, then name: the end that names no type comes first.
    expect(names()).toEqual(['ZUSED', 'ZOBJ2']);
  });

  it('reads on past a page that holds nothing for the lens', async () => {
    const view = await open(
      'used-by',
      transport(usedBy([edge(1, { kind: 'hcpr_input' })], 1), usedBy([edge(2)], null, 1)),
    );
    expect(rows(view).map(visibleText)).toEqual(['ZOBJ2 ADSO Object 2 uses']);
    expect(button(view, 'Load more')).toBeUndefined();
  });

  it('lists each downstream object once, at its nearest hop, and says when the flow goes on', async () => {
    const hop = (to: string, depth: number, from: string) => ({
      ...edge(depth, { from_id: from, to_id: to, kind: 'hcpr_input', depth }),
      to_technical_name: to.toUpperCase(),
      to_object_type: 'HCPR',
      to_display_name: to,
    });
    const view = await open(
      'downstream',
      transport({
        tool: 'catalog_lineage',
        arguments: { id: 'e1' },
        structuredContent: {
          chain: [hop('a', 1, 'e1'), hop('b', 3, 'a'), hop('b', 2, 'a')],
          truncated: true,
          truncated_by: 'max_depth',
        },
      }),
    );
    expect(rows(view).map(visibleText)).toEqual(['A HCPR a 1', 'B HCPR b 2']);
    expect(visibleText(view)).toContain('The flow goes on beyond what is shown');
  });

  it('says why a lens is empty', async () => {
    const view = await open('used-by', transport(usedBy([])));
    expect(visibleText(view)).toContain('Nothing uses this entity');
  });

  it('shows an error with a retry', async () => {
    const view = await open('depends-on', new ReplayTransport({ calls: [get] }));
    expect(deepQueryAll(view, '[role="alert"]')).toHaveLength(1);
    expect(button(view, 'Retry')).toBeDefined();
  });
});

describe('a list that is not all there', () => {
  const many = Array.from({ length: 10 }, (_, i) => edge(i));
  const placeholder = (view: Element) => deepQueryAll<HTMLInputElement>(view, 'input[type="search"]')[0]!;

  it('words the filter and its empty text as of the loaded rows', async () => {
    const view = await open('used-by', transport(usedBy(many, 10)));
    expect(placeholder(view).placeholder).toBe('Filter the 10 loaded by name or type');
    placeholder(view).value = 'nothing like this';
    placeholder(view).dispatchEvent(new Event('input'));
    await settle(view);
    expect(visibleText(view)).toContain('No match in the 10 loaded');
  });

  it('drops the qualification once everything is there', async () => {
    const view = await open('used-by', transport(usedBy(many)));
    expect(placeholder(view).placeholder).toBe('Filter 10 by name or type');
  });

  it('counts the users of the end of a flow as N+ while there are more', async () => {
    const downstream: RecordedCall = { tool: 'catalog_lineage', arguments: { id: 'e1' }, structuredContent: { chain: [] } };
    const view = await mount<View & { view: string }>('erpl-relationships',
      { entityId: 'e1', lens: 'downstream', view: 'table' }, transport(downstream, usedBy(many, 10)));
    await settle(view);
    expect(visibleText(view)).toContain('See Used by (10+)');
  });
});

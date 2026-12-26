// The arrows of <erpl-lineage-graph> open what they carry: a field table, a DTP's settings, or why
// there is none. A field row starts the trace of that field.
import { afterEach, describe, expect, it } from 'vitest';

import '../../../src/components/lineage';
import { NAVIGATE_EVENT, type NavigateEvent } from '../../../src/components/shared';
import { ReplayTransport, type RecordedCall, type ReplayPayload } from '../../../src/transport/replay';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';
import { expected, fixture } from '../../support/replay';

type Graph = HTMLElement & { entityId: string; direction: string; depth: number };

const picture = fixture<ReplayPayload>('x_graph_both_zsdr01.payload.json');
const nodes: { id: string; technical_name: string }[] = expected('x_graph_both_zsdr01').nodes;
const idOf = (name: string) => nodes.find((n) => n.technical_name === name)!.id;
const [trfn, adso, dtp, rsds] = ['ZTRFN_COMPLEX', 'ZSDR01', 'ZDTP_ERP_SALES', 'ZRSDS_ERP'].map(idOf);

const edge = (from: string, to: string, structuredContent: Record<string, unknown>): RecordedCall => ({
  tool: 'catalog_lineage_edge',
  arguments: { from_id: from, to_id: to },
  structuredContent,
});

const end = (id: string, name: string, type: string) => ({ id, technical_name: name, object_type: type, display_name: name });

const transform = edge(trfn!, adso!, {
  from: end(trfn!, 'ZTRFN_COMPLEX', 'TRFN'),
  to: end(adso!, 'ZSDR01', 'ADSO'),
  kinds: ['lineage'],
  label: 'transform · 3 fields',
  fields: [
    { to_field: 'MATERIAL', from_fields: ['MATNR'], kind: 'direct', changes: false, rule: '1', rule_type: 'StepDirect' },
    { to_field: 'AMOUNT_LOC', from_fields: ['AMOUNT', 'WAERS'], kind: 'formula', changes: true,
      formula: 'SOURCE_FIELDS-AMOUNT * 1.19' },
    { to_field: 'MATERIAL', from_fields: ['MATERIAL'], kind: 'routine', changes: true,
      routine: { kind: 'field', class: 'ZCL_TRFN_ROUTINE', method: 'MAP_FIELD', code: 'result = source_fields-material.' } },
    { to_field: 'FIXED_FLAG', from_fields: [], kind: 'constant', changes: true, constant: 'X' },
  ],
  transformation: end(trfn!, 'ZTRFN_COMPLEX', 'TRFN'),
  routines: [{ kind: 'start', class: 'ZCL_TRFN_ROUTINE', method: 'START_FORM' }],
});

const load = edge(dtp!, adso!, {
  from: end(dtp!, 'ZDTP_ERP_SALES', 'DTPA'),
  to: end(adso!, 'ZSDR01', 'ADSO'),
  kinds: ['lineage'],
  label: 'DTP load',
  fields: [],
  dtp: {
    id: dtp, technical_name: 'ZDTP_ERP_SALES', display_name: 'Load sales from ERP', type: 'standard',
    source: { name: 'ZRSDS_ERP', type: 'RSDS' }, target: { name: 'ZSDR01', type: 'ADSO' },
    source_system: 'ERP', extraction_mode: 'delta', settings: { error_handling: { max_errors: '100' } },
    filters: [], filter_note: 'The filter is not in the catalog.',
  },
  transformations: [{ ...end(trfn!, 'ZTRFN_COMPLEX', 'TRFN'), from_id: rsds, to_id: adso }],
  note: 'A DTP moves records from its source to its target; it maps no fields.',
});

const open = () =>
  mount<Graph>('erpl-lineage-graph', { entityId: adso, depth: 5 },
    new ReplayTransport([picture, { calls: [transform, load] }]));

const arrows = (el: Element) => deepQueryAll<SVGElement>(el, 'polyline.dp-edge[data-arrow]');
const arrow = (el: Element, from: string, to: string) =>
  arrows(el).find((a) => a.getAttribute('data-arrow') === `${from}>${to}`)!;
const panel = (el: Element) => deepQueryAll<HTMLElement>(el, 'erpl-edge-panel')[0];

const routes = (run: () => void) => {
  const seen: unknown[] = [];
  const listen = (event: Event) => seen.push((event as NavigateEvent).detail.route);
  document.body.addEventListener(NAVIGATE_EVENT, listen);
  run();
  document.body.removeEventListener(NAVIGATE_EVENT, listen);
  return seen;
};

afterEach(() => document.body.replaceChildren());

describe('arrows of erpl-lineage-graph', () => {
  it('makes every arrow of the picture a button with a name, a wide hit line and its label', async () => {
    const view = await open();
    const drawn = (picture.calls[0]!.structuredContent!.edges as { from_id: string; to_id: string }[])
      .map((e) => `${e.from_id}>${e.to_id}`);
    expect(arrows(view).map((a) => a.getAttribute('data-arrow')).sort()).toEqual([...new Set(drawn)].sort());
    for (const a of arrows(view)) {
      expect(a.getAttribute('tabindex')).toBe('0');
      expect(a.getAttribute('role')).toBe('button');
      expect(a.previousElementSibling?.classList.contains('edge-hit')).toBe(true);
    }
    expect(arrow(view, trfn!, adso!).getAttribute('aria-label')).toMatch(/: ZTRFN_COMPLEX to ZSDR01\. Show its fields$/);
    // Every label takes a click for its arrow.
    const label = deepQueryAll(view, 'text.dp-edge-label[data-arrow]');
    expect(label.length).toBe(deepQueryAll(view, 'text.dp-edge-label').length);
    expect(label.every((t) => !t.hasAttribute('pointer-events'))).toBe(true);
  });

  it('opens the field table of an arrow on click, and closes it with Escape', async () => {
    const view = await open();
    expect(panel(view)).toBeUndefined();
    const hit = arrow(view, trfn!, adso!).previousElementSibling!;
    hit.dispatchEvent(new MouseEvent('click', { bubbles: true, composed: true }));
    await settle(view);
    const text = visibleText(panel(view)!);
    expect(text).toContain('transform · 3 fields');
    expect(text).toContain('MATERIAL MATNR = Direct');
    expect(text).toContain('AMOUNT_LOC AMOUNT, WAERS ƒ Formula · changes the value SOURCE_FIELDS-AMOUNT * 1.19');
    expect(text).toContain('FIXED_FLAG none 1 Constant · changes the value Constant X');
    expect(text).toContain('Routine: ZCL_TRFN_ROUTINE=>MAP_FIELD');
    expect(text).toContain('Start routine: ZCL_TRFN_ROUTINE=>START_FORM · code not in the catalog');
    // The routine's code is there, folded.
    const code = deepQueryAll<HTMLDetailsElement>(panel(view)!, 'details');
    expect(code.some((d) => !d.open && d.textContent!.includes('result = source_fields-material.'))).toBe(true);
    expect(arrow(view, trfn!, adso!).classList.contains('selected')).toBe(true);

    deepQueryAll(view, '.canvas')[0]!.dispatchEvent(new KeyboardEvent('keydown', { key: 'Escape', bubbles: true }));
    await settle(view);
    expect(panel(view)).toBeUndefined();
    expect(arrow(view, trfn!, adso!).classList.contains('selected')).toBe(false);
  });

  it('opens an arrow with Enter on it', async () => {
    const view = await open();
    arrow(view, dtp!, adso!).dispatchEvent(new KeyboardEvent('keydown', { key: 'Enter', bubbles: true, composed: true }));
    await settle(view);
    expect(visibleText(panel(view)!)).toContain('DTP load');
  });

  it('shows a DTP: no fields, its settings, the filter it cannot show, and the transformation', async () => {
    const view = await open();
    arrow(view, dtp!, adso!).dispatchEvent(new MouseEvent('click', { bubbles: true, composed: true }));
    await settle(view);
    const text = visibleText(panel(view)!);
    expect(text).toContain('it maps no fields');
    expect(text).toContain('Source ZRSDS_ERP (RSDS)');
    expect(text).toContain('Extraction mode Delta');
    expect(text).toContain('Filter The filter is not in the catalog.');
    expect(deepQueryAll(panel(view)!, 'table')).toEqual([]);
    // The transformation's arrow opens in its place.
    deepQueryAll<HTMLButtonElement>(panel(view)!, 'button.link')[0]!.click();
    await settle(view);
    expect(visibleText(panel(view)!)).toContain('transform · 3 fields');
  });

  it('starts the trace of a field from its row', async () => {
    const view = await open();
    arrow(view, trfn!, adso!).dispatchEvent(new MouseEvent('click', { bubbles: true, composed: true }));
    await settle(view);
    const rows = deepQueryAll<HTMLTableRowElement>(panel(view)!, 'tr.field');
    const route = { name: 'relate', id: adso, lens: 'fields', field: 'AMOUNT_LOC' };
    expect(routes(() => rows[1]!.click())).toEqual([route]);
    expect(routes(() => deepQueryAll<HTMLButtonElement>(rows[1]!, 'button.trace')[0]!.click())).toEqual([route]);
    expect(deepQueryAll(rows[1]!, 'button.trace')[0]!.getAttribute('aria-label')).toBe('Trace AMOUNT_LOC in ZSDR01');
  });

  it('opens nothing in a thumbnail', async () => {
    const view = await mount<Graph>('erpl-lineage-graph', { entityId: adso, depth: 5, thumbnail: true },
      new ReplayTransport([picture]));
    expect(arrows(view)).toEqual([]);
  });
});

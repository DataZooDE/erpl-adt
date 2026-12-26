// <erpl-field-lineage>: pick a field, see its way as the server draws it and the same hops as a
// table; without a picture the table stands alone.
import { afterEach, describe, expect, it } from 'vitest';

import '../../../src/components/lineage/field-lineage';
import { NAVIGATE_EVENT, type NavigateEvent } from '../../../src/components/shared';
import { ReplayTransport, type RecordedCall } from '../../../src/transport/replay';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';

type View = HTMLElement & { entityId: string; field: string; direction: string };

const get: RecordedCall = {
  tool: 'catalog_get',
  arguments: { id: 'q' },
  structuredContent: {
    id: 'q', domain: 'BW', object_type: 'ELEM', technical_name: 'ZQ', display_name: 'ZQ',
    fields: [
      { name: '0CALDAY', role: 'row' },
      { name: '0AMOUNT', role: 'key_figure' },
      { name: '1KYFNM', role: 'column' },
    ],
  },
};

const node = (entity: string, field: string, name: string, type: string, depth: number) => ({
  id: `${entity}#${field}`, entity_id: entity, field, technical_name: name, object_type: type,
  display_name: name, object_label: name, lane: 'Other', depth,
});

const svg = '<svg xmlns="http://www.w3.org/2000/svg" width="400" height="100">' +
  '<rect data-node="q#0AMOUNT" class="dp-node"/><rect data-node="a#0AMOUNT" class="dp-node"/>' +
  '<rect data-node="t#AMOUNT" class="dp-node"/>' +
  '<polyline class="dp-edge" data-from="a#0AMOUNT" data-to="q#0AMOUNT" points="0,0 1,1"/></svg>';

const diagram = (rendered: boolean): RecordedCall => ({
  tool: 'catalog_field_lineage_diagram',
  arguments: { id: 'q', field: '0AMOUNT', variant: 'light' },
  structuredContent: {
    id: 'q', field: '0AMOUNT',
    renderer: rendered ? 'anofox' : 'none', svg: rendered ? svg : null,
    ...(rendered ? {} : { reason: 'anofox_visualization is not installed' }),
    nodes: [node('q', '0AMOUNT', 'ZQ', 'ELEM', 0), node('a', '0AMOUNT', 'ZA', 'ADSO', -1),
      node('t', 'AMOUNT', 'ZT', 'TRFN', -2)],
    edges: [
      { from_id: 'a#0AMOUNT', to_id: 'q#0AMOUNT', kind: 'lineage', label: '= copied', rule: 'copied', changes: false },
      { from_id: 't#AMOUNT', to_id: 'a#0AMOUNT', kind: 'lineage', label: 'ƒ formula', rule: 'formula', changes: true,
        formula: 'AMOUNT * 2' },
    ],
    hops: [], complete: true, truncated: false,
  },
});

const open = (props: Record<string, unknown>, rendered = true) =>
  mount<View>('erpl-field-lineage', { entityId: 'q', ...props }, new ReplayTransport({ calls: [get, diagram(rendered)] }));

const routes = (run: () => void) => {
  const seen: unknown[] = [];
  const listen = (event: Event) => seen.push((event as NavigateEvent).detail.route);
  document.body.addEventListener(NAVIGATE_EVENT, listen);
  run();
  document.body.removeEventListener(NAVIGATE_EVENT, listen);
  return seen;
};

afterEach(() => document.body.replaceChildren());

describe('erpl-field-lineage', () => {
  it('offers the fields grouped by their role, rows first', async () => {
    const view = await open({});
    const groups = deepQueryAll<HTMLOptGroupElement>(view, 'optgroup').map((g) => g.label);
    expect(groups).toEqual(['Rows', 'Columns', 'Key figures']);
    expect(visibleText(view)).toContain('Pick a field to see where its value comes from and where it goes.');
    const select = deepQueryAll<HTMLSelectElement>(view, 'select')[0]!;
    select.value = '0AMOUNT';
    expect(routes(() => select.dispatchEvent(new Event('change')))).toEqual([
      { name: 'relate', id: 'q', lens: 'fields', field: '0AMOUNT' },
    ]);
  });

  it('draws the way, opens an object from its box, and lists the hops with their rules', async () => {
    const view = await open({ field: '0AMOUNT' });
    const boxes = deepQueryAll<SVGElement>(view, 'rect[data-node]');
    expect(boxes.map((b) => b.getAttribute('aria-label'))).toContain('AMOUNT in ZT, TRFN. Open the object');
    expect(routes(() => boxes[2]!.dispatchEvent(new MouseEvent('click', { bubbles: true, composed: true }))))
      .toEqual([{ name: 'entity', id: 't' }]);
    const rows = deepQueryAll<HTMLTableRowElement>(view, 'tbody tr').map(visibleText);
    expect(rows).toEqual([
      '2 up ZT TRFN AMOUNT origin: no mapping leads further',
      '1 up ZA ADSO 0AMOUNT AMOUNT in ZT ƒ Formula · changes the value AMOUNT * 2',
      'Start ZQ ELEM 0AMOUNT 0AMOUNT in ZA = Copied',
    ]);
    // A field of another hop is traced from there.
    const other = deepQueryAll<HTMLButtonElement>(view, 'tbody button.link')[0]!;
    expect(routes(() => other.click())).toEqual([{ name: 'relate', id: 't', lens: 'fields', field: 'AMOUNT' }]);
  });

  it('lists the hops alone when there is no picture, and says why', async () => {
    const view = await open({ field: '0AMOUNT' }, false);
    expect(deepQueryAll(view, 'svg')).toEqual([]);
    expect(visibleText(view)).toContain('No picture: anofox_visualization is not installed. The hops are listed below.');
    expect(deepQueryAll(view, 'tbody tr').length).toBe(3);
  });
});

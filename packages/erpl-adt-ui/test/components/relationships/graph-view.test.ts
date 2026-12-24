// The Graph | Table toggle of the two data flow lenses, on recorded pictures and tables.
import { describe, expect, it } from 'vitest';

import '../../../src/components/relationships';
import { NAVIGATE_EVENT, type NavigateEvent } from '../../../src/components/shared';
import { ReplayTransport, type RecordedCall, type ReplayPayload } from '../../../src/transport/replay';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';
import { expected, fixture } from '../../support/replay';

type View = HTMLElement & { entityId: string; lens: string; view: string };

const id: string = expected('x_graph_both_zsdr01').id;

const get: RecordedCall = {
  tool: 'catalog_get',
  arguments: { id },
  structuredContent: { id, domain: 'BW', object_type: 'ADSO', technical_name: 'ZSDR01', display_name: 'ZSDR01' },
};

const hop = (from: string, to: string, depth: number) => ({
  id: `${from}->${to}`,
  from_id: from === 'ZSDR01' ? id : from,
  to_id: to === 'ZSDR01' ? id : to,
  from_technical_name: from,
  to_technical_name: to,
  from_object_type: 'ADSO',
  to_object_type: 'HCPR',
  kind: 'lineage',
  resolution: 'resolved',
  depth,
});

const flow = (direction: string, chain: unknown[]): RecordedCall => ({
  tool: 'catalog_lineage',
  arguments: direction === 'up' ? { id, direction } : { id },
  structuredContent: { chain, truncated: false },
});

const transport = (...names: string[]) =>
  new ReplayTransport([
    { calls: [get, flow('down', [hop('ZSDR01', 'ZSDC01', 1)]), flow('up', [hop('ZRSDS_ERP', 'ZSDR01', 1)])] },
    ...names.map((name) => fixture<ReplayPayload>(`${name}.payload.json`)),
  ]);

const open = (lens: string, view = '', names = ['x_graph_both_zsdr01', 'x_graph_down_zsdr01']) =>
  mount<View>('erpl-relationships', { entityId: id, lens, view }, transport(...names));

const nodeIds = (view: Element) =>
  deepQueryAll(view, 'rect[data-node]').map((n) => n.getAttribute('data-node')).sort();
const rows = (view: Element) => deepQueryAll<HTMLElement>(view, '.row').map(visibleText);
const viewTabs = (view: Element) => deepQueryAll<HTMLElement>(view, '[aria-label="View"] [role="tab"]');

describe('erpl-relationships, data flow views', () => {
  it.each([
    ['downstream', 'x_graph_down_zsdr01'],
    ['lineage', 'x_graph_both_zsdr01'],
  ])('shows %s as a graph unless asked otherwise', async (lens, name) => {
    const view = await open(lens);
    expect(nodeIds(view)).toEqual(expected(name).nodes.map((n: { id: string }) => n.id).sort());
    expect(viewTabs(view).map(visibleText)).toEqual(['Graph', 'Table']);
    expect(viewTabs(view).map((t) => t.getAttribute('aria-selected'))).toEqual(['true', 'false']);
    expect(visibleText(view)).not.toContain('Description'); // the table's header
  });

  it('switches to the table and asks the router for that address', async () => {
    const view = await open('downstream');
    const seen: unknown[] = [];
    const listen = (event: Event) => seen.push((event as NavigateEvent).detail.route);
    document.body.addEventListener(NAVIGATE_EVENT, listen);
    viewTabs(view)[1]!.click();
    await settle(view);
    document.body.removeEventListener(NAVIGATE_EVENT, listen);
    expect(seen).toEqual([{ name: 'relate', id, lens: 'downstream', view: 'table' }]);
    expect(rows(view)).toHaveLength(1);
    expect(nodeIds(view)).toEqual([]);
  });

  it('has a table of both directions for the lineage lens', async () => {
    const view = await open('lineage', 'table');
    expect(rows(view)[0]).toContain('ZRSDS_ERP');
    expect(rows(view)[0]).toContain('1 up');
    expect(rows(view)[1]).toContain('ZSDC01');
    expect(rows(view)[1]).toContain('1 down');
  });

  it('shows the table under the reason when there is no picture', async () => {
    const view = await open('downstream', '', []);
    expect(visibleText(view)).toContain('No graph:');
    expect(rows(view)).toHaveLength(1);
  });

  it('has no view toggle on the other lenses', async () => {
    const view = await open('drivers');
    expect(viewTabs(view)).toEqual([]);
  });
});

// FL (kit side): what the arrow panel and the field trace show equals SQL over the fixture
// catalog (scripts/ci/ui_dod/cases/fl.py, queries fl_arrow_fields and fl_field_walk).
import { afterEach, describe, expect, it } from 'vitest';

import '../../../src/components/lineage';
import '../../../src/components/lineage/field-lineage';
import { ReplayTransport, type ReplayPayload } from '../../../src/transport/replay';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';
import { expected, fixture } from '../../support/replay';

type Row = { to_field: string; from_fields: string[] | null };
type Step = { step_from: string; step_to: string };

afterEach(() => document.body.replaceChildren());

async function panelOf(edgeCase: string) {
  const want = expected(edgeCase) as { from_id: string; to_id: string; rows: Row[] };
  const view = await mount<HTMLElement>('erpl-lineage-graph', { entityId: expected('x_graph_both_zsdr01').id, depth: 5 },
    new ReplayTransport([fixture<ReplayPayload>('x_graph_both_zsdr01.payload.json'),
      fixture<ReplayPayload>(`${edgeCase}.payload.json`)]));
  const line = deepQueryAll<SVGElement>(view, 'polyline.dp-edge[data-arrow]')
    .find((a) => a.getAttribute('data-arrow') === `${want.from_id}>${want.to_id}`);
  expect(line, 'the arrow is in the picture').toBeTruthy();
  line!.dispatchEvent(new MouseEvent('click', { bubbles: true, composed: true }));
  await settle(view);
  return { panel: deepQueryAll<HTMLElement>(view, 'erpl-edge-panel')[0]!, want };
}

const cells = (row: HTMLTableRowElement) => [...row.cells].map((c) => visibleText(c));

describe('FL1: an arrow lists the fields SQL has', () => {
  for (const edgeCase of ['fl_edge_ztrfn_zsdr01', 'fl_edge_zrsds_ztrfn']) {
    it(edgeCase, async () => {
      const { panel, want } = await panelOf(edgeCase);
      const rows = deepQueryAll<HTMLTableRowElement>(panel, 'tr.field').map((r) => {
        const [target, source] = cells(r);
        return `${target!.split(' ')[0]} <- ${source}`;
      });
      expect(rows.sort()).toEqual(want.rows
        .map((r) => `${r.to_field} <- ${r.from_fields?.join(', ') || 'none'}`).sort());
    });
  }

  it('fl_edge_zdtp_zsdr01: a DTP maps no fields', async () => {
    const { panel, want } = await panelOf('fl_edge_zdtp_zsdr01');
    expect(want.rows).toEqual([]);
    expect(deepQueryAll(panel, 'tr.field')).toEqual([]);
    expect(visibleText(panel)).toContain('maps no fields');
    expect(visibleText(panel)).toContain('ZDTP_ERP_SALES');
  });
});

describe('FL2: the way of a field equals the SQL walk', () => {
  for (const [fieldCase, field] of [['fl_field_zsdr01_material', 'MATERIAL'],
    ['fl_field_zq_overview_0calmonth', '0CALMONTH']] as const) {
    it(fieldCase, async () => {
      const want = expected(fieldCase) as { id: string; steps: Step[] };
      const view = await mount<HTMLElement>('erpl-field-lineage', { entityId: want.id, field },
        new ReplayTransport(fixture<ReplayPayload>(`${fieldCase}.payload.json`)));
      const keys = new Set([`${want.id}#${field}`, ...want.steps.flatMap((s) => [s.step_from, s.step_to])]);
      // A box per object and field, in the picture and in the table.
      const boxes = deepQueryAll<SVGElement>(view, 'rect[data-node]').map((r) => r.getAttribute('data-node'));
      expect(new Set(boxes)).toEqual(keys);
      expect(deepQueryAll(view, 'tbody tr').length).toBe(keys.size);
      // An arrow per pair of boxes SQL has a step for.
      const lines = deepQueryAll<SVGElement>(view, 'polyline.dp-edge')
        .map((l) => `${l.getAttribute('data-from')}>${l.getAttribute('data-to')}`);
      expect(new Set(lines)).toEqual(new Set(want.steps.map((s) => `${s.step_from}>${s.step_to}`)));
      expect(visibleText(view)).not.toContain('No picture');
    });
  }
});

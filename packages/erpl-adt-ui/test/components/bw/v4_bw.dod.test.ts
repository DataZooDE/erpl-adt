// SQL DoD (L2): what the BW section shows equals what SQL reads from the fixture catalog.
import { describe, expect, it } from 'vitest';

import '../../../src/components/bw';
import type { ErplBwSection } from '../../../src/components/bw';
import { parseEntity } from '../../../src/models';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';
import { expected, fixture, replay } from '../../support/replay';
import { block, facts, labels, tableRows } from './support';

async function section(name: string) {
  const want = expected(name);
  const transport = replay(name);
  const entity = await transport.getEntity(want.id);
  const el = await mount<ErplBwSection>('erpl-bw-section', { entity }, transport);
  return { el, want };
}

/** The given columns of a SQL row as the label/value lines the screen should have. */
const lines = (row: Record<string, unknown>, columns: [string, string][]) =>
  Object.fromEntries(columns.filter(([, c]) => row[c] !== null).map(([label, c]) => [label, String(row[c])]));

describe('InfoObject', () => {
  it('shows exception aggregation and unit of 0D_FC_PRICE', async () => {
    const { el, want } = await section('v4_iobj_price');
    const row = want.iobj[0];
    expect(labels(el)).toEqual(['INFOOBJECT']);
    expect(facts(el, 'iobj')).toEqual({
      ...lines(row, [['Type', 'iobj_type'], ['Aggregation', 'aggregation'], ['Unit', 'unit_iobj'], ['Decimals', 'decimals']]),
      'Exception aggregation': `${row.exception_aggregation} by ${row.exception_ref_iobj}`,
    });
  });

  it('shows the non-cumulative flows of 0D_FC_N_STK', async () => {
    const { el, want } = await section('v4_iobj_stock');
    const row = want.iobj[0];
    expect(facts(el, 'iobj')).toEqual({
      ...lines(row, [['Type', 'iobj_type'], ['Aggregation', 'aggregation'], ['Exception aggregation', 'exception_aggregation'],
        ['Inflow', 'inflow_iobj'], ['Outflow', 'outflow_iobj']]),
      'Non-cumulative': 'Yes',
    });
  });

  it('lists the attributes of 0D_FC_CUST', async () => {
    const { el, want } = await section('v4_iobj_cust');
    expect(labels(el)).toEqual(['INFOOBJECT', 'ATTRIBUTES']);
    const kind = { NAV: 'navigation', DIS: 'display' } as Record<string, string>;
    expect(tableRows(el, 'attributes')).toEqual(want.attributes.map((a: any) => [
      a.attribute_iobj,
      [kind[a.attr_type] ?? a.attr_type, a.time_dependent ? 'time-dependent' : ''].filter(Boolean).join(' · '),
      a.nav_name ?? '',
    ]));
  });
});

const sorted = (rows: string[][]) => rows.map((r) => r.join('|')).sort();

describe('CompositeProvider ZSDC01', () => {
  it('shows the union node, its inputs and their mapping counts', async () => {
    const { el, want } = await section('v4_hcpr');
    const node = want.hcpr_nodes[0];
    expect(labels(el)).toEqual([`${node.node_type} ${node.node}`.toUpperCase(), 'MAPPINGS']);
    expect(tableRows(el, `node-${node.node}`)).toEqual(want.hcpr_inputs.map((i: any) => [
      i.provider, i.provider_type, i.alias,
      String(want.hcpr_mapping_counts.find((c: any) => c.input === i.input).n),
    ]));
  });

  it('shows every mapping as target ← source', async () => {
    const { el, want } = await section('v4_hcpr');
    expect(want.hcpr_mappings.length).toBeLessThanOrEqual(200);
    expect(sorted(tableRows(el, 'mappings'))).toEqual(sorted(want.hcpr_mappings.map((m: any) =>
      [m.target_field, `← ${m.source_field}`, m.input])));
  });
});

describe('ADSO ZT133E1', () => {
  it('shows the settings as text', async () => {
    const { el, want } = await section('v4_adso');
    const row = want.adso[0];
    const flags: [string, string][] = [
      ['Activate data', 'activate_data'], ['Write change log', 'write_changelog'], ['Unique data records', 'unique_records'],
      ['Direct update', 'direct_update'], ['Planning mode', 'planning_mode'], ['Non-cumulative key figures', 'is_ncum'],
      ['Snapshot scenario', 'snapshot'], ['Cube delta only', 'cube_delta_only'],
    ];
    const shown = facts(el, 'settings');
    expect(labels(el)).toEqual(['SETTINGS']);
    expect(shown['Model type']).toBe(row.model_type);
    for (const [label, column] of flags) expect(shown[label]).toBe(row[column] ? 'Yes' : 'No');
  });
});

describe('Transformation ZTRFN_COMPLEX', () => {
  it('shows source, target, rules and routines', async () => {
    const { el, want } = await section('v4_trfn');
    const s = want.trfn_settings[0];
    expect(labels(el)).toEqual(['TRANSFORMATION', 'RULES', 'ROUTINES']);
    expect(facts(el, 'trfn')).toEqual({
      Source: `${s.source_name} (${s.source_type})`,
      Target: `${s.target_name} (${s.target_type})`,
    });
    expect(tableRows(el, 'rules').map((r) => r.slice(0, 3))).toEqual(
      want.trfn_rules.map((r: any) => [r.targets, r.sources, r.rule]));
    expect(tableRows(el, 'routines')).toEqual(want.trfn_routines.map((r: any) =>
      [[r.kind, `${r.class_name}=>${r.method}`, r.field].filter(Boolean).join(' · ')]));
  });

  it('says how many parts were not read and lists them on demand', async () => {
    const { el, want } = await section('v4_trfn');
    const unread = block(el, 'unread')!;
    const count = `${want.unknown[0].total} parts not read`;
    expect(visibleText(unread)).toContain(count);
    for (const part of want.unknown) expect(visibleText(el)).not.toContain(part.path);

    deepQueryAll<HTMLButtonElement>(unread, 'button')[0]!.click();
    await settle(el);
    expect(deepQueryAll(block(el, 'unread')!, 'li span').map(visibleText)).toEqual(want.unknown.map((u: any) => u.path));
  });

  it('reads the recorded answer the same way through parseEntity', () => {
    const call = fixture<{ calls: { structuredContent: Record<string, unknown> }[] }>('v4_trfn.payload.json').calls[0]!;
    expect(parseEntity(call.structuredContent).bw!.schemaComplete).toBe(false);
  });
});

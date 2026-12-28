// SQL DoD (L2): the query, DTP, DataSource and process chain blocks show what SQL reads from the fixture catalog.
import { afterEach, describe, expect, it } from 'vitest';

import '../../../src/components/bw';
import type { ErplBwSection } from '../../../src/components/bw';
import { mount, visibleText } from '../../support/mount';
import { expected, replay } from '../../support/replay';
import { block, facts, links, tableRows } from './support';

afterEach(() => document.body.replaceChildren());

async function section(name: string) {
  const want = expected(name);
  const transport = replay(name);
  const entity = await transport.getEntity(want.id);
  const el = await mount<ErplBwSection>('erpl-bw-section', { entity }, transport);
  return { el, want };
}

const AXES: Record<string, string> = { rows: 'Rows', columns: 'Columns', free: 'Free' };
const WORDS: Record<string, string> = {
  Optional: 'optional', UserEntry: 'manual entry', SAPExit: 'SAP exit', ReplacementPath: 'replacement path',
};
const KINDS = (component: string, formula: string) =>
  component === 'formula' ? 'calculated' : formula.includes(' WHERE ') ? 'restricted' : 'basic';
const OPERATORS: Record<string, string> = { LessThan: '<', TopN: 'top', GreaterThan: '>' };

describe.each(['x_query_overview', 'x_query_customer', 'x_query_stock'])('query %s', (name) => {
  it('links the provider', async () => {
    const { el, want } = await section(name);
    const provider = want.x_query_provider[0].provider;
    expect(facts(el, 'query').Provider).toBe(provider);
    expect(links(el).map(([text]) => text)).toContain(provider);
  });

  it('lists rows, columns and free characteristics in order', async () => {
    const { el, want } = await section(name);
    const rows = tableRows(el, 'axes').map((r) => [r[0], r[1]]);
    const wanted = ['rows', 'columns', 'free'].flatMap((axis) =>
      want.x_query_axes.filter((r: any) => r.axis === axis).map((r: any) => [AXES[axis], r.name]));
    expect(rows).toEqual(wanted);
  });

  it('shows the filters as fixed or default values', async () => {
    const { el, want } = await section(name);
    expect(tableRows(el, 'filters')).toEqual(want.x_query_filters.map((r: any) => [r.name, r.formula, r.kind]));
  });

  it('shows the key figures with what they compute', async () => {
    const { el, want } = await section(name);
    expect(tableRows(el, 'keyfigures')).toEqual(want.x_query_keyfigures.map((r: any) =>
      [r.name, KINDS(r.component_type, r.formula), r.formula]));
  });

  it('shows the variables', async () => {
    const { el, want } = await section(name);
    const rows = tableRows(el, 'variables');
    expect(rows).toHaveLength(want.x_query_variables.length);
    want.x_query_variables.forEach((v: any, i: number) => {
      expect(rows[i]![0]).toContain(v.name);
      expect(rows[i]![0]).toContain(v.description);
      expect(rows[i]![1]).toBe(v.info_object);
      expect(rows[i]![3]).toBe(`${WORDS[v.input_type]} · ${WORDS[v.proc_type]}`);
    });
  });

  it('summarises the conditions', async () => {
    const { el, want } = await section(name);
    const rows = tableRows(el, 'conditions');
    expect(rows).toHaveLength(want.x_query_conditions.length);
    want.x_query_conditions.forEach((c: any, i: number) => {
      expect(rows[i]![1]).toContain(`${OPERATORS[c.operator]} ${c.value}`);
    });
  });
});

describe('DTP', () => {
  it('shows source, target and type, the ends linked', async () => {
    const { el, want } = await section('x_dtp');
    const row = want.x_dtp[0];
    expect(facts(el, 'dtp')).toMatchObject({
      Type: row.dtp_type,
      Source: `${row.source_name} (${row.source_type})`,
      'Source system': row.source_system,
      Target: `${row.target_name} (${row.target_type})`,
    });
    expect(links(el).map(([text]) => text)).toEqual(expect.arrayContaining([row.source_name, row.target_name]));
    expect(visibleText(el)).not.toContain('No view');
  });
});

describe('DataSource', () => {
  it('shows the settings, segments and fields', async () => {
    const { el, want } = await section('x_rsds');
    const row = want.x_rsds_settings[0];
    expect(facts(el, 'rsds')).toMatchObject({
      'Source system': row.source_system,
      Type: expect.stringContaining(row.rsds_type),
      'Delta process': row.delta_process,
      'Application component': row.application_component,
    });
    expect(facts(el, 'rsds').Adapter).toContain(row.adapter);
    expect(facts(el, 'rsds')).toMatchObject({ 'Generic delta field': 'MATNR', 'Real-time delta': 'No' });
    expect(facts(el, 'rsds').delta).toBeUndefined();
    expect(visibleText(block(el, 'segments')!)).toContain(`PSA version ${row.psa_version}`);
    expect(tableRows(el, 'rsds-fields')).toEqual(want.x_rsds_fields.map((f: any) =>
      [f.name, f.data_type, f.conversion_routine ?? '', f.transfer ? 'Yes' : 'No']));
    expect(visibleText(el)).not.toContain('No view');
  });
});

describe('process chain', () => {
  it('shows the start and every step in order, the DTP linked', async () => {
    const { el, want } = await section('x_chain');
    const row = want.x_chain_settings[0];
    expect(facts(el, 'chain')).toEqual({
      Starts: `Scheduled from ${row.start_date} ${row.start_time}`,
      'Repeats every': row.repeats_every,
    });
    const shown = tableRows(el, 'chain-steps');
    expect(shown).toHaveLength(row.step_count);
    want.x_chain_steps.forEach((s: any, i: number) => {
      expect(shown[i]![0]).toBe(String(s.position));
      expect(shown[i]![1]).toContain(`(${s.step_type})`);
      expect(shown[i]![2]).toBe(
        (s.object ?? s.variant) + (s.load_source ? ` (${s.load_source} → ${s.load_target})` : ''));
      expect(shown[i]![3]).toBe(s.after ?? '');
    });
    expect(links(el).map(([text]) => text)).toContain('ZDTP_ERP_SALES');
  });
});

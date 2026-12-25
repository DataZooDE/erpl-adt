// Behaviours of the query, DTP, DataSource and transformation blocks on captured and small
// synthetic definitions.
import { afterEach, describe, expect, it } from 'vitest';

import '../../../src/components/bw';
import type { ErplBwSection } from '../../../src/components/bw';
import { parseEntity } from '../../../src/models';
import { ReplayTransport, type RecordedCall } from '../../../src/transport/replay';
import { mount, visibleText } from '../../support/mount';
import { fixture } from '../../support/replay';
import { block, facts, labels, links, tableRows } from './support';

const show = (json: Record<string, unknown>, transport?: ReplayTransport) =>
  mount<ErplBwSection>('erpl-bw-section', { entity: parseEntity(json) }, transport);
const captured = (name: string) => fixture<Record<string, any>>(`queries/${name}.json`);
const bwOnly = (bw: Record<string, unknown>) => ({ id: 'E1', domain: 'BW', object_type: 'X', bw });

afterEach(() => document.body.replaceChildren());

describe('query variables', () => {
  it('show type, entry and the default value the definition holds, not its hint', async () => {
    const el = await show(captured('variables'));
    const rows = tableRows(el, 'variables');
    const p21 = rows.find((r) => r[0]!.startsWith('0D_FC_P21'))!;
    expect(p21.slice(1)).toEqual([
      '0D_FC_PH2', 'characteristic value · single value', 'mandatory, initial allowed · manual entry',
      '= FC014 (Pressure Cooker)',
    ]);
    const tr23 = rows.find((r) => r[0]!.startsWith('0D_FC_TR23'))!;
    expect(tr23[2]).toBe('text · single value');
    expect(tr23[4]).toBe('');
  });
});

describe('query conditions', () => {
  it('compare with a variable by its name', async () => {
    const el = await show(captured('condition'));
    expect(tableRows(el, 'conditions')[0]![1]).toContain('> 0D_FC_F01');
  });

  it('list exceptions with their alert levels', async () => {
    const definition = {
      info_provider: 'ZCUBE',
      main_component: {
        columns: [{ info_object_name: '1KYFNM', kind: 'CustomDimension', members: [{ id: 'M1', description: { value: 'Revenue' } }] }],
        exceptions: [{
          active: false,
          description: { value: 'Low revenue' },
          tokens: [{ alert_level: 3, operator: 'Between', from_value: { value: '1' }, to_value: { value: '9' }, first_member: { member: 'M1' } }],
        }],
      },
    };
    const el = await show(bwOnly({ query_components: [{ ordinal: 0, name: 'ZQ', component_type: 'QUERY', role: 'component', definition }] }));
    expect(tableRows(el, 'exceptions')).toEqual([['Low revenue (inactive)', 'Revenue', 'Level 3 (good): 1 to 9']]);
    expect(labels(el)).toEqual(['QUERY', 'EXCEPTIONS']);
  });
});

describe('reusable key figures', () => {
  it('are listed as restricted and calculated, with exception aggregation', async () => {
    const el = await show(captured('measures'));
    const rows = tableRows(el, 'keyfigures');
    expect(rows).toContainEqual(['0TCT_MCA1_CK310', 'calculated', '0TCTTIMEALL / 0TCTQUCOUNT [exception: SUM]']);
    expect(rows.find((r) => r[0] === '0TCT_MCA1_RK323')![1]).toBe('restricted');
  });
});

describe('structures', () => {
  it('name their members under the axis', async () => {
    const definition = {
      info_provider: 'ZCUBE',
      main_component: {
        columns: [{
          info_object_name: '1KYFNM', kind: 'CustomDimension', description: { value: 'Key Figures' },
          members: [{ description: { value: 'Revenue' }, child_members: [{ description: { value: 'Net' } }] }],
        }],
      },
    };
    const el = await show(bwOnly({ query_components: [
      { ordinal: 0, name: '1KYFNM', component_type: 'DIMENSION', role: 'columns' },
      { ordinal: 1, name: 'ZQ', component_type: 'QUERY', role: 'component', definition },
    ] }));
    expect(tableRows(el, 'axes')).toEqual([['Columns', '1KYFNM', 'Key Figures: Revenue, Net']]);
  });
});

describe('DTP filters', () => {
  it('show include, exclude and routine', async () => {
    const el = await show(bwOnly({
      dtp_settings: {
        dtp_type: 'FLEXIBLE', source_name: 'A', source_type: 'RSDS', target_name: 'B', target_type: 'ADSO',
        request_selection_mode: 'DELTA', semantic_groups: ['0CALDAY', '0COMP_CODE'],
        extraction: { packageSize: '50000' }, error_handling: { errorDtp: 'ZDTP_ERROR' },
        definition: { program_flow: [{ id: 'SRC', name: 'DataSource' }, { id: 'TRG', name: 'Target Node' }] },
      },
      dtp_filters: [
        { field: '0CALDAY', selected: true, low: '20240101', high: '20241231', op: 'BT', excluding: false, routine: 'l_t_range-low = sy-datum.' },
        { field: '0COMP_CODE', low: '2000', op: 'EQ', excluding: true },
      ],
    }));
    expect(facts(el, 'dtp')).toMatchObject({
      'Update mode': 'DELTA',
      'Semantic group': '0CALDAY, 0COMP_CODE',
      'Package size': '50000',
      'Error DTP': 'ZDTP_ERROR',
      'Program flow': 'DataSource → Target Node',
    });
    expect(tableRows(el, 'dtp-filters')).toEqual([
      ['0CALDAY', 'BT 20240101 – 20241231', 'Yes'],
      ['0COMP_CODE', 'not EQ 2000', ''],
    ]);
  });
});

const edge = (from: string, to: string, kind: string) => ({
  id: `${from}->${to}#${kind}`, from_id: `id-${from}`, to_id: `id-${to}`, kind, resolution: 'resolved',
  from_technical_name: from, to_technical_name: to,
});
const page = (tool: string, edges: unknown[]): RecordedCall => ({
  tool,
  arguments: { id: 'E1', max_results: 500 },
  structuredContent: { edges, has_more: false, next_cursor: null },
});

const incoming = (edges: unknown[]): RecordedCall => ({
  ...page('catalog_edges', edges),
  arguments: { id: 'E1', direction: 'in', max_results: 500 },
});

describe('transformation', () => {
  it('links its source, which is an incoming data flow', async () => {
    const transport = new ReplayTransport({ calls: [
      page('catalog_edges', [edge('T', 'ZSDR01', 'lineage')]),
      incoming([edge('ZRSDS_ERP', 'T', 'lineage')]),
    ] });
    const el = await show(bwOnly({ trfn_settings: { source_name: 'ZRSDS_ERP', target_name: 'ZSDR01' } }), transport);
    expect(links(el)).toEqual([['ZRSDS_ERP', '/entity/id-ZRSDS_ERP'], ['ZSDR01', '/entity/id-ZSDR01']]);
  });
});

describe('joins', () => {
  it('say the join type once', async () => {
    const el = await show(bwOnly({
      hcpr_nodes: [{
        node: 'J1', node_type: 'join',
        joins: [{ joinType: 'leftOuter', join_type: 'leftOuter', cardinality: 'CN_1', left_fields: ['A'], right_fields: ['B'] }],
      }],
    }));
    expect(visibleText(block(el, 'node-J1')!)).toContain('Join: A = B · joinType leftOuter · cardinality CN_1');
    expect(visibleText(el)).not.toContain('join_type');
  });
});

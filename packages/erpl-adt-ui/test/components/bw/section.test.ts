// Behaviours of the BW section, on the legacy fixtures and small synthetic definitions.
import { afterEach, describe, expect, it, vi } from 'vitest';

import '../../../src/components/bw';
import type { ErplBwSection } from '../../../src/components/bw';
import { parseEntity } from '../../../src/models';
import { ReplayTransport, type RecordedCall } from '../../../src/transport/replay';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';
import { fixture } from '../../support/replay';
import { block, facts, labels, links, tableRows } from './support';

const legacy = (name: string) => fixture<Record<string, any>>(`legacy/${name}.json`);
const bwOnly = (bw: Record<string, unknown>) => ({ id: 'E1', domain: 'BW', object_type: 'X', bw });
const show = (json: Record<string, unknown>, transport?: ReplayTransport) =>
  mount<ErplBwSection>('erpl-bw-section', { entity: parseEntity(json) }, transport);

afterEach(() => document.body.replaceChildren());

describe('erpl-bw-section', () => {
  it('shows nothing for an entity without a bw block', async () => {
    const el = await show({ id: 'E1', domain: 'DDIC' });
    expect(visibleText(el)).toBe('');
  });

  it('uses no card element and no shadow', async () => {
    for (const name of ['iobj_price', 'iobj_customer', 'adso', 'hcpr', 'trfn']) {
      const el = await show(legacy(name));
      expect(deepQueryAll(el, '[class*="card"], erpl-card')).toEqual([]);
    }
    const styles = (customElements.get('erpl-bw-section') as any).elementStyles.map((s: any) => s.cssText).join('');
    expect(styles).not.toMatch(/box-shadow|border-radius/);
  });

  it('shows stock coverage, fixed unit and compounding', async () => {
    const json = legacy('iobj_stock');
    Object.assign(json.bw.infoobject, {
      fixed_unit: 'MON',
      stock_coverage: { periods: 3, demand_keyfigure: 'ZDEMAND' },
    });
    json.bw.iobj_compounding = [{ compound_iobj: '0COMP_CODE' }];
    const el = await show(json);
    expect(facts(el, 'iobj')).toMatchObject({
      'Fixed unit': 'MON',
      'Stock coverage periods': '3',
      'Demand key figure': 'ZDEMAND',
      'Compounded with': '0COMP_CODE',
    });
  });

  it('shows master data, texts and hierarchies of a characteristic', async () => {
    const el = await show(legacy('iobj_customer'));
    expect(facts(el, 'iobj')).toMatchObject({
      'Master data': 'Yes',
      Texts: 'Yes',
      Hierarchies: 'Yes (TIME_DEPENDENT_STRUCTURE)',
    });
    expect(facts(el, 'iobj')['Exception aggregation']).toBeUndefined();
  });

  it('shows joins, constants and nulls of a join node', async () => {
    const el = await show(bwOnly({
      hcpr_nodes: [{
        node: 'J1',
        node_type: 'join',
        joins: [{ joinType: 'leftOuter', cardinality: 'CN_1', left_fields: ['CUSTOMER'], right_fields: ['0CUSTOMER'] }],
      }],
      hcpr_mappings: [
        { node: 'J1', input: 'A', target_field: 'FLAG', constant: 'X' },
        { node: 'J1', input: 'A', target_field: 'NOTHING', is_null: true },
      ],
    }));
    expect(labels(el)).toEqual(['JOIN J1', 'MAPPINGS']);
    expect(visibleText(block(el, 'node-J1')!)).toContain('Join: CUSTOMER = 0CUSTOMER · joinType leftOuter · cardinality CN_1');
    expect(tableRows(el, 'mappings')).toEqual([['FLAG', "← constant 'X'", 'A'], ['NOTHING', '← null', 'A']]);
  });

  it('narrows the mappings with the filter', async () => {
    const el = await show(legacy('hcpr'));
    const input = deepQueryAll<HTMLInputElement>(el, 'input')[0]!;
    input.value = 'doctype';
    input.dispatchEvent(new Event('input'));
    await settle(el);
    const targets = tableRows(el, 'mappings').map((r) => r[0]);
    expect(targets.length).toBeGreaterThan(0);
    expect(targets.every((t) => t === 'ZDOCTYPE')).toBe(true);
  });

  it('draws at most 200 mappings and says how many more', async () => {
    const hcpr_mappings = Array.from({ length: 230 }, (_, i) => ({ node: 'U1', input: 'A', target_field: `F${i}`, source_field: 'S' }));
    const el = await show(bwOnly({ hcpr_mappings }));
    expect(tableRows(el, 'mappings')).toHaveLength(200);
    expect(visibleText(block(el, 'mappings')!)).toContain('30 more — narrow the filter.');
  });

  it('shows formulas, constants, lookups and expands a routine source', async () => {
    const json = legacy('trfn');
    json.bw.trfn_routines[0].abap_source = 'METHOD start.\nENDMETHOD.';
    json.bw.trfn_routines[0].language = 'sqlscript';
    const el = await show(json);
    const details = tableRows(el, 'rules').map((r) => r[3]);
    expect(details).toContain('SOURCE_FIELDS-AMOUNT * 1.19');
    expect(details).toContain("constant 'X'");
    expect(details).toContain('lookup IOBJ 0MATERIAL');
    expect(tableRows(el, 'routines')[0]![0]).toContain('SQLScript');

    expect(visibleText(el)).not.toContain('METHOD start.');
    deepQueryAll<HTMLElement>(block(el, 'routines')!, '.row')[0]!.click();
    await settle(el);
    expect(visibleText(el)).toContain('METHOD start.');
  });

  it('says how many more unknown parts there are than it lists', async () => {
    const el = await show(bwOnly({ schema_complete: false, unknown_parts: ['a@b'], unknown_parts_total: 4 }));
    expect(visibleText(el)).toContain('4 parts not read');
    deepQueryAll<HTMLButtonElement>(el, 'button')[0]!.click();
    await settle(el);
    expect(visibleText(el)).toContain('… and 3 more');
  });

  it('uses the singular for one unread part', async () => {
    const el = await show(bwOnly({ unknown_parts: ['a@b'], schema_complete: false }));
    expect(visibleText(el)).toContain('1 part not read');
  });

  it('names the blocks it has no view for', async () => {
    const el = await show(bwOnly({ openhub_settings: { kind: 'S' } }));
    expect(visibleText(el)).toContain('openhub_settings');
  });
});

// The edge payloads as catalog_edges answers them, names included.
const edge = (from: string, to: string, kind: string, resolution = 'resolved') => ({
  id: `${from}->${to}#${kind}`, from_id: `id-${from}`, to_id: `id-${to}`, kind, resolution,
  from_technical_name: from, to_technical_name: resolution === 'resolved' ? to : null,
});
const page = (tool: string, edges: unknown[], id = 'E1', cursor?: number, next: number | null = null): RecordedCall => ({
  tool,
  arguments: { id, max_results: 500, ...(cursor ? { cursor } : {}) },
  structuredContent: { edges, has_more: next !== null, next_cursor: next },
});

const incoming = (edges: unknown[]): RecordedCall => {
  const call = page('catalog_edges', edges);
  return { ...call, arguments: { ...call.arguments, direction: 'in' } };
};

describe('InfoObject references', () => {
  it('link to the entity when the catalog has it, across pages', async () => {
    const transport = new ReplayTransport({ calls: [
      page('catalog_edges', [edge('P', '0CALDAY', 'exception_ref')], 'E1', undefined, 500),
      page('catalog_edges', [edge('P', '0CURRENCY', 'unit_of', 'unresolved')], 'E1', 500),
    ] });
    const el = await show({ ...legacy('iobj_price'), id: 'E1' }, transport);
    expect(links(el)).toEqual([['0CALDAY', '/entity/id-0CALDAY']]);
    expect(facts(el, 'iobj').Unit).toBe('0CURRENCY');
  });

  it('link the inputs of a CompositeProvider and announce the navigation', async () => {
    const transport = new ReplayTransport({ calls: [
      page('catalog_edges', [edge('ZSDC01', '0CALDAY', 'uses_iobj')]),
      incoming([edge('ZSDR01', 'ZSDC01', 'hcpr_input')]),
    ] });
    const el = await show({ ...legacy('hcpr'), id: 'E1' }, transport);
    expect(links(el)).toContainEqual(['ZSDR01', '/entity/id-ZSDR01']);
    expect(links(el)).toContainEqual(['0CALDAY', '/entity/id-0CALDAY']);

    const heard = vi.fn();
    el.addEventListener('erpl-navigate', (e) => heard((e as CustomEvent).detail.route));
    deepQueryAll<HTMLAnchorElement>(el, 'a').find((a) => visibleText(a) === 'ZSDR01')!.click();
    expect(heard).toHaveBeenCalledWith({ name: 'entity', id: 'id-ZSDR01' });
  });

  it('link the lookup target of a transformation rule', async () => {
    const transport = new ReplayTransport({ calls: [page('catalog_edges', [edge('T', '0MATERIAL', 'trfn_lookup')])] });
    const el = await show({ ...legacy('trfn'), id: 'E1' }, transport);
    expect(links(el)).toContainEqual(['0MATERIAL', '/entity/id-0MATERIAL']);
    expect(tableRows(el, 'rules').map((r) => r[3])).toContain('lookup IOBJ 0MATERIAL');
  });

  it('stay plain text when the server cannot answer', async () => {
    const el = await show(legacy('iobj_price'), new ReplayTransport({ calls: [] }));
    expect(links(el)).toEqual([]);
    expect(facts(el, 'iobj').Unit).toBe('0CURRENCY');
  });
});

describe('the fields of a MultiProvider or InfoCube', () => {
  const fields = [
    { ordinal: 0, name: 'ZCUST', info_object: 'ZCUST', description: 'Customer', dimension: 'ZDIM1' },
    { ordinal: 1, name: 'ZAMOUNT', info_object: 'ZAMOUNT', role: 'key_figure', aggregation: 'SUM' },
  ];

  it('are listed with InfoObject, dimension and role', async () => {
    const el = await show(bwOnly({ provider_fields: fields }));
    expect(tableRows(el, 'fields')).toEqual([
      ['ZCUST', 'ZCUST', 'ZDIM1', ''],
      ['ZAMOUNT', 'ZAMOUNT', '', 'key figure · SUM'],
    ]);
    expect(block(el, 'other')).toBeUndefined();
  });

  it('stop at 200 rows and say how many are left', async () => {
    const many = Array.from({ length: 205 }, (_, i) => ({ name: `F${i}` }));
    const el = await show(bwOnly({ provider_fields: many }));
    expect(tableRows(el, 'fields')).toHaveLength(200);
    expect(visibleText(el)).toContain('5 more');
  });

  it('are not repeated where another view already shows the object', async () => {
    const el = await show(bwOnly({ provider_fields: fields, adso_settings: { model_type: 'x' } }));
    expect(block(el, 'fields')).toBeUndefined();
  });
});

describe('the codes of a DataSource', () => {
  const rsds = (rsds_type: string, name: string) =>
    bwOnly({ rsds_settings: { rsds_type, adapter: { name } } });

  it('are put in words where they are known, the code kept', async () => {
    expect(facts(await show(rsds('D', 'ASCIICONV')), 'rsds'))
      .toMatchObject({ Type: 'Transaction data (D)', Adapter: 'Text file (ASCIICONV)' });
    expect(facts(await show(rsds('HIER', 'ZOWN')), 'rsds')).toMatchObject({ Type: 'Hierarchies (HIER)', Adapter: 'ZOWN' });
    expect(facts(await show(rsds('X', 'constructor')), 'rsds')).toMatchObject({ Type: 'X', Adapter: 'constructor' });
  });
});

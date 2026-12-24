// Ports the behaviours of the Dart BW model tests; the fixtures are catalog_get answers captured
// from a catalog built of test/testdata/bw.
import { describe, expect, it } from 'vitest';

import { parseEntity, parseField } from '../../src/models';
import { fixture } from '../support/replay';

const entity = (name: string) => parseEntity(fixture(`legacy/${name}.json`));

describe('CatalogEntity.bw', () => {
  it('is null without a bw block or when the block is not an object', () => {
    expect(parseEntity({ id: 'a', domain: 'DDIC' }).bw).toBeNull();
    expect(parseEntity({ bw: 'nonsense' }).bw).toBeNull();
    expect(parseEntity({ bw: [1] }).bw).toBeNull();
  });

  it('ignores unknown keys and keeps missing values null', () => {
    const bw = parseEntity({
      bw: { infoobject: { iobj_type: 'KYF', brand_new: 1 }, brand_new_block: [1, 2] },
    }).bw!;
    expect(bw.infoObject!.iobjType).toBe('KYF');
    expect(bw.infoObject!.aggregation).toBeNull();
    expect(bw.infoObject!.decimals).toBeNull();
    expect(bw.infoObject!.compounding).toEqual([]);
    expect(bw.infoObject!.attributes).toEqual([]);
    expect([bw.adso, bw.hcpr, bw.trfn]).toEqual([null, null, null]);
    expect(bw.schemaComplete).toBe(true);
    expect(bw.unknownParts).toEqual([]);
    expect(bw.unknownPartsTotal).toBe(0);
  });

  it('tolerates wrong types', () => {
    const bw = parseEntity({
      bw: {
        infoobject: { iobj_type: 7, decimals: 'two', has_texts: 'yes' },
        iobj_attributes: 'none',
        hcpr_inputs: [1, null],
        trfn_rules: [{ source_fields: 'MATNR' }],
        unknown_parts: null,
      },
    }).bw!;
    expect(bw.infoObject!.iobjType).toBe('7');
    expect(bw.infoObject!.decimals).toBeNull();
    expect(bw.infoObject!.hasTexts).toBeNull();
    expect(bw.infoObject!.attributes).toEqual([]);
    expect(bw.hcpr!.inputs).toEqual([]);
    expect(bw.trfn!.rules).toHaveLength(1);
    expect(bw.trfn!.rules[0]!.sourceFields).toEqual([]);
  });
});

describe('InfoObject', () => {
  it('reads a key figure with exception aggregation and unit', () => {
    const iobj = entity('iobj_price').bw!.infoObject!;
    expect(iobj).toMatchObject({
      aggregation: 'SUM',
      exceptionAggregation: 'AV0',
      exceptionRefIobj: '0CALDAY',
      unitIobj: '0CURRENCY',
      decimals: 2,
      isKeyFigure: true,
      isNonCumulative: false,
    });
  });

  it('reads non-cumulative flows and stock coverage', () => {
    const iobj = entity('iobj_stock').bw!.infoObject!;
    expect(iobj).toMatchObject({
      isNonCumulative: true,
      inflowIobj: '0D_FC_K_IN',
      outflowIobj: '0D_FC_K_OUT',
    });
    const coverage = parseEntity({
      bw: {
        infoobject: {
          stock_coverage: { periods: 3, stock_keyfigure: 'S', demand_keyfigure: 'D' },
        },
      },
    }).bw!.infoObject!.stockCoverage!;
    expect(coverage).toMatchObject({
      periods: 3,
      stockKeyfigure: 'S',
      demandKeyfigure: 'D',
      timeGranularity: null,
    });
  });

  it('reads attributes, compounding and master data flags', () => {
    const iobj = entity('iobj_customer').bw!.infoObject!;
    expect(iobj.attributes[0]).toEqual({
      name: '0D_FC_INDUS',
      type: 'NAV',
      timeDependent: true,
      navName: '0D_FC_CUST__0D_FC_INDUS',
    });
    expect(iobj.hasMasterData).toBe(true);
    expect(iobj.hasHierarchies).toBe(true);
    const compounded = parseEntity({
      bw: {
        infoobject: { iobj_type: 'CHA' },
        iobj_compounding: [{ compound_iobj: '0COMP_CODE', ordinal: 0 }],
      },
    }).bw!;
    expect(compounded.infoObject!.compounding).toEqual(['0COMP_CODE']);
  });
});

describe('providers and transformations', () => {
  it('reads ADSO settings', () => {
    const adso = entity('adso').bw!.adso!;
    expect(adso.modelType).toBe('standard');
    expect(adso.rows).toContainEqual({ label: 'Write change log', value: 'Yes' });
  });

  it('lists other ADSO settings after the flags, without repeating them', () => {
    const adso = parseEntity({
      bw: {
        adso_settings: {
          activate_data: false,
          ncum_time: '0CALDAY',
          settings: { activateData: 'false', ncumtim: '0CALDAY', planningLevel: 2, nested: {} },
        },
      },
    }).bw!.adso!;
    expect(adso.rows).toEqual([
      { label: 'Activate data', value: 'No' },
      { label: 'Non-cumulative time characteristic', value: '0CALDAY' },
      { label: 'planningLevel', value: '2' },
    ]);
  });

  it('reads CompositeProvider nodes, inputs, mappings and joins', () => {
    const hcpr = entity('hcpr').bw!.hcpr!;
    expect(hcpr.nodes).toHaveLength(1);
    expect(hcpr.nodes[0]).toMatchObject({ name: 'U1', type: 'union' });
    expect(hcpr.inputs.map((i) => i.provider)).toEqual(['ZSDR01', 'ZSDR02']);
    expect(hcpr.mappings[0]).toMatchObject({ target: '0CALDAY', source: '0CALDAY' });
    const join = parseEntity({
      bw: {
        hcpr_nodes: [
          {
            node: 'J1',
            node_type: 'join',
            joins: [{ joinType: 'leftOuter', left_fields: ['A'], right_fields: ['B'] }],
          },
        ],
      },
    }).bw!.hcpr!.nodes[0]!.joins[0]!;
    expect(join).toEqual({
      leftFields: ['A'],
      rightFields: ['B'],
      properties: { joinType: 'leftOuter' },
    });
  });

  it('keeps an empty constant', () => {
    const mappings = parseEntity({
      bw: { hcpr_mappings: [{ target_field: 'A', constant: '' }, { target_field: 'B' }] },
    }).bw!.hcpr!.mappings;
    expect(mappings.map((m) => m.constant)).toEqual(['', null]);
  });

  it('reads transformation rules, routines and the incomplete flag', () => {
    const bw = entity('trfn').bw!;
    expect(bw.trfn!.sourceName).toBe('ZRSDS_ERP');
    expect(bw.trfn!.rules).toHaveLength(6);
    expect(bw.trfn!.rules[2]!.formula).toBe('SOURCE_FIELDS-AMOUNT * 1.19');
    expect(bw.trfn!.rules[2]!.sourceFields).toEqual(['AMOUNT', 'WAERS']);
    expect(bw.trfn!.rules[5]!.lookupObject).toBe('0MATERIAL');
    expect(bw.trfn!.routines.at(-1)!.method).toBe('MAP_FIELD');
    expect(bw.schemaComplete).toBe(false);
    expect(bw.unknownParts).toEqual(['newerFlag', 'source.segment.element@newAttr']);
    expect(bw.unknownPartsTotal).toBe(2);
  });
});

describe('field annotations', () => {
  // catalog_get sends an object for BW fields and a list of lines for CDS.
  it('reads an annotation object', () => {
    const fields = entity('iobj_price').fields;
    expect(fields).toHaveLength(1);
    expect(fields[0]).toMatchObject({
      exceptionAggregation: 'AV0 by 0CALDAY',
      nonCumulative: false,
      annotations: null,
    });
  });

  it('reads non_cumulative and several reference characteristics', () => {
    const field = parseField({ name: 'S', annotations: { non_cumulative: true } });
    expect(field.nonCumulative).toBe(true);
    expect(field.exceptionAggregation).toBeNull();
    expect(
      parseField({
        annotations: {
          exception_aggregation: { type: 'MAX', ref_characteristics: ['0CALDAY', '0MATERIAL'] },
        },
      }).exceptionAggregation,
    ).toBe('MAX by 0CALDAY, 0MATERIAL');
  });

  it('keeps annotation lines as lines', () => {
    const field = parseField({ name: 'S', annotations: ['@Semantics.amount: true'] });
    expect(field.annotations).toEqual(['@Semantics.amount: true']);
  });
});

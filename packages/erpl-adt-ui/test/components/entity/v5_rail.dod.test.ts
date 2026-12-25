// SQL DoD (L2) of the entity rail: every section as shown equals what SQL says.
import { describe, expect, it } from 'vitest';

import '../../../src/components/entity/rail';
import { kindLabel } from '../../../src/components/shared/format';
import { mount, settle } from '../../support/mount';
import { expected, fixture, replay } from '../../support/replay';
import { button, facts, headings, rows } from './rail.support';

const CASES = ['v5_0calday', 'v5_0currency', 'v5_0d_fc_price', 'v5_zsdr01', 'v5_zsdc01'];

type Row = Record<string, string>;

/** What catalog_get recorded, to know whether the server says who changed the entity. */
function payload(name: string): Row {
  const file = fixture<{ calls: { tool: string; structuredContent: Row }[] }>(`${name}.payload.json`);
  return file.calls.find((c) => c.tool === 'catalog_get')!.structuredContent;
}

describe('entity rail equals SQL', () => {
  it.each(CASES)('%s', async (name) => {
    const want = expected(name);
    const el = await mount('erpl-entity-rail', { entityId: want.id }, replay(name));

    const p = want.provenance[0];
    const changedBy = 'changed_by' in payload(name) ? p.changed_by : null;
    const provenance = [
      ['System', p.system_sid],
      [p.domain === 'BW' ? 'InfoArea' : 'Package', p.package_or_infoarea],
      ['Changed by', changedBy],
      ['Changed at', p.changed_at && `${p.changed_at.slice(0, 16)} UTC`],
      ['Extracted', p.extracted_at && `${p.extracted_at.slice(0, 16)} UTC`],
    ].filter(([, value]) => value);
    expect(facts(el)).toEqual(Object.fromEntries(provenance));

    for (const [section, key] of [['depends-on', 'depends_on'], ['used-by', 'used_by']] as const) {
      const all = want[key] as Row[];
      const lines = all.map((r) => `${r.technical_name} ${kindLabel(r.kind!)}`);
      const more = button(el, section);
      expect(more !== undefined, section).toBe(all.length > 20);
      if (more) {
        expect(rows(el, section)).toHaveLength(20);
        more.click();
        await settle(el);
      }
      // The rail groups by type; SQL lists the data flow first.
      expect(rows(el, section).sort(), section).toEqual([...lines].sort());
    }

    expect(rows(el, 'downstream').sort()).toEqual(
      want.downstream.map((r: { technical_name: string; depth: number }) =>
        `${r.technical_name} ${r.depth} ${r.depth === 1 ? 'hop' : 'hops'}`).sort(),
    );
    expect(rows(el, 'drivers')).toEqual(want.drivers.map((r: Row) => `${r.name} ${r.formula}`));
    expect(headings(el).includes('DRIVERS')).toBe(want.drivers.length > 0);
  });

  it('covers the use cases', () => {
    expect(expected('v5_0calday').used_by.map((r: Row) => r.technical_name)).toEqual(['0D_FC_PRICE', 'ZSDC01', 'ZT133E1']);
    expect(expected('v5_zsdr01').downstream).toEqual([
      { technical_name: 'ZSDC01', depth: 1 },
      { technical_name: 'ZQ_SALES_BY_CUSTOMER', depth: 2 },
      { technical_name: 'ZQ_SALES_OVERVIEW', depth: 2 },
    ]);
    // A CompositeProvider depends on its inputs, and they are used by it.
    const inputs = expected('v5_zsdc01').depends_on.filter((r: Row) => r.kind === 'hcpr_input');
    expect(inputs.map((r: Row) => r.technical_name)).toEqual(['ZSDR01', 'ZSDR02']);
    expect(expected('v5_zsdc01').depends_on.slice(0, 2)).toEqual(inputs);
    expect(expected('v5_zsdr01').used_by.map((r: Row) => r.technical_name)).toEqual(['ZSDC01']);
  });
});

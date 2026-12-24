// M2: the entity app shows what SQL says (L2): page, BW section and rail in one column.
import { afterEach, describe, expect, it } from 'vitest';

import { startApp } from '../../src/mcp-apps/app';
import { deepQueryAll, visibleText } from '../support/mount';
import { expected, fixture, replay } from '../support/replay';
import { fakeHost } from './fake-host';
import { follow, idle, names, one, railNames, title } from './support';

const CASES = ['m2_0d_fc_price', 'm2_0d_fc_n_stk', 'm2_0calday', 'm2_zsdc01', 'm2_ztrfn_complex'];

afterEach(() => document.body.replaceChildren());

async function start(cases: string[], options: Parameters<typeof fakeHost>[1]) {
  const host = fakeHost(replay(...cases), options);
  const view = await startApp('entity', { targetWindow: host.window });
  await idle(view);
  return { view, host };
}

const pageText = (view: Element) => visibleText(one(view, 'erpl-entity-page')!);

describe('entity app', () => {
  it.each(CASES)('%s: header, pill and rail equal SQL', async (name) => {
    const want = expected(name);
    const header = want.header[0];
    const { view } = await start([name], { input: { id: want.id } });

    expect(title(view)).toEqual([header.display_name]);
    expect(pageText(view)).toContain(`${header.domain} · ${header.object_type} · ${header.technical_name}`);
    expect(deepQueryAll(view, 'erpl-pill').map(visibleText)).toEqual(header.incomplete ? ['Incomplete'] : []);
    for (const button of deepQueryAll<HTMLElement>(view, '[data-section] button')) button.click();
    await idle(view);
    expect(railNames(view, 'used-by').sort()).toEqual(names(want.rail_used_by, 'technical_name'));
    expect(railNames(view, 'depends-on').sort()).toEqual(names(want.rail_depends_on, 'technical_name'));
    expect(one(view, 'erpl-sidebar')).toBeUndefined();
    expect(one(view, 'button.back')).toBeUndefined();
  });

  it('says what the BW definition says (exception aggregation, stock flows)', async () => {
    for (const name of ['m2_0d_fc_price', 'm2_0d_fc_n_stk']) {
      const want = expected(name);
      const iobj = want.iobj[0];
      const { view } = await start([name], { input: { id: want.id } });
      const text = visibleText(one(view, 'erpl-bw-section')!);
      for (const value of [iobj.iobj_type, iobj.exception_aggregation, iobj.exception_ref_iobj,
        iobj.unit_iobj, iobj.inflow_iobj, iobj.outflow_iobj]) {
        if (value) expect(text).toContain(value);
      }
    }
  });

  it('counts the mappings of ZSDC01 and lists the unread parts of ZTRFN_COMPLEX', async () => {
    const hcpr = expected('m2_zsdc01');
    const { view } = await start(['m2_zsdc01'], { input: { id: hcpr.id } });
    const text = visibleText(one(view, 'erpl-bw-section')!);
    for (const row of hcpr.hcpr_mapping_counts) expect(text).toContain(row.input);
    const payload = fixture<{ calls: { tool: string; structuredContent: any }[] }>('m2_zsdc01.payload.json');
    const got = payload.calls.find((c) => c.tool === 'catalog_get')!.structuredContent.bw.hcpr_mappings;
    expect(got).toHaveLength(hcpr.hcpr_mapping_counts.reduce((sum: number, r: { n: number }) => sum + r.n, 0));

    const trfn = expected('m2_ztrfn_complex');
    const other = (await start(['m2_ztrfn_complex'], { input: { id: trfn.id } })).view;
    one(other, '[data-block="unread"] button')!.click();
    await idle(other);
    const unread = visibleText(one(other, '[data-block="unread"]')!);
    for (const row of trfn.unknown) expect(unread).toContain(row.path);
  });

  it('loads a USED BY entity in the app and goes back', async () => {
    const calday = expected('m2_0calday');
    const price = expected('m2_0d_fc_price');
    const { view, host } = await start(['m2_0calday', 'm2_0d_fc_price'], { input: { id: calday.id } });
    await follow(view, 'used-by', '0D_FC_PRICE');
    expect(host.calls).toContainEqual({ name: 'catalog_get', arguments: { id: price.id, sections: ['all'] } });
    expect(title(view)).toEqual([price.header[0].display_name]);
    expect(railNames(view, 'depends-on').sort()).toEqual(names(price.rail_depends_on, 'technical_name'));

    one(view, 'button.back')!.click();
    await idle(view);
    expect(title(view)).toEqual([calday.header[0].display_name]);
  });

  it('takes the id from the result when the host sends no input', async () => {
    const want = expected('m2_0d_fc_price');
    const { view } = await start(['m2_0d_fc_price'], { result: { structuredContent: { id: want.id } } });
    expect(title(view)).toEqual([want.header[0].display_name]);
  });

  it('reports a failed tool call', async () => {
    const { view } = await start(['m2_0d_fc_price'], {
      result: { isError: true, content: [{ type: 'text', text: 'No catalog database' }] },
    });
    expect(visibleText(one(view, '[role="alert"]')!)).toContain('No catalog database');
  });

  it('offers no action the app cannot carry out', async () => {
    const want = expected('m2_0calday');
    const { view } = await start(['m2_0calday'], { input: { id: want.id } });
    expect(pageText(view)).not.toContain('Curate');
    expect(pageText(view)).not.toContain('Add business context');
    expect(one(view, '[aria-label="More actions"]')).toBeUndefined();
  });
});

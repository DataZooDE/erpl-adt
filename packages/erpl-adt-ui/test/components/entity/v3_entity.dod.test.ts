// SQL DoD (L2) of the entity page: header, pill and fields as shown equal what SQL says.
import { describe, expect, it } from 'vitest';

import '../../../src/components/entity/page';
import { deepQueryAll, mount, visibleText } from '../../support/mount';
import { expected, replay } from '../../support/replay';

const CASES = ['v3_0d_fc_price', 'v3_0d_fc_n_stk', 'v3_zsdc01', 'v3_zt133e1', 'v3_ztrfn_complex'];

describe('entity page equals SQL', () => {
  it.each(CASES)('%s', async (name) => {
    const want = expected(name);
    const header = want.header[0];
    const page = await mount(
      'erpl-entity-page',
      { entityId: want.id, now: new Date('2026-12-24T12:00:00') },
      replay(name),
    );

    const title = deepQueryAll(page, 'h1').map(visibleText);
    expect(title).toEqual([header.display_name]);
    expect(deepQueryAll(page, '.subtitle').map(visibleText)).toEqual([
      `${header.domain} · ${header.object_type} · ${header.technical_name} · extracted today`,
    ]);
    expect(header.extracted_at.startsWith('2026-12-24')).toBe(true);
    expect(deepQueryAll(page, 'erpl-pill').map(visibleText)).toEqual(
      header.incomplete ? ['Incomplete'] : header.curated ? ['Curated'] : [],
    );

    // The page's own fields table, not the tables of the BW section inside the page.
    const table = page.shadowRoot!.querySelector('erpl-divided-table');
    const rows = (table ? deepQueryAll(table, '.row') : []).map((row) =>
      [...row.querySelectorAll('.cell')].map((cell) => visibleText(cell)),
    );
    const cells = want.fields.map((f: Record<string, string | boolean>) => [
      f.is_key ? `${f.name} key` : f.name,
      f.role,
      f.type,
      f.description,
    ]);
    const sorted = (list: string[][]) => list.map((c) => c.join(' | ')).sort();
    expect(sorted(rows)).toEqual(sorted(cells));
  });
});

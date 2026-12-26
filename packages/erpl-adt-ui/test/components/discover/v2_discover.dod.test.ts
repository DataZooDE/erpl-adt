// L2: the explorer shows what SQL says about the fixture catalog.
import { describe, expect, it } from 'vitest';

import '../../../src/components/discover';
import { mount } from '../../support/mount';
import { expected, replay } from '../../support/replay';
import { click, labels, rowLabel, search } from './support';

const want = expected('v2_discover');
const open = () => mount('erpl-discover', {}, replay('v2_discover'));

type TypeCount = { domain: string; object_type: string; n: number };
type Row = { technical_name: string; display_name: string; object_subtype: string | null };

describe('v2 discover against SQL', () => {
  it('shows the domains and types with their counts', async () => {
    const view = await open();
    const types = want.types as TypeCount[];
    const domains = [...new Set(types.map((t) => t.domain))];
    expect(labels(view)).toEqual(
      domains.flatMap((domain) => {
        const own = types.filter((t) => t.domain === domain);
        // A query element group is named, with its code beside the name.
        const label = (type: string) => (type === 'ELEM' ? 'Query elements ELEM' : type);
        return [`${domain} ${own.reduce((sum, t) => sum + t.n, 0)}`, ...own.map((t) => `${label(t.object_type)} ${t.n}`)];
      }),
    );
  });

  it('lists the rows of a type (UC3: BW, HCPR, ZSDC01)', async () => {
    const view = await open();
    const hcpr = `HCPR ${want.rows_HCPR.length}`;
    await click(view, hcpr);
    const shown = labels(view);
    const from = shown.indexOf(hcpr) + 1;
    expect(shown.slice(from, from + want.rows_HCPR.length)).toEqual(want.rows_HCPR.map(rowLabel));
  });

  it('splits a type by subtype and loses no row', async () => {
    const view = await open();
    await click(view, `IOBJ ${want.rows_IOBJ.length}`);
    for (const s of want.subtypes) await click(view, `${s.object_subtype} ${s.n}`);
    const names = new Set((want.rows_IOBJ as Row[]).map(rowLabel));
    const shownRows = labels(view).filter((label) => names.has(label));
    expect(shownRows.sort()).toEqual((want.rows_IOBJ as Row[]).map(rowLabel).sort());
  });

  it('puts the exact name first when searching (UC1: 0D_FC_PRICE)', async () => {
    const view = await open();
    await search(view, '0D_FC_PRICE');
    expect(labels(view)[0]).toBe(rowLabel(want.top[0]));
  });
});

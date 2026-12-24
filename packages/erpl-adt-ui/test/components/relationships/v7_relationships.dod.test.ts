// SQL DoD of the Relationships view: the rows of each lens equal what SQL says.
import { describe, expect, it } from 'vitest';

import '../../../src/components/relationships';
import { kindLabel } from '../../../src/components/shared/format';
import { deepQueryAll, mount, visibleText } from '../../support/mount';
import { expected, replay } from '../../support/replay';

type Row = Record<string, string | number>;

const cells = (view: Element) =>
  deepQueryAll(view, '.row').map((row) => [...row.querySelectorAll('.cell')].map(visibleText));

const open = (name: string, lens: string) =>
  mount('erpl-relationships', { entityId: expected(name).id, lens }, replay(name));

const sorted = (rows: string[][]) => rows.map((row) => row.join(' | ')).sort();

describe('erpl-relationships against SQL', () => {
  it.each([
    ['v7_used_by', 'used-by', 'from'],
    ['v7_depends_on', 'depends-on', 'to'],
  ] as const)('%s', async (name, lens, side) => {
    const want = expected(name);
    const view = await open(name, lens);
    expect(sorted(cells(view))).toEqual(
      sorted(
        want.rows.map((r: Row) => [
          r[`${side}_technical_name`],
          r[`${side}_object_type`],
          r[`${side}_display_name`],
          kindLabel(String(r.kind)),
        ]),
      ),
    );
    // Every edge of the catalog is there (paging adds nothing on the fixture).
    expect(cells(view)).toHaveLength(want.counts[0][lens === 'used-by' ? 'used_by' : 'depends_on']);
  });

  it('downstream of ZSDR01 is ZSDC01', async () => {
    const want = expected('v7_downstream');
    const view = await open('v7_downstream', 'downstream');
    expect(cells(view).map((row) => [row[0], row.at(-1)])).toEqual(
      want.rows.map((r: Row) => [r.technical_name, String(r.depth)]),
    );
  });

  it('has no drivers on the fixture', async () => {
    expect(expected('v7_drivers').rows).toEqual([]);
    const view = await open('v7_drivers', 'drivers');
    expect(cells(view)).toEqual([]);
    expect(visibleText(view)).toContain('No calculated fields');
  });

  it.each(['v7_used_by', 'v7_depends_on', 'v7_downstream', 'v7_drivers'])(
    'heads %s with the entity',
    async (name) => {
      const [header] = expected(name).header;
      const view = await open(name, 'used-by');
      expect(deepQueryAll(view, 'h1').map(visibleText)).toEqual([header.display_name]);
      expect(visibleText(view)).toContain(`${header.domain} · ${header.object_type} · ${header.technical_name}`);
    },
  );
});

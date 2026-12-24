// The Sync status view on synthetic answers: the states the fixture catalog does not have.
import { describe, expect, it } from 'vitest';

import '../../../src/components/sync';
import { ReplayTransport, type RecordedCall } from '../../../src/transport/replay';
import { deepQueryAll, mount, visibleText } from '../../support/mount';

const run = (counts: Record<string, number>, status = 'ok', id = 'r') => ({
  id,
  started_at: '2026-01-05 08:00:00',
  finished_at: '2026-01-05 08:01:00',
  mode: 'incremental',
  scope: 'infoarea:ZFIXTURES',
  status,
  ...counts,
});

const stats = (more: Record<string, number> = {}): RecordedCall => ({
  tool: 'catalog_stats',
  arguments: {},
  structuredContent: { entity_count: 50, ...more },
});

const runs = (list: unknown[]): RecordedCall => ({
  tool: 'catalog_sync_status',
  arguments: {},
  structuredContent: { runs: list },
});

const view = (...calls: RecordedCall[]) => mount('erpl-sync-status', {}, new ReplayTransport({ calls }));

const rows = (element: Element) => deepQueryAll(element, '.item').map(visibleText);
const pills = (element: Element) =>
  deepQueryAll(element, 'erpl-pill').map((p) => `${p.getAttribute('kind')} ${visibleText(p)}`);

describe('erpl-sync-status', () => {
  it.each([
    [{ changed: 2, unchanged: 6 }, '2 changed · 6 unchanged'],
    [{ unchanged: 8 }, '8 unchanged'],
    [{ added: 50 }, '50 added'],
    [{ changed: 1, added: 2, removed: 3, unchanged: 4 }, '1 changed · 2 added · 3 removed · 4 unchanged'],
    [{}, 'No changes'],
  ])('sums up a run of %o as "%s"', async (counts, label) => {
    const element = await view(stats(), runs([run(counts)]));
    expect(rows(element)).toEqual([`2026-01-05 08:01 UTC InfoArea ZFIXTURES incremental ${label}`]);
  });

  it.each([
    ['partial', 'Partial'],
    ['interrupted', 'Interrupted'],
  ])('marks a last run that was %s in the header and in its row', async (status, word) => {
    const element = await view(stats(), runs([run({ added: 1 }, status, 'b'), run({ added: 2 }, 'ok', 'a')]));
    expect(pills(element)).toEqual([`warning ${word}`, `warning ${word}`]);
    expect(rows(element)[0]).toContain(`1 added ${word}`);
  });

  it('shows no header pill when only an earlier run was not ok', async () => {
    const element = await view(stats(), runs([run({ added: 1 }, 'ok', 'b'), run({ added: 2 }, 'partial', 'a')]));
    const header = deepQueryAll(element, 'erpl-page-header')[0]!;
    expect(header.querySelector('erpl-pill')).toBeNull();
    expect(pills(element)).toEqual(['warning Partial']);
  });

  it('sets unresolved edges apart only when there are some', async () => {
    const none = await view(stats({ unresolved_edge_count: 0 }), runs([]));
    expect(deepQueryAll(none, '.warn')).toEqual([]);
    const some = await view(stats({ unresolved_edge_count: 3 }), runs([]));
    expect(deepQueryAll(some, '.warn').map(visibleText)).toEqual(['3']);
  });

  it('says so when nothing was ever synced', async () => {
    const element = await view(stats(), runs([]));
    expect(visibleText(element)).toContain('No sync runs yet');
    expect(visibleText(element)).not.toContain('Last run');
  });

  it('shows why the catalog could not be read', async () => {
    const element = await view(stats(), {
      tool: 'catalog_sync_status',
      arguments: {},
      isError: true,
      text: 'catalog is locked',
    });
    expect(deepQueryAll(element, '[role="alert"]').map(visibleText)).toEqual([
      expect.stringContaining('catalog is locked'),
    ]);
  });

  it('has no cards and no icons', async () => {
    const element = await view(stats(), runs([run({ added: 1 })]));
    expect(deepQueryAll(element, 'svg, img, .card')).toEqual([]);
  });
});

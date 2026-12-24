// SQL DoD of the Sync status view: what it shows is what SQL says about the fixture catalog.
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';

import '../../../src/components/sync';
import { scopeLabel } from '../../../src/components/shared/scope';
import { expected, replay } from '../../support/replay';
import { deepQueryAll, mount, visibleText } from '../../support/mount';

const STRIP = [
  ['Entities', 'entity_count'],
  ['Fields', 'field_count'],
  ['Edges', 'edge_count'],
  ['Unresolved', 'unresolved_edge_count'],
  ['Curated', 'curated_entity_count'],
] as const;

describe('erpl-sync-status against SQL', () => {
  beforeEach(() => {
    vi.useFakeTimers({ toFake: ['Date'] });
    vi.setSystemTime(new Date(2026, 11, 24, 12));
  });
  afterEach(() => vi.useRealTimers());

  it('shows the stats in the strip', async () => {
    const [stats] = expected('v6_sync').stats;
    const view = await mount('erpl-sync-status', {}, replay('v6_sync'));
    expect(deepQueryAll(view, '.stat').map(visibleText)).toEqual(
      STRIP.map(([label, key]) => `${label.toUpperCase()} ${stats[key]}`),
    );
  });

  it('shows one row per run, newest first, with its change label', async () => {
    const { run_labels, v6_runs } = expected('v6_sync');
    const view = await mount('erpl-sync-status', {}, replay('v6_sync'));
    expect(run_labels.map((r: { label: string }) => r.label)).toEqual([
      '2 changed · 11 unchanged',
      '13 unchanged',
      '59 added',
    ]);
    // Without the chevron and warning count of a run that has warnings.
    const lines = deepQueryAll(view, '.item').map((i) => visibleText(i).replace(/^▸ /, '').replace(/ \d+ warnings?$/, ''));
    expect(lines).toEqual(
      v6_runs.map(
        (r: { finished: string; scope: string; mode: string }, i: number) =>
          `${r.finished} UTC ${scopeLabel(r.scope)} ${r.mode} ${run_labels[i].label}`,
      ),
    );
  });

  it('heads the page with the last run and no pill when it was ok', async () => {
    const [last] = expected('v6_sync').v6_runs;
    const view = await mount('erpl-sync-status', {}, replay('v6_sync'));
    const header = deepQueryAll(view, 'erpl-page-header')[0]!;
    expect(visibleText(header)).toBe(`Sync status Last run today ${last.finished.slice(11)} UTC · ${scopeLabel(last.scope)}`);
    expect(deepQueryAll(view, 'erpl-pill')).toEqual([]);
  });
});

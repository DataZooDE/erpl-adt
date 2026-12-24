// M4: the sync MCP app shows the stats and runs of SQL.
import { describe, expect, it } from 'vitest';

import { startSyncApp } from '../../src/mcp-apps/sync-app';
import { deepQueryAll, settle, visibleText } from '../support/mount';
import { expected, replay } from '../support/replay';
import { viewHost } from './view-host';

const STRIP = [
  ['ENTITIES', 'entity_count'],
  ['FIELDS', 'field_count'],
  ['EDGES', 'edge_count'],
  ['UNRESOLVED', 'unresolved_edge_count'],
  ['CURATED', 'curated_entity_count'],
] as const;

describe('sync app', () => {
  it('shows the strip and the runs', async () => {
    const want = expected('m4_sync');
    const host = viewHost(replay('m4_sync'));
    await startSyncApp(host.transport, host.root);
    await settle(host.root);
    expect(deepQueryAll(host.root, '.stat').map(visibleText)).toEqual(
      STRIP.map(([label, key]) => `${label} ${want.stats[0][key]}`),
    );
    expect(deepQueryAll(host.root, '.item').map(visibleText)).toEqual(
      want.v6_runs.map(
        (r: { finished: string; scope: string; mode: string }, i: number) =>
          `${r.finished} UTC ${r.scope} ${r.mode} ${want.run_labels[i].label}`,
      ),
    );
    expect(host.sent.map((m) => m.method)).toContain('ui/notifications/initialized');
  });
});

// The server writes its times in UTC without saying so; the UI shows them in the reader's zone and
// names it.
import { afterEach, describe, expect, it } from 'vitest';

import '../../../src/components/entity/rail';
import '../../../src/components/shell';
import '../../../src/components/sync';
import { localClock, localTime, serverTime } from '../../../src/components/shared/format';
import type { JsonObject } from '../../../src/models/values';
import { ReplayTransport } from '../../../src/transport/replay';
import { deepQueryAll, mount, visibleText } from '../../support/mount';

const zone = process.env.TZ;
afterEach(() => (process.env.TZ = zone));

describe('server times', () => {
  it('are UTC, with a space or a T, with or without a fraction or Z', () => {
    const want = Date.UTC(2026, 11, 24, 23, 30, 5);
    for (const text of ['2026-12-24 23:30:05', '2026-12-24T23:30:05Z', '2026-12-24 23:30:05.272409']) {
      expect(Math.floor(serverTime(text)!.getTime() / 1000) * 1000, text).toBe(want);
    }
    expect(serverTime('')).toBeNull();
    expect(serverTime(null)).toBeNull();
    expect(serverTime('soon')).toBeNull();
  });

  it('are shown in the local zone, which is named', () => {
    process.env.TZ = 'Europe/Berlin';
    expect(localTime('2026-12-24 23:30:05')).toBe('2026-12-25 00:30 CET');
    expect(localTime('2026-07-01 12:00:00')).toBe('2026-07-01 14:00 CEST');
    expect(localClock('2026-12-24 08:05:00')).toBe('09:05 CET');
    process.env.TZ = 'UTC';
    expect(localTime('2026-12-24 23:30:05')).toBe('2026-12-24 23:30 UTC');
  });

  it('stay as written when they are not a time', () => {
    expect(localTime('soon')).toBe('soon');
    expect(localTime(null)).toBe('');
  });
});

const replay = () =>
  new ReplayTransport({
    calls: [
      {
        tool: 'catalog_stats',
        arguments: {},
        structuredContent: {
          entity_count: 1,
          schema_version: 4,
          system_sid: 'A4H',
          system_sids: ['A4H'],
          cache_synced_at: '2026-01-01 23:30:00',
        } as JsonObject,
      },
      { tool: 'catalog_object_types', arguments: {}, structuredContent: { types: [] } },
      {
        tool: 'catalog_sync_status',
        arguments: {},
        structuredContent: {
          runs: [{ id: '1', finished_at: '2026-01-01 23:30:00', scope: 's', mode: 'full', status: 'ok' }],
        } as JsonObject,
      },
    ],
  });

describe('in the views', () => {
  it('the footer names the system and the local time of the last sync', async () => {
    process.env.TZ = 'Europe/Berlin';
    const sidebar = await mount('erpl-sidebar', {}, replay());
    const [footer] = deepQueryAll<HTMLElement>(sidebar, 'footer');
    expect(visibleText(footer!)).toBe('A4H · schema v4 · synced 00:30 CET');
    expect(footer!.title).toBe('2026-01-02 00:30 CET');
  });

  it('the sync runs are dated in the local zone', async () => {
    process.env.TZ = 'Europe/Berlin';
    const view = await mount('erpl-sync-status', {}, replay());
    expect(visibleText(view)).toContain('2026-01-02 00:30 CET s full');
  });
});

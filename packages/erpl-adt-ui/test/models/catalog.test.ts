import { describe, expect, it } from 'vitest';

import {
  parseEdge,
  parseEntity,
  parseSearchPage,
  parseStats,
  parseSyncRun,
} from '../../src/models';

describe('parseEntity', () => {
  it('defaults every missing value', () => {
    const entity = parseEntity({});
    expect(entity).toMatchObject({
      id: '',
      domain: '',
      objectType: '',
      objectSubtype: null,
      technicalName: '',
      displayName: '',
      bizDefinition: null,
      extractedAt: null,
      fields: [],
      bw: null,
      isCurated: false,
    });
  });

  it('is curated by attribution, not by a business field', () => {
    expect(parseEntity({ biz_owner: 'x', biz_definition: 'y' }).isCurated).toBe(false);
    expect(parseEntity({ biz_curated_by: 'mcp' }).isCurated).toBe(true);
    expect(parseEntity({ biz_curated_at: '2026-01-01 00:00:00' }).isCurated).toBe(true);
  });
});

describe('parseSearchPage', () => {
  it('reads hits with their score and the cursor', () => {
    const page = parseSearchPage({
      hits: [{ id: 'a', score: 2 }, { id: 'b' }],
      has_more: true,
      next_cursor: 2,
    });
    expect(page.hits.map((h) => [h.entity.id, h.score])).toEqual([
      ['a', 2],
      ['b', 0],
    ]);
    expect([page.hasMore, page.nextCursor]).toEqual([true, 2]);
    expect(parseSearchPage({})).toEqual({ hits: [], hasMore: false, nextCursor: null });
  });
});

describe('parseEdge', () => {
  it('reads the names of both ends; null when that side is not in the catalog', () => {
    const edge = parseEdge({
      id: 'e',
      from_id: 'f',
      to_id: 't',
      kind: 'unit_of',
      resolution: 'resolved',
      detail: { aggregation: 'AV0' },
      from_technical_name: '0D_FC_PRICE',
      from_object_type: 'IOBJ',
      from_display_name: 'Price',
      to_technical_name: null,
      to_object_type: null,
      to_display_name: null,
    });
    expect(edge).toMatchObject({
      fromId: 'f',
      toId: 't',
      fromTechnicalName: '0D_FC_PRICE',
      fromObjectType: 'IOBJ',
      fromDisplayName: 'Price',
      toTechnicalName: null,
      toObjectType: null,
      toDisplayName: null,
      detail: { aggregation: 'AV0' },
      depth: null,
    });
  });

  it('tolerates a server without names', () => {
    expect(parseEdge({ kind: 'uses' })).toMatchObject({ toTechnicalName: null, detail: null });
  });
});

describe('parseSyncRun and parseStats', () => {
  it('counts 0 for what a server does not count', () => {
    expect(parseSyncRun({ id: 'r', added: 3 })).toMatchObject({
      added: 3,
      changed: 0,
      removed: 0,
      unchanged: 0,
      status: '',
    });
  });

  it('reads the cache meta every tool emits', () => {
    const stats = parseStats({
      entity_count: 50,
      schema_version: 4,
      cache_synced_at: '2026-12-24 09:10:00',
      cache_last_run: { finished_at: '2026-12-24 09:12:00', scope: 's', status: 'partial' },
    });
    expect(stats).toMatchObject({
      entityCount: 50,
      fieldCount: 0,
      schemaVersion: 4,
      cacheSyncedAt: '2026-12-24 09:10:00',
      cacheLastRun: { finishedAt: '2026-12-24 09:12:00', scope: 's', status: 'partial' },
    });
    expect(parseStats({ cache_synced_at: null })).toMatchObject({
      schemaVersion: 0,
      cacheSyncedAt: null,
      cacheLastRun: null,
    });
  });
});

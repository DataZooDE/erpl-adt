// The fields newer servers add, and that older ones leave out.
import { describe, expect, it } from 'vitest';

import { parseBwDetails } from '../../src/models/bw';
import { parseEdge, parseSearchPage, parseStats, parseSyncRun } from '../../src/models/catalog';

describe('fields of newer servers', () => {
  it('reads the curated marker of a search hit', () => {
    const { hits } = parseSearchPage({ hits: [{ id: 'a', curated: true }, { id: 'b', object_subtype: 'REP' }] });
    expect(hits.map((h) => h.entity.isCurated)).toEqual([true, false]);
    expect(hits[1]!.entity.objectSubtype).toBe('REP');
  });

  // Only the server with tiered scores says `curated`; an old one's BM25 scores are all small.
  it('tells a similar name from a match', () => {
    const { hits } = parseSearchPage({ hits: [{ curated: false, score: 80 }, { curated: false, score: 1000 }, { score: 4 }] });
    expect(hits.map((h) => h.similar)).toEqual([true, false, false]);
  });

  it('reads every kind of a merged edge, else its one kind', () => {
    expect(parseEdge({ kind: 'hcpr_input', kinds: ['hcpr_input', 'xref'] }).kinds).toEqual(['hcpr_input', 'xref']);
    expect(parseEdge({ kind: 'xref' }).kinds).toEqual(['xref']);
    expect(parseEdge({ kind: 'xref', from_subtype: 'REP' }).fromSubtype).toBe('REP');
  });

  it('reads run warnings as objects and as the plain texts of older servers', () => {
    expect(parseSyncRun({ warnings: [{ message: 'A', count: 3 }, 'B'], incomplete_scopes: ['infoarea:X'] }))
      .toMatchObject({ warnings: [{ message: 'A', count: 3 }, { message: 'B', count: 1 }],
        incompleteScopes: ['infoarea:X'] });
    expect(parseSyncRun({}).warnings).toEqual([]);
  });

  it('reads the synced scope', () => {
    expect(parseStats({ cache_synced_scope: 'infoarea:X' }).cacheSyncedScope).toBe('infoarea:X');
  });

  it('reads why a definition has no details', () => {
    expect(parseBwDetails({ details_unavailable: { reason: 'no resource' } })!.detailsUnavailable).toBe('no resource');
    expect(parseBwDetails({ details_unavailable: [{ reason: 'r' }] })!.detailsUnavailable).toBe('r');
    expect(parseBwDetails({})!.detailsUnavailable).toBeNull();
  });
});

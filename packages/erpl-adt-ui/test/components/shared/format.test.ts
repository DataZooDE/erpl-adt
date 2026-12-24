import { describe, expect, it } from 'vitest';

import { changeLabel, formatRelative, kindLabel } from '../../../src/components/shared/format';
import expected from '../../fixtures/sync.expected.json';
import payload from '../../fixtures/sync.payload.json';

describe('formatRelative', () => {
  it('counts local calendar days', () => {
    const now = new Date(2026, 11, 24, 9);
    const table: [Date, string][] = [
      [new Date(2026, 11, 24, 0, 5), 'today'],
      [new Date(2026, 11, 24, 11), 'today'],
      [new Date(2026, 11, 23, 23, 59), 'yesterday'],
      [new Date(2026, 11, 22, 12), '2 days ago'],
      [new Date(2026, 11, 17), '7 days ago'],
      [new Date(2026, 11, 16), '2026-12-16'],
      [new Date(2025, 0, 5), '2025-01-05'],
      [new Date(2026, 11, 26), '2026-12-26'],
    ];
    for (const [when, want] of table) expect(formatRelative(when, now), String(when)).toBe(want);
  });
});

describe('changeLabel', () => {
  it('equals SQL (run_labels.sql) for every run of the fixture', () => {
    const runs = payload.calls.find((c) => c.tool === 'catalog_sync_status')!.structuredContent.runs!;
    expect(runs.map((run) => [run.id, changeLabel(run)])).toEqual(
      expected.run_labels.map((row) => [row.id, row.label]),
    );
  });

  it('says so when nothing is counted', () => {
    expect(changeLabel({ changed: 0, added: 0, removed: 0, unchanged: 0 })).toBe('No changes');
    expect(changeLabel({})).toBe('No changes');
    expect(changeLabel({ removed: 1, added: 2 })).toBe('2 added · 1 removed');
  });
});

describe('kindLabel', () => {
  it('words the edge kinds and falls back to the name without separators', () => {
    const table = {
      uses_iobj: 'uses',
      uses: 'uses',
      unit_of: 'Unit',
      exception_ref: 'Exception aggregation reference',
      hcpr_input: 'Input',
      attribute: 'Attribute',
      compounding: 'Compounding',
      reference: 'Reference characteristic',
      noncumulative_flow: 'Non-cumulative flow',
      stock_coverage: 'Stock coverage',
      trfn_lookup: 'Lookup',
      lineage: 'Data flow',
      field_mapping: 'Field mapping',
      xref: 'Cross-reference',
      'elem-provider': 'Query provider',
      fk: 'Foreign key',
      association: 'Association',
      some_new_kind: 'Some new kind',
    };
    for (const [kind, label] of Object.entries(table)) expect(kindLabel(kind), kind).toBe(label);
  });
});

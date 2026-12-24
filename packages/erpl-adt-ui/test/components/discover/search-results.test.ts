// Search hits say what they are, can be narrowed by type, and explain an empty result.
import { describe, expect, it } from 'vitest';

import '../../../src/components/discover';
import { ReplayTransport, type RecordedCall } from '../../../src/transport/replay';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';
import { explorer, items, label, search } from './support';

const GUID = '0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG';
const types = [{ domain: 'BW', object_type: 'ELEM', count: 2 }, { domain: 'BW', object_type: 'TRFN', count: 1 }];
const subtypes = [{ domain: 'BW', object_type: 'ELEM', object_subtype: 'REP', count: 2 }];
const report = { id: 'q', domain: 'BW', object_type: 'ELEM', object_subtype: 'REP', technical_name: 'ZQ',
  display_name: 'Sales query', curated: true };
const load = { id: 't', domain: 'BW', object_type: 'TRFN', technical_name: GUID, display_name: 'Load sales' };

const call = (tool: string, args: Record<string, unknown>, structuredContent: Record<string, unknown>): RecordedCall =>
  ({ tool, arguments: args, structuredContent });

function transport() {
  const counts = (query: string, t: unknown[], s: unknown[]) => [
    call('catalog_object_types', query ? { query } : {}, { types: t }),
    call('catalog_object_subtypes', query ? { query } : {}, { subtypes: s }),
  ];
  return new ReplayTransport({
    calls: [
      ...counts('', types, subtypes),
      ...counts('sales', types, subtypes),
      ...counts('zzz', [], []),
      call('catalog_search', { query: 'sales', max_results: 50 }, { hits: [report, load] }),
      call('catalog_search', { query: 'sales', max_results: 50, object_type: 'ELEM', subtype: 'REP' }, { hits: [report] }),
      call('catalog_search', { query: 'zzz', max_results: 50 }, { hits: [] }),
      call('catalog_search', { query: 'slaes', max_results: 50 }, { hits: [{ ...load, curated: false, score: 90 }] }),
      call('catalog_stats', {}, { cache_synced_scope: 'infoarea:ZFIXTURES' }),
    ],
  });
}

const open = (t = transport()) => mount('erpl-discover', {}, t);
const chips = (view: Element) => deepQueryAll<HTMLButtonElement>(explorer(view), '.chips button');

describe('search results', () => {
  it('badge the type, mark curated hits and title a generated id by its description', async () => {
    const view = await open();
    await search(view, 'sales');
    const [first, second] = items(view);
    expect(visibleText(first!)).toBe('ZQ REP Curated Sales query');
    expect(label(second!)).toBe(`Load sales ${GUID}`);
  });

  it('narrow to a type', async () => {
    const view = await open();
    await search(view, 'sales');
    expect(chips(view).map(visibleText)).toEqual(['All', 'REP 2', 'TRFN 1']);
    chips(view)[1]!.click();
    await settle(view);
    expect(items(view).map(label)).toEqual(['ZQ Sales query']);
  });

  it('explain an empty result and name the synced scope', async () => {
    const view = await open();
    await search(view, 'zzz');
    const text = visibleText(explorer(view).shadowRoot!.querySelector('nav')!);
    expect(text).toContain('Nothing matches “zzz”');
    expect(text).toContain('part of the technical name');
    expect(text).toContain('by any part');
    expect(text).not.toContain('whole words');
    expect(text).toContain('InfoArea ZFIXTURES');
  });

  it('say when the hits are only similar names', async () => {
    const view = await open();
    await search(view, 'slaes');
    expect(visibleText(explorer(view).shadowRoot!.querySelector('nav')!)).toContain('No exact match for “slaes”');
  });

  it('keep the search text for the next explorer of the same catalog', async () => {
    const t = transport();
    await search(await open(t), 'sales');
    const view = await open(t);
    await settle(view);
    expect(explorer(view).shadowRoot!.querySelector('input')!.value).toBe('sales');
    expect(items(view)).toHaveLength(2);
  });
});

describe('type chips', () => {
  it('keep the hits without a subtype, under their type', async () => {
    const counted = [{ domain: 'BW', object_type: 'ELEM', count: 3 }, { domain: 'BW', object_type: 'TRFN', count: 1 }];
    const bare = new ReplayTransport({
      calls: [
        call('catalog_object_types', {}, { types: counted }),
        call('catalog_object_subtypes', {}, { subtypes }),
        call('catalog_object_types', { query: 'sales' }, { types: counted }),
        call('catalog_object_subtypes', { query: 'sales' }, { subtypes }),
        call('catalog_search', { query: 'sales', max_results: 50 }, { hits: [report, load] }),
      ],
    });
    const view = await mount('erpl-discover', {}, bare);
    await search(view, 'sales');
    expect(chips(view).map(visibleText)).toEqual(['All', 'ELEM 3', 'REP 2', 'TRFN 1']);
  });
});

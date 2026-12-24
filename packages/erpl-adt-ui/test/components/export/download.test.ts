// Export downloads from the catalog itself (catalog_export); the command is only the second way.
import { afterEach, describe, expect, it, vi } from 'vitest';

import '../../../src/components/export';
import { ReplayTransport, type RecordedCall } from '../../../src/transport/replay';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';

const hit = (domain: string, scope: string) => ({ domain, package_or_infoarea: scope, system_sid: 'A4H' });
const search: RecordedCall = {
  tool: 'catalog_search',
  arguments: { query: '', max_results: 500 },
  structuredContent: { hits: [hit('BW', 'ZAREA'), hit('BW', 'ZOTHER')] },
};
const exported = (args: Record<string, unknown>): RecordedCall => ({
  tool: 'catalog_export',
  arguments: args,
  structuredContent: { text: 'a;b', filename: 'catalog.csv', mime_type: 'text/csv', entity_count: 2 },
});

const view = (props: Record<string, unknown>, ...calls: RecordedCall[]) =>
  mount('erpl-feed-export', props, new ReplayTransport({ calls: [search, ...calls] }));

const radio = (el: Element, group: string, ends: string) =>
  deepQueryAll<HTMLInputElement>(el, `input[name="${group}"]`).find((i) => i.value.endsWith(ends))!;
const download = (el: Element) => deepQueryAll<HTMLButtonElement>(el, 'button.download')[0]!;

async function choose(el: Element, input: HTMLInputElement) {
  input.click();
  await settle(el);
}

afterEach(() => vi.restoreAllMocks());

describe('export download', () => {
  it('saves what catalog_export returns, for the chosen scope, format and curation', async () => {
    const saved: { name: string; href: string }[] = [];
    vi.spyOn(HTMLAnchorElement.prototype, 'click').mockImplementation(function (this: HTMLAnchorElement) {
      saved.push({ name: this.download, href: this.href });
    });
    const blobs: Blob[] = [];
    vi.spyOn(URL, 'createObjectURL').mockImplementation((blob) => (blobs.push(blob as Blob), 'blob:x'));
    vi.spyOn(URL, 'revokeObjectURL').mockImplementation(() => undefined);
    const el = await view({}, exported({ scope: { infoarea: 'ZAREA' }, format: 'csv', include_curation: false, max_chars: 0 }));
    await choose(el, radio(el, 'format', 'csv'));
    await choose(el, deepQueryAll<HTMLInputElement>(el, 'input[type="checkbox"]')[0]!);
    download(el).click();
    await settle(el);
    expect(saved.map((s) => s.name)).toEqual(['catalog.csv']);
    expect(await blobs[0]!.text()).toBe('a;b');
    expect(blobs[0]!.type).toBe('text/csv');
    expect(visibleText(el)).toContain('Saved catalog.csv with 2 objects');
    // No command builds a CSV.
    expect(deepQueryAll(el, '.command')).toEqual([]);
  });

  it('preselects the InfoArea of the entity it was opened from', async () => {
    const el = await view({ entityId: 'x' }, { tool: 'catalog_get', arguments: { id: 'x' },
      structuredContent: { id: 'x', domain: 'BW', package_or_infoarea: 'ZOTHER' } });
    expect(radio(el, 'scope', 'ZOTHER').checked).toBe(true);
  });

  it('explains why OpenMetadata is not offered for a scope without tables', async () => {
    const el = await view({});
    await choose(el, radio(el, 'format', 'openmetadata'));
    expect(download(el).disabled).toBe(true);
    expect(visibleText(el)).toContain('this scope exports no tables');
  });

  it('says so when the server cannot export', async () => {
    const el = await view({}, { tool: 'catalog_export', arguments: { scope: { infoarea: 'ZAREA' }, format: 'json', include_curation: true, max_chars: 0 },
      isError: true, text: 'Unknown tool: catalog_export' });
    download(el).click();
    await settle(el);
    expect(visibleText(deepQueryAll(el, '[role="alert"]')[0]!)).toContain('This server cannot export');
  });
});

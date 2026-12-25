// A large catalog: the page opens from counts, and the export is fetched in pages.
import { afterEach, describe, expect, it, vi } from 'vitest';

import '../../../src/components/export';
import { ReplayTransport, type RecordedCall } from '../../../src/transport/replay';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';

const stats: RecordedCall = {
  tool: 'catalog_stats',
  arguments: { scopes: true },
  structuredContent: {
    scopes: [
      { domain: 'BW', system_sid: 'A4H', package_or_infoarea: 'ZAREA', count: 13000 },
      { domain: 'DDIC', system_sid: 'A4H', package_or_infoarea: '', count: 762 },
    ],
  },
};
const args = { format: 'json', include_curation: true, max_chars: 0, limit: 1000 };
const page = (format: string, more: Record<string, unknown>, text: string, result: Record<string, unknown>): RecordedCall => ({
  tool: 'catalog_export',
  arguments: { ...args, format, ...more },
  structuredContent: { text, filename: `catalog.${format}`, mime_type: 'text/plain', total_entities: 3, ...result },
});

class Server extends ReplayTransport {
  override async toolArguments(name: string): Promise<string[]> {
    return name === 'catalog_stats' ? ['scopes'] : ['scope', 'format', 'offset', 'limit', 'max_chars'];
  }
}

const view = (...calls: RecordedCall[]) => mount('erpl-feed-export', {}, new Server({ calls: [stats, ...calls] }));
const pick = async (el: Element, group: string, ends: string) => {
  deepQueryAll<HTMLInputElement>(el, `input[name="${group}"]`).find((i) => i.value.endsWith(ends))!.click();
  await settle(el);
};
async function download(el: Element): Promise<string> {
  const made: Blob[] = [];
  vi.spyOn(HTMLAnchorElement.prototype, 'click').mockImplementation(() => undefined);
  vi.spyOn(URL, 'createObjectURL').mockImplementation((blob) => (made.push(blob as Blob), 'blob:x'));
  vi.spyOn(URL, 'revokeObjectURL').mockImplementation(() => undefined);
  await pick(el, 'scope', 'all');
  deepQueryAll<HTMLButtonElement>(el, 'button.download')[0]!.click();
  await settle(el);
  return made.length ? made[0]!.text() : '';
}

afterEach(() => vi.restoreAllMocks());

describe('export of a large catalog', () => {
  it('lists the scopes from the counts, without reading the objects', async () => {
    const server = new Server({ calls: [stats] });
    const el = await mount('erpl-feed-export', {}, server);
    expect(deepQueryAll(el, '.scope').map(visibleText)).toEqual([
      'ZAREA InfoArea BW 13000 objects',
      'Whole catalog all objects, also those without package or InfoArea BW, DDIC 13762 objects',
    ]);
    expect(server.requests.map((r) => r.tool)).toEqual(['catalog_stats']);
  });

  it('shows what an export of a scope holds, not only what is listed in it', async () => {
    const totals: RecordedCall = {
      ...stats,
      structuredContent: {
        ...(stats.structuredContent as object),
        scope_totals: [
          { kind: 'infoarea', system_sid: 'A4H', package_or_infoarea: 'ZAREA', members: 13000, total: 13500 },
        ],
      },
    };
    const el = await mount('erpl-feed-export', {}, new Server({ calls: [totals] }));
    expect(deepQueryAll(el, '.scope').map(visibleText)).toEqual([
      'ZAREA InfoArea BW 13500 objects, 13000 listed in it',
      'Whole catalog all objects, also those without package or InfoArea BW, DDIC 13762 objects',
    ]);
  });

  it('puts the pages of a JSON export together', async () => {
    const feed = (names: string[], warnings: string[]) =>
      JSON.stringify({ built_at: 't', edges: [], entities: names.map((n) => ({ n })), system_sid: 'A4H', warnings });
    const el = await view(
      page('json', {}, feed(['a', 'b'], ['w']), { entity_count: 2, truncated: true, next_offset: 2 }),
      page('json', { offset: 2 }, feed(['c'], ['w']), { entity_count: 1, truncated: false }),
    );
    expect(JSON.parse(await download(el))).toEqual({
      built_at: 't', edges: [], entities: [{ n: 'a' }, { n: 'b' }, { n: 'c' }], system_sid: 'A4H', warnings: ['w'],
    });
    expect(visibleText(el)).toContain('Saved catalog.json with 3 objects');
  });

  it('keeps one header of a CSV export', async () => {
    const el = await view(
      page('csv', {}, 'id,name\r\n1,a\r\n2,b\r\n', { entity_count: 2, truncated: true, next_offset: 2 }),
      page('csv', { offset: 2 }, 'id,name\r\n3,c\r\n', { entity_count: 1, truncated: false }),
    );
    await pick(el, 'format', 'csv');
    expect(await download(el)).toBe('id,name\r\n1,a\r\n2,b\r\n3,c\r\n');
  });

  it('fails rather than save a part', async () => {
    const el = await view(page('json', {}, '{}', { entity_count: 2, truncated: true }));
    expect(await download(el)).toBe('');
    expect(visibleText(el)).toContain('Export failed: the server sent only 2 of 3 objects');
  });
});

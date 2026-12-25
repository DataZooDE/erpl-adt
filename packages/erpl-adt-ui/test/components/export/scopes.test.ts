// What the download really holds: one system, the whole catalog, and a saved file.
import { afterEach, describe, expect, it, vi } from 'vitest';

import '../../../src/components/export';
import { buildCommand } from '../../../src/components/export/command';
import { ReplayTransport, type RecordedCall } from '../../../src/transport/replay';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';

const hit = (domain: string, scope: string | undefined, sid: string) => ({
  domain,
  ...(scope === undefined ? {} : { package_or_infoarea: scope }),
  system_sid: sid,
});
const search = (...hits: unknown[]): RecordedCall => ({
  tool: 'catalog_search',
  arguments: { query: '', max_results: 500 },
  structuredContent: { hits },
});
const twice = search(hit('DDIC', 'ZSALES', 'A4H'), hit('DDIC', 'ZSALES', 'PRD'), hit('DDIC', undefined, 'PRD'));
const exported = (args: Record<string, unknown>, more: Record<string, unknown> = {}): RecordedCall => ({
  tool: 'catalog_export',
  arguments: args,
  structuredContent: { text: '{}', filename: 'catalog.json', mime_type: 'application/json', entity_count: 1, ...more },
});
const args = { format: 'json', include_curation: true, max_chars: 0 };

/** A server with (or without) the system filter. */
class Server extends ReplayTransport {
  constructor(private readonly filters: boolean, ...calls: RecordedCall[]) {
    super({ calls });
  }
  override async toolArguments(): Promise<string[]> {
    return this.filters ? ['scope', 'format', 'system_sid'] : ['scope', 'format'];
  }
}

const view = (server: ReplayTransport) => mount('erpl-feed-export', {}, server);
const rows = (el: Element) => deepQueryAll(el, '.scope').map(visibleText);
const download = async (el: Element) => {
  deepQueryAll<HTMLButtonElement>(el, 'button.download')[0]!.click();
  await settle(el);
};
const pick = async (el: Element, ends: string) => {
  deepQueryAll<HTMLInputElement>(el, 'input[name="scope"]').find((i) => i.value.endsWith(ends))!.click();
  await settle(el);
};
const outcome = (el: Element) => visibleText(deepQueryAll(el, '.go')[0]!);
const blobs = () => {
  const made: Blob[] = [];
  vi.spyOn(HTMLAnchorElement.prototype, 'click').mockImplementation(() => undefined);
  vi.spyOn(URL, 'createObjectURL').mockImplementation((blob) => (made.push(blob as Blob), 'blob:x'));
  vi.spyOn(URL, 'revokeObjectURL').mockImplementation(() => undefined);
  return made;
};

afterEach(() => vi.restoreAllMocks());

describe('export across systems', () => {
  it('merges same-named scopes and says so where the server cannot filter by system', async () => {
    const made = blobs();
    const el = await view(new Server(false, twice, exported({ ...args, scope: { package: 'ZSALES' } })));
    expect(rows(el)[0]).toBe('ZSALES Package DDIC 2 objects all systems');
    await download(el);
    expect(made).toHaveLength(1);
  });

  it('keeps them apart and asks for one system where the server can', async () => {
    const made = blobs();
    const el = await view(new Server(true, twice,
      exported({ ...args, scope: { package: 'ZSALES' }, system_sid: 'PRD' })));
    expect(rows(el).slice(0, 2)).toEqual(['ZSALES Package DDIC 1 object A4H', 'ZSALES Package DDIC 1 object PRD']);
    await pick(el, 'PRD ZSALES');
    await download(el);
    expect(made).toHaveLength(1);
  });

  it('offers the whole catalog, with the objects that have no package or InfoArea', async () => {
    const made = blobs();
    const el = await view(new Server(true, twice, exported(args)));
    expect(rows(el).at(-1)).toBe('Whole catalog all objects, also those without package or InfoArea DDIC 3 objects all systems');
    await pick(el, 'all');
    await download(el);
    expect(made).toHaveLength(1);
    expect(deepQueryAll(el, '.command')).toEqual([]);
  });

  it('does not save a part of the export as if it were all of it', async () => {
    const made = blobs();
    const el = await view(new Server(false, twice,
      exported({ ...args, scope: { package: 'ZSALES' } }, { truncated: true, entity_count: 1, total_entities: 2 })));
    await download(el);
    expect(made).toHaveLength(0);
    expect(outcome(el)).toContain('Export failed: the server sent only 1 of 2 objects');
  });
});

describe('export on the desktop', () => {
  class Desktop extends ReplayTransport {
    readonly saved: [string, string][] = [];
    constructor(private readonly answer: () => Promise<string | null>) {
      super({ calls: [search(hit('DDIC', 'ZSALES', 'A4H')), exported({ ...args, scope: { package: 'ZSALES' } })] });
    }
    saveFile(name: string, text: string): Promise<string | null> {
      this.saved.push([name, text]);
      return this.answer();
    }
  }

  it('says where the file is, only once it is written', async () => {
    let written!: (path: string) => void;
    const server = new Desktop(() => new Promise((resolve) => (written = resolve)));
    const el = await view(server);
    await download(el);
    expect(server.saved).toEqual([['catalog.json', '{}']]);
    expect(outcome(el)).not.toContain('Saved');
    written('/home/me/catalog.json');
    await settle(el);
    expect(outcome(el)).toContain('Saved /home/me/catalog.json with 1 object');
  });

  it('claims nothing when the dialog is dismissed', async () => {
    const el = await view(new Desktop(async () => null));
    await download(el);
    expect(outcome(el)).toContain('Not saved');
    expect(outcome(el)).not.toMatch(/Saved/);
  });

  it('says why the file could not be written', async () => {
    const el = await view(new Desktop(async () => Promise.reject(new Error('permission denied'))));
    await download(el);
    expect(outcome(el)).toContain('Export failed: permission denied');
  });
});

describe('the copied command', () => {
  it('quotes what a shell would take as a redirection', () => {
    const scope = { key: '', name: 'ZPKG>/tmp/x', kind: 'package', sid: '', sids: [], domains: [], count: 1, members: 1 } as const;
    expect(buildCommand({ ...scope, sids: [], domains: [] }, '<SID>', 'json'))
      .toBe("erpl-adt catalog build --sid '<SID>' --package 'ZPKG>/tmp/x' --format json");
  });
});

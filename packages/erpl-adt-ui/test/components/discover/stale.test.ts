// What the explorer shows belongs to what was asked, and to the catalog as it is now.
import { describe, expect, it } from 'vitest';

import '../../../src/components/discover';
import { NAVIGATE_EVENT } from '../../../src/components/shared';
import { subtypesOf } from '../../../src/components/shared/types';
import { CatalogError } from '../../../src/transport/errors';
import { ReplayTransport } from '../../../src/transport/replay';
import type { JsonObject } from '../../../src/models/values';
import { mount, settle, visibleText } from '../../support/mount';
import { click, explorer, labels, search, searchInput } from './support';

const entity = (name: string) => ({ id: name, domain: 'BW', object_type: 'ADSO', technical_name: name, display_name: name });
const page = (...names: string[]) => ({ structuredContent: { hits: names.map(entity), has_more: false, next_cursor: null } });

/** A server whose answers the test writes; `search` decides for itself when to answer. */
class Server extends ReplayTransport {
  rows = ['ZOLD'];
  synced = '2026-01-01 00:00:00';
  search_ = (query: string): Promise<unknown> => Promise.resolve(page(...(query ? [query.toUpperCase()] : this.rows)));
  constructor() {
    super({ calls: [] });
  }
  protected override async toolsCall(name: string, args: JsonObject): Promise<unknown> {
    if (name === 'catalog_search') return this.search_(String(args.query));
    if (name === 'catalog_object_types') {
      return { structuredContent: { types: [{ domain: 'BW', object_type: 'ADSO', count: this.rows.length }] } };
    }
    if (name === 'catalog_object_subtypes') return { structuredContent: { subtypes: [] } };
    if (name === 'catalog_stats') return { structuredContent: { entity_count: 1, cache_synced_at: this.synced } };
    return { structuredContent: {} };
  }
}

const open = (server: Server) => mount('erpl-discover', {}, server);
const enter = async (view: Element) => {
  searchInput(view).dispatchEvent(new KeyboardEvent('keydown', { key: 'Enter', bubbles: true, composed: true, cancelable: true }));
  await settle(view);
};

describe('search results and their query', () => {
  it('does not open a hit of the previous query while the new search runs', async () => {
    const server = new Server();
    const view = await open(server);
    const opened: unknown[] = [];
    view.addEventListener(NAVIGATE_EVENT, (event) => opened.push((event as CustomEvent).detail.route));
    await search(view, 'za');
    server.search_ = () => new Promise(() => undefined);
    await search(view, 'zabc');
    await enter(view);
    expect(opened).toEqual([]);
  });

  it('does not report the failure of a search that has been overtaken', async () => {
    const server = new Server();
    const view = await open(server);
    let fail!: (error: Error) => void;
    server.search_ = () => new Promise((_, reject) => (fail = reject));
    await search(view, 'slow');
    const failSlow = fail;
    server.search_ = async () => page('ZFAST');
    await search(view, 'fast');
    failSlow(new CatalogError('transport', 'timed out'));
    await settle(view);
    expect(visibleText(explorer(view))).not.toContain('timed out');
    expect(labels(view)).toContain('ZFAST');
  });
});

describe('a catalog that changed', () => {
  it('reads the open branches again after a sync', async () => {
    const server = new Server();
    const view = await open(server);
    await server.stats();
    await click(view, 'ADSO 1');
    expect(labels(view)).toContain('ZOLD');
    server.rows = ['ZNEW'];
    server.synced = '2026-02-02 00:00:00';
    await server.stats();
    await settle(view);
    expect(labels(view)).toContain('ZNEW');
    expect(labels(view)).not.toContain('ZOLD');
  });

  it('reads them again after curating, also in a view made later', async () => {
    const server = new Server();
    const view = await open(server);
    await click(view, 'ADSO 1');
    view.remove();
    server.rows = ['ZCURATED'];
    await server.annotate('ZOLD', { owner: 'x' });
    expect(labels(await open(server))).toContain('ZCURATED');
  });
});

describe('subtypes', () => {
  it('asks again after a failed read', async () => {
    const server = new Server();
    server.search_ = () => Promise.reject(new Error('locked'));
    expect((await subtypesOf(server, 'ELEM')).size).toBe(0);
    server.search_ = async () => ({ structuredContent: { hits: [{ ...entity('Q'), object_subtype: 'REP' }] } });
    expect((await subtypesOf(server, 'ELEM')).get('Q')).toBe('REP');
  });
});

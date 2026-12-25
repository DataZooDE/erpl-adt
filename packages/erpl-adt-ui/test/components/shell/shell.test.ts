import { afterEach, describe, expect, it, vi } from 'vitest';

import '../../../src/index';
import type { ErplAppShell } from '../../../src/components/shell';
import { emitNavigate } from '../../../src/components/shared';
import { HttpTransport } from '../../../src/transport/http';
import { ReplayTransport } from '../../../src/transport/replay';
import type { JsonObject } from '../../../src/models/values';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';
import { replay } from '../../support/replay';

const sidebarOf = (shell: Element) => deepQueryAll(shell, 'erpl-sidebar')[0]!;
const link = (shell: Element, label: string) =>
  deepQueryAll<HTMLAnchorElement>(sidebarOf(shell), 'a').find((a) => visibleText(a).startsWith(label))!;
const current = (shell: Element) =>
  deepQueryAll<HTMLAnchorElement>(sidebarOf(shell), 'a[aria-current="page"]').map((a) =>
    a.getAttribute('href'),
  );
/** The view in the content area: the shell renders exactly one. */
const view = (shell: Element) => shell.shadowRoot!.querySelector('main')!.firstElementChild!;

const open = async (path: string, transport = replay('v1_sidebar')) => {
  history.replaceState(null, '', path);
  return mount<ErplAppShell>('erpl-app-shell', {}, transport);
};

const stats = (lastStatus: string | null, syncedAt: string | null) =>
  new ReplayTransport({
    calls: [
      {
        tool: 'catalog_stats',
        arguments: {},
        structuredContent: {
          entity_count: 1,
          schema_version: 4,
          cache_synced_at: syncedAt,
          cache_last_run: lastStatus && { finished_at: '2026-01-02 11:00:00', status: lastStatus },
        } as JsonObject,
      },
      { tool: 'catalog_object_types', arguments: {}, structuredContent: { types: [] } },
    ],
  });

afterEach(() => vi.unstubAllGlobals());

describe('erpl-app-shell', () => {
  it('has a sidebar with its sections on every route, next to that view', async () => {
    const routes: [string, string][] = [
      ['/', 'erpl-discover'],
      ['/?domain=BW', 'erpl-discover'],
      ['/entity/abc', 'erpl-discover'],
      ['/entity/abc/relate?lens=drivers', 'erpl-relationships'],
      ['/curate/abc', 'erpl-curate'],
      ['/admin/sync', 'erpl-sync-status'],
      ['/admin/feed', 'erpl-feed-export'],
    ];
    for (const [path, tag] of routes) {
      const shell = await open(path);
      expect(visibleText(sidebarOf(shell)), path).toMatch(
        /erpl-adt catalog NAVIGATE Discover .*Sync status Export DOMAINS ABAP .*DDIC .*CDS .*BW /,
      );
      expect(view(shell).localName, path).toBe(tag);
    }
  });

  it('tells the views what the route names', async () => {
    expect(view(await open('/entity/abc')).getAttribute('selected-id')).toBe('abc');
    expect(view(await open('/?domain=BW')).getAttribute('domain')).toBe('BW');
    const relate = view(await open('/entity/abc/relate?lens=drivers'));
    expect([relate.getAttribute('entity-id'), relate.getAttribute('lens')]).toEqual(['abc', 'drivers']);
    expect(view(await open('/entity/abc/relate')).getAttribute('lens')).toBe('used-by');
    expect(view(await open('/curate/abc')).getAttribute('entity-id')).toBe('abc');
  });

  it('follows erpl-navigate from a view and keeps the sidebar in step', async () => {
    const shell = await open('/');
    expect(current(shell)).toEqual(['/']);
    emitNavigate(view(shell), { name: 'sync' });
    await settle(shell);
    expect(location.pathname).toBe('/admin/sync');
    expect(view(shell).localName).toBe('erpl-sync-status');
    expect(current(shell)).toEqual(['/admin/sync']);
  });

  it('filters Discover by a clicked domain, and follows the back button', async () => {
    const shell = await open('/admin/feed');
    link(shell, 'BW').click();
    await settle(shell);
    expect(location.pathname + location.search).toBe('/?domain=BW');
    expect(view(shell).getAttribute('domain')).toBe('BW');
    expect(current(shell)).toEqual(['/?domain=BW']);
    history.replaceState(null, '', '/curate/abc');
    window.dispatchEvent(new PopStateEvent('popstate'));
    await settle(shell);
    expect(view(shell).localName).toBe('erpl-curate');
  });

  it('mutes a domain without entities', async () => {
    const shell = await open('/');
    expect(link(shell, 'ABAP').classList.contains('empty')).toBe(true);
    expect(link(shell, 'BW').classList.contains('empty')).toBe(false);
  });

  it('warns on Sync status when the latest run is not complete', async () => {
    const dot = (shell: Element) => link(shell, 'Sync status').querySelector('.alert');
    for (const status of ['partial', 'interrupted']) {
      const shell = await open('/', stats(status, '2026-01-01 08:05:00'));
      expect(dot(shell)?.getAttribute('aria-label'), status).toBe(`Last sync ${status}`);
      // The time stays that of the last complete run.
      expect(visibleText(sidebarOf(shell))).toContain('schema v4 · synced 08:05 UTC');
    }
    expect(dot(await open('/', stats('ok', '2026-01-02 11:00:00')))).toBeNull();
    expect(dot(await open('/', stats(null, null)))).toBeNull();
  });

  it('leaves out what it does not know, and says when the catalog does not answer', async () => {
    const never = await open('/', stats(null, null));
    expect(deepQueryAll(sidebarOf(never), 'footer').map(visibleText)).toEqual(['schema v4']);
    const failing = await open('/', new ReplayTransport({ calls: [] }));
    expect(deepQueryAll(sidebarOf(failing), 'footer').map(visibleText)).toEqual(['Catalog unavailable']);
    expect(visibleText(link(failing, 'Discover'))).toBe('Discover');
    expect(visibleText(link(failing, 'BW'))).toBe('BW');
  });
});

describe('web entry', () => {
  it('gives the shell of the page the HTTP transport', async () => {
    vi.stubGlobal('fetch', () => new Promise(() => {}));
    history.replaceState(null, '', '/');
    document.body.innerHTML = '<erpl-app-shell></erpl-app-shell>';
    await import('../../../src/web-entry');
    expect(document.querySelector<ErplAppShell>('erpl-app-shell')!.transport).toBeInstanceOf(HttpTransport);
  });

  it('reads the counts again after a navigation and when the window gets the focus', async () => {
    let entities = 1;
    const fetch = vi.fn(async (_url: unknown, init?: { body?: unknown }) => {
      const { id, params } = JSON.parse(String(init!.body));
      const structuredContent =
        params.name === 'catalog_stats' ? { entity_count: entities }
        : params.name === 'catalog_object_types' ? { types: [] }
        : { runs: [] };
      return new Response(JSON.stringify({ jsonrpc: '2.0', id, result: { structuredContent } }));
    });
    const shell = await open('/', new HttpTransport({ fetch: fetch as typeof globalThis.fetch }) as never);
    const discover = () => visibleText(link(shell, 'Discover'));
    expect(discover()).toBe('Discover 1');

    entities = 2;
    link(shell, 'Sync status').click();
    await settle(shell);
    expect(discover()).toBe('Discover 2');

    entities = 3;
    window.dispatchEvent(new Event('focus'));
    await settle(shell);
    expect(discover()).toBe('Discover 3');
  });
});

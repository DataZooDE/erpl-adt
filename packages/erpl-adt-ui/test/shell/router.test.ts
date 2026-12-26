import { afterEach, describe, expect, it, vi } from 'vitest';

import { parseRoute, routePath, Router, type Route } from '../../src/shell/router';

const routes: [string, Route][] = [
  ['/', { name: 'discover' }],
  ['/?domain=BW', { name: 'discover', domain: 'BW' }],
  ['/entity/BW%3A%2FBIC%2FX', { name: 'entity', id: 'BW:/BIC/X' }],
  ['/entity/abc/relate', { name: 'relate', id: 'abc' }],
  ['/entity/abc/relate?lens=drivers', { name: 'relate', id: 'abc', lens: 'drivers' }],
  ['/entity/abc/relate?lens=fields&field=0D_NW_NETV', { name: 'relate', id: 'abc', lens: 'fields', field: '0D_NW_NETV' }],
  ['/curate/abc', { name: 'curate', id: 'abc' }],
  ['/admin/sync', { name: 'sync' }],
  ['/admin/feed', { name: 'feed' }],
];

describe('routes', () => {
  it('parse and print the same paths', () => {
    for (const [path, route] of routes) {
      expect(parseRoute(path), path).toEqual(route);
      expect(routePath(route), path).toBe(path);
    }
  });

  it('send everything else to discover, including the desktop index file', () => {
    for (const path of ['', '/index.html', '/nope', '/entity', '/entity/%E0%A4%A', '/admin']) {
      expect(parseRoute(path), path).toEqual({ name: 'discover' });
    }
    expect(parseRoute('/entity/abc/relate?lens=nope')).toEqual({ name: 'relate', id: 'abc' });
  });
});

describe('Router', () => {
  let router: Router | undefined;
  afterEach(() => router?.dispose());

  it('starts at the address of the page and pushes history on navigation', () => {
    history.replaceState(null, '', '/admin/sync');
    router = new Router();
    expect(router.route).toEqual({ name: 'sync' });
    const seen = vi.fn();
    router.subscribe(seen);
    const before = history.length;
    router.navigate({ name: 'entity', id: 'a' });
    expect(location.pathname).toBe('/entity/a');
    expect(history.length).toBe(before + 1);
    router.navigate({ name: 'feed' }, { replace: true });
    expect(history.length).toBe(before + 1);
    expect(seen.mock.calls.map(([r]) => r.name)).toEqual(['entity', 'feed']);
  });

  it('follows the back button and stops when disposed', () => {
    history.replaceState(null, '', '/');
    router = new Router();
    const seen = vi.fn();
    router.subscribe(seen);
    history.replaceState(null, '', '/curate/z');
    window.dispatchEvent(new PopStateEvent('popstate'));
    expect(router.route).toEqual({ name: 'curate', id: 'z' });
    router.dispose();
    window.dispatchEvent(new PopStateEvent('popstate'));
    expect(seen).toHaveBeenCalledTimes(1);
  });
});

describe('the view of a data flow lens', () => {
  it('is part of the address', () => {
    const route = { name: 'relate', id: 'a b', lens: 'lineage', view: 'table' } as const;
    expect(routePath(route)).toBe('/entity/a%20b/relate?lens=lineage&view=table');
    expect(parseRoute(routePath(route))).toEqual(route);
  });

  it('is left out when unknown', () => {
    expect(parseRoute('/entity/x/relate?lens=downstream&view=cloud')).toEqual({ name: 'relate', id: 'x', lens: 'downstream' });
  });
});

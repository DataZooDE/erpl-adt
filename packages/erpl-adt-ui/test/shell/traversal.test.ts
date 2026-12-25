// A refused Back or Forward leaves the history as it was: nothing pushed, nothing lost.
import { describe, expect, it, vi } from 'vitest';

import { Router, type Route } from '../../src/shell/router';

/** Lets the traversals, each a timer that may set the next, run out. */
async function quiet() {
  for (let i = 0; i < 5; i++) await new Promise((resolve) => setTimeout(resolve, 2));
}

/** A window with a history that can be travelled, as a browser's: popstate comes later. */
function browser(path: string) {
  const entries: { path: string; state: unknown }[] = [{ path, state: null }];
  let at = 0;
  const listeners = new Set<(event: { state: unknown }) => void>();
  const win = {
    location: {
      get pathname() { return entries[at]!.path.split('?')[0]!; },
      get search() { return entries[at]!.path.includes('?') ? `?${entries[at]!.path.split('?')[1]}` : ''; },
    },
    history: {
      get state() { return entries[at]!.state; },
      pushState(state: unknown, _title: string, to: string) { entries.splice(++at, entries.length, { path: to, state }); },
      replaceState(state: unknown, _title: string, to?: string) { entries[at] = { path: to ?? entries[at]!.path, state }; },
      go(delta: number) {
        setTimeout(() => {
          if (!entries[at + delta]) return;
          at += delta;
          for (const listener of listeners) listener({ state: entries[at]!.state });
        });
      },
    },
    addEventListener: (_type: string, listener: (event: { state: unknown }) => void) => listeners.add(listener),
    removeEventListener: (_type: string, listener: (event: { state: unknown }) => void) => listeners.delete(listener),
  };
  const travel = async (delta: number) => {
    win.history.go(delta);
    await quiet();
  };
  return { win: win as unknown as Window, travel, paths: () => entries.map((e) => e.path), current: () => entries[at]!.path };
}

const discover: Route = { name: 'discover' };

function start() {
  const page = browser('/');
  const router = new Router(page.win);
  router.navigate({ name: 'entity', id: 'x' });
  router.navigate({ name: 'curate', id: 'x' });
  const asked: (() => void)[] = [];
  const seen = vi.fn();
  router.guard((_route, proceed) => (asked.push(proceed), true));
  router.subscribe(seen);
  return { ...page, router, asked, seen };
}

describe('Router with a guard', () => {
  it('undoes a refused Back without touching the entries', async () => {
    const page = start();
    await page.travel(-1);
    expect(page.current()).toBe('/curate/x');
    expect(page.paths()).toEqual(['/', '/entity/x', '/curate/x']);
    expect(page.seen).not.toHaveBeenCalled();
    expect(page.asked).toHaveLength(1);
  });

  it('completes the Back once confirmed, and the next Back goes further, not to the editor', async () => {
    const page = start();
    await page.travel(-1);
    page.asked[0]!();
    await quiet();
    expect(page.current()).toBe('/entity/x');
    expect(page.router.route).toEqual({ name: 'entity', id: 'x' });
    page.router.guard(() => false);
    await page.travel(-1);
    expect(page.router.route).toEqual(discover);
    await page.travel(1);
    await page.travel(1);
    expect(page.current()).toBe('/curate/x');
  });

  it('keeps the forward entries of a refused Forward', async () => {
    const page = browser('/');
    const router = new Router(page.win);
    router.navigate({ name: 'curate', id: 'x' });
    router.navigate({ name: 'sync' });
    await page.travel(-1);
    router.guard(() => true);
    await page.travel(1);
    expect(page.current()).toBe('/curate/x');
    expect(page.paths()).toEqual(['/', '/curate/x', '/admin/sync']);
  });
});

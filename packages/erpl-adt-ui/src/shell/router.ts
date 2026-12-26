// Path routes of the kit, over the history API. They need the server to answer any path with the
// app (webui's SPA fallback); in Tauri the app starts on its index file, which counts as `/`.

export const LENSES = ['used-by', 'depends-on', 'upstream', 'downstream', 'lineage', 'fields', 'drivers'] as const;
export type RelationLens = (typeof LENSES)[number];
/** How a lens of the data flow is shown; the graph unless the table is asked for. */
export const VIEWS = ['graph', 'table'] as const;
export type RelationView = (typeof VIEWS)[number];

export type Route =
  | { name: 'discover'; domain?: string }
  | { name: 'entity'; id: string }
  /** `field`: of the field lineage lens, the field traced. */
  | { name: 'relate'; id: string; lens?: RelationLens; view?: RelationView; field?: string }
  | { name: 'curate'; id: string }
  | { name: 'sync' }
  /** `entity`: preselect the scope that holds it. */
  | { name: 'feed'; entity?: string };

const DISCOVER: Route = { name: 'discover' };

/** The route of a path with its query, e.g. `/entity/x/relate?lens=drivers`. Unknown: discover. */
export function parseRoute(path: string): Route {
  const [pathname = '', query = ''] = path.split('?', 2);
  const params = new URLSearchParams(query);
  let parts: string[];
  try {
    parts = pathname.split('/').filter(Boolean).map(decodeURIComponent);
  } catch {
    return DISCOVER; // a malformed escape
  }
  const [head, id, tail] = parts;
  if (parts.length === 0) {
    const domain = params.get('domain');
    return domain ? { name: 'discover', domain } : DISCOVER;
  }
  if (head === 'admin' && parts.length === 2 && id === 'sync') return { name: id };
  if (head === 'admin' && parts.length === 2 && id === 'feed') {
    const entity = params.get('entity');
    return entity ? { name: id, entity } : { name: id };
  }
  if (head === 'curate' && id && parts.length === 2) return { name: 'curate', id };
  if (head === 'entity' && id && parts.length === 2) return { name: 'entity', id };
  if (head === 'entity' && id && parts.length === 3 && tail === 'relate') {
    const lens = LENSES.find((l) => l === params.get('lens'));
    const view = VIEWS.find((v) => v === params.get('view'));
    const field = params.get('field');
    return { name: 'relate', id, ...(lens && { lens }), ...(view && { view }), ...(field && { field }) };
  }
  return DISCOVER;
}

/** The path of a route; the inverse of parseRoute. */
export function routePath(route: Route): string {
  switch (route.name) {
    case 'discover':
      return route.domain ? `/?${new URLSearchParams({ domain: route.domain })}` : '/';
    case 'entity':
      return `/entity/${encodeURIComponent(route.id)}`;
    case 'relate': {
      const query = new URLSearchParams({
        ...(route.lens && { lens: route.lens }),
        ...(route.view && { view: route.view }),
        ...(route.field && { field: route.field }),
      }).toString();
      return `/entity/${encodeURIComponent(route.id)}/relate${query && `?${query}`}`;
    }
    case 'curate':
      return `/curate/${encodeURIComponent(route.id)}`;
    case 'sync':
      return '/admin/sync';
    case 'feed':
      return route.entity ? `/admin/feed?${new URLSearchParams({ entity: route.entity })}` : '/admin/feed';
  }
}

/** Asked before Back or Forward leads away; true holds it until `proceed` is called. */
export type Guard = (route: Route, proceed: () => void) => boolean;

/** Where an entry stands in the history, so that a refused traversal can be undone. */
const position = (state: unknown): number | undefined => {
  const at = (state as { erpl?: unknown } | null)?.erpl;
  return typeof at === 'number' ? at : undefined;
};

export class Router {
  private current: Route;
  private readonly listeners = new Set<(route: Route) => void>();
  private blocks?: Guard;
  private at: number;
  /** The traversal being undone, and what to do once it is. */
  private undoing?: { then?: () => void };
  /** The next popstate was confirmed already. */
  private confirmed = false;

  constructor(private readonly win: Window = window) {
    this.current = this.address();
    const at = position(win.history.state);
    this.at = at ?? 0;
    if (at === undefined) this.write('replaceState', this.at);
    win.addEventListener('popstate', this.onPopState);
  }

  guard(blocks: Guard): void {
    this.blocks = blocks;
  }

  private write(how: 'pushState' | 'replaceState', at: number, path?: string): void {
    const state = { ...(this.win.history.state as object | null), erpl: at };
    this.win.history[how](state, '', path);
  }

  private readonly onPopState = (event: PopStateEvent) => {
    const target = position(event.state);
    if (this.undoing) {
      const { then } = this.undoing;
      this.undoing = undefined;
      then?.();
      return;
    }
    const route = this.address();
    const delta = target === undefined ? 0 : target - this.at;
    const confirmed = this.confirmed;
    this.confirmed = false;
    const travel = () => {
      this.confirmed = true;
      this.win.history.go(delta);
    };
    const held = !confirmed && this.blocks?.(route, () => {
      // An entry of unknown position cannot be travelled to again.
      if (!delta) this.navigate(route);
      else if (this.undoing) this.undoing.then = travel;
      else travel();
    });
    if (!held) {
      this.at = target ?? this.at;
      this.show(route);
    } else if (delta) {
      this.undoing = {};
      this.win.history.go(-delta);
    } else {
      this.write('pushState', ++this.at, routePath(this.current));
    }
  };

  get route(): Route {
    return this.current;
  }

  navigate(route: Route, { replace = false } = {}): void {
    if (!replace) this.at += 1;
    this.write(replace ? 'replaceState' : 'pushState', this.at, routePath(route));
    this.show(route);
  }

  /** Calls `listener` on every change; returns the way to stop. */
  subscribe(listener: (route: Route) => void): () => void {
    this.listeners.add(listener);
    return () => this.listeners.delete(listener);
  }

  dispose(): void {
    this.win.removeEventListener('popstate', this.onPopState);
    this.listeners.clear();
  }

  private address(): Route {
    return parseRoute(this.win.location.pathname + this.win.location.search);
  }

  private show(route: Route): void {
    this.current = route;
    for (const listener of this.listeners) listener(route);
  }
}

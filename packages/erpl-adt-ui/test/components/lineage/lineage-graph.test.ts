// <erpl-lineage-graph> on recorded pictures (x_graph_*), checked against the SQL walk.
import { afterEach, describe, expect, it, vi } from 'vitest';

import '../../../src/components/lineage';
import { NAVIGATE_EVENT, type NavigateEvent } from '../../../src/components/shared';
import { ReplayTransport } from '../../../src/transport/replay';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';
import { expected, fixture, replay } from '../../support/replay';

type Graph = HTMLElement & { entityId: string; direction: string; depth: number; thumbnail: boolean };

const nodes = (el: Element) => deepQueryAll<SVGElement>(el, 'rect[data-node]');
const ids = (el: Element) => nodes(el).map((n) => n.getAttribute('data-node')!).sort();
const sqlIds = (name: string) => expected(name).nodes.map((n: { id: string }) => n.id).sort();

const open = (name: string, props: Record<string, unknown>, transport = replay(name)) =>
  mount<Graph>('erpl-lineage-graph', { entityId: expected(name).id, ...props }, transport);

const routes = (run: () => void) => {
  const seen: unknown[] = [];
  const listen = (event: Event) => seen.push((event as NavigateEvent).detail.route);
  document.body.addEventListener(NAVIGATE_EVENT, listen);
  run();
  document.body.removeEventListener(NAVIGATE_EVENT, listen);
  return seen;
};

/** A matchMedia whose scheme the test switches. */
function scheme(dark: boolean) {
  const listeners = new Set<() => void>();
  const query = {
    matches: dark,
    addEventListener: (_: string, l: () => void) => listeners.add(l),
    removeEventListener: (_: string, l: () => void) => listeners.delete(l),
  };
  vi.stubGlobal('matchMedia', () => query);
  return {
    listeners,
    set(next: boolean) {
      query.matches = next;
      listeners.forEach((l) => l());
    },
  };
}

afterEach(() => {
  vi.unstubAllGlobals();
  delete document.documentElement.dataset.theme;
});

describe('erpl-lineage-graph', () => {
  it.each([
    ['x_graph_down_zsdr01', 'down', 5],
    ['x_graph_both_zsdr01', 'both', 5],
    ['x_graph_up_zsdc01', 'up', 5],
  ])('draws the entities SQL walks to (%s)', async (name, direction, depth) => {
    const view = await open(name, { direction, depth });
    expect(ids(view)).toEqual(sqlIds(name));
  });

  it('asks for the picture of the current colour scheme, and again when it changes', async () => {
    const media = scheme(false);
    const transport = replay('x_graph_both_zsdr01');
    const view = await open('x_graph_both_zsdr01', { depth: 5 }, transport);
    const light = deepQueryAll(view, 'rect[data-lane]')[0]!.getAttribute('fill');
    media.set(true);
    await settle(view);
    expect(transport.requests.map((r) => r.arguments.variant)).toEqual(['light', 'dark']);
    expect(deepQueryAll(view, 'rect[data-lane]')[0]!.getAttribute('fill')).not.toBe(light);
    view.remove();
    expect(media.listeners.size).toBe(0);
  });

  it('follows the theme the host set over the system', async () => {
    scheme(false);
    document.documentElement.dataset.theme = 'dark';
    const transport = replay('x_graph_both_zsdr01');
    await open('x_graph_both_zsdr01', { depth: 5 }, transport);
    expect(transport.requests[0]!.arguments.variant).toBe('dark');
  });

  it('marks the entity shown and lets every node be reached by keyboard', async () => {
    const view = await open('x_graph_both_zsdr01', { depth: 5 });
    const current = nodes(view).filter((n) => n.getAttribute('aria-current') === 'true');
    expect(current.map((n) => n.getAttribute('data-node'))).toEqual([view.entityId]);
    expect(current[0]!.classList.contains('current')).toBe(true);
    for (const node of nodes(view)) {
      expect(node.getAttribute('tabindex')).toBe('0');
      expect(node.getAttribute('role')).toBe('link');
    }
    expect(nodes(view).map((n) => n.getAttribute('aria-label'))).toContain('ZSDC01, HCPR, Sales: orders and billing');
  });

  it('opens an entity on click, Enter and Space', async () => {
    const view = await open('x_graph_both_zsdr01', { depth: 5 });
    const other = nodes(view).find((n) => n.getAttribute('data-node') !== view.entityId)!;
    const route = { name: 'entity', id: other.getAttribute('data-node') };
    const press = (key: string) => other.dispatchEvent(new KeyboardEvent('keydown', { key, bubbles: true }));
    expect(routes(() => other.dispatchEvent(new MouseEvent('click', { bubbles: true, composed: true })))).toEqual([route]);
    expect(routes(() => press('Enter'))).toEqual([route]);
    expect(routes(() => press(' '))).toEqual([route]);
    expect(routes(() => press('a'))).toEqual([]);
  });

  const answer = (structuredContent: Record<string, unknown>) =>
    new ReplayTransport({
      calls: [{ tool: 'catalog_lineage_diagram', arguments: { id: 'e1', variant: 'light' }, structuredContent }],
    });

  async function fallback(transport: ReplayTransport) {
    const view = document.createElement('erpl-lineage-graph') as Graph & { transport: unknown };
    const table = document.createElement('p');
    table.slot = 'fallback';
    table.textContent = 'THE TABLE';
    view.append(table);
    Object.assign(view, { entityId: 'e1', transport });
    document.body.replaceChildren(view);
    await settle(view);
    return view;
  }

  it('shows the fallback and why, when the server draws nothing', async () => {
    const view = await fallback(answer({ svg: null, renderer: 'none', reason: 'extension offline', nodes: [], edges: [] }));
    expect(visibleText(view)).toBe('No graph: extension offline THE TABLE');
    expect(nodes(view)).toEqual([]);
  });

  it('shows the fallback when the server has no such tool', async () => {
    const view = await fallback(new ReplayTransport({ calls: [] }));
    expect(visibleText(view)).toMatch(/^No graph: .*THE TABLE$/);
  });

  it('shows the fallback when the answer is not an SVG', async () => {
    const view = await fallback(answer({ svg: '<div>no</div>', renderer: 'anofox', nodes: [], edges: [] }));
    expect(visibleText(view)).toContain('THE TABLE');
  });

  it('says when the lineage goes on beyond the picture', async () => {
    const picture = fixture<{ calls: { structuredContent: Record<string, unknown> }[] }>(
      'x_graph_both_zsdr01.payload.json',
    ).calls[0]!.structuredContent;
    for (const truncated of [true, false]) {
      const view = await mount<Graph>('erpl-lineage-graph', { entityId: 'e1' }, answer({ ...picture, truncated }));
      expect(visibleText(view).includes('goes on beyond')).toBe(truncated);
    }
  });

  it('as a thumbnail links to the graph and has no nodes of its own to tab to', async () => {
    const view = await open('x_graph_thumb_zsdr01', { depth: 2, thumbnail: true });
    expect(ids(view)).toEqual(sqlIds('x_graph_thumb_zsdr01'));
    expect(nodes(view).filter((n) => n.hasAttribute('tabindex'))).toEqual([]);
    const link = deepQueryAll<HTMLAnchorElement>(view, 'a')[0]!;
    expect(link.getAttribute('href')).toBe(`/entity/${view.entityId}/relate?lens=lineage&view=graph`);
    expect(routes(() => link.dispatchEvent(new MouseEvent('click', { bubbles: true, composed: true, button: 0 })))).toEqual([
      { name: 'relate', id: view.entityId, lens: 'lineage', view: 'graph' },
    ]);
  });
});

// The LINEAGE block of the entity rail: a thumbnail of the graph two hops around the entity.
import { describe, expect, it } from 'vitest';

import '../../../src/components/entity';
import { NAVIGATE_EVENT, type NavigateEvent } from '../../../src/components/shared';
import { ReplayTransport } from '../../../src/transport/replay';
import { deepQueryAll, mount } from '../../support/mount';
import { expected, replay } from '../../support/replay';

const block = (rail: Element) => deepQueryAll(rail, '[data-section="lineage"]')[0];
const graph = (rail: Element) => deepQueryAll<HTMLElement>(rail, 'erpl-lineage-graph')[0]!;

describe('erpl-entity-rail, lineage', () => {
  it('draws two hops around the entity and leads to the graph', async () => {
    const { id, nodes } = expected('x_graph_thumb_zsdr01');
    const transport = replay('x_graph_thumb_zsdr01');
    const rail = await mount('erpl-entity-rail', { entityId: id }, transport);
    expect(transport.requests.find((r) => r.tool === 'catalog_lineage_diagram')!.arguments).toEqual({
      id, direction: 'both', max_depth: 2, variant: 'light', include_svg: true,
    });
    expect(graph(rail).dataset.state).toBe('ready');
    expect(block(rail)!.hasAttribute('hidden')).toBe(false);
    expect(deepQueryAll(rail, 'rect[data-node]')).toHaveLength(nodes.length);
    const seen: unknown[] = [];
    const listen = (event: Event) => seen.push((event as NavigateEvent).detail.route);
    document.body.addEventListener(NAVIGATE_EVENT, listen);
    deepQueryAll<HTMLAnchorElement>(graph(rail), 'a')[0]!
      .dispatchEvent(new MouseEvent('click', { bubbles: true, composed: true }));
    document.body.removeEventListener(NAVIGATE_EVENT, listen);
    expect(seen).toEqual([{ name: 'relate', id, lens: 'lineage', view: 'graph' }]);
  });

  it('shows no block without a picture', async () => {
    const rail = await mount('erpl-entity-rail', { entityId: 'e1' }, new ReplayTransport({ calls: [] }));
    expect(graph(rail).dataset.state).toBe('none');
    expect(block(rail)!.hasAttribute('hidden')).toBe(true);
  });

  it('can be left out, where there is no graph view to lead to', async () => {
    const rail = await mount('erpl-entity-rail', { entityId: 'e1', noLineage: true }, new ReplayTransport({ calls: [] }));
    expect(block(rail)).toBeUndefined();
  });
});

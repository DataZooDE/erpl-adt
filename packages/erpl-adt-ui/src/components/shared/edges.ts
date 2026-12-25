// Which end of an edge depends on the other. The server's from -> to says either "from uses to" or
// "data moves from `from` to `to`"; the rail and the Relationships view both ask here.
import type { CatalogEdgePage, CatalogEdgeRef } from '../../models';

export type Relation = 'depends-on' | 'used-by';

/** The end of an edge. */
export type Side = 'from' | 'to';

/** An edge and its other end: the one that is not the entity asked about. */
export interface Neighbor {
  edge: CatalogEdgeRef;
  side: Side;
}

// The kinds whose from -> to is the data flow. Every other kind reads "from uses to".
const DATA_FLOW = new Set(['hcpr_input', 'lineage', 'field_mapping', 'xref', 'elem-provider']);

/**
 * `uses` has two sources: a function module using a DDIC type (a dependency), and a BW
 * cross-reference from a provider to what reads it (a data flow).
 */
export function isDataFlow(edge: CatalogEdgeRef): boolean {
  return DATA_FLOW.has(edge.kind) || (edge.kind === 'uses' && edge.fromObjectType !== 'FUGR/FF');
}

/** Sort order of both views: the data flow (inputs, consumers) before what is merely used. */
export const flowRank = (edge: CatalogEdgeRef): number => (isDataFlow(edge) ? 0 : 1);

/**
 * What an entity depends on, or what uses it, from its own edges (`outgoing`, catalog_edges) and
 * the edges to it (`incoming`, catalog_edges direction `in`). Each answer may hold both.
 */
export function neighbors(relation: Relation, outgoing: CatalogEdgeRef[], incoming: CatalogEdgeRef[]): Neighbor[] {
  const depends = relation === 'depends-on';
  return [
    ...outgoing.filter((edge) => isDataFlow(edge) !== depends).map((edge) => ({ edge, side: 'to' as const })),
    ...incoming.filter((edge) => isDataFlow(edge) === depends).map((edge) => ({ edge, side: 'from' as const })),
  ];
}

/** Every edge of a paged read. */
export async function allEdges(page: (cursor?: number) => Promise<CatalogEdgePage>): Promise<CatalogEdgeRef[]> {
  let next = await page();
  const edges = [...next.edges];
  while (next.nextCursor !== null) {
    next = await page(next.nextCursor);
    edges.push(...next.edges);
  }
  return edges;
}

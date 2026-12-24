// Where the names in a BW definition lead. The names come from the server, which resolves them on
// the entity's edges: a name without a resolved edge is not in the catalog and stays text.
import type { CatalogEdgePage, CatalogEntity } from '../../models';
import type { CatalogTransport } from '../../transport/types';

export interface BwReferences {
  /** What the entity refers to (InfoObjects, lookups): technical name -> entity id. */
  refs: Map<string, string>;
  /** The providers that feed a CompositeProvider: technical name -> entity id. */
  inputs: Map<string, string>;
}

export const noReferences = (): BwReferences => ({ refs: new Map(), inputs: new Map() });

const PAGE = 500;
const FEEDS = new Set(['lineage', 'xref', 'elem-provider']);

async function allEdges(page: (cursor?: number) => Promise<CatalogEdgePage>) {
  let next = await page();
  const edges = [...next.edges];
  while (next.nextCursor !== null) {
    next = await page(next.nextCursor);
    edges.push(...next.edges);
  }
  return edges;
}

/** Never rejects: a server that cannot answer leaves the names as text. */
export async function loadReferences(transport: CatalogTransport, entity: CatalogEntity): Promise<BwReferences> {
  const found = noReferences();
  const { id, bw } = entity;
  const flows = bw && (bw.query || bw.trfn || bw.dtp);
  if (!bw || !(bw.infoObject || bw.hcpr || flows || bw.providerFields.length)) return found;

  const outgoing = async () => {
    const edges = await allEdges((cursor) => transport.edgesFrom(id, { maxResults: PAGE, cursor }));
    for (const edge of edges) {
      if (edge.resolution === 'resolved' && edge.toTechnicalName) found.refs.set(edge.toTechnicalName, edge.toId);
    }
  };
  const incoming = async () => {
    const edges = await allEdges((cursor) => transport.whereUsed(id, { maxResults: PAGE, cursor }));
    for (const edge of edges) {
      if (!edge.fromTechnicalName) continue;
      if (edge.kind === 'hcpr_input') found.inputs.set(edge.fromTechnicalName, edge.fromId);
      // A query's provider and a load's source feed the entity.
      else if (flows && FEEDS.has(edge.kind)) found.refs.set(edge.fromTechnicalName, edge.fromId);
    }
  };
  await Promise.allSettled([outgoing(), bw.hcpr || flows ? incoming() : Promise.resolve()]);
  return found;
}

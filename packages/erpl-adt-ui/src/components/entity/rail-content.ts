// What the entity rail says about an entity, as plain functions of the tool answers.
import type { CatalogEdgePage, CatalogEdgeRef } from '../../models';
import { string, type JsonObject } from '../../models/values';
import { flowRank, type Neighbor, type Side } from '../shared/edges';
import { kindLabel } from '../shared/format';
import type { KvEntry } from '../shared/kv-table';

/** One row of a rail section. */
export interface RailRow {
  /** The entity it leads to; null: not in the catalog (or not an entity). */
  id: string | null;
  name: string;
  /** The edge kind, the hops or the formula. */
  what: string;
  /** The display name, when it says more than the technical name. */
  title?: string;
  mono?: boolean;
  /** The other end of an edge is not in the catalog: the name is its technical id. */
  unsure?: boolean;
}

/** From the raw catalog_get answer: the entity model carries neither system nor author. */
export function provenance(entity: JsonObject): KvEntry[] {
  const minute = (value: unknown) => string(value)?.slice(0, 16);
  return [
    { label: 'System', value: string(entity.system_sid) },
    { label: entity.domain === 'BW' ? 'InfoArea' : 'Package', value: string(entity.package_or_infoarea) },
    { label: 'Changed by', value: string(entity.changed_by) },
    { label: 'Changed at', value: minute(entity.changed_at) },
    { label: 'Extracted', value: minute(entity.extracted_at) },
  ].filter((entry) => !!entry.value);
}

export async function allEdges(page: (cursor?: number) => Promise<CatalogEdgePage>): Promise<CatalogEdgeRef[]> {
  let next = await page();
  const edges = [...next.edges];
  while (next.nextCursor !== null) {
    next = await page(next.nextCursor);
    edges.push(...next.edges);
  }
  return edges;
}

const byName = (a: RailRow, b: RailRow) =>
  a.name < b.name ? -1 : a.name > b.name ? 1 : a.what < b.what ? -1 : a.what > b.what ? 1 : 0;

/** The far end of an edge as a row; `end` is the side that is not the entity of the rail. */
function endRow(edge: CatalogEdgeRef, end: Side, what: string): RailRow {
  const id = end === 'from' ? edge.fromId : edge.toId;
  const name = end === 'from' ? edge.fromTechnicalName : edge.toTechnicalName;
  const title = end === 'from' ? edge.fromDisplayName : edge.toDisplayName;
  return {
    id: name === null ? null : id,
    name: name ?? id,
    what,
    title: name === null ? 'Not in the catalog' : title && title !== name ? title : undefined,
    unsure: name === null,
  };
}

/** One row per other entity and kind: the data flow first, then the rest, each in name order. */
export function edgeRows(neighbors: Neighbor[]): RailRow[] {
  const rows = new Map(
    neighbors.map(({ edge, side }) => [
      `${side === 'from' ? edge.fromId : edge.toId} ${edge.kind}`,
      { rank: flowRank(edge), row: endRow(edge, side, kindLabel(edge.kind)) },
    ]),
  );
  return [...rows.values()].sort((a, b) => a.rank - b.rank || byName(a.row, b.row)).map(({ row }) => row);
}

/** Every entity the chain reaches, once, with the fewest hops; nearest first. */
export function downstreamRows(chain: CatalogEdgeRef[], start: string): RailRow[] {
  const nearest = new Map<string, CatalogEdgeRef>();
  for (const edge of chain) {
    const depth = edge.depth ?? 1;
    const seen = nearest.get(edge.toId);
    if (edge.toId !== start && (!seen || depth < (seen.depth ?? 1))) nearest.set(edge.toId, edge);
  }
  return [...nearest.values()]
    .map((edge) => ({ edge, depth: edge.depth ?? 1 }))
    .map(({ edge, depth }) => ({ depth, row: endRow(edge, 'to', `${depth} ${depth === 1 ? 'hop' : 'hops'}`) }))
    .sort((a, b) => a.depth - b.depth || byName(a.row, b.row))
    .map(({ row }) => row);
}

// What the entity rail says about an entity, as plain functions of the tool answers.
import type { CatalogEdgePage, CatalogEdgeRef } from '../../models';
import { string, type JsonObject } from '../../models/values';
import { localTime } from '../shared/format';
import type { KvEntry } from '../shared/kv-table';
import { byType, codeOf, relationText, nameOf, related, type Related } from '../shared/related';
import { entityLabel } from '../shared/types';

/** One row of a rail section. */
export interface RailRow {
  /** The entity it leads to; null: not in the catalog (or not an entity). */
  id: string | null;
  name: string;
  /** The edge kind, the hops or the formula. */
  what: string;
  /** The type code of the other end. */
  code?: string;
  /** The display name, when it says more than the technical name. */
  title?: string;
  mono?: boolean;
  /** The other end of an edge is not in the catalog: the name is its technical id. */
  unsure?: boolean;
}

/** From the raw catalog_get answer: the entity model carries neither system nor author. */
export function provenance(entity: JsonObject): KvEntry[] {
  return [
    { label: 'System', value: string(entity.system_sid) },
    { label: entity.domain === 'BW' ? 'InfoArea' : 'Package', value: string(entity.package_or_infoarea) },
    { label: 'Changed by', value: string(entity.changed_by) },
    { label: 'Changed at', value: localTime(string(entity.changed_at)) },
    { label: 'Extracted', value: localTime(string(entity.extracted_at)) },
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

/** One row per other entity, by type and name, with every relation it has. */
export function edgeRows(rows: Related[], subtypes: Map<string, string>): RailRow[] {
  return byType(rows, subtypes).map((row) => endRow(row, relationText(row), subtypes));
}

function endRow(row: Related, what: string, subtypes: Map<string, string>): RailRow {
  const title = row.name === null ? 'Not in the catalog'
    : entityLabel(row.name, row.title).detail || undefined;
  return {
    id: row.name === null ? null : row.id,
    name: nameOf(row),
    what,
    code: codeOf(row, subtypes),
    title,
    unsure: row.name === null,
  };
}

/** Every entity the chain reaches, once, with the fewest hops. */
export function downstream(chain: CatalogEdgeRef[], start: string): { rows: Related[]; hops: Map<string, number> } {
  const hops = new Map<string, number>();
  const nearest = new Map<string, CatalogEdgeRef>();
  for (const edge of chain) {
    const depth = edge.depth ?? 1;
    if (edge.toId !== start && (!nearest.has(edge.toId) || depth < hops.get(edge.toId)!)) {
      nearest.set(edge.toId, edge);
      hops.set(edge.toId, depth);
    }
  }
  return { rows: related([...nearest.values()].map((edge) => ({ edge, side: 'to' as const }))), hops };
}

export function downstreamRows(
  { rows, hops }: ReturnType<typeof downstream>,
  subtypes: Map<string, string>,
): RailRow[] {
  return byType(rows, subtypes).map((row) => {
    const depth = hops.get(row.id)!;
    return endRow(row, `${depth} ${depth === 1 ? 'hop' : 'hops'}`, subtypes);
  });
}

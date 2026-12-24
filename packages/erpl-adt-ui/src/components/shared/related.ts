// The other ends of an entity's edges as one list: each object once, with every relation it has to
// the entity, grouped by type and in name order.
import type { CatalogEdgeRef } from '../../models';
import type { CatalogTransport } from '../../transport/types';
import type { Neighbor, Side } from './edges';
import { kindLabel } from './format';
import { entityLabel, subtypesOf, typeCode } from './types';

/** Types whose subtype is what a reader means. */
const SUBTYPED = ['ELEM', 'IOBJ'];

export interface Related {
  id: string;
  /** Null: the other end is not in the catalog. */
  name: string | null;
  title: string | null;
  objectType: string;
  subtype: string | null;
  kinds: string[];
  /** Not pinned to one object in the catalog. */
  unsure: boolean;
  /** How the server says it could not resolve the edge; empty when resolved. */
  resolution: string;
  edge: CatalogEdgeRef;
  side: Side;
}

function other(edge: CatalogEdgeRef, side: Side): Omit<Related, 'kinds' | 'edge' | 'side' | 'unsure' | 'resolution'> {
  return side === 'from'
    ? { id: edge.fromId, name: edge.fromTechnicalName, title: edge.fromDisplayName,
        objectType: edge.fromObjectType ?? '', subtype: edge.fromSubtype }
    : { id: edge.toId, name: edge.toTechnicalName, title: edge.toDisplayName,
        objectType: edge.toObjectType ?? '', subtype: edge.toSubtype };
}

/** Each other end once. Older servers send one edge per kind, newer ones `kinds` on one. */
export function related(neighbors: Neighbor[]): Related[] {
  const found = new Map<string, Related>();
  for (const { edge, side } of neighbors) {
    const end = other(edge, side);
    const resolution = edge.resolution === 'resolved' ? '' : edge.resolution;
    const unsure = resolution !== '' || end.name === null;
    const seen = found.get(end.id);
    if (!seen) {
      found.set(end.id, { ...end, kinds: [...new Set(edge.kinds)], unsure, resolution, edge, side });
    } else {
      seen.kinds = [...new Set([...seen.kinds, ...edge.kinds])];
      if (!unsure) Object.assign(seen, { unsure, resolution });
    }
  }
  return [...found.values()];
}

export const codeOf = (row: Related, subtypes: Map<string, string>): string =>
  typeCode(row.objectType, row.subtype ?? subtypes.get(row.id));

export const relationText = (row: Related): string => [...new Set(row.kinds.map(kindLabel))].join(', ');

/** The relations, and why an edge is not resolved. */
export const kindsText = (row: Related): string =>
  row.resolution ? `${relationText(row)} · ${row.resolution}` : relationText(row);

export const nameOf = (row: Related): string =>
  row.name === null ? row.id : entityLabel(row.name, row.title).title;

const order = (a: string, b: string) => (a < b ? -1 : a > b ? 1 : 0);

/** By type, then name. */
export function byType(rows: Related[], subtypes: Map<string, string>): Related[] {
  return [...rows].sort(
    (a, b) => order(codeOf(a, subtypes), codeOf(b, subtypes)) || order(nameOf(a), nameOf(b)),
  );
}

/** Whether a row answers the words typed into the filter. */
export function matches(row: Related, subtypes: Map<string, string>, needle: string): boolean {
  const text = [nameOf(row), row.name, row.title, codeOf(row, subtypes), kindsText(row)].join(' ').toLowerCase();
  return needle.toLowerCase().split(/\s+/).every((word) => text.includes(word));
}

/** id -> subtype for the rows a server named by type only. */
export async function missingSubtypes(transport: CatalogTransport, rows: Related[]): Promise<Map<string, string>> {
  const types = SUBTYPED.filter((type) => rows.some((r) => r.objectType === type && !r.subtype && r.name !== null));
  const maps = await Promise.all(types.map((type) => subtypesOf(transport, type)));
  return new Map(maps.flatMap((map) => [...map]));
}

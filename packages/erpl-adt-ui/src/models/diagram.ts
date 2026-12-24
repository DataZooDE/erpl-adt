// The result of catalog_lineage_diagram: a picture of the data flow around one entity.
import { boolean, integer, rows, string, type JsonObject } from './values';

export type LineageDirection = 'down' | 'up' | 'both';

export interface DiagramNode {
  id: string;
  technicalName: string;
  objectType: string;
  /** REP, RKF or CKF of a query element; empty where the server names none. */
  subtype: string;
  displayName: string;
  /** Hops from the entity asked about. */
  depth: number;
}

export interface LineageDiagram {
  /** Text from the server: show it only through sanitizeSvg. Null when nothing was drawn. */
  svg: string | null;
  renderer: string;
  /** Why nothing was drawn. */
  reason: string | null;
  nodes: DiagramNode[];
  edges: { fromId: string; toId: string; kind: string }[];
  truncated: boolean;
}

export function parseDiagram(j: JsonObject): LineageDiagram {
  return {
    svg: string(j.svg),
    renderer: string(j.renderer) ?? 'none',
    reason: string(j.reason),
    nodes: rows(j.nodes).map((n) => ({
      id: string(n.id) ?? '',
      technicalName: string(n.technical_name) ?? '',
      objectType: string(n.object_type) ?? '',
      subtype: string(n.subtype) ?? '',
      displayName: string(n.display_name) ?? '',
      depth: integer(n.depth) ?? 0,
    })),
    edges: rows(j.edges).map((e) => ({
      fromId: string(e.from_id) ?? '',
      toId: string(e.to_id) ?? '',
      kind: string(e.kind) ?? '',
    })),
    truncated: boolean(j.truncated) ?? false,
  };
}

// Result shapes of the other catalog_* tools.
import { parseEntity, type CatalogEntity } from './entity';
import { boolean, integer, object, rows, string, texts, type JsonObject } from './values';

export interface CatalogSearchHit {
  entity: CatalogEntity;
  score: number;
  /** Found only as a similar spelling: the lowest tier of a server that ranks by tiers. */
  similar: boolean;
}

export interface CatalogSearchPage {
  hits: CatalogSearchHit[];
  hasMore: boolean;
  nextCursor: number | null;
}

export interface CatalogEdgeRef {
  id: string;
  fromId: string;
  toId: string;
  kind: string;
  /** Every kind that relates the two ends, from a server that merges rows; else just `kind`. */
  kinds: string[];
  fromSubtype: string | null;
  toSubtype: string | null;
  resolution: string;
  /** e.g. association: {cardinality, on_condition} */
  detail: JsonObject | null;
  /** Hops from the start entity; lineage only. */
  depth: number | null;
  // The names of both ends; null when that end is not in the catalog.
  fromTechnicalName: string | null;
  fromObjectType: string | null;
  fromDisplayName: string | null;
  toTechnicalName: string | null;
  toObjectType: string | null;
  toDisplayName: string | null;
}

/** One page of catalog_where_used or catalog_edges. */
export interface CatalogEdgePage {
  edges: CatalogEdgeRef[];
  hasMore: boolean;
  nextCursor: number | null;
}

export interface CatalogLineage {
  chain: CatalogEdgeRef[];
  /** The flow goes on behind the last edges shown. */
  truncated: boolean;
  /** max_depth or max_edges, when truncated. */
  truncatedBy: string | null;
}

export interface DriverTreeField {
  name: string;
  formula: string;
}

export interface CatalogSyncRun {
  id: string;
  startedAt: string;
  finishedAt: string;
  mode: string;
  scope: string;
  added: number;
  changed: number;
  removed: number;
  /** Read again and found equal; 0 from a server that does not count them. */
  unchanged: number;
  status: string;
  /** What the run could not do; older servers send plain texts. */
  warnings: SyncWarning[];
  /** How many there were; the server lists the first ones only. */
  warningCount: number;
  incompleteScopes: string[];
}

export interface SyncWarning {
  message: string;
  count: number;
}

export interface CatalogLastRun {
  finishedAt: string;
  scope: string;
  status: string;
}

export interface CatalogStats {
  entityCount: number;
  fieldCount: number;
  edgeCount: number;
  unresolvedEdgeCount: number;
  curatedEntityCount: number;
  schemaVersion: number;
  /** The system the catalog was read from; null when empty or read from several. */
  systemSid: string | null;
  systemSids: string[];
  /** End of the last run that read its whole scope; null when there is none. */
  cacheSyncedAt: string | null;
  /** What that run read, e.g. `infoarea:ZFIXTURES`. */
  cacheSyncedScope: string | null;
  /** The last run, also a partial or interrupted one. */
  cacheLastRun: CatalogLastRun | null;
}

export interface CatalogObjectTypeCount {
  domain: string;
  objectType: string;
  count: number;
}

export interface CatalogObjectSubtypeCount extends CatalogObjectTypeCount {
  objectSubtype: string;
}

/** A search hit: newer servers say `curated` themselves. */
function parseHit(j: JsonObject): CatalogEntity {
  const entity = parseEntity(j);
  return {
    ...entity,
    isCurated: entity.isCurated || j.curated === true,
  };
}

export function parseSearchPage(j: JsonObject): CatalogSearchPage {
  return {
    hits: rows(j.hits).map((hit) => ({
      entity: parseHit(hit),
      score: typeof hit.score === 'number' ? hit.score : 0,
      similar: typeof hit.curated === 'boolean' && typeof hit.score === 'number' && hit.score <= 100,
    })),
    hasMore: boolean(j.has_more) ?? false,
    nextCursor: integer(j.next_cursor),
  };
}

export function parseEdge(j: JsonObject): CatalogEdgeRef {
  return {
    id: string(j.id) ?? '',
    fromId: string(j.from_id) ?? '',
    toId: string(j.to_id) ?? '',
    kind: string(j.kind) ?? '',
    kinds: texts(j.kinds).length ? texts(j.kinds) : [string(j.kind) ?? ''],
    fromSubtype: string(j.from_subtype) ?? string(j.from_object_subtype),
    toSubtype: string(j.to_subtype) ?? string(j.to_object_subtype),
    resolution: string(j.resolution) ?? '',
    detail: object(j.detail),
    depth: integer(j.depth),
    fromTechnicalName: string(j.from_technical_name),
    fromObjectType: string(j.from_object_type),
    fromDisplayName: string(j.from_display_name),
    toTechnicalName: string(j.to_technical_name),
    toObjectType: string(j.to_object_type),
    toDisplayName: string(j.to_display_name),
  };
}

export function parseEdgePage(j: JsonObject): CatalogEdgePage {
  return {
    edges: rows(j.edges).map(parseEdge),
    hasMore: boolean(j.has_more) ?? false,
    nextCursor: integer(j.next_cursor),
  };
}

export function parseLineage(j: JsonObject): CatalogLineage {
  return {
    chain: rows(j.chain).map(parseEdge),
    truncated: boolean(j.truncated) ?? false,
    truncatedBy: string(j.truncated_by),
  };
}

export function parseDriverTree(j: JsonObject): DriverTreeField[] {
  return rows(j.fields).map((f) => ({
    name: string(f.name) ?? '',
    formula: string(f.formula) ?? '',
  }));
}

export function parseSyncRun(j: JsonObject): CatalogSyncRun {
  return {
    id: string(j.id) ?? '',
    startedAt: string(j.started_at) ?? '',
    finishedAt: string(j.finished_at) ?? '',
    mode: string(j.mode) ?? '',
    scope: string(j.scope) ?? '',
    added: integer(j.added) ?? 0,
    changed: integer(j.changed) ?? 0,
    removed: integer(j.removed) ?? 0,
    unchanged: integer(j.unchanged) ?? 0,
    status: string(j.status) ?? '',
    warnings: (Array.isArray(j.warnings) ? j.warnings : []).flatMap(parseWarning),
    warningCount: integer(j.warning_count) ?? (Array.isArray(j.warnings) ? j.warnings.length : 0),
    incompleteScopes: texts(j.incomplete_scopes),
  };
}

function parseWarning(value: unknown): SyncWarning[] {
  if (typeof value === 'string') return [{ message: value, count: 1 }];
  const j = object(value);
  const message = string(j?.message);
  return message === null ? [] : [{ message, count: integer(j?.count) ?? 1 }];
}

export function parseSyncRuns(j: JsonObject): CatalogSyncRun[] {
  return rows(j.runs).map(parseSyncRun);
}

export function parseStats(j: JsonObject): CatalogStats {
  const last = object(j.cache_last_run);
  return {
    entityCount: integer(j.entity_count) ?? 0,
    fieldCount: integer(j.field_count) ?? 0,
    edgeCount: integer(j.edge_count) ?? 0,
    unresolvedEdgeCount: integer(j.unresolved_edge_count) ?? 0,
    curatedEntityCount: integer(j.curated_entity_count) ?? 0,
    schemaVersion: integer(j.schema_version) ?? 0,
    systemSid: string(j.system_sid),
    systemSids: Array.isArray(j.system_sids) ? j.system_sids.map(String) : [],
    cacheSyncedAt: string(j.cache_synced_at),
    cacheSyncedScope: string(j.cache_synced_scope),
    cacheLastRun: last && {
      finishedAt: string(last.finished_at) ?? '',
      scope: string(last.scope) ?? '',
      status: string(last.status) ?? '',
    },
  };
}

function parseTypeCount(j: JsonObject): CatalogObjectTypeCount {
  return {
    domain: string(j.domain) ?? '',
    objectType: string(j.object_type) ?? '',
    count: integer(j.count) ?? 0,
  };
}

export function parseObjectTypes(j: JsonObject): CatalogObjectTypeCount[] {
  return rows(j.types).map(parseTypeCount);
}

export function parseObjectSubtypes(j: JsonObject): CatalogObjectSubtypeCount[] {
  return rows(j.subtypes).map((s) => ({
    ...parseTypeCount(s),
    objectSubtype: string(s.object_subtype) ?? '',
  }));
}

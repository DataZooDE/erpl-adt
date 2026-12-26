// The transport contract of the kit: the catalog_* MCP tools, typed. Every host implements it by
// way of McpCatalogTransport (./catalog).
import type {
  CatalogEdgePage,
  CatalogEntity,
  CatalogLineage,
  CatalogObjectSubtypeCount,
  CatalogObjectTypeCount,
  CatalogSearchPage,
  CatalogStats,
  CatalogSyncRun,
  DriverTreeField,
  FieldLineageDiagram,
  JsonObject,
  LineageEdgeDetail,
  LineageDiagram,
  LineageDirection,
} from '../models';

export interface PageOptions {
  maxResults?: number;
  /** A prior page's nextCursor. */
  cursor?: number;
}

export interface SearchOptions extends PageOptions {
  mode?: string;
  domain?: string;
  objectType?: string;
  objectSubtype?: string;
  curatedOnly?: boolean;
}

export interface EdgeOptions extends PageOptions {
  /** Only these edge kinds; empty or absent: all. */
  kinds?: string[];
}

export interface Annotation {
  definition?: string;
  owner?: string;
  lob?: string;
  confidentiality?: string;
}

/** Every method rejects with a CatalogError. */
export interface CatalogTransport {
  /** An empty query browses all entities in technical-name order. */
  search(query: string, options?: SearchOptions): Promise<CatalogSearchPage>;
  /** Null for an id the catalog does not have. */
  getEntity(id: string): Promise<CatalogEntity | null>;
  /** The edges pointing at the entity. */
  edgesTo(id: string, options?: PageOptions): Promise<CatalogEdgePage>;
  /** The edges from the entity: what it depends on. */
  edgesFrom(id: string, options?: EdgeOptions): Promise<CatalogEdgePage>;
  /** The data flow downstream of the entity, or with direction `up` into it. */
  lineage(id: string, options?: { maxDepth?: number; direction?: 'down' | 'up' }): Promise<CatalogLineage>;
  /** The data flow around the entity as a picture. */
  lineageDiagram(
    id: string,
    options?: { direction?: LineageDirection; maxDepth?: number; variant?: 'light' | 'dark' },
  ): Promise<LineageDiagram>;
  /** What the arrow from one entity to another in the lineage diagram stands for, field by field. */
  lineageEdge(fromId: string, toId: string): Promise<LineageEdgeDetail>;
  /** One field's way, upstream and downstream, as a picture and as hops. */
  fieldLineageDiagram(
    id: string,
    field: string,
    options?: { direction?: LineageDirection; maxDepth?: number; variant?: 'light' | 'dark' },
  ): Promise<FieldLineageDiagram>;
  driverTree(id: string): Promise<DriverTreeField[]>;
  /** Newest first. */
  syncStatus(options?: { maxResults?: number }): Promise<CatalogSyncRun[]>;
  stats(): Promise<CatalogStats>;
  /** Counts of what is there; a query narrows them as it narrows search. */
  objectTypes(query?: string): Promise<CatalogObjectTypeCount[]>;
  objectSubtypes(query?: string): Promise<CatalogObjectSubtypeCount[]>;
  annotate(id: string, annotation: Annotation): Promise<void>;
  /** The structured content of any tool. */
  callTool(name: string, args?: JsonObject): Promise<JsonObject>;
  /** Grows with every change of the catalog this transport learns of: what was read before is old. */
  readonly revision?: number;
  onInvalidate?(listener: () => void): () => void;
  /** The arguments a tool takes on this server; empty when the host cannot say. */
  toolArguments?(name: string): Promise<string[]>;
  /**
   * Saves a file where the reader says, in hosts whose page cannot download. The path written, or
   * null when they dismissed the dialog. Absent: the page downloads it itself.
   */
  saveFile?(name: string, text: string): Promise<string | null>;
}

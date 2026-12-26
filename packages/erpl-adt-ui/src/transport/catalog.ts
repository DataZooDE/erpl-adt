// What all transports share: the tool names, their arguments and the reading of a tools/call
// result. A transport only has to deliver that result.
import {
  parseDiagram,
  parseDriverTree,
  parseEdgePage,
  parseEntity,
  parseFieldDiagram,
  parseLineage,
  parseLineageEdge,
  parseObjectSubtypes,
  parseObjectTypes,
  parseSearchPage,
  parseStats,
  parseSyncRuns,
} from '../models';
import { isObject, object, rows, type JsonObject } from '../models/values';
import { CatalogError } from './errors';
import type {
  Annotation,
  CatalogTransport,
  EdgeOptions,
  PageOptions,
  SearchOptions,
} from './types';
import type { LineageDirection } from '../models';

/** The arguments that were given; absent ones are left to the server's defaults. */
const given = (args: JsonObject): JsonObject =>
  Object.fromEntries(Object.entries(args).filter(([, value]) => value !== undefined));

// A tool error text is plain, or erpl-adt's Error as JSON.
function toolError(result: JsonObject): CatalogError {
  const block = Array.isArray(result.content) ? result.content[0] : undefined;
  const text = isObject(block) && typeof block.text === 'string' ? block.text : 'The tool failed';
  try {
    const parsed: unknown = JSON.parse(text);
    const detail = isObject(parsed) && isObject(parsed.error) ? parsed.error : parsed;
    if (isObject(detail) && typeof detail.message === 'string') {
      return new CatalogError('tool', detail.message);
    }
  } catch {
    // plain text
  }
  return new CatalogError('tool', text);
}

/** The data of a tools/call result: structuredContent, else the JSON of the first text block. */
export function unwrapToolResult(result: unknown): JsonObject {
  if (!isObject(result)) throw new CatalogError('protocol', 'Empty response from the MCP server');
  if (result.isError === true) throw toolError(result);
  if (isObject(result.structuredContent)) return result.structuredContent;
  const block = Array.isArray(result.content) ? result.content[0] : undefined;
  if (isObject(block) && typeof block.text === 'string') {
    try {
      const data: unknown = JSON.parse(block.text);
      if (isObject(data)) return data;
    } catch {
      // reported below
    }
    throw new CatalogError('protocol', 'The tool returned no JSON object');
  }
  throw new CatalogError('protocol', 'The tool returned no content');
}

export abstract class McpCatalogTransport implements CatalogTransport {
  /** Sends tools/call and returns its result object. */
  protected abstract toolsCall(name: string, args: JsonObject): Promise<unknown>;

  /** Sends another MCP request, where the host lets the page do that. */
  protected rpc?(method: string, params: JsonObject): Promise<unknown>;

  revision = 0;
  private syncedAt: unknown;
  private readonly invalidated = new Set<() => void>();

  onInvalidate(listener: () => void): () => void {
    this.invalidated.add(listener);
    return () => this.invalidated.delete(listener);
  }

  private invalidate(): void {
    this.revision += 1;
    for (const listener of [...this.invalidated]) listener();
  }

  async toolArguments(name: string): Promise<string[]> {
    const listed = await this.rpc?.('tools/list', {});
    const tool = rows(isObject(listed) ? listed.tools : undefined).find((t) => t.name === name);
    return Object.keys(object(object(tool?.inputSchema)?.properties) ?? {});
  }

  async callTool(name: string, args: JsonObject = {}): Promise<JsonObject> {
    return unwrapToolResult(await this.toolsCall(name, given(args)));
  }

  async search(query: string, options: SearchOptions = {}) {
    return parseSearchPage(
      await this.callTool('catalog_search', {
        query,
        mode: options.mode,
        max_results: options.maxResults,
        cursor: options.cursor,
        domain: options.domain,
        object_type: options.objectType,
        subtype: options.objectSubtype,
        curated_only: options.curatedOnly,
      }),
    );
  }

  async getEntity(id: string) {
    try {
      // All of it: the default answer is cut to what a model can read.
      return parseEntity(await this.callTool('catalog_get', { id, sections: ['all'] }));
    } catch (error) {
      // catalog_get has no other way to say "not there".
      if (error instanceof CatalogError && error.message.startsWith('No entity with id')) {
        return null;
      }
      throw error;
    }
  }

  // Not catalog_where_used: the views work out who uses whom themselves, from both ends.
  async edgesTo(id: string, options: PageOptions = {}) {
    const args = { id, direction: 'in', max_results: options.maxResults, cursor: options.cursor };
    return parseEdgePage(await this.callTool('catalog_edges', args));
  }

  async edgesFrom(id: string, options: EdgeOptions = {}) {
    return parseEdgePage(
      await this.callTool('catalog_edges', {
        id,
        kinds: options.kinds?.length ? options.kinds : undefined,
        max_results: options.maxResults,
        cursor: options.cursor,
      }),
    );
  }

  async lineage(id: string, options: { maxDepth?: number; direction?: 'down' | 'up' } = {}) {
    const args = { id, max_depth: options.maxDepth, direction: options.direction };
    let answer = await this.callTool('catalog_lineage', args);
    const lineage = parseLineage(answer);
    // A long chain comes in pages.
    while (answer.has_more === true) {
      answer = await this.callTool('catalog_lineage', { ...args, cursor: answer.next_cursor });
      lineage.chain.push(...parseLineage(answer).chain);
    }
    return lineage;
  }

  async lineageDiagram(
    id: string,
    options: { direction?: LineageDirection; maxDepth?: number; variant?: 'light' | 'dark' } = {},
  ) {
    const { direction, maxDepth, variant } = options;
    // All of the picture, however large: it is drawn, not read by a model.
    const args = { id, direction, max_depth: maxDepth, variant, include_svg: true };
    return parseDiagram(await this.callTool('catalog_lineage_diagram', args));
  }

  async lineageEdge(fromId: string, toId: string) {
    return parseLineageEdge(await this.callTool('catalog_lineage_edge', { from_id: fromId, to_id: toId }));
  }

  async fieldLineageDiagram(
    id: string,
    field: string,
    options: { direction?: LineageDirection; maxDepth?: number; variant?: 'light' | 'dark' } = {},
  ) {
    const { direction, maxDepth, variant } = options;
    const args = { id, field, direction, max_depth: maxDepth, variant };
    return parseFieldDiagram(await this.callTool('catalog_field_lineage_diagram', args));
  }

  async driverTree(id: string) {
    return parseDriverTree(await this.callTool('catalog_driver_tree', { id }));
  }

  async syncStatus(options: { maxResults?: number } = {}) {
    const args = { max_results: options.maxResults };
    return parseSyncRuns(await this.callTool('catalog_sync_status', args));
  }

  async stats() {
    const stats = parseStats(await this.callTool('catalog_stats'));
    // A sync since the last look.
    const changed = this.syncedAt !== undefined && stats.cacheSyncedAt !== this.syncedAt;
    this.syncedAt = stats.cacheSyncedAt;
    if (changed) this.invalidate();
    return stats;
  }

  async objectTypes(query?: string) {
    const args = { query: query || undefined };
    return parseObjectTypes(await this.callTool('catalog_object_types', args));
  }

  async objectSubtypes(query?: string) {
    const args = { query: query || undefined };
    return parseObjectSubtypes(await this.callTool('catalog_object_subtypes', args));
  }

  async annotate(id: string, annotation: Annotation) {
    const { definition, owner, lob, confidentiality } = annotation;
    await this.callTool('catalog_annotate', { id, definition, owner, lob, confidentiality });
    this.invalidate();
  }
}

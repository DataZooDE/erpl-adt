// Answers from recorded tool calls (<case>.payload.json of the SQL DoD harness), for tests.
import { isObject, type JsonObject } from '../models/values';
import { McpCatalogTransport } from './catalog';
import { CatalogError } from './errors';

export interface RecordedCall {
  tool: string;
  arguments: JsonObject;
  structuredContent?: JsonObject;
  isError?: boolean;
  /** The text of a tool error. */
  text?: string;
}

export interface ReplayPayload {
  case?: string;
  calls: RecordedCall[];
}

// The server's defaults: passing one is the same as leaving it out.
const DEFAULTS: Record<string, JsonObject> = {
  catalog_search: { mode: 'fts', max_results: 20, cursor: 0, curated_only: false },
  catalog_where_used: { max_results: 50, cursor: 0 },
  catalog_edges: { direction: 'out', max_results: 50, cursor: 0 },
  catalog_lineage: { max_depth: 5, direction: 'down', cursor: 0 },
  catalog_lineage_diagram: { direction: 'both', max_depth: 3, include_svg: true },
  catalog_field_lineage_diagram: { direction: 'both', max_depth: 10 },
  catalog_sync_status: { max_results: 10 },
  catalog_object_types: { query: '' },
  catalog_object_subtypes: { query: '' },
};

// Stable JSON: object keys sorted.
function canonical(value: unknown): string {
  if (Array.isArray(value)) return `[${value.map(canonical).join(',')}]`;
  if (!isObject(value)) return JSON.stringify(value);
  const entries = Object.keys(value)
    .sort()
    .map((key) => `${JSON.stringify(key)}:${canonical(value[key])}`);
  return `{${entries.join(',')}}`;
}

function callKey(tool: string, args: JsonObject): string {
  const defaults = DEFAULTS[tool] ?? {};
  // Asking for the whole entity is what the recordings, made before catalog_get paged, hold.
  const meant = Object.entries(args).filter(
    ([key, value]) => defaults[key] !== value && !(tool === 'catalog_get' && key === 'sections'),
  );
  return `${tool} ${canonical(Object.fromEntries(meant))}`;
}

export class ReplayTransport extends McpCatalogTransport {
  private readonly answers = new Map<string, RecordedCall>();
  /** The calls made so far, in order. */
  readonly requests: { tool: string; arguments: JsonObject }[] = [];

  constructor(payloads: ReplayPayload | ReplayPayload[]) {
    super();
    for (const payload of [payloads].flat()) {
      for (const call of payload.calls) {
        this.answers.set(callKey(call.tool, call.arguments), call);
      }
    }
  }

  protected async toolsCall(name: string, args: JsonObject): Promise<unknown> {
    this.requests.push({ tool: name, arguments: args });
    const key = callKey(name, args);
    const call = this.answers.get(key);
    if (!call) throw new CatalogError('protocol', `no recorded call: ${key}`);
    return call.isError
      ? { isError: true, content: [{ type: 'text', text: call.text ?? '' }] }
      : { structuredContent: call.structuredContent };
  }
}

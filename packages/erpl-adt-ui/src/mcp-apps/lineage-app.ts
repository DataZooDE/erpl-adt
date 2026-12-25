// The lineage MCP app: the Relationships view of the entity a tool was called for, opened on the
// lens of that tool. The data flow tools open on the graph (the table where there is none).
import { isObject, type JsonObject } from '../models/values';
import type { RelationLens } from '../shell/router';
import { McpAppTransport, type McpAppToolResult } from '../transport/mcp-app';
import { collapseLong } from './collapse';
import { CANCELLED, notice, SILENT } from './notice';
import { relationsView } from './relations';
import { connectView, hostToolName, isFramed, watchToolCall } from './view-frame';

/**
 * The lens of the tool called. Without the tool's name from the host, the result tells: only
 * catalog_where_used and catalog_edges answer alike: the first says so (`relation`), and the
 * edges of the second show which end was asked for.
 */
function lensOf(tool: string, args: JsonObject, data: JsonObject): RelationLens {
  if (tool === 'catalog_lineage_diagram' || 'renderer' in data) return args.direction === 'down' ? 'downstream' : 'lineage';
  if (tool === 'catalog_lineage' || 'chain' in data) return args.direction === 'up' ? 'lineage' : 'downstream';
  if (tool === 'catalog_driver_tree' || 'fields' in data) return 'drivers';
  if (tool === 'catalog_where_used' || data.relation === 'used-by') return 'used-by';
  if (args.direction === 'in') return 'used-by';
  if (args.direction === 'out' || tool === 'catalog_edges') return 'depends-on';
  const edge: unknown = Array.isArray(data.edges) ? data.edges[0] : undefined;
  return isObject(edge) && edge.from_id === args.id ? 'depends-on' : 'used-by';
}

export async function startLineageApp(transport: McpAppTransport, root: HTMLElement): Promise<void> {
  root.style.padding = 'var(--space-md)';
  let args: JsonObject = {};
  /** The id of the entity of the call: given, or found by the name given instead. */
  let id = '';

  // The view asks for the flow itself; it has to ask as far as the tool call did.
  const lineage = transport.lineage.bind(transport);
  transport.lineage = (asked, options = {}) =>
    lineage(asked, typeof args.max_depth === 'number' && asked === id ? { ...options, maxDepth: args.max_depth } : options);

  const say = (message: string, options: Parameters<typeof notice>[1] = {}) =>
    root.replaceChildren(notice(message, options));

  const named = () => typeof args.id === 'string' || typeof args.technical_name === 'string';

  /** The tools also take a technical name; the views go by id. */
  const find = async (): Promise<string> => {
    if (typeof args.id === 'string') return args.id;
    const { technical_name, object_type } = args;
    const found = await transport.callTool('catalog_get', { technical_name, object_type });
    return String(found.id);
  };

  /** The view of the tool call, from its arguments and whatever its result said. */
  const open = async (data: JsonObject): Promise<void> => {
    if (!named()) return say('The host did not say which entity to show.', { error: true });
    try {
      id = await find();
    } catch (error) {
      return say(`Could not load this: ${(error as Error).message}`, { error: true, retry: () => void open(data) });
    }
    const tool = hostToolName(transport.hostContext);
    // As far as the tool call looked; the picture tool stops at 3 hops unless told otherwise.
    const depth = typeof args.max_depth === 'number' ? args.max_depth
      : tool === 'catalog_lineage_diagram' || 'renderer' in data ? 3 : undefined;
    const view = relationsView(transport, {
      id,
      lens: lensOf(tool, { ...args, id }, data),
      direction: args.direction === 'up' ? 'up' : undefined,
      depth,
    });
    root.replaceChildren(view);
  };

  /** Without a result the view can still be had: it asks the tools itself. */
  const anyway = () => (named() ? () => void open({}) : undefined);

  const show = (result: McpAppToolResult) => {
    if (!result.error) return void open(result.data);
    const gone = result.error.message.startsWith('No entity with id');
    say(`Could not load this: ${result.error.message}`, { error: true, retry: gone ? undefined : anyway() });
  };

  const wait = watchToolCall(transport, {
    input: (input) => (args = input),
    result: show,
    cancelled: () => say(CANCELLED, { action: 'Load anyway', retry: anyway() }),
    silent: () => say(SILENT, { error: true, retry: anyway() }),
  });
  collapseLong(root);

  const connect = async (): Promise<void> => {
    try {
      await connectView(transport, 'lineage', root);
      say('Loading…');
      wait();
    } catch (error) {
      say((error as Error).message, { error: true, retry: () => void connect() });
    }
  };
  await connect();
}

if (isFramed()) void startLineageApp(new McpAppTransport(), document.getElementById('app')!);

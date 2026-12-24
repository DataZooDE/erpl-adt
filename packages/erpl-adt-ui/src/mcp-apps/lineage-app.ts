// The lineage MCP app: the Relationships view of the entity a tool was called for, opened on the
// lens of that tool. The data flow tools open on the graph (the table where there is none).
import { ErplRelationships } from '../components/relationships';
import { NAVIGATE_EVENT, type NavigateEvent } from '../components/shared/navigate';
import { isObject, type JsonObject } from '../models/values';
import type { RelationLens } from '../shell/router';
import { McpAppTransport, type McpAppToolResult } from '../transport/mcp-app';
import { connectView, hostToolName, isFramed } from './view-frame';

/**
 * The lens of the tool called. Without the tool's name from the host, the result tells: only
 * catalog_where_used and catalog_edges answer alike, and their edges show which end was asked for.
 */
function lensOf(tool: string, args: JsonObject, data: JsonObject): RelationLens {
  if (tool === 'catalog_lineage_diagram' || 'renderer' in data) return args.direction === 'down' ? 'downstream' : 'lineage';
  if (tool === 'catalog_lineage' || 'chain' in data) return args.direction === 'up' ? 'lineage' : 'downstream';
  if (tool === 'catalog_driver_tree' || 'fields' in data) return 'drivers';
  if (tool === 'catalog_where_used') return 'used-by';
  if (args.direction === 'in') return 'used-by';
  if (args.direction === 'out' || tool === 'catalog_edges') return 'depends-on';
  const edge: unknown = Array.isArray(data.edges) ? data.edges[0] : undefined;
  return isObject(edge) && edge.from_id === args.id ? 'depends-on' : 'used-by';
}

function note(root: HTMLElement, text: string): void {
  const paragraph = document.createElement('p');
  paragraph.setAttribute('role', 'alert');
  paragraph.textContent = text;
  root.replaceChildren(paragraph);
}

export async function startLineageApp(transport: McpAppTransport, root: HTMLElement): Promise<void> {
  root.style.padding = 'var(--space-md)';
  let args: JsonObject = {};
  let tool = '';

  // The view asks for the flow itself; it has to ask as far as the tool call did.
  const lineage = transport.lineage.bind(transport);
  transport.lineage = (id, options = {}) =>
    lineage(id, typeof args.max_depth === 'number' && id === args.id ? { ...options, maxDepth: args.max_depth } : options);

  const show = (result: McpAppToolResult) => {
    if (result.error) return note(root, `Could not load this: ${result.error.message}`);
    if (typeof args.id !== 'string') return note(root, 'The host did not say which entity to show.');

    const view = new ErplRelationships();
    view.transport = transport;
    view.entityId = args.id;
    view.lens = lensOf(tool, args, result.data);
    if (args.direction === 'up') view.direction = 'up';
    // As far as the tool call looked; the picture tool stops at 3 hops unless told otherwise.
    if (typeof args.max_depth === 'number') view.depth = args.max_depth;
    else if (tool === 'catalog_lineage_diagram' || 'renderer' in result.data) view.depth = 3;

    const visited: string[] = [];
    const back = document.createElement('button');
    back.type = 'button';
    back.className = 'back';
    back.textContent = 'Back';
    back.hidden = true;
    back.addEventListener('click', () => {
      view.entityId = visited.pop() ?? view.entityId;
      back.hidden = visited.length === 0;
    });
    // There is no router: another entity opens in place. A lens change the view did itself.
    view.addEventListener(NAVIGATE_EVENT, (event) => {
      const { route } = (event as NavigateEvent).detail;
      if ((route.name !== 'entity' && route.name !== 'relate') || route.id === view.entityId) return;
      visited.push(view.entityId);
      view.entityId = route.id;
      back.hidden = false;
    });
    root.replaceChildren(back, view);
  };

  transport.onToolInput((params) => {
    args = isObject(params.arguments) ? params.arguments : {};
  });
  transport.onToolResult(show);
  tool = hostToolName(await connectView(transport, 'lineage', root));
}

if (isFramed()) void startLineageApp(new McpAppTransport(), document.getElementById('app')!);

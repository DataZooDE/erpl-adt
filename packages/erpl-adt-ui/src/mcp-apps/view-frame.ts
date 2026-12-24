// What the single-view MCP apps (lineage, sync) share: the handshake with the host and telling it
// how tall the view is.
import { isObject } from '../models/values';
import type { McpAppInitResult, McpAppTransport } from '../transport/mcp-app';

/**
 * Shakes hands with the host and keeps it informed about the size of `root`. Register the tool
 * input and result listeners before calling it.
 */
export async function connectView(
  transport: McpAppTransport,
  name: string,
  root: HTMLElement,
): Promise<McpAppInitResult> {
  const init = await transport.initialize({ name: `erpl-adt-${name}`, version: '1' });
  if (typeof ResizeObserver === 'function') {
    // The root, not the body: the body is as tall as the frame the host gave us.
    new ResizeObserver(() => transport.notifySizeChange(root.scrollWidth, root.scrollHeight)).observe(root);
  }
  return init;
}

/** The name of the tool this app was opened for, if the host says it. */
export function hostToolName(init: McpAppInitResult): string {
  const info = init.hostContext?.toolInfo;
  const tool = isObject(info) ? info.tool : undefined;
  return isObject(tool) && typeof tool.name === 'string' ? tool.name : '';
}

/** Inside a host's frame there is a parent to talk to; a test imports the module without one. */
export const isFramed = () => window.parent !== window;

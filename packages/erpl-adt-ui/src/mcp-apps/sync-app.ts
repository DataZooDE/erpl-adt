// The sync MCP app: the Sync status view. It takes no arguments, so it loads at once, whichever of
// catalog_sync_status and catalog_stats opened it.
import { ErplSyncStatus } from '../components/sync';
import { McpAppTransport } from '../transport/mcp-app';
import { connectView, isFramed } from './view-frame';

export async function startSyncApp(transport: McpAppTransport, root: HTMLElement): Promise<void> {
  await connectView(transport, 'sync', root);
  const view = new ErplSyncStatus();
  view.transport = transport;
  // The narrow frame of a chat: less room around the page than in the web UI.
  view.style.padding = 'var(--space-md)';
  root.replaceChildren(view);
}

if (isFramed()) void startSyncApp(new McpAppTransport(), document.getElementById('app')!);

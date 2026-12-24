// The sync MCP app: the Sync status view. It takes no arguments, so it loads at once, whichever of
// catalog_sync_status and catalog_stats opened it.
import { ErplSyncStatus } from '../components/sync';
import { McpAppTransport } from '../transport/mcp-app';
import { collapseLong } from './collapse';
import { CANCELLED, notice } from './notice';
import { connectView, isFramed, watchToolCall } from './view-frame';

export async function startSyncApp(transport: McpAppTransport, root: HTMLElement): Promise<void> {
  let cancelled = false;
  const show = () => {
    const view = new ErplSyncStatus();
    view.transport = transport;
    // The narrow frame of a chat: less room around the page than in the web UI.
    view.style.padding = 'var(--space-md)';
    root.replaceChildren(view);
  };
  const say = (message: string, options: Parameters<typeof notice>[1]) =>
    root.replaceChildren(notice(message, options));

  // Stats and runs fail for the same reason: one message for the app, not one per part.
  transport.onCallFailure(({ message }) => say(`Could not load this: ${message}`, { error: true, retry: show }));
  watchToolCall(transport, {
    result: () => {},
    cancelled: () => {
      cancelled = true;
      say(CANCELLED, { action: 'Load anyway', retry: show });
    },
  });
  collapseLong(root);

  const connect = async (): Promise<void> => {
    try {
      await connectView(transport, 'sync', root);
      if (!cancelled) show();
    } catch (error) {
      say((error as Error).message, { error: true, retry: () => void connect() });
    }
  };
  await connect();
}

if (isFramed()) void startSyncApp(new McpAppTransport(), document.getElementById('app')!);

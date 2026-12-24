// An MCP Apps host for component tests of the lineage and sync apps: it answers the handshake and
// the app's tools/call requests from a replay transport, and pushes a tool call as a host does.
import { McpAppTransport, type McpAppWindowLike } from '../../src/transport/mcp-app';
import type { ReplayTransport } from '../../src/transport/replay';
import { settle } from '../support/mount';

type Message = { id?: number; method?: string; params?: Record<string, any> };

export function viewHost(replay: ReplayTransport, hostContext: Record<string, unknown> = {}) {
  const listeners = new Set<(event: MessageEvent) => void>();
  const sent: Message[] = [];
  const say = (data: unknown) => {
    for (const listener of listeners) listener({ data, source: parent } as unknown as MessageEvent);
  };
  const answer = async (name: string, args: Record<string, unknown>) => {
    try {
      const { sections: _, ...recorded } = args;
      return { structuredContent: await replay.callTool(name, recorded) };
    } catch (error) {
      return { isError: true, content: [{ type: 'text', text: (error as Error).message }] };
    }
  };
  const parent = {
    postMessage(message: unknown) {
      const { id, method, params } = message as Message;
      sent.push({ id, method, params });
      if (id === undefined) return;
      if (method === 'ui/initialize') say({ jsonrpc: '2.0', id, result: { hostContext } });
      if (method === 'tools/call') {
        void answer(params!.name, params!.arguments).then((result) => say({ jsonrpc: '2.0', id, result }));
      }
    },
  };
  const win: McpAppWindowLike = {
    parent,
    addEventListener: (_type, listener) => void listeners.add(listener),
    removeEventListener: (_type, listener) => void listeners.delete(listener),
  };
  document.body.replaceChildren(document.createElement('div'));
  const root = document.body.firstElementChild as HTMLElement;

  return {
    transport: new McpAppTransport({ targetWindow: win }),
    root,
    sent,
    /** The host's tool call: its input, then its result. */
    async call(tool: string, args: Record<string, unknown>, result?: unknown) {
      say({ jsonrpc: '2.0', method: 'ui/notifications/tool-input', params: { arguments: args } });
      say({
        jsonrpc: '2.0',
        method: 'ui/notifications/tool-result',
        params: result ?? (await answer(tool, args)),
      });
      await settle(root);
    },
  };
}

// A SEP-1865 host in memory: it answers the handshake, pushes the tool input and result it was
// given and answers the app's tools/call requests from recorded payloads.
import type { McpAppWindowLike } from '../../src/transport/mcp-app';
import type { ReplayTransport } from '../../src/transport/replay';

interface Options {
  /** The arguments of the tool call the app shows; absent: no tool-input. */
  input?: Record<string, unknown>;
  /** params of ui/notifications/tool-result. */
  result?: Record<string, unknown>;
  theme?: string;
  /** More of the host context, e.g. toolInfo or containerDimensions. */
  context?: Record<string, unknown>;
  /** The tool the host calls with `input` and whose result it pushes, when no `result` is given. */
  tool?: string;
  /** Methods of the app the host never answers. */
  hang?: string[];
}

type Message = { id?: number; method?: string; params?: Record<string, any> };

export function fakeHost(replay: ReplayTransport, options: Options = {}) {
  let listener: ((event: MessageEvent) => void) | undefined;
  const calls: { name: string; arguments: Record<string, unknown> }[] = [];
  const emit = (message: Record<string, unknown>) =>
    setTimeout(() => listener?.({ source: parent, data: { jsonrpc: '2.0', ...message } } as unknown as MessageEvent), 0);

  /** Everything the app posted. */
  const sent: Message[] = [];
  const answer = async (name: string, args: Record<string, unknown>) => {
    try {
      // Recorded before the app asked for every section.
      const { sections: _, ...recorded } = args;
      return { structuredContent: await replay.callTool(name, recorded) };
    } catch (error) {
      return { isError: true, content: [{ type: 'text', text: (error as Error).message }] };
    }
  };
  const parent = {
    postMessage(message: unknown) {
      const { id, method, params } = message as Message;
      sent.push(message as Message);
      if (method && options.hang?.includes(method)) return;
      if (method === 'ui/initialize') {
        const hostContext = { theme: options.theme ?? 'light', ...options.context };
        emit({ id, result: { protocolVersion: params?.protocolVersion, hostContext } });
      } else if (method === 'ui/notifications/initialized') {
        if (options.input) emit({ method: 'ui/notifications/tool-input', params: { arguments: options.input } });
        if (options.result) emit({ method: 'ui/notifications/tool-result', params: options.result });
        else if (options.tool) {
          void answer(options.tool, options.input ?? {}).then((result) =>
            emit({ method: 'ui/notifications/tool-result', params: result }));
        }
      } else if (method === 'tools/call') {
        const { name, arguments: args } = params as { name: string; arguments: Record<string, unknown> };
        calls.push({ name, arguments: args });
        void answer(name, args).then((result) => emit({ id, result }));
      } else if (method === 'ui/update-model-context') {
        emit({ id, result: {} });
      }
    },
  };
  const window: McpAppWindowLike = {
    parent,
    addEventListener: (_type, added) => (listener = added),
    removeEventListener: () => (listener = undefined),
  };
  return { window, calls, sent, send: emit };
}

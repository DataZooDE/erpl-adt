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
}

type Message = { id?: number; method?: string; params?: Record<string, any> };

export function fakeHost(replay: ReplayTransport, options: Options = {}) {
  let listener: ((event: MessageEvent) => void) | undefined;
  const calls: { name: string; arguments: Record<string, unknown> }[] = [];
  const emit = (message: Record<string, unknown>) =>
    setTimeout(() => listener?.({ source: parent, data: { jsonrpc: '2.0', ...message } } as unknown as MessageEvent), 0);

  const parent = {
    postMessage(message: unknown) {
      const { id, method, params } = message as Message;
      if (method === 'ui/initialize') {
        emit({ id, result: { protocolVersion: params?.protocolVersion, hostContext: { theme: options.theme ?? 'light' } } });
      } else if (method === 'ui/notifications/initialized') {
        if (options.input) emit({ method: 'ui/notifications/tool-input', params: { arguments: options.input } });
        if (options.result) emit({ method: 'ui/notifications/tool-result', params: options.result });
      } else if (method === 'tools/call') {
        const { name, arguments: args } = params as { name: string; arguments: Record<string, unknown> };
        calls.push({ name, arguments: args });
        replay.callTool(name, args).then(
          (data) => emit({ id, result: { structuredContent: data } }),
          (error: Error) => emit({ id, result: { isError: true, content: [{ type: 'text', text: error.message }] } }),
        );
      }
    },
  };
  const window: McpAppWindowLike = {
    parent,
    addEventListener: (_type, added) => (listener = added),
    removeEventListener: () => (listener = undefined),
  };
  return { window, calls };
}

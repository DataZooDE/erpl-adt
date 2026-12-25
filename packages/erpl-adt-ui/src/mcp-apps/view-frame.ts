// What the four MCP apps share: the handshake with the host, its theme and height limit, the fate
// of the tool call the app was opened for, and telling the chat what the user looks at.
import { isObject, type JsonObject } from '../models/values';
import type { McpAppInitResult, McpAppToolResult, McpAppTransport } from '../transport/mcp-app';
import type { CatalogTransport } from '../transport/types';
import './notice';

/** Elements of this tag anywhere below `root`, shadow roots included. */
function deep(root: ParentNode, tag: string, found: Element[] = []): Element[] {
  for (const element of root.querySelectorAll('*')) {
    if (element.localName === tag) found.push(element);
    if (element.shadowRoot) deep(element.shadowRoot, tag, found);
  }
  return found;
}

/** The colour scheme of the host; pictures drawn for the other one are asked for again. */
function applyTheme(theme: unknown): void {
  if (theme !== 'light' && theme !== 'dark') return;
  const page = document.documentElement;
  if (page.dataset.theme === theme) return;
  page.dataset.theme = theme;
  page.style.colorScheme = theme;
  for (const graph of deep(document.body, 'erpl-lineage-graph')) {
    (graph as Element & { requestUpdate(name: string, old: unknown): void }).requestUpdate('transport', undefined);
  }
}

/** The most the host lets the app be tall; undefined: no limit given. */
function maxHeight(context: JsonObject): number | undefined {
  const size = context.containerDimensions;
  if (!isObject(size)) return undefined;
  const limit = size.height ?? size.maxHeight;
  return typeof limit === 'number' && limit > 0 ? limit : undefined;
}

const sized = new WeakSet<Element>();

/**
 * Shakes hands with the host, follows its theme and height limit and keeps it informed about the
 * size of `root`. Register the tool call listeners before calling it.
 */
export async function connectView(
  transport: McpAppTransport,
  name: string,
  root: HTMLElement,
): Promise<McpAppInitResult> {
  // The frame is as tall as its content, so a graph capped by the frame's height (vh) would
  // chase its own size.
  root.style.setProperty('--erpl-graph-max-height', '640px');
  const stop = transport.onHostContext((context) => {
    applyTheme(context.theme);
    const limit = maxHeight(context);
    root.style.maxHeight = limit ? `${limit}px` : '';
    root.style.overflowY = limit ? 'auto' : '';
    root.style.setProperty('--erpl-frame-height', limit ? `${limit}px` : '');
  });
  let init: McpAppInitResult;
  try {
    init = await transport.initialize({ name: `erpl-adt-${name}`, version: '1' });
  } catch (error) {
    stop();
    throw error;
  }
  if (typeof ResizeObserver === 'function' && !sized.has(root)) {
    sized.add(root);
    // The root, not the body: the body is as tall as the frame the host gave us.
    new ResizeObserver(() => {
      const height = Math.min(root.scrollHeight, maxHeight(transport.hostContext) ?? Infinity);
      transport.notifySizeChange(root.scrollWidth, height);
    }).observe(root);
  }
  return init;
}

/** The name of the tool this app was opened for, if the host says it. */
export function hostToolName(context: JsonObject): string {
  const info = context.toolInfo;
  const tool = isObject(info) ? info.tool : undefined;
  return isObject(tool) && typeof tool.name === 'string' ? tool.name : '';
}

interface ToolCallHandlers {
  input?(args: JsonObject): void;
  result(result: McpAppToolResult): void;
  /** The host cancelled the call: there will be no result. */
  cancelled(): void;
  /** Nothing came within the timeout. A result that still comes is delivered all the same. */
  silent?(): void;
}

/** Follows the tool call of the host. Returns how to start waiting, once the handshake is done. */
export function watchToolCall(transport: McpAppTransport, handlers: ToolCallHandlers): () => void {
  let settled = false;
  let timer: ReturnType<typeof setTimeout> | undefined;
  const settle = () => {
    settled = true;
    clearTimeout(timer);
  };
  transport.onToolInput((params) => handlers.input?.(isObject(params.arguments) ? params.arguments : {}));
  transport.onToolResult((result) => {
    settle();
    handlers.result(result);
  });
  transport.onToolCancelled(() => {
    settle();
    handlers.cancelled();
  });
  return () => {
    clearTimeout(timer);
    if (!settled) timer = setTimeout(() => handlers.silent?.(), transport.timeoutMs);
  };
}

let told = 0;

/** Tells the chat which entity the user looks at, and how. */
export async function tellModel(
  transport: CatalogTransport & Pick<McpAppTransport, 'updateModelContext'>,
  id: string,
  view: string,
): Promise<void> {
  const turn = ++told;
  try {
    const entity = await transport.getEntity(id);
    // A later click may have overtaken this one.
    if (!entity || turn !== told) return;
    const { technicalName, objectType } = entity;
    await transport.updateModelContext(
      `The user is looking at ${objectType} ${technicalName} (view: ${view}) in the erpl-adt catalog app.`,
      { technical_name: technicalName, object_type: objectType, id, view },
    );
  } catch {
    // A host that takes no context, or an entity that cannot be read: the user loses nothing.
  }
}

/** Inside a host's frame there is a parent to talk to; a test imports the module without one. */
export const isFramed = () => window.parent !== window;

// Mounts an element for a component test and reads what a user would see of it.
import type { CatalogTransport } from '../../src/transport/types';

/**
 * Creates `tag` with the given properties (and `transport`, as an MCP app would set it), attaches it
 * to the document and waits until it and its children have rendered. Import the element's module first.
 */
export async function mount<T extends HTMLElement = HTMLElement>(
  tag: string,
  props: Record<string, unknown> = {},
  transport?: CatalogTransport,
): Promise<T> {
  const element = document.createElement(tag) as T;
  Object.assign(element, props, transport ? { transport } : {});
  document.body.replaceChildren(element);
  await settle(element);
  return element;
}

type Updating = Element & { updateComplete?: Promise<boolean> };

/** Waits for pending answers of a replay transport and the renders that follow. */
export async function settle(root: Element): Promise<void> {
  for (let round = 0; round < 3; round++) {
    await new Promise((resolve) => setTimeout(resolve, 0));
    for (const element of [root, ...deepQueryAll(root, '*')]) await (element as Updating).updateComplete;
  }
}

/** querySelectorAll that also looks into shadow roots. */
export function deepQueryAll<T extends Element = Element>(root: Element | ShadowRoot, selector: string): T[] {
  const found: T[] = [];
  const visit = (node: Element | ShadowRoot) => {
    if (node instanceof Element && node.shadowRoot) visit(node.shadowRoot);
    for (const child of node.children) {
      if (child.matches(selector)) found.push(child as T);
      visit(child);
    }
  };
  visit(root);
  return found;
}

/** The text of the flat tree (shadow roots and slots), with whitespace collapsed. */
export function visibleText(node: Node): string {
  const parts: string[] = [];
  const visit = (current: Node) => {
    if (current.nodeType === Node.TEXT_NODE) {
      parts.push(current.textContent ?? '');
      return;
    }
    if (current instanceof Element) {
      if (current.matches('style, script, [hidden]')) return;
      parts.push(' ');
      if (current instanceof HTMLSlotElement) {
        const assigned = current.assignedNodes({ flatten: true });
        (assigned.length ? assigned : [...current.childNodes]).forEach(visit);
      } else {
        (current.shadowRoot ?? current).childNodes.forEach(visit);
      }
      parts.push(' ');
      return;
    }
    current.childNodes.forEach(visit);
  };
  visit(node);
  return parts.join('').replace(/\s+/g, ' ').trim();
}

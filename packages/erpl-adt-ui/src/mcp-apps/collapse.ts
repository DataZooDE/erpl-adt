// Keeps the first view of an app compact: long tables and lists of the kit's components show their
// first rows and "Show N more". Done from outside, because the components are shared with the web
// UI, where there is room.
import { BUTTON_STYLE } from './notice';

/** Rows shown before "Show N more". */
export const ROWS = 10;

const open = new WeakSet<Element>();

function setHidden(element: HTMLElement, hidden: boolean): void {
  if (element.hidden !== hidden) element.hidden = hidden;
}

// Not `:scope >`: on a shadow root Chromium matches nothing with it.
const children = (of: Element | ShadowRoot, matching: string) =>
  [...of.children].filter((child): child is HTMLElement => child.matches(matching));

function collapse(list: Element | ShadowRoot, key: Element, rows: HTMLElement[]): void {
  let button = children(list, 'button[data-more]')[0] as HTMLButtonElement | undefined;
  // The list's own "Show all <total>", when it has one; one button is enough.
  const own = list instanceof Element
    ? (list.nextElementSibling as HTMLButtonElement | null)
    : null;
  const all = own?.localName === 'button' ? own : null;
  const total = Number(/\d+/.exec(all?.textContent ?? '')?.[0] ?? rows.length);
  // Not worth a button for one or two rows.
  const long = !open.has(key) && total > ROWS + 2;
  rows.forEach((row, i) => setHidden(row, long && i >= ROWS));
  if (all) setHidden(all, long);
  if (!long) return button?.remove();
  const label = `Show ${total - ROWS} more`;
  if (!button) {
    button = document.createElement('button');
    button.type = 'button';
    button.dataset.more = '';
    button.style.cssText = `${BUTTON_STYLE};margin-top:var(--space-xs)`;
    button.addEventListener('click', () => {
      open.add(key);
      rows.forEach((row) => setHidden(row, false));
      children(list, 'button[data-more]')[0]?.remove();
      if (all) {
        setHidden(all, false);
        all.click();
      }
    });
    list.append(button);
  }
  if (button.textContent !== label) button.textContent = label;
}

/** Applies the limit below `root`, now and whenever something there renders. */
export function collapseLong(root: ShadowRoot | HTMLElement): void {
  if (typeof MutationObserver === 'undefined') return;
  const watched = new WeakSet<Node>();
  let scheduled = false;
  const observer = new MutationObserver(() => schedule());
  const visit = (node: ShadowRoot | Element) => {
    if (node instanceof ShadowRoot && !watched.has(node)) {
      watched.add(node);
      observer.observe(node, { childList: true, subtree: true });
    }
    if (node instanceof ShadowRoot && node.host.localName === 'erpl-divided-table') {
      collapse(node, node.host, children(node, '.item'));
    }
    for (const element of node.querySelectorAll('*')) {
      if (element.localName === 'ul' && !element.hasAttribute('data-own-paging')) {
        collapse(element, element, children(element, 'li'));
      }
      if (element.shadowRoot) visit(element.shadowRoot);
    }
  };
  const schedule = () => {
    if (scheduled) return;
    scheduled = true;
    setTimeout(() => {
      scheduled = false;
      visit(root);
    }, 0);
  };
  observer.observe(root, { childList: true, subtree: true });
  schedule();
}

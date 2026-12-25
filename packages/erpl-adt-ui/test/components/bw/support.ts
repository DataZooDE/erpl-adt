// Reads what the BW section shows, block by block.
import { deepQueryAll, visibleText } from '../../support/mount';

/** The block of the section, e.g. "iobj" or "mappings". */
export function block(el: Element, name: string): Element | undefined {
  return deepQueryAll(el, `[data-block="${name}"]`)[0];
}

/** The label/value lines of a block's key/value table. */
export function facts(el: Element, name: string): Record<string, string> {
  const found: Record<string, string> = {};
  const root = block(el, name);
  if (!root) return found;
  for (const dt of deepQueryAll(root, 'dt')) found[visibleText(dt)] = visibleText(dt.nextElementSibling!);
  return found;
}

/** The cells of each row of a block's table. */
export function tableRows(el: Element, name: string): string[][] {
  const root = block(el, name);
  if (!root) return [];
  return deepQueryAll(root, '.row').map((row) => [...row.querySelectorAll('.cell')].map(visibleText));
}

/** The caps headings of the section, in order. */
export function labels(el: Element): string[] {
  return deepQueryAll(el, 'erpl-section-label').map(visibleText);
}

export const links = (el: Element): [string, string][] =>
  deepQueryAll<HTMLAnchorElement>(el, 'a').map((a) => [visibleText(a), a.getAttribute('href') ?? '']);

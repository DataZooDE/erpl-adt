// Reads what the entity rail shows, section by section.
import { deepQueryAll, visibleText } from '../../support/mount';

export function section(el: Element, name: string): Element | undefined {
  return deepQueryAll(el, `[data-section="${name}"]`)[0];
}

export const headings = (el: Element) => deepQueryAll(el, 'erpl-section-label').map(visibleText);

/** The label/value lines of the provenance section. */
export function facts(el: Element): Record<string, string> {
  const found: Record<string, string> = {};
  const root = section(el, 'provenance');
  if (!root) return found;
  for (const dt of deepQueryAll(root, 'dt')) found[visibleText(dt)] = visibleText(dt.nextElementSibling!);
  return found;
}

/** `NAME what` of each row of a section, what being the edge kind, the hops or the formula. */
export function rows(el: Element, name: string): string[] {
  const root = section(el, name);
  if (!root) return [];
  return deepQueryAll(root, 'li').map((row) =>
    [...row.querySelectorAll('.name, .what')].map(visibleText).join(' '),
  );
}

export function links(el: Element, name: string): [string, string][] {
  const root = section(el, name);
  if (!root) return [];
  return deepQueryAll<HTMLAnchorElement>(root, 'a').map((a) => [visibleText(a), a.getAttribute('href') ?? '']);
}

export const button = (el: Element, name: string) => deepQueryAll<HTMLButtonElement>(section(el, name)!, 'button')[0];

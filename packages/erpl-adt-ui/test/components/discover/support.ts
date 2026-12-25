// Helpers over the explorer column.
import { deepQueryAll, settle, visibleText } from '../../support/mount';

export function explorer(view: Element): HTMLElement {
  return deepQueryAll<HTMLElement>(view, 'erpl-catalog-explorer')[0]!;
}

/** The tree nodes and rows of the explorer, in the order shown. */
export function items(view: Element): HTMLElement[] {
  return deepQueryAll<HTMLElement>(explorer(view), '[data-item]');
}

/** What an item names, without the type badge and curated marker of a search hit. */
export function label(item: HTMLElement): string {
  let text = visibleText(item);
  for (const mark of item.querySelectorAll('erpl-type-badge, .curated')) text = text.replace(` ${visibleText(mark)}`, '');
  return text;
}

export const labels = (view: Element) => items(view).map(label);

export async function click(view: Element, wanted: string): Promise<void> {
  const found = items(view).find((item) => label(item) === wanted);
  if (!found) throw new Error(`no item "${wanted}" in ${JSON.stringify(labels(view))}`);
  found.click();
  await settle(view);
}

export const searchInput = (view: Element) => deepQueryAll<HTMLInputElement>(explorer(view), 'input')[0]!;

/** Types into the search box and waits past the debounce. */
export async function search(view: Element, text: string): Promise<void> {
  const input = searchInput(view);
  input.value = text;
  input.dispatchEvent(new Event('input'));
  await new Promise((resolve) => setTimeout(resolve, 200));
  await settle(view);
}

export const rowLabel = (r: { technical_name: string; display_name: string }) =>
  r.display_name && r.display_name !== r.technical_name
    ? `${r.technical_name} ${r.display_name}`
    : r.technical_name;

// Helpers over the explorer column.
import { deepQueryAll, settle, visibleText } from '../../support/mount';

export function explorer(view: Element): HTMLElement {
  return deepQueryAll<HTMLElement>(view, 'erpl-catalog-explorer')[0]!;
}

/** The tree nodes and rows of the explorer, in the order shown. */
export function items(view: Element): HTMLElement[] {
  return deepQueryAll<HTMLElement>(explorer(view), '[data-item]');
}

export const labels = (view: Element) => items(view).map(visibleText);

export async function click(view: Element, label: string): Promise<void> {
  const found = items(view).find((item) => visibleText(item) === label);
  if (!found) throw new Error(`no item "${label}" in ${JSON.stringify(labels(view))}`);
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

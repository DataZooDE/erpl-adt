import { deepQueryAll, settle, visibleText } from '../support/mount';

/** Lets the host's answers, the debounce-free loads and the renders finish. */
export async function idle(view: Element): Promise<void> {
  for (let round = 0; round < 6; round++) await settle(view);
}

export const one = <T extends Element = HTMLElement>(view: Element, selector: string) =>
  deepQueryAll<T>(view, selector)[0];

export const title = (view: Element) => deepQueryAll(view, 'h1').map(visibleText);

/** The link names of a rail section. */
export function railNames(view: Element, section: string): string[] {
  const found = one(view, `[data-section="${section}"]`);
  return found ? [...found.querySelectorAll('li .name')].map(visibleText) : [];
}

export async function follow(view: Element, section: string, name: string): Promise<void> {
  const link = [...one(view, `[data-section="${section}"]`)!.querySelectorAll<HTMLElement>('a.name')]
    .find((a) => visibleText(a) === name);
  if (!link) throw new Error(`no ${name} in ${section}`);
  link.click();
  await idle(view);
}

export const names = (rows: Record<string, string>[], key: string) => [...new Set(rows.map((r) => r[key]!))].sort();

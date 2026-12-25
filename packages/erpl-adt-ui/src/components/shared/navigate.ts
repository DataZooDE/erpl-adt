// How a component asks to go somewhere. It does not touch the address bar: the web and desktop
// shell hand the event to the router, an MCP app loads the entity in place.
import type { Route } from '../../shell/router';

export const NAVIGATE_EVENT = 'erpl-navigate';

export type NavigateEvent = CustomEvent<{ route: Route }>;

export function emitNavigate(from: EventTarget, route: Route): void {
  from.dispatchEvent(new CustomEvent(NAVIGATE_EVENT, { detail: { route }, bubbles: true, composed: true }));
}

/** `@click` handler of `<a href=${routePath(route)}>`: plain clicks navigate inside the app. */
export function followLink(from: EventTarget, event: MouseEvent, route: Route): void {
  if (event.button !== 0 || event.metaKey || event.ctrlKey || event.shiftKey || event.altKey) return;
  event.preventDefault();
  emitNavigate(from, route);
}

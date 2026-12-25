// The Relationships view inside an app: there is no router, so another entity opens in place, with
// Back to the one before. The lineage app is this; the entity app switches to it.
import { ErplRelationships } from '../components/relationships';
import { NAVIGATE_EVENT, type NavigateEvent } from '../components/shared/navigate';
import type { LineageDirection } from '../models';
import type { RelationLens } from '../shell/router';
import type { McpAppTransport } from '../transport/mcp-app';
import { BUTTON_STYLE } from './notice';
import { tellModel } from './view-frame';

export interface RelationsOptions {
  id: string;
  lens: RelationLens;
  direction?: LineageDirection;
  depth?: number;
}

export function relationsView(transport: McpAppTransport, options: RelationsOptions): HTMLElement {
  const view = new ErplRelationships();
  view.transport = transport;
  view.entityId = options.id;
  view.lens = options.lens;
  if (options.direction) view.direction = options.direction;
  if (options.depth) view.depth = options.depth;

  const visited: string[] = [];
  const back = document.createElement('button');
  back.type = 'button';
  back.className = 'back';
  back.textContent = '← Back';
  back.style.cssText = `${BUTTON_STYLE};margin-bottom:var(--space-sm)`;
  back.hidden = true;

  /** The lens and, for a data flow, how it is shown. */
  const seen = () => (view.view ? `${view.lens} ${view.view}` : view.lens);
  const show = (id: string) => {
    view.entityId = id;
    back.hidden = visited.length === 0;
    void tellModel(transport, id, seen());
  };
  back.addEventListener('click', () => show(visited.pop() ?? view.entityId));
  view.addEventListener(NAVIGATE_EVENT, (event) => {
    event.stopPropagation();
    const { route } = (event as NavigateEvent).detail;
    if (route.name !== 'entity' && route.name !== 'relate') return;
    // A change of lens: the view did it itself.
    if (route.id === view.entityId) {
      if (route.name === 'relate') void tellModel(transport, route.id, seen());
      return;
    }
    visited.push(view.entityId);
    show(route.id);
  });

  const root = document.createElement('div');
  root.append(back, view);
  return root;
}

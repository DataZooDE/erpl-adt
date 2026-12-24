// The frame of the web and desktop UI: the sidebar, and next to it the view of the current route.
import './sidebar';
import '../curate';
import '../discover';
import '../export';
import '../relationships';
import '../sync';

import { provide } from '@lit/context';
import { css, html, LitElement, nothing } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import { Router, type Route } from '../../shell/router';
import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import { NAVIGATE_EVENT, type NavigateEvent } from '../shared/navigate';
import { transportContext } from '../shared/transport-context';

@customElement('erpl-app-shell')
export class ErplAppShell extends LitElement {
  /** Provided to the sidebar and to every view. */
  @provide({ context: transportContext })
  @property({ attribute: false }) transport?: CatalogTransport;

  @state() private route: Route = { name: 'discover' };
  private router?: Router;

  static override styles = [
    base,
    css`
      :host {
        display: grid;
        grid-template-columns: 220px minmax(0, 1fr);
        grid-template-rows: minmax(0, 1fr);
        height: 100vh;
        overflow: hidden;
        background: var(--canvas-bg);
      }
      main { min-width: 0; overflow: auto; padding: var(--space-page-padding); }
      /* Discover draws its columns edge to edge and pads them itself. */
      main.flush { padding: 0; }
    `,
  ];

  constructor() {
    super();
    this.addEventListener(NAVIGATE_EVENT, (event) => {
      event.stopPropagation();
      this.router?.navigate((event as NavigateEvent).detail.route);
    });
  }

  override connectedCallback() {
    super.connectedCallback();
    this.router = new Router();
    this.route = this.router.route;
    this.router.subscribe((route) => (this.route = route));
  }

  override disconnectedCallback() {
    this.router?.dispose();
    super.disconnectedCallback();
  }

  override render() {
    const flush = this.route.name === 'discover' || this.route.name === 'entity';
    return html`<erpl-sidebar .route=${this.route}></erpl-sidebar>
      <main class=${flush ? 'flush' : ''}>${this.view(this.route)}</main>`;
  }

  private view(route: Route) {
    switch (route.name) {
      // One element for both, so that opening an entity keeps the tree and its state.
      case 'discover':
      case 'entity':
        return html`<erpl-discover
          selected-id=${route.name === 'entity' ? route.id : ''}
          domain=${(route.name === 'discover' && route.domain) || nothing}
        ></erpl-discover>`;
      case 'relate':
        return html`<erpl-relationships entity-id=${route.id} lens=${route.lens ?? 'used-by'}
          view=${route.view ?? ''}></erpl-relationships>`;
      case 'curate':
        return html`<erpl-curate entity-id=${route.id}></erpl-curate>`;
      case 'sync':
        return html`<erpl-sync-status></erpl-sync-status>`;
      case 'feed':
        return html`<erpl-feed-export></erpl-feed-export>`;
    }
  }
}

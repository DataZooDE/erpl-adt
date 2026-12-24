// The frame of the web and desktop UI: the sidebar, and next to it the view of the current route.
import './sidebar';
import '../shared/splitter';
import '../curate';
import '../discover';
import '../export';
import '../relationships';
import '../sync';

import { provide } from '@lit/context';
import { css, html, LitElement, nothing } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import type { ErplCurate } from '../curate';
import { PanelSize } from '../../shell/panel-size';
import { Router, type Route } from '../../shell/router';
import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import { TITLE_EVENT, type TitleEvent } from '../shared/events';
import { NAVIGATE_EVENT, type NavigateEvent } from '../shared/navigate';
import { PanelsController } from '../shared/panels';
import { transportContext } from '../shared/transport-context';

@customElement('erpl-app-shell')
export class ErplAppShell extends LitElement {
  /** Provided to the sidebar and to every view. */
  @provide({ context: transportContext })
  @property({ attribute: false }) transport?: CatalogTransport;

  @state() private route: Route = { name: 'discover' };
  private router?: Router;
  /** Where the reader wants to go while an edit is unsaved; undefined: no question open. */
  @state() private leaving?: Route;

  /** The room the view keeps beside the sidebar. */
  private readonly sidebar = new PanelSize({ name: 'width.sidebar', initial: 220, min: 160,
    max: () => Math.min(400, (this.clientWidth || window.innerWidth) - 600) });

  static override styles = [
    base,
    css`
      :host {
        display: grid;
        grid-template-columns: var(--sidebar-width, 220px) 1px minmax(0, 1fr);
        grid-template-rows: minmax(0, 1fr);
        height: 100vh;
        overflow: hidden;
        background: var(--canvas-bg);
      }
      main { min-width: 0; overflow: auto; padding: var(--space-page-padding); }
      /* Discover draws its columns edge to edge and pads them itself. */
      main.flush { padding: 0; }
      .ask { position: fixed; inset: 0; z-index: 10; display: grid; place-items: center;
        background: rgb(0 0 0 / 0.4); }
      .ask > div { max-width: 360px; padding: var(--space-lg); border: 1px solid var(--line-strong);
        border-radius: var(--radius-lg); background: var(--canvas-bg); }
      .ask p { margin: var(--space-xs) 0 var(--space-md); }
      .ask footer { display: flex; justify-content: flex-end; gap: var(--space-xs); }
      .ask button { padding: 6px 12px; border: 1px solid var(--line-strong); border-radius: var(--radius-sm);
        background: var(--canvas-bg); color: var(--ink); font: inherit; cursor: pointer; }
      /* A narrow window puts the sidebar above the view. */
      @media (max-width: 899px) {
        :host { grid-template-columns: minmax(0, 1fr); grid-template-rows: auto minmax(0, 1fr); }
        :host > erpl-splitter { display: none; }
      }
    `,
  ];

  constructor() {
    super();
    new PanelsController(this, [this.sidebar]);
    this.addEventListener(NAVIGATE_EVENT, (event) => {
      event.stopPropagation();
      const { route } = (event as NavigateEvent).detail;
      if (this.unsaved() && !(route.name === 'curate' && this.route.name === 'curate' && route.id === this.route.id)) {
        this.leaving = route;
      } else {
        this.router?.navigate(route);
      }
    });
    this.addEventListener(TITLE_EVENT, (event) => this.name((event as TitleEvent).detail.title));
  }

  private unsaved(): boolean {
    return !!this.renderRoot?.querySelector<ErplCurate>('erpl-curate')?.dirty;
  }

  private name(title: string): void {
    document.title = title ? `${title} · erpl-adt catalog` : 'erpl-adt catalog';
  }

  private show(route: Route): void {
    // Back and Forward have moved the address already: put it back and ask.
    const from = this.route;
    if (from.name === 'curate' && !(route.name === 'curate' && route.id === from.id) && this.unsaved()) {
      this.leaving = route;
      this.router?.navigate(from);
      return;
    }
    this.route = route;
    // Entity views name themselves once they know the object.
    if (route.name === 'sync') this.name('Sync status');
    else if (route.name === 'feed') this.name('Export');
    else if (route.name === 'discover') this.name(route.domain ?? '');
  }

  private discard(): void {
    const route = this.leaving!;
    this.leaving = undefined;
    this.route = route;
    this.router?.navigate(route);
  }

  override connectedCallback() {
    super.connectedCallback();
    this.router = new Router();
    this.route = this.router.route;
    this.router.subscribe((route) => this.show(route));
    this.show(this.route);
  }

  override disconnectedCallback() {
    this.router?.dispose();
    super.disconnectedCallback();
  }

  protected override updated() {
    // Through the CSSOM: a style attribute would fall foul of the desktop app's CSP.
    this.style.setProperty('--sidebar-width', `${this.sidebar.size}px`);
  }

  override render() {
    const flush = this.route.name === 'discover' || this.route.name === 'entity';
    return html`<erpl-sidebar .route=${this.route}></erpl-sidebar>
      <erpl-splitter label="Resize navigation sidebar" .panel=${this.sidebar} .now=${this.sidebar.size}
        .limit=${this.sidebar.max}></erpl-splitter>
      <main class=${flush ? 'flush' : ''}>${this.view(this.route)}</main>
      ${this.leaving ? this.renderQuestion() : nothing}`;
  }

  private renderQuestion() {
    const keep = () => (this.leaving = undefined);
    return html`<div class="ask">
      <div role="alertdialog" aria-labelledby="ask-title" @keydown=${(e: KeyboardEvent) => e.key === 'Escape' && keep()}>
        <strong id="ask-title">Discard unsaved changes?</strong>
        <p>Your edits to this entry are not saved.</p>
        <footer>
          <button type="button" autofocus @click=${keep}>Keep editing</button>
          <button type="button" @click=${() => this.discard()}>Discard changes</button>
        </footer>
      </div>
    </div>`;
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
        return html`<erpl-feed-export entity-id=${route.entity ?? ''}></erpl-feed-export>`;
    }
  }
}

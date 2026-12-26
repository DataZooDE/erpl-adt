// The Discover view: the catalog explorer, the selected entity and its rail, side by side.
import '../entity';
import './explorer';
import './start';
import '../shared/splitter';

import { consume } from '@lit/context';
import { css, html, LitElement, nothing } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import type { CatalogEntity } from '../../models';
import { PanelSize } from '../../shell/panel-size';
import { routePath } from '../../shell/router';
import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import { ENTITY_EVENT, type EntityEvent } from '../shared/events';
import { followLink } from '../shared/navigate';
import { PanelsController } from '../shared/panels';
import { transportContext } from '../shared/transport-context';

export * from './explorer';

/** What the entity page keeps, however wide the panels beside it are asked to be. */
const PAGE_ROOM = 320;
/** From this window width the rail stands beside the page; below, under it. */
const RAIL_BESIDE = 1100;

@customElement('erpl-discover')
export class ErplDiscover extends LitElement {
  @property({ attribute: 'selected-id', reflect: true }) selectedId: string = '';
  /** Keeps the explorer to one domain, e.g. `BW`; empty: all. */
  @property() domain: string = '';
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;

  /** The entity page's answer for the id it was last asked about. */
  @state() private shown?: { id: string; entity: CatalogEntity | null };
  /** Narrow windows keep the explorer out of the way of an entity until asked. */
  @state() private browsing = false;

  private get room(): number {
    return (this.clientWidth || window.innerWidth) - PAGE_ROOM - 2;
  }

  private readonly explorer: PanelSize = new PanelSize({ name: 'width.explorer', initial: 276, min: 200,
    max: () => Math.min(560, this.room - (window.innerWidth >= RAIL_BESIDE ? this.rail.min : 0)) });
  private readonly rail: PanelSize = new PanelSize({ name: 'width.rail', initial: 300, min: 220,
    max: () => Math.min(window.innerWidth * 0.6,
      this.room - (this.explorer.collapsed ? 0 : this.explorer.size!)) });

  constructor() {
    super();
    new PanelsController(this, [this.explorer, this.rail]);
    this.addEventListener(ENTITY_EVENT, (event) => (this.shown = (event as EntityEvent).detail));
  }

  protected override willUpdate(changed: Map<PropertyKey, unknown>): void {
    if (changed.has('selectedId')) this.browsing = false;
  }

  protected override updated(): void {
    // Through the CSSOM: a style attribute would fall foul of the desktop app's CSP.
    this.style.setProperty('--explorer-width', `${this.explorer.collapsed ? 0 : this.explorer.size}px`);
    this.style.setProperty('--rail-width', `${this.rail.collapsed ? 0 : this.rail.size}px`);
    this.toggleAttribute('data-explorer-collapsed', this.explorer.collapsed);
    this.toggleAttribute('data-rail-collapsed', this.rail.collapsed);
  }

  static override styles = [
    base,
    css`
      :host {
        display: grid;
        grid-template-columns: var(--explorer-width, 276px) 1px minmax(0, 1fr);
        grid-template-rows: minmax(0, 1fr);
        height: 100%;
        min-height: 0;
      }
      erpl-catalog-explorer { min-width: 0; min-height: 0; }
      /* The entity and its rail scroll as one: one scroll bar, not two. */
      .detail {
        display: grid;
        grid-template-columns: minmax(0, 1fr) 1px var(--rail-width, 300px);
        grid-template-rows: minmax(100%, auto);
        min-width: 0;
        min-height: 0;
        overflow: auto;
        /* Its own height is the room it is given, so the rail's line can be as tall as what shows. */
        container-type: size;
      }
      /* The line stays the height of the visible area while page and rail scroll, its button with it. */
      .detail > erpl-splitter { position: sticky; top: 0; align-self: start; height: 100cqh; }
      .detail.alone { grid-template-columns: minmax(0, 1fr); }
      main, aside { min-width: 0; min-height: 0; }
      erpl-entity-page { height: auto; overflow: visible; }
      aside { padding: var(--space-page-padding); }
      .home { display: block; min-width: 0; overflow: auto; }
      .browse { display: none; }
      /* A folded panel is out of sight and out of the tab order. */
      @media (min-width: 900px) {
        :host([data-explorer-collapsed]) erpl-catalog-explorer { visibility: hidden; overflow: hidden; }
      }
      @media (min-width: 1100px) {
        :host([data-rail-collapsed]) aside { visibility: hidden; overflow: hidden; height: 0; padding: 0; }
      }
      /* The rail moves under the page. */
      @media (max-width: 1099px) {
        .detail { display: block; }
        aside { border-top: 1px solid var(--line); }
        .detail > erpl-splitter { display: none; }
      }
      /* The explorer and the entity take turns. */
      @media (max-width: 899px) {
        :host { grid-template-columns: minmax(0, 1fr); }
        :host > erpl-splitter { display: none; }
        :host([selected-id]:not([selected-id=''])) { grid-template-rows: auto minmax(0, 1fr); }
        :host([selected-id]:not([selected-id=''])) erpl-catalog-explorer:not(.open) { display: none; }
        .home { display: none; }
        .browse { display: block; padding: var(--space-xs) var(--space-md); border: 0;
          border-bottom: 1px solid var(--line); background: none; color: var(--primary); font: inherit;
          text-align: left; cursor: pointer; }
        erpl-catalog-explorer.open { max-height: 60vh; border-bottom: 1px solid var(--line); }
      }
    `,
  ];

  private renderMissing() {
    const home = { name: 'discover' } as const;
    return html`<a href=${routePath(home)} @click=${(e: MouseEvent) => followLink(this, e, home)}>Back to Discover</a>`;
  }

  override render() {
    const shown = this.shown?.id === this.selectedId ? this.shown.entity : undefined;
    const missing = shown === null;
    return html`${this.selectedId
        ? html`<button type="button" class="browse" aria-expanded=${String(this.browsing)}
            @click=${() => (this.browsing = !this.browsing)}>${this.browsing ? 'Hide' : 'Browse'} catalog</button>`
        : nothing}
      <erpl-catalog-explorer
        class=${this.browsing ? 'open' : ''}
        selected-id=${this.selectedId}
        domain=${this.domain}
        .reveal=${shown ?? undefined}
        .transport=${this.transport}
      ></erpl-catalog-explorer>
      <erpl-splitter label="Resize catalog explorer" collapsible="catalog explorer" .panel=${this.explorer}
        .now=${this.explorer.size} .limit=${this.explorer.max}></erpl-splitter>
      ${this.selectedId
        ? html`<div class="detail ${missing ? 'alone' : ''}">
            <main>
              <erpl-entity-page entity-id=${this.selectedId} .transport=${this.transport}>
                <div slot="missing">${this.renderMissing()}</div>
              </erpl-entity-page>
            </main>
            ${missing
              ? nothing
              : html`<erpl-splitter label="Resize details panel" pane="after" collapsible="details panel"
                  .panel=${this.rail} .now=${this.rail.size} .limit=${this.rail.max}></erpl-splitter><aside>
                  <erpl-entity-rail entity-id=${this.selectedId} .transport=${this.transport}></erpl-entity-rail>
                </aside>`}
          </div>`
        : html`<erpl-catalog-start class="home detail alone" .transport=${this.transport}></erpl-catalog-start>`}`;
  }
}

// The Discover view: the catalog explorer, the selected entity and its rail, side by side.
import '../entity';
import './explorer';
import './start';

import { consume } from '@lit/context';
import { css, html, LitElement, nothing } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import type { CatalogEntity } from '../../models';
import { routePath } from '../../shell/router';
import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import { ENTITY_EVENT, type EntityEvent } from '../shared/events';
import { followLink } from '../shared/navigate';
import { transportContext } from '../shared/transport-context';

export * from './explorer';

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

  constructor() {
    super();
    this.addEventListener(ENTITY_EVENT, (event) => (this.shown = (event as EntityEvent).detail));
  }

  protected override willUpdate(changed: Map<PropertyKey, unknown>): void {
    if (changed.has('selectedId')) this.browsing = false;
  }

  static override styles = [
    base,
    css`
      :host {
        display: grid;
        grid-template-columns: 276px minmax(0, 1fr);
        grid-template-rows: minmax(0, 1fr);
        height: 100%;
        min-height: 0;
      }
      erpl-catalog-explorer { border-right: 1px solid var(--line); min-height: 0; }
      .detail {
        display: grid;
        grid-template-columns: minmax(0, 1fr) 300px;
        grid-template-rows: minmax(0, 1fr);
        min-width: 0;
        min-height: 0;
      }
      .detail.alone { grid-template-columns: minmax(0, 1fr); }
      main, aside { min-width: 0; min-height: 0; }
      /* The entity page scrolls and pads itself: one scroll bar, not two. */
      main { overflow: hidden; }
      aside { overflow: auto; padding: var(--space-page-padding); border-left: 1px solid var(--line); }
      .home { display: block; min-width: 0; overflow: auto; }
      .browse { display: none; }
      /* The rail moves under the page, and the two scroll as one. */
      @media (max-width: 1099px) {
        .detail { display: block; overflow: auto; }
        main, aside { overflow: visible; }
        erpl-entity-page { height: auto; overflow: visible; }
        aside { border-left: 0; border-top: 1px solid var(--line); }
      }
      /* The explorer and the entity take turns. */
      @media (max-width: 899px) {
        :host { grid-template-columns: minmax(0, 1fr); }
        :host([selected-id]:not([selected-id=''])) { grid-template-rows: auto minmax(0, 1fr); }
        :host([selected-id]:not([selected-id=''])) erpl-catalog-explorer:not(.open) { display: none; }
        .home { display: none; }
        .browse { display: block; padding: var(--space-xs) var(--space-md); border: 0;
          border-bottom: 1px solid var(--line); background: none; color: var(--primary); font: inherit;
          text-align: left; cursor: pointer; }
        erpl-catalog-explorer { border-right: 0; }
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
      ${this.selectedId
        ? html`<div class="detail ${missing ? 'alone' : ''}">
            <main>
              <erpl-entity-page entity-id=${this.selectedId} .transport=${this.transport}>
                <div slot="missing">${this.renderMissing()}</div>
              </erpl-entity-page>
            </main>
            ${missing
              ? nothing
              : html`<aside>
                  <erpl-entity-rail entity-id=${this.selectedId} .transport=${this.transport}></erpl-entity-rail>
                </aside>`}
          </div>`
        : html`<erpl-catalog-start class="home detail alone" .transport=${this.transport}></erpl-catalog-start>`}`;
  }
}

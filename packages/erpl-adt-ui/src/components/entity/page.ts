// The entity page: one scrolling column with header, business context, BW section and fields.
import { consume } from '@lit/context';
import { css, html, LitElement, nothing, type PropertyValues } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';
import { keyed } from 'lit/directives/keyed.js';

import type { CatalogEntity } from '../../models';
import { routePath, type Route } from '../../shell/router';
import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import '../bw';
import '../preview/data-preview';
import '../shared/divided-table';
import type { DividedRow } from '../shared/divided-table';
import '../shared/kv-table';
import { emitNavigate, followLink } from '../shared/navigate';
import '../shared/page-header';
import '../shared/pill';
import '../shared/section-label';
import { emit, ENTITY_EVENT, TITLE_EVENT } from '../shared/events';
import { transportContext } from '../shared/transport-context';
import { businessContext, fieldDetail, fieldType, status, subtitle } from './page-content';

@customElement('erpl-entity-page')
export class ErplEntityPage extends LitElement {
  @property({ attribute: 'entity-id' }) entityId: string = '';
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;
  /** Hides what only the web and desktop shell can do: curating, export, relationships. */
  @property({ attribute: 'read-only', type: Boolean }) readOnly = false;
  /** The time "extracted today" is measured from; the clock when unset. */
  @property({ attribute: false }) now?: Date;

  /** Undefined while loading, null when the catalog does not have it. */
  @state() private entity?: CatalogEntity | null;
  @state() private failure = '';
  @state() private menuOpen = false;

  private request = 0;

  static override styles = [
    base,
    css`
      :host { height: 100%; min-width: 0; overflow-y: auto; }
      .page { display: flex; flex-direction: column; gap: var(--space-section-gap);
        max-width: 960px; padding: var(--space-page-padding); }
      .note { padding: var(--space-page-padding); color: var(--ink-muted); }
      .subtitle { margin-top: var(--space-xxs); color: var(--ink-muted); overflow-wrap: anywhere; }
      section > erpl-section-label { padding-bottom: var(--space-xs); border-bottom: 1px solid var(--line);
        margin-bottom: var(--space-xs); }
      .actions { display: flex; gap: var(--space-xs); }
      button, a.primary { display: inline-flex; align-items: center; height: 28px; padding: 0 var(--space-sm);
        border: 1px solid var(--line-strong); border-radius: var(--radius-sm); background: var(--canvas-bg);
        color: var(--ink); font: inherit; cursor: pointer; }
      button:hover { background: var(--inset-bg); }
      a.primary { border-color: var(--primary); background: var(--primary); color: var(--on-primary); }
      a.primary:hover { background: var(--primary-hover); text-decoration: none; }
      .more { position: relative; }
      [role='menu'] { position: absolute; top: calc(100% + var(--space-xxs)); right: 0; z-index: 1;
        min-width: 160px; padding: var(--space-xxs); border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm); background: var(--canvas-bg); box-shadow: var(--shadow-xs); }
      [role='menuitem'] { display: flex; width: 100%; border: 0; }
    `,
  ];

  private readonly onOutsideClick = (event: Event) => {
    const more = this.renderRoot.querySelector('.more');
    if (more && !event.composedPath().includes(more)) this.menuOpen = false;
  };

  override connectedCallback(): void {
    super.connectedCallback();
    document.addEventListener('click', this.onOutsideClick);
  }

  override disconnectedCallback(): void {
    document.removeEventListener('click', this.onOutsideClick);
    super.disconnectedCallback();
  }

  protected override willUpdate(changed: PropertyValues): void {
    if (changed.has('entityId') || changed.has('transport')) void this.load();
  }

  private async load(): Promise<void> {
    const request = ++this.request;
    this.entity = undefined;
    this.failure = '';
    this.menuOpen = false;
    if (!this.transport || !this.entityId) return;
    try {
      const entity = await this.transport.getEntity(this.entityId);
      if (request !== this.request) return;
      this.entity = entity;
      emit(this, ENTITY_EVENT, { id: this.entityId, entity });
      emit(this, TITLE_EVENT, { title: entity ? entity.technicalName : 'Not found' });
    } catch (error) {
      if (request === this.request) this.failure = error instanceof Error ? error.message : String(error);
    }
  }

  private closeMenu(event: KeyboardEvent): void {
    if (event.key !== 'Escape' || !this.menuOpen) return;
    this.menuOpen = false;
    this.renderRoot.querySelector<HTMLElement>('.more > button')?.focus();
  }

  private menuItem(label: string, route: Route) {
    return html`<button role="menuitem" @click=${() => {
      this.menuOpen = false;
      emitNavigate(this, route);
    }}>${label}</button>`;
  }

  private link(route: Route, label: string, className = '') {
    return html`<a class=${className} href=${routePath(route)}
      @click=${(event: MouseEvent) => followLink(this, event, route)}>${label}</a>`;
  }

  private renderHeader(entity: CatalogEntity, now: Date) {
    const pill = status(entity, now);
    return html`<header>
      <erpl-page-header entity title=${entity.displayName || entity.technicalName}>
        ${pill ? html`<erpl-pill slot="pill" kind=${pill.kind}>${pill.label}</erpl-pill>` : nothing}
        ${this.readOnly ? nothing : html`<div slot="actions" class="actions">
          ${this.link({ name: 'curate', id: entity.id }, 'Curate', 'primary')}
          <div class="more" @keydown=${this.closeMenu}>
            <button aria-label="More actions" aria-haspopup="menu" aria-expanded=${String(this.menuOpen)}
              @click=${() => (this.menuOpen = !this.menuOpen)}>…</button>
            ${this.menuOpen
              ? html`<div role="menu">
                  ${this.menuItem('Export', { name: 'feed', entity: entity.id })}
                  ${this.menuItem('Relationships', { name: 'relate', id: entity.id })}
                </div>`
              : nothing}
          </div>
        </div>`}
      </erpl-page-header>
      <div class="subtitle mono">${subtitle(entity, now)}</div>
    </header>`;
  }

  private renderContext(entity: CatalogEntity) {
    const entries = businessContext(entity);
    return html`<section>
      <erpl-section-label text="Business context"></erpl-section-label>
      ${entries.length
        ? html`<erpl-kv-table .entries=${entries}></erpl-kv-table>`
        : html`<p class="muted">Not curated yet${this.readOnly
            ? nothing
            : html` · ${this.link({ name: 'curate', id: entity.id }, 'Add business context')}`}</p>`}
    </section>`;
  }

  private renderFields(entity: CatalogEntity) {
    if (!entity.fields.length) return nothing;
    // A query's rows, columns and key figures are shown with their texts by the BW section.
    if (entity.bw?.query?.characteristics.length) return nothing;
    // A column no field has a value for says nothing: a query states neither types nor descriptions.
    const role = entity.fields.some((f) => f.role);
    const type = entity.fields.some((f) => f.dataType);
    const described = entity.fields.some((f) => f.description);
    const shown = <T>(...cells: [boolean, T][]) => cells.filter(([on]) => on).map(([, cell]) => cell);
    const rows: DividedRow[] = entity.fields.map((field) => {
      const detail = fieldDetail(field);
      return {
        id: field.name,
        cells: shown<unknown>(
          [true, html`<span class="mono">${field.name}</span>${field.isKey ? html` <span class="meta">key</span>` : nothing}`],
          [role, field.role?.replace(/_/g, ' ') ?? ''],
          [type, html`<span class="mono">${fieldType(field)}</span>`],
          [described, field.description ?? ''],
        ),
        detail: detail.length ? html`<erpl-kv-table .entries=${detail}></erpl-kv-table>` : undefined,
      };
    });
    // keyed: a row left open does not stay open on another entity's field of the same name.
    return html`<section>
      <erpl-section-label text="Fields"></erpl-section-label>
      ${keyed(
        entity.id,
        html`<erpl-divided-table
          .header=${shown([true, 'Name'], [role, 'Role'], [type, 'Type'], [described, 'Description'])}
          .columns=${shown([true, 3], [role, 2], [type, 2], [described, 4])} .rows=${rows}></erpl-divided-table>`,
      )}
    </section>`;
  }

  override render() {
    if (!this.entityId) return html`<p class="note">Select an entity</p>`;
    if (this.failure) {
      return html`<div class="note" role="alert">
        <p>Could not load this entity: ${this.failure}</p>
        <button @click=${() => void this.load()}>Retry</button>
      </div>`;
    }
    const entity = this.entity;
    if (entity === undefined) return html`<p class="note">Loading…</p>`;
    if (entity === null) {
      return html`<div class="note">
        <p>This entity is not in the catalog.</p>
        <p>It may not have been synced, or the link is from another catalog.</p>
        <slot name="missing"></slot>
      </div>`;
    }
    const now = this.now ?? new Date();
    return html`<div class="page">
      ${this.renderHeader(entity, now)} ${this.renderContext(entity)}
      ${entity.bw
        ? html`<erpl-bw-section .entity=${entity} .transport=${this.transport}></erpl-bw-section>`
        : nothing}
      ${this.renderFields(entity)}
      ${this.readOnly
        ? nothing
        : html`<erpl-data-preview .entity=${entity} .transport=${this.transport}></erpl-data-preview>`}
    </div>`;
  }
}

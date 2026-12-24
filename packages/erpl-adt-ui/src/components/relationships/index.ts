// The Relationships view: one entity's edges, seen through one of four lenses.
import { consume } from '@lit/context';
import { css, html, LitElement, nothing, type PropertyValues } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';
import { keyed } from 'lit/directives/keyed.js';

import type { CatalogEdgePage, CatalogEdgeRef, CatalogEntity, CatalogLineage, DriverTreeField } from '../../models';
import { LENSES, routePath, type RelationLens } from '../../shell/router';
import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import '../shared/divided-table';
import { emitNavigate, followLink } from '../shared/navigate';
import '../shared/page-header';
import { transportContext } from '../shared/transport-context';
import { downstreamTable, driverTable, edgeTable, type Table } from './rows';

const TABS: Record<RelationLens, { label: string; empty: string }> = {
  'used-by': { label: 'Used by', empty: 'Nothing uses this entity' },
  'depends-on': { label: 'Depends on', empty: 'This entity depends on nothing' },
  downstream: { label: 'Downstream', empty: 'Nothing downstream of this entity' },
  drivers: { label: 'Drivers', empty: 'No calculated fields' },
};

/** What one lens has loaded. */
type Data =
  | { lens: 'used-by' | 'depends-on'; edges: CatalogEdgeRef[]; nextCursor: number | null }
  | { lens: 'downstream'; lineage: CatalogLineage }
  | { lens: 'drivers'; fields: DriverTreeField[] };

const message = (error: unknown) => (error instanceof Error ? error.message : String(error));

@customElement('erpl-relationships')
export class ErplRelationships extends LitElement {
  @property({ attribute: 'entity-id' }) entityId: string = '';
  @property() lens: RelationLens = 'used-by';
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;

  @state() private entity?: CatalogEntity | null;
  @state() private data?: Data;
  @state() private failure = '';
  @state() private moreFailure = '';
  @state() private loadingMore = false;

  // Answers to an earlier question are dropped.
  private headerRequest = 0;
  private request = 0;

  static override styles = [
    base,
    css`
      .subtitle { margin-top: var(--space-xxs); color: var(--ink-muted); overflow-wrap: anywhere; }
      .toolbar { display: flex; flex-wrap: wrap; gap: var(--space-xs); margin: var(--space-md) 0;
        padding: var(--space-xs) 0; border-block: 1px solid var(--line); }
      button { height: 28px; padding: 0 var(--space-sm); border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm); background: var(--canvas-bg); color: var(--ink); font: inherit;
        cursor: pointer; }
      button:hover:not(:disabled) { background: var(--inset-bg); }
      button[aria-selected='true'] { border-color: var(--primary); color: var(--primary); font-weight: 600; }
      .after { margin-top: var(--space-sm); display: flex; flex-wrap: wrap; align-items: center;
        gap: var(--space-sm); }
      .note { color: var(--ink-muted); }
      .error { color: var(--danger); }
    `,
  ];

  private get current(): RelationLens {
    return LENSES.includes(this.lens) ? this.lens : 'used-by';
  }

  protected override willUpdate(changed: PropertyValues): void {
    const subject = changed.has('entityId') || changed.has('transport');
    if (subject) void this.loadEntity();
    if (subject || changed.has('lens')) void this.load();
  }

  private async loadEntity(): Promise<void> {
    const request = ++this.headerRequest;
    this.entity = undefined;
    if (!this.transport || !this.entityId) return;
    try {
      const entity = await this.transport.getEntity(this.entityId);
      if (request === this.headerRequest) this.entity = entity;
    } catch {
      // The lens reports what is wrong with the server; only the header stays away.
    }
  }

  private async fetch(transport: CatalogTransport, lens: RelationLens): Promise<Data> {
    const id = this.entityId;
    switch (lens) {
      case 'used-by':
      case 'depends-on': {
        const page = await this.page(transport, lens);
        return { lens, edges: page.edges, nextCursor: page.nextCursor };
      }
      case 'downstream':
        return { lens, lineage: await transport.lineage(id) };
      case 'drivers':
        return { lens, fields: await transport.driverTree(id) };
    }
  }

  private page(transport: CatalogTransport, lens: 'used-by' | 'depends-on', cursor?: number): Promise<CatalogEdgePage> {
    const options = cursor === undefined ? {} : { cursor };
    return lens === 'used-by'
      ? transport.whereUsed(this.entityId, options)
      : transport.edgesFrom(this.entityId, options);
  }

  private async load(): Promise<void> {
    const request = ++this.request;
    this.data = undefined;
    this.failure = '';
    this.moreFailure = '';
    this.loadingMore = false;
    if (!this.transport || !this.entityId) return;
    try {
      const data = await this.fetch(this.transport, this.current);
      if (request === this.request) this.data = data;
    } catch (error) {
      if (request === this.request) this.failure = message(error);
    }
  }

  private async loadMore(): Promise<void> {
    const data = this.data;
    if (!this.transport || !data || !('edges' in data) || data.nextCursor === null || this.loadingMore) return;
    const request = this.request;
    this.loadingMore = true;
    this.moreFailure = '';
    try {
      const page = await this.page(this.transport, data.lens, data.nextCursor);
      if (request !== this.request) return;
      this.data = { lens: data.lens, edges: [...data.edges, ...page.edges], nextCursor: page.nextCursor };
    } catch (error) {
      if (request === this.request) this.moreFailure = message(error);
    }
    if (request === this.request) this.loadingMore = false;
  }

  /** The router turns this into the address; without one (an MCP app) the property is enough. */
  private show(lens: RelationLens): void {
    this.lens = lens;
    emitNavigate(this, { name: 'relate', id: this.entityId, lens });
  }

  private async onTabKey(event: KeyboardEvent): Promise<void> {
    const step = event.key === 'ArrowRight' ? 1 : event.key === 'ArrowLeft' ? -1 : 0;
    if (!step) return;
    event.preventDefault();
    const next = LENSES[(LENSES.indexOf(this.current) + step + LENSES.length) % LENSES.length]!;
    this.show(next);
    await this.updateComplete;
    this.renderRoot.querySelector<HTMLElement>('[aria-selected="true"]')?.focus();
  }

  private renderHeader() {
    const entity = this.entity;
    if (!entity) return nothing;
    const route = { name: 'entity', id: entity.id } as const;
    return html`<header>
      <erpl-page-header entity title=${entity.displayName || entity.technicalName}></erpl-page-header>
      <div class="subtitle mono">${entity.domain} · ${entity.objectType} ·
        <a href=${routePath(route)} @click=${(event: MouseEvent) => followLink(this, event, route)}>${entity.technicalName}</a>
      </div>
    </header>`;
  }

  private table(data: Data): Table {
    const open = (id: string) => emitNavigate(this, { name: 'entity', id });
    switch (data.lens) {
      case 'used-by':
        return edgeTable(data.edges, 'from', open);
      case 'depends-on':
        return edgeTable(data.edges, 'to', open);
      case 'downstream':
        return downstreamTable(data.lineage.chain, open);
      case 'drivers':
        return driverTable(data.fields);
    }
  }

  private renderLens() {
    if (this.failure) {
      return html`<div class="after" role="alert">
        <span class="error">Could not load this: ${this.failure}</span>
        <button @click=${() => void this.load()}>Retry</button>
      </div>`;
    }
    const data = this.data;
    if (!data) return this.transport ? html`<p class="meta">Loading…</p>` : nothing;
    const table = this.table(data);
    // keyed: each lens has its own columns, and no row state carries over.
    return html`
      ${keyed(
        data.lens,
        html`<erpl-divided-table .header=${table.header} .columns=${table.columns} .rows=${table.rows}
          empty-text=${TABS[data.lens].empty}></erpl-divided-table>`,
      )}
      ${data.lens === 'downstream' && data.lineage.truncated
        ? html`<p class="after meta">The flow goes on beyond what is shown.</p>`
        : nothing}
      ${'edges' in data && data.nextCursor !== null
        ? html`<div class="after">
            <button ?disabled=${this.loadingMore} @click=${() => void this.loadMore()}>Load more</button>
            ${this.moreFailure
              ? html`<span class="error" role="alert">Could not load more: ${this.moreFailure}</span>`
              : nothing}
          </div>`
        : nothing}
    `;
  }

  override render() {
    if (!this.entityId) return html`<p class="note">Select an entity</p>`;
    if (this.entity === null) return html`<p class="note">This entity is not in the catalog.</p>`;
    const current = this.current;
    return html`
      ${this.renderHeader()}
      <div class="toolbar" role="tablist" aria-label="Relationships" @keydown=${this.onTabKey}>
        ${LENSES.map(
          (lens) => html`<button role="tab" aria-selected=${String(lens === current)}
            tabindex=${lens === current ? '0' : '-1'} @click=${() => this.show(lens)}>${TABS[lens].label}</button>`,
        )}
      </div>
      <div role="tabpanel" aria-label=${TABS[current].label}>${this.renderLens()}</div>
    `;
  }
}

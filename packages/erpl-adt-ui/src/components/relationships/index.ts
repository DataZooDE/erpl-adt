// The Relationships view: one entity's edges, seen through one of five lenses. The data flow lenses
// (downstream, lineage) show a graph, or on request a table.
import { consume } from '@lit/context';
import { css, html, LitElement, nothing, type PropertyValues } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';
import { keyed } from 'lit/directives/keyed.js';

import type { CatalogEdgePage, CatalogEntity, CatalogLineage, DriverTreeField, LineageDirection } from '../../models';
import { LENSES, routePath, VIEWS, type RelationLens, type RelationView } from '../../shell/router';
import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import '../lineage';
import '../lineage/field-lineage';
import '../shared/divided-table';
import { neighbors, type Neighbor, type Relation } from '../shared/edges';
import { emitNavigate, followLink } from '../shared/navigate';
import '../shared/page-header';
import { transportContext } from '../shared/transport-context';
import { emit, TITLE_EVENT } from '../shared/events';
import { missingSubtypes } from '../shared/related';
import {
  driverTable,
  listedDownstream,
  listedEdges,
  listedLineage,
  listedUpstream,
  relatedTable,
  type Listed,
  type Table,
} from './rows';
import { errorMessage } from '../shared/error-message';

/** Longer lists get a filter box. */
const FILTERED = 8;

const TABS: Record<RelationLens, { label: string; empty: string }> = {
  'used-by': { label: 'Used by', empty: 'Nothing uses this entity' },
  'depends-on': { label: 'Depends on', empty: 'This entity depends on nothing' },
  upstream: { label: 'Upstream', empty: 'Nothing upstream of this entity' },
  downstream: { label: 'Downstream', empty: 'Nothing downstream of this entity' },
  lineage: { label: 'Lineage', empty: 'No data flow is recorded for this entity' },
  fields: { label: 'Field lineage', empty: '' },
  drivers: { label: 'Drivers', empty: 'No calculated fields' },
};

/** Where the next page of the entity's edges (`out`) and of the edges to it (`in`) starts; null: all read. */
interface Cursors {
  out: number | null;
  in: number | null;
}

const more = (next: Cursors) => next.out !== null || next.in !== null;

/** What one lens has loaded. */
type Data =
  | { lens: Relation; neighbors: Neighbor[]; next: Cursors }
  | { lens: 'upstream' | 'downstream'; lineage: CatalogLineage }
  | { lens: 'lineage'; up: CatalogLineage | null; down: CatalogLineage | null }
  | { lens: 'drivers'; fields: DriverTreeField[] }
  | { lens: 'fields' };

const VIEW_LABELS: Record<RelationView, string> = { graph: 'Graph', table: 'Table' };


@customElement('erpl-relationships')
export class ErplRelationships extends LitElement {
  @property({ attribute: 'entity-id' }) entityId: string = '';
  @property() lens: RelationLens = 'used-by';
  /** Of the data flow lenses; empty: the graph. */
  @property() view: RelationView | '' = '';
  /** Which way the lineage lens looks. */
  @property() direction: LineageDirection = 'both';
  /** Of the field lineage lens: the field traced. */
  @property() field = '';
  /** Hops of the data flow lenses, the table's and the graph's alike. */
  @property({ type: Number }) depth = 5;
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;

  @state() private entity?: CatalogEntity | null;
  @state() private data?: Data;
  @state() private failure = '';
  @state() private moreFailure = '';
  @state() private loadingMore = false;
  @state() private subtypes = new Map<string, string>();
  @state() private needle = '';
  /** How many use the entity, when nothing flows on from it. */
  @state() private users = '';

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
      .toolbar > div { display: flex; flex-wrap: wrap; gap: var(--space-xs); }
      .views { margin-left: auto; }
      .after { margin-top: var(--space-sm); display: flex; flex-wrap: wrap; align-items: center;
        gap: var(--space-sm); }
      .note { color: var(--ink-muted); }
      .error { color: var(--danger); }
      input { width: 100%; max-width: 320px; margin-bottom: var(--space-xs); padding: 4px 8px;
        border: 1px solid var(--line-strong); border-radius: var(--radius-sm); background: var(--canvas-bg);
        color: var(--ink); font: inherit; }
      .link { height: auto; padding: 0; border: 0; color: var(--primary); }
    `,
  ];

  private get current(): RelationLens {
    return LENSES.includes(this.lens) ? this.lens : 'used-by';
  }

  private get isFlow(): boolean {
    return this.current === 'upstream' || this.current === 'downstream' || this.current === 'lineage';
  }

  private get shownAs(): RelationView {
    return this.view === 'table' ? 'table' : 'graph';
  }

  protected override willUpdate(changed: PropertyValues): void {
    const subject = changed.has('entityId') || changed.has('transport');
    if (subject) void this.loadEntity();
    if (subject || ['lens', 'direction', 'depth'].some((key) => changed.has(key))) void this.load();
  }

  private async loadEntity(): Promise<void> {
    const request = ++this.headerRequest;
    this.entity = undefined;
    if (!this.transport || !this.entityId) return;
    try {
      const entity = await this.transport.getEntity(this.entityId);
      if (request !== this.headerRequest) return;
      this.entity = entity;
      if (entity) emit(this, TITLE_EVENT, { title: entity.technicalName });
    } catch {
      // The lens reports what is wrong with the server; only the header stays away.
    }
  }

  private async fetch(transport: CatalogTransport, lens: RelationLens): Promise<Data> {
    const id = this.entityId;
    switch (lens) {
      case 'used-by':
      case 'depends-on':
        return { lens, ...(await this.page(transport, lens)) };
      case 'upstream':
        return { lens, lineage: await transport.lineage(id, { maxDepth: this.depth, direction: 'up' }) };
      case 'downstream':
        return { lens, lineage: await transport.lineage(id, { maxDepth: this.depth }) };
      case 'lineage': {
        const flow = (direction: 'up' | 'down') =>
          this.direction === 'both' || this.direction === direction
            ? transport.lineage(id, { maxDepth: this.depth, ...(direction === 'up' && { direction }) })
            : Promise.resolve(null);
        const [up, down] = await Promise.all([flow('up'), flow('down')]);
        return { lens, up, down };
      }
      case 'drivers':
        return { lens, fields: await transport.driverTree(id) };
      case 'fields':
        return { lens };
    }
  }

  /**
   * The next rows of a dependency lens. A page holds edges of both lenses, so this reads on until
   * it has a row or there is nothing left.
   */
  private async page(
    transport: CatalogTransport,
    lens: Relation,
    from?: Cursors,
  ): Promise<{ neighbors: Neighbor[]; next: Cursors }> {
    const id = this.entityId;
    const none: CatalogEdgePage = { edges: [], hasMore: false, nextCursor: null };
    // No cursor at all: the first page. null: that direction is read to its end.
    const read = (page: (cursor?: number) => Promise<CatalogEdgePage>, cursor?: number | null) =>
      cursor === null ? Promise.resolve(none) : page(cursor);
    let next: Cursors | undefined = from;
    let found: Neighbor[] = [];
    do {
      const [out, into] = await Promise.all([
        read((cursor) => transport.edgesFrom(id, cursor === undefined ? {} : { cursor }), next?.out),
        read((cursor) => transport.edgesTo(id, cursor === undefined ? {} : { cursor }), next?.in),
      ]);
      next = { out: out.nextCursor, in: into.nextCursor };
      found = neighbors(lens, out.edges, into.edges);
    } while (!found.length && more(next));
    return { neighbors: found, next };
  }

  private async load(): Promise<void> {
    const request = ++this.request;
    this.data = undefined;
    this.failure = '';
    this.moreFailure = '';
    this.loadingMore = false;
    this.needle = '';
    this.users = '';
    if (!this.transport || !this.entityId) return;
    try {
      const data = await this.fetch(this.transport, this.current);
      if (request !== this.request) return;
      this.data = data;
      void this.complete(this.transport, data, request);
    } catch (error) {
      if (request === this.request) this.failure = errorMessage(error);
    }
  }

  private listed(data: Data): Listed | null {
    switch (data.lens) {
      case 'used-by':
      case 'depends-on':
        return listedEdges(data.neighbors);
      case 'upstream':
        return listedUpstream(data.lineage.chain);
      case 'downstream':
        return listedDownstream(data.lineage.chain);
      case 'lineage':
        return listedLineage(data.up?.chain ?? [], data.down?.chain ?? []);
      case 'drivers':
      case 'fields':
        return null;
    }
  }

  /** What the rows arrive without: subtypes, and for an end of the flow who uses it. */
  private async complete(transport: CatalogTransport, data: Data, request: number): Promise<void> {
    const found = await missingSubtypes(transport, this.listed(data)?.rows ?? []);
    if (request === this.request && found.size) this.subtypes = new Map([...this.subtypes, ...found]);
    if (data.lens !== 'downstream' || data.lineage.chain.length) return;
    try {
      const { neighbors: users, next } = await this.page(transport, 'used-by');
      if (request === this.request) this.users = `${listedEdges(users).rows.length}${more(next) ? '+' : ''}`;
    } catch {
      // Only the pointer to Used by is missing then.
    }
  }

  private async loadMore(): Promise<void> {
    const data = this.data;
    if (!this.transport || !data || !('neighbors' in data) || !more(data.next) || this.loadingMore) return;
    const request = this.request;
    this.loadingMore = true;
    this.moreFailure = '';
    try {
      const page = await this.page(this.transport, data.lens, data.next);
      if (request !== this.request) return;
      this.data = { lens: data.lens, neighbors: [...data.neighbors, ...page.neighbors], next: page.next };
      void this.complete(this.transport, this.data, request);
    } catch (error) {
      if (request === this.request) this.moreFailure = errorMessage(error);
    }
    if (request === this.request) this.loadingMore = false;
  }

  /** The router turns this into the address; without one (an MCP app) the property is enough. */
  private show(lens: RelationLens, view = this.view): void {
    this.lens = lens;
    this.view = view;
    emitNavigate(this, { name: 'relate', id: this.entityId, lens, ...(view && { view }) });
  }

  private async onViewKey(event: KeyboardEvent): Promise<void> {
    if (event.key !== 'ArrowRight' && event.key !== 'ArrowLeft') return;
    event.preventDefault();
    event.stopPropagation();
    this.show(this.current, this.shownAs === 'graph' ? 'table' : 'graph');
    await this.updateComplete;
    this.renderRoot.querySelector<HTMLElement>('.views [aria-selected="true"]')?.focus();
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
    if (data.lens === 'drivers') return driverTable(data.fields);
    if (data.lens === 'fields') return { header: [], columns: [], rows: [] };
    const open = (id: string) => emitNavigate(this, { name: 'entity', id });
    return relatedTable(this.listed(data)!, this.subtypes, this.needle, open);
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
    const listed = this.listed(data);
    const count = listed?.rows.length ?? 0;
    // Of a list read in part, the filter only searches what is here.
    const partial = 'neighbors' in data && more(data.next);
    // keyed: each lens has its own columns, and no row state carries over.
    return html`
      ${count > FILTERED
        ? html`<input type="search" aria-label="Filter the list" placeholder="Filter ${partial ? `the ${count} loaded` : count} by name or type"
            .value=${this.needle} @input=${(e: Event) => (this.needle = (e.target as HTMLInputElement).value)} />`
        : nothing}
      ${keyed(
        data.lens,
        html`<erpl-divided-table .header=${table.header} .columns=${table.columns} .rows=${table.rows}
          empty-text=${this.needle ? (partial ? `No match in the ${count} loaded` : 'No match') : TABS[data.lens].empty}></erpl-divided-table>`,
      )}
      ${this.users
        ? html`<p class="after">No data flows on from here.
            <button type="button" class="link" @click=${() => this.show('used-by')}>See Used by (${this.users})</button></p>`
        : nothing}
      ${((data.lens === 'upstream' || data.lens === 'downstream') && data.lineage.truncated) ||
      (data.lens === 'lineage' && (data.up?.truncated || data.down?.truncated))
        ? html`<p class="after meta">The flow goes on beyond what is shown.</p>`
        : nothing}
      ${'neighbors' in data && more(data.next)
        ? html`<div class="after">
            <button ?disabled=${this.loadingMore} @click=${() => void this.loadMore()}>Load more</button>
            ${this.moreFailure
              ? html`<span class="error" role="alert">Could not load more: ${this.moreFailure}</span>`
              : nothing}
          </div>`
        : nothing}
    `;
  }

  private renderViews() {
    if (!this.isFlow) return nothing;
    return html`<div class="views" role="tablist" aria-label="View" @keydown=${this.onViewKey}>
      ${VIEWS.map(
        (view) => html`<button role="tab" aria-selected=${String(view === this.shownAs)}
          tabindex=${view === this.shownAs ? '0' : '-1'} @click=${() => this.show(this.current, view)}>
          ${VIEW_LABELS[view]}</button>`,
      )}
    </div>`;
  }

  /** The table stands in when there is no picture. */
  private renderPanel() {
    if (this.current === 'fields') {
      return html`<erpl-field-lineage entity-id=${this.entityId} field=${this.field} .transport=${this.transport}></erpl-field-lineage>`;
    }
    if (!this.isFlow || this.shownAs === 'table') return this.renderLens();
    return html`<erpl-lineage-graph resizable entity-id=${this.entityId} depth=${this.depth}
      direction=${this.current === 'downstream' ? 'down' : this.current === 'upstream' ? 'up' : this.direction} .transport=${this.transport}>
      <div slot="fallback">${this.renderLens()}</div>
    </erpl-lineage-graph>`;
  }

  override render() {
    if (!this.entityId) return html`<p class="note">Select an entity</p>`;
    if (this.entity === null) return html`<p class="note">This entity is not in the catalog.</p>`;
    const current = this.current;
    return html`
      ${this.renderHeader()}
      <div class="toolbar">
        <div role="tablist" aria-label="Relationships" @keydown=${this.onTabKey}>
          ${LENSES.map(
            (lens) => html`<button role="tab" aria-selected=${String(lens === current)}
              tabindex=${lens === current ? '0' : '-1'} @click=${() => this.show(lens)}>${TABS[lens].label}</button>`,
          )}
        </div>
        ${this.renderViews()}
      </div>
      <div role="tabpanel" aria-label=${TABS[current].label}>${this.renderPanel()}</div>
    `;
  }
}

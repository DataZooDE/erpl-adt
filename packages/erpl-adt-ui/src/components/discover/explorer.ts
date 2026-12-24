// The left column of Discover: search, and the catalog as a domain → type → subtype tree.
// It asks to open an entity with a navigate event, so any host can use it on its own.
import '../shared/section-label';

import { consume } from '@lit/context';
import { css, html, LitElement, nothing, type TemplateResult } from 'lit';
import { customElement, property, query, state } from 'lit/decorators.js';

import type { CatalogEntity, CatalogObjectSubtypeCount, CatalogObjectTypeCount } from '../../models';
import { routePath, type Route } from '../../shell/router';
import { base } from '../../theme/shared';
import type { CatalogTransport, SearchOptions } from '../../transport/types';
import { emitNavigate, followLink } from '../shared/navigate';
import { transportContext } from '../shared/transport-context';

const TYPE_PAGE = 100;
const SEARCH_PAGE = 50;
const DEBOUNCE_MS = 150;

/** The entities loaded so far for one tree node or for the search. */
interface Listing {
  entities: CatalogEntity[];
  nextCursor: number | null;
}

@customElement('erpl-catalog-explorer')
export class ErplCatalogExplorer extends LitElement {
  @property({ attribute: 'selected-id' }) selectedId: string = '';
  /** Only this domain; empty: all. */
  @property() domain: string = '';
  /** A search to start with; what the user types afterwards is their own. */
  @property() query: string = '';
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;

  @state() private types?: CatalogObjectTypeCount[];
  @state() private subtypes: CatalogObjectSubtypeCount[] = [];
  /** Nodes the user clicked: domains start open, everything below starts closed. */
  @state() private toggled = new Set<string>();
  @state() private listings = new Map<string, Listing>();
  @state() private text = '';
  /** Null while there is no search. */
  @state() private hits: Listing | null = null;
  @state() private error = '';

  @query('input') private input!: HTMLInputElement;

  private timer: ReturnType<typeof setTimeout> | undefined;
  /** Counts the searches, so that a late answer of an earlier one is dropped. */
  private searches = 0;

  static override styles = [
    base,
    css`
      :host { display: flex; flex-direction: column; overflow: hidden; }
      .top { padding: var(--space-md) var(--space-sm) var(--space-xs); }
      .scope { display: flex; align-items: baseline; justify-content: space-between; padding: 0 var(--space-sm) var(--space-xs); }
      input {
        width: 100%;
        padding: 6px 10px;
        border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm);
        background: var(--canvas-bg);
        color: var(--ink);
        font: inherit;
      }
      .list { flex: 1; overflow: auto; padding: 0 var(--space-xs) var(--space-md); }
      .item {
        display: flex;
        align-items: center;
        gap: 6px;
        width: 100%;
        padding: 4px var(--space-xs);
        border: 0;
        border-radius: var(--radius-xs);
        background: none;
        color: var(--ink);
        font: inherit;
        text-align: left;
        text-decoration: none;
        cursor: pointer;
      }
      .item:hover { background: var(--inset-bg); text-decoration: none; }
      .node::before { content: '▸'; width: 10px; color: var(--ink-subtle); }
      .node[aria-expanded='true']::before { content: '▾'; }
      .name { flex: 1; }
      .row { display: block; overflow: hidden; }
      .row > span { display: block; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
      .row[aria-current='page'] { background: var(--primary-nav); }
      .row[aria-current='page'] .mono { color: var(--primary); font-weight: 600; }
      .row[aria-current='page'] .meta { color: var(--ink-muted); }
      .more { color: var(--primary); }
      .level-1 { padding-left: 20px; }
      .level-2 { padding-left: 32px; }
      .level-3 { padding-left: 44px; }
      .note { padding: var(--space-xs); color: var(--ink-subtle); }
      .error { padding: var(--space-xs); color: var(--danger); overflow-wrap: anywhere; }
    `,
  ];

  override willUpdate(changed: Map<PropertyKey, unknown>): void {
    if (changed.has('transport')) {
      this.types = undefined;
      this.listings = new Map();
      void this.loadTree();
    }
    if (changed.has('query') && this.query) this.text = this.query.trim();
    if ((changed.has('transport') || changed.has('domain') || changed.has('query')) && this.text) {
      void this.runSearch();
    }
  }

  override disconnectedCallback(): void {
    super.disconnectedCallback();
    clearTimeout(this.timer);
    this.timer = undefined;
  }

  private async attempt(work: () => Promise<void>): Promise<void> {
    this.error = '';
    try {
      await work();
    } catch (error) {
      this.error = error instanceof Error ? error.message : String(error);
    }
  }

  private loadTree(): Promise<void> | undefined {
    const transport = this.transport;
    if (!transport) return;
    return this.attempt(async () => {
      const [types, subtypes] = await Promise.all([transport.objectTypes(), transport.objectSubtypes()]);
      if (transport !== this.transport) return;
      this.types = types;
      this.subtypes = subtypes;
    });
  }

  private loadRows(key: string, options: SearchOptions): Promise<void> | undefined {
    const transport = this.transport;
    if (!transport) return;
    return this.attempt(async () => {
      const before = this.listings.get(key);
      const page = await transport.search('', {
        ...options,
        maxResults: TYPE_PAGE,
        cursor: before?.nextCursor ?? undefined,
      });
      // Another click may have added this page while we waited.
      if (transport !== this.transport || this.listings.get(key) !== before) return;
      this.listings = new Map(this.listings).set(key, {
        entities: [...(before?.entities ?? []), ...page.hits.map((hit) => hit.entity)],
        nextCursor: page.hasMore ? page.nextCursor : null,
      });
    });
  }

  private async runSearch(more = false): Promise<void> {
    clearTimeout(this.timer);
    this.timer = undefined;
    const run = ++this.searches;
    const transport = this.transport;
    const text = this.text;
    const before = more ? this.hits : null;
    if (!text || !transport) {
      this.hits = null;
      this.error = '';
      return;
    }
    await this.attempt(async () => {
      const page = await transport.search(text, {
        domain: this.domain || undefined,
        maxResults: SEARCH_PAGE,
        cursor: before?.nextCursor ?? undefined,
      });
      if (run !== this.searches) return;
      this.hits = {
        entities: [...(before?.entities ?? []), ...page.hits.map((hit) => hit.entity)],
        nextCursor: page.hasMore ? page.nextCursor : null,
      };
    });
  }

  private onInput(): void {
    this.text = this.input.value.trim();
    clearTimeout(this.timer);
    this.timer = setTimeout(() => void this.runSearch(), DEBOUNCE_MS);
  }

  private toggle(key: string, load?: () => unknown): void {
    const toggled = new Set(this.toggled);
    if (!toggled.delete(key)) toggled.add(key);
    this.toggled = toggled;
    if (load && toggled.has(key) && !this.listings.has(key)) load();
  }

  /** ↑/↓ move between the search box and the items, → and ← open and close a node. */
  private onKeyDown(event: KeyboardEvent): void {
    const items = [...this.renderRoot.querySelectorAll<HTMLElement>('[data-item]')];
    const target = event.composedPath()[0] as HTMLElement;
    const at = items.indexOf(target);
    const { key } = event;
    if (key === 'ArrowDown') {
      items[Math.min(at + 1, items.length - 1)]?.focus();
    } else if (key === 'ArrowUp' && at >= 0) {
      (items[at - 1] ?? this.input).focus();
    } else if (key === 'Enter' && target === this.input) {
      // A search still waiting for the typing to stop runs now; else open the best hit.
      if (this.timer !== undefined) void this.runSearch();
      else if (this.hits?.entities[0]) emitNavigate(this, { name: 'entity', id: this.hits.entities[0].id });
    } else if (
      (key === 'ArrowRight' && target.getAttribute('aria-expanded') === 'false') ||
      (key === 'ArrowLeft' && target.getAttribute('aria-expanded') === 'true')
    ) {
      target.click();
    } else {
      return;
    }
    event.preventDefault();
  }

  private renderRow(entity: CatalogEntity, level: number) {
    const route: Route = { name: 'entity', id: entity.id };
    const named = entity.displayName && entity.displayName !== entity.technicalName;
    return html`<a
      class="item row level-${level}"
      data-item
      href=${routePath(route)}
      aria-current=${entity.id === this.selectedId ? 'page' : nothing}
      @click=${(event: MouseEvent) => followLink(this, event, route)}
    >
      <span class="mono">${entity.technicalName}</span>
      ${named ? html`<span class="meta" title=${entity.displayName}>${entity.displayName}</span>` : nothing}
    </a>`;
  }

  private renderMore(level: number, load: () => unknown) {
    return html`<button class="item more level-${level}" data-item @click=${load}>Show more</button>`;
  }

  private renderNode(key: string, label: string, count: number, level: number, open: boolean, load?: () => unknown) {
    return html`<button
      class="item node level-${level}"
      data-item
      aria-expanded=${String(open)}
      @click=${() => this.toggle(key, load)}
    >
      <span class="name">${label}</span><span class="meta">${count}</span>
    </button>`;
  }

  private renderListing(key: string, options: SearchOptions, level: number, filter?: (e: CatalogEntity) => boolean) {
    const listing = this.listings.get(key);
    if (!listing) return nothing;
    const entities = filter ? listing.entities.filter(filter) : listing.entities;
    return html`${entities.map((entity) => this.renderRow(entity, level))}
    ${listing.nextCursor !== null ? this.renderMore(level, () => this.loadRows(key, options)) : nothing}`;
  }

  private renderType({ domain, objectType, count }: CatalogObjectTypeCount): TemplateResult {
    const key = `${domain}/${objectType}`;
    const open = this.toggled.has(key);
    const options = { domain, objectType };
    const subtypes = this.subtypes.filter((s) => s.domain === domain && s.objectType === objectType);
    // Entities without a subtype sit directly under their type.
    const plain = count > subtypes.reduce((sum, s) => sum + s.count, 0);
    const load = plain ? () => this.loadRows(key, options) : undefined;
    return html`${this.renderNode(key, objectType, count, 1, open, load)}
    ${open
      ? html`${subtypes.map((s) => {
          const subKey = `${key}/${s.objectSubtype}`;
          const subOptions = { ...options, objectSubtype: s.objectSubtype };
          const subOpen = this.toggled.has(subKey);
          return html`${this.renderNode(subKey, s.objectSubtype, s.count, 2, subOpen, () =>
            this.loadRows(subKey, subOptions),
          )}
          ${subOpen ? this.renderListing(subKey, subOptions, 3) : nothing}`;
        })}
        ${plain ? this.renderListing(key, options, 2, (e) => !e.objectSubtype) : nothing}`
      : nothing}`;
  }

  private renderTree() {
    if (!this.types) return nothing;
    const types = this.types.filter((t) => !this.domain || t.domain === this.domain);
    if (!types.length) {
      return html`<p class="note">${this.domain ? `No ${this.domain} objects` : 'The catalog is empty'}</p>`;
    }
    return [...new Set(types.map((t) => t.domain))].map((domain) => {
      const own = types.filter((t) => t.domain === domain);
      const open = !this.toggled.has(domain);
      const count = own.reduce((sum, t) => sum + t.count, 0);
      return html`${this.renderNode(domain, domain, count, 0, open)}
      ${open ? own.map((t) => this.renderType(t)) : nothing}`;
    });
  }

  private renderHits(hits: Listing) {
    if (!hits.entities.length) return html`<p class="note">Nothing matches.</p>`;
    return html`${hits.entities.map((entity) => this.renderRow(entity, 0))}
    ${hits.nextCursor !== null ? this.renderMore(0, () => this.runSearch(true)) : nothing}`;
  }

  override render() {
    return html`<div class="top">
        <input
          type="search"
          .value=${this.query}
          placeholder="Search catalog…"
          aria-label="Search catalog"
          autocomplete="off"
          spellcheck="false"
          @input=${this.onInput}
          @keydown=${this.onKeyDown}
        />
      </div>
      ${this.domain
        ? html`<div class="scope">
            <erpl-section-label text=${this.domain}></erpl-section-label>
            <a href=${routePath({ name: 'discover' })} @click=${(event: MouseEvent) => followLink(this, event, { name: 'discover' })}>All domains</a>
          </div>`
        : nothing}
      ${this.error ? html`<p class="error" role="alert">${this.error}</p>` : nothing}
      <nav class="list" aria-label="Catalog" @keydown=${this.onKeyDown}>
        ${this.hits ? this.renderHits(this.hits) : this.renderTree()}
      </nav>`;
  }
}

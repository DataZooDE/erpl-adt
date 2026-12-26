// The left column of Discover: search, and the catalog as a domain → type → subtype tree.
// It asks to open an entity with a navigate event, so any host can use it on its own.
import '../shared/section-label';
import '../shared/type-badge';

import { consume } from '@lit/context';
import { css, html, LitElement, nothing, type TemplateResult } from 'lit';
import { customElement, property, query, state } from 'lit/decorators.js';

import type { CatalogEntity, CatalogObjectSubtypeCount, CatalogObjectTypeCount } from '../../models';
import { routePath, type Route } from '../../shell/router';
import { base } from '../../theme/shared';
import type { CatalogTransport, SearchOptions } from '../../transport/types';
import { emitNavigate, followLink } from '../shared/navigate';
import { transportContext } from '../shared/transport-context';
import { scopeLabel } from '../shared/scope';
import { entityLabel, groupName, SUBTYPED, subtypeName, subtypeOrder, typeCode } from '../shared/types';

const TYPE_PAGE = 100;
const SEARCH_PAGE = 50;
const DEBOUNCE_MS = 150;
/** Pages read at most to show the row of the entity on screen. */
const REVEAL_PAGES = 30;

/** The entities loaded so far for one tree node or for the search. */
interface Listing {
  entities: CatalogEntity[];
  nextCursor: number | null;
  /** Every hit of a search is only a similar spelling. */
  similar?: boolean;
  /** What a tree node is read with. */
  options?: SearchOptions;
  /** Which search the hits answer. */
  run?: number;
}

/** A type the hits can be narrowed to. */
interface Chip {
  objectType: string;
  objectSubtype?: string;
  count: number;
}

/** What the reader did in the tree; it outlives the element, which a change of view discards. */
interface Memory {
  text: string;
  only: Chip | null;
  toggled: Set<string>;
  listings: Map<string, Listing>;
  revision?: number;
}

// Per transport, that is per catalog.
const memories = new WeakMap<CatalogTransport, Memory>();

@customElement('erpl-catalog-explorer')
export class ErplCatalogExplorer extends LitElement {
  @property({ attribute: 'selected-id' }) selectedId: string = '';
  /** Only this domain; empty: all. */
  @property() domain: string = '';
  /** A search to start with; what the user types afterwards is their own. */
  @property() query: string = '';
  /** The entity on screen: its branch opens and its row is marked. */
  @property({ attribute: false }) reveal?: CatalogEntity;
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
  @state() private only: Chip | null = null;
  @state() private chips: Chip[] = [];
  @state() private scope = '';
  @state() private error = '';

  @query('input') private input!: HTMLInputElement;

  private timer: ReturnType<typeof setTimeout> | undefined;
  /** Counts the searches, so that a late answer of an earlier one is dropped. */
  private searches = 0;
  private revealed = '';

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
      .row .line { display: flex; align-items: center; gap: 6px; }
      .line .label { min-width: 0; overflow: hidden; text-overflow: ellipsis; }
      .curated { flex: none; font-size: 10px; font-weight: 600; color: var(--success); }
      .chips { display: flex; flex-wrap: wrap; gap: var(--space-xxs); padding: 0 var(--space-xs) var(--space-xs); }
      .chips button { padding: 1px 8px; border: 1px solid var(--line-strong); border-radius: 999px;
        background: none; color: var(--ink-muted); font: inherit; font-size: var(--text-meta-size); cursor: pointer; }
      .chips button[aria-pressed='true'] { border-color: var(--primary); color: var(--primary); font-weight: 600; }
      .tips { margin: var(--space-xxs) 0; padding-left: var(--space-md); }
      .note { padding: var(--space-xs); color: var(--ink-subtle); }
      .error { padding: var(--space-xs); color: var(--danger); overflow-wrap: anywhere; }
    `,
  ];

  override willUpdate(changed: Map<PropertyKey, unknown>): void {
    if (changed.has('transport')) {
      const memory = this.transport && memories.get(this.transport);
      this.types = undefined;
      this.listings = memory?.listings ?? new Map();
      this.toggled = memory?.toggled ?? new Set();
      this.text = memory?.text ?? '';
      this.only = memory?.only ?? null;
      this.hits = null;
      this.chips = [];
      this.revealed = '';
      this.watch();
      void this.loadTree();
      if (memory && memory.revision !== this.transport?.revision) void this.reread();
    }
    if (changed.has('query') && this.query) this.text = this.query.trim();
    if ((changed.has('transport') || changed.has('domain') || changed.has('query')) && this.text) {
      void this.runSearch();
    }
  }

  override updated(): void {
    if (this.transport) {
      const { text, only, toggled, listings } = this;
      memories.set(this.transport, { text, only, toggled, listings, revision: this.transport.revision });
    }
    const { reveal } = this;
    if (reveal && reveal.id === this.selectedId && this.revealed !== reveal.id && this.types && !this.text) {
      this.revealed = reveal.id;
      void this.open(reveal);
    }
  }

  /** Opens the branch of an entity, reads on until its row is there and scrolls to it. */
  private async open({ id, domain, objectType, objectSubtype }: CatalogEntity): Promise<void> {
    const type = `${domain}/${objectType}`;
    const key = objectSubtype ? `${type}/${objectSubtype}` : type;
    const options = { domain, objectType, ...(objectSubtype && { objectSubtype }) };
    const toggled = new Set(this.toggled).add(type).add(key);
    toggled.delete(domain);
    this.toggled = toggled;
    for (let page = 0; page < REVEAL_PAGES; page++) {
      const listing = this.listings.get(key);
      if (listing?.entities.some((e) => e.id === id) || listing?.nextCursor === null) break;
      await this.loadRows(key, options);
      if (this.listings.get(key) === listing) break;
    }
    await this.updateComplete;
    this.renderRoot.querySelector('[aria-current="page"]')?.scrollIntoView?.({ block: 'nearest' });
  }

  private unwatch?: () => void;

  private watch(): void {
    this.unwatch?.();
    this.unwatch = this.transport?.onInvalidate?.(() => {
      void this.loadTree();
      void this.reread();
      if (this.text) void this.runSearch();
    });
  }

  /** The catalog changed: the rows of the branches that were open are read again. */
  private async reread(): Promise<void> {
    const old = [...this.listings];
    this.listings = new Map();
    await Promise.all(old.map(([key, listing]) => this.loadRows(key, listing.options!)));
  }

  override connectedCallback(): void {
    super.connectedCallback();
    if (this.hasUpdated) this.watch();
  }

  override disconnectedCallback(): void {
    super.disconnectedCallback();
    this.unwatch?.();
    clearTimeout(this.timer);
    this.timer = undefined;
  }

  /** `current` says whether anybody still waits for this work, so also for its failure. */
  private async attempt(work: () => Promise<void>, current: () => boolean = () => true): Promise<void> {
    this.error = '';
    try {
      await work();
    } catch (error) {
      if (current()) this.error = error instanceof Error ? error.message : String(error);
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
        options,
      });
    }, () => transport === this.transport);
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
      this.only = null;
      this.chips = [];
      this.error = '';
      return;
    }
    if (!more) void this.loadChips(run, transport, text);
    await this.attempt(async () => {
      const page = await transport.search(text, {
        domain: this.domain || undefined,
        objectType: this.only?.objectType,
        objectSubtype: this.only?.objectSubtype,
        maxResults: SEARCH_PAGE,
        cursor: before?.nextCursor ?? undefined,
      });
      if (run !== this.searches) return;
      if (!page.hits.length && !before) void this.loadScope(transport);
      this.hits = {
        similar: page.hits.length > 0 && page.hits.every((hit) => hit.similar) && (before?.similar ?? true),
        entities: [...(before?.entities ?? []), ...page.hits.map((hit) => hit.entity)],
        nextCursor: page.hasMore ? page.nextCursor : null,
        run,
      };
    }, () => run === this.searches);
  }

  /** The types among the matches. A server that cannot count them leaves the hits unfiltered. */
  private async loadChips(run: number, transport: CatalogTransport, text: string): Promise<void> {
    try {
      const [types, subtypes] = await Promise.all([transport.objectTypes(text), transport.objectSubtypes(text)]);
      if (run !== this.searches) return;
      const inDomain = <T extends { domain: string }>(rows: T[]) =>
        rows.filter((row) => !this.domain || row.domain === this.domain);
      const chips = new Map<string, Chip>();
      const add = (objectType: string, count: number, objectSubtype?: string) => {
        const code = typeCode(objectType, objectSubtype);
        const chip = chips.get(code) ?? { objectType, objectSubtype, count: 0 };
        chips.set(code, { ...chip, count: chip.count + count });
      };
      // A subtyped type keeps a chip of its own where some hits have no subtype to be found under.
      for (const t of inDomain(types)) {
        const under = subtypes.filter((s) => s.domain === t.domain && s.objectType === t.objectType);
        if (!SUBTYPED.has(t.objectType) || t.count > under.reduce((sum, s) => sum + s.count, 0)) add(t.objectType, t.count);
      }
      for (const s of inDomain(subtypes)) if (SUBTYPED.has(s.objectType)) add(s.objectType, s.count, s.objectSubtype);
      this.chips = [...chips.values()].sort(
        (a, b) => Number(!SUBTYPED.has(a.objectType)) - Number(!SUBTYPED.has(b.objectType)));
    } catch {
      if (run === this.searches) this.chips = [];
    }
  }

  private async loadScope(transport: CatalogTransport): Promise<void> {
    try {
      this.scope = scopeLabel((await transport.stats()).cacheSyncedScope);
    } catch {
      this.scope = '';
    }
  }

  private narrow(chip: Chip | null): void {
    this.only = chip;
    void this.runSearch();
  }

  private onInput(): void {
    this.text = this.input.value.trim();
    this.only = null;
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
      // Never a hit of what was typed before.
      else if (this.hits?.run === this.searches && this.hits.entities[0]) emitNavigate(this, { name: 'entity', id: this.hits.entities[0].id });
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

  /** A hit says its type and whether it is curated; in the tree the node above says the type. */
  private renderRow(entity: CatalogEntity, level: number, hit = false) {
    const route: Route = { name: 'entity', id: entity.id };
    const { title, detail, mono } = entityLabel(entity.technicalName, entity.displayName);
    return html`<a
      class="item row level-${level}"
      data-item
      href=${routePath(route)}
      aria-current=${entity.id === this.selectedId ? 'page' : nothing}
      @click=${(event: MouseEvent) => followLink(this, event, route)}
    >
      <span class="line">
        <span class="label ${mono ? 'mono' : ''}">${title}</span>
        ${hit
          ? html`<erpl-type-badge code=${typeCode(entity.objectType, entity.objectSubtype)}></erpl-type-badge>`
          : nothing}
        ${entity.isCurated ? html`<span class="curated" title="Curated: has business context">Curated</span>` : nothing}
      </span>
      ${detail ? html`<span class="meta" title=${detail}>${detail}</span>` : nothing}
    </a>`;
  }

  private renderMore(level: number, load: () => unknown) {
    return html`<button class="item more level-${level}" data-item @click=${load}>Show more</button>`;
  }

  /** `code`: the type code beside a name that stands for it. */
  private renderNode(key: string, label: string, count: number, level: number, open: boolean, load?: () => unknown,
    code = '') {
    return html`<button
      class="item node level-${level}"
      data-item
      aria-expanded=${String(open)}
      @click=${() => this.toggle(key, load)}
    >
      <span class="name">${label}${code && code !== label ? html` <span class="meta code">${code}</span>` : nothing}</span><span class="meta">${count}</span>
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
    const subtypes = this.subtypes.filter((s) => s.domain === domain && s.objectType === objectType)
      .sort((a, b) => subtypeOrder(objectType, a.objectSubtype, b.objectSubtype));
    // Entities without a subtype sit directly under their type.
    const plain = count > subtypes.reduce((sum, s) => sum + s.count, 0);
    const load = plain ? () => this.loadRows(key, options) : undefined;
    return html`${this.renderNode(key, groupName(objectType), count, 1, open, load, objectType)}
    ${open
      ? html`${subtypes.map((s) => {
          const subKey = `${key}/${s.objectSubtype}`;
          const subOptions = { ...options, objectSubtype: s.objectSubtype };
          const subOpen = this.toggled.has(subKey);
          return html`${this.renderNode(subKey, subtypeName(objectType, s.objectSubtype) ?? s.objectSubtype, s.count, 2, subOpen,
            () => this.loadRows(subKey, subOptions), s.objectSubtype)}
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

  private renderChips() {
    if (this.chips.length < 2 && !this.only) return nothing;
    const same = (a: Chip | null, b: Chip) =>
      a?.objectType === b.objectType && a?.objectSubtype === b.objectSubtype;
    return html`<div class="chips" role="group" aria-label="Narrow to a type">
      <button type="button" aria-pressed=${String(!this.only)} @click=${() => this.narrow(null)}>All</button>
      ${this.chips.map(
        (chip) => html`<button type="button" aria-pressed=${String(same(this.only, chip))}
          @click=${() => this.narrow(chip)}>${typeCode(chip.objectType, chip.objectSubtype)} ${chip.count}</button>`,
      )}
    </div>`;
  }

  private renderNoHits() {
    return html`<div class="note">
      <p>Nothing matches “${this.text}”.</p>
      <ul class="tips">
        <li>Search finds technical names by any part, words of descriptions, business context and field
          texts, and close misspellings.</li>
        <li>Try part of the technical name, fewer words, or another word.</li>
        <li>Or clear the box and browse the tree.</li>
      </ul>
      ${this.scope ? html`<p>Only what was synced is here: ${this.scope}.</p>` : nothing}
    </div>`;
  }

  private renderHits(hits: Listing) {
    return html`${this.renderChips()}
    ${hits.similar ? html`<p class="note">No exact match for “${this.text}”. Similar names:</p>` : nothing}
    ${hits.entities.length ? hits.entities.map((entity) => this.renderRow(entity, 0, true)) : this.renderNoHits()}
    ${hits.nextCursor !== null ? this.renderMore(0, () => this.runSearch(true)) : nothing}`;
  }

  override render() {
    return html`<div class="top">
        <input
          type="search"
          .value=${this.text}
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

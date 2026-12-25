// What catalog_search answered, as it answered it: the same hits, in the same order, under the
// filters of the call. Typing or "Show more" asks again with those filters.
import '../components/shared/section-label';

import { css, html, LitElement, nothing, type PropertyValues } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import { followLink } from '../components/shared/navigate';
import { parseSearchPage, type CatalogEntity } from '../models';
import { isObject, type JsonObject } from '../models/values';
import { routePath } from '../shell/router';
import { base } from '../theme/shared';
import type { CatalogTransport } from '../transport/types';
import { BUTTON_STYLE } from './notice';

const DEBOUNCE_MS = 150;
/** Hits shown before "Show more": the first view of an app stays compact. */
const SHOWN = 10;

/** The filters of a call in words. */
function filters(args: JsonObject): string[] {
  const text = (value: unknown) => (typeof value === 'string' ? value : '');
  return [
    text(args.domain),
    text(args.object_type),
    text(args.subtype) && `subtype ${text(args.subtype)}`,
    args.curated_only === true ? 'curated only' : '',
    typeof args.max_results === 'number' ? `${args.max_results} per page` : '',
  ].filter(Boolean);
}

@customElement('erpl-mcp-results')
export class ErplMcpResults extends LitElement {
  @property({ attribute: false }) transport?: CatalogTransport;
  /** The arguments of the catalog_search call. */
  @property({ attribute: false }) args: JsonObject = {};
  /** Its result; absent: the element asks. */
  @property({ attribute: false }) answer?: JsonObject;

  @state() private asked: JsonObject = {};
  @state() private hits: CatalogEntity[] | null = null;
  @state() private next: number | null = null;
  @state() private failure = '';
  /** The reader asked for more than the first rows. */
  @state() private all = false;
  /** The hits the server marks as curated. */
  private readonly curated = new Set<string>();

  private timer: ReturnType<typeof setTimeout> | undefined;
  private turn = 0;

  static override styles = [
    base,
    css`
      .top { padding: var(--space-md) var(--space-md) var(--space-xs); }
      input { width: 100%; padding: 6px 10px; border: 1px solid var(--line-strong); border-radius: var(--radius-sm);
        background: var(--canvas-bg); color: var(--ink); font: inherit; }
      .filters, .after { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-xs);
        margin-top: var(--space-xs); color: var(--ink-muted); }
      ul { margin: 0; padding: 0 var(--space-xs); list-style: none; }
      a { display: block; padding: 4px var(--space-xs); border-radius: var(--radius-xs); color: var(--ink);
        overflow-wrap: anywhere; }
      a:hover { background: var(--inset-bg); text-decoration: none; }
      a > span { display: block; }
      .after { padding: 0 var(--space-md) var(--space-md); }
      .note { padding: var(--space-xs) var(--space-md); color: var(--ink-subtle); }
      .error { color: var(--danger); overflow-wrap: anywhere; }
    `,
  ];

  protected override willUpdate(changed: PropertyValues): void {
    if (!changed.has('args') && !changed.has('answer')) return;
    this.asked = this.args;
    this.failure = '';
    this.turn++;
    if (this.answer) this.take(this.answer, []);
    else void this.ask();
  }

  private take(data: JsonObject, before: CatalogEntity[]): void {
    const page = parseSearchPage(data);
    if (!before.length) this.all = false;
    this.hits = [...before, ...page.hits.map((hit) => hit.entity)];
    for (const hit of Array.isArray(data.hits) ? data.hits : []) {
      if (isObject(hit) && hit.curated === true) this.curated.add(String(hit.id));
    }
    this.next = page.hasMore ? page.nextCursor : null;
  }

  private async ask(cursor?: number): Promise<void> {
    const transport = this.transport;
    if (!transport) return;
    const turn = ++this.turn;
    const before = cursor === undefined ? [] : (this.hits ?? []);
    this.failure = '';
    try {
      const data = await transport.callTool('catalog_search', { ...this.asked, ...(cursor !== undefined && { cursor }) });
      if (turn === this.turn) this.take(data, before);
    } catch (error) {
      if (turn === this.turn) this.failure = (error as Error).message;
    }
  }

  private onInput(event: Event): void {
    const query = (event.target as HTMLInputElement).value.trim();
    clearTimeout(this.timer);
    this.timer = setTimeout(() => {
      this.asked = { ...this.asked, query };
      void this.ask();
    }, DEBOUNCE_MS);
  }

  private clear(): void {
    this.asked = typeof this.asked.query === 'string' ? { query: this.asked.query } : {};
    void this.ask();
  }

  private renderHit(entity: CatalogEntity, hidden: boolean) {
    const route = { name: 'entity', id: entity.id } as const;
    const named = entity.displayName && entity.displayName !== entity.technicalName;
    const type = [entity.domain, entity.objectType, entity.objectSubtype].filter(Boolean).join(' · ');
    const curated = this.curated.has(entity.id) || entity.isCurated;
    return html`<li ?hidden=${hidden}><a data-item href=${routePath(route)}
      @click=${(event: MouseEvent) => followLink(this, event, route)}>
      <span class="mono">${entity.technicalName}</span>
      ${named ? html`<span>${entity.displayName}</span>` : nothing}
      <span class="meta">${type}${curated ? ' · curated' : ''}</span>
    </a></li>`;
  }

  /** First what is here already, then the next page. */
  private more(): void {
    if (this.all && this.next !== null) void this.ask(this.next);
    else this.all = true;
  }

  override render() {
    const words = filters(this.asked);
    const hits = this.hits;
    // Not worth a button for one or two rows.
    const hidden = !this.all && !!hits && hits.length > SHOWN + 2;
    return html`<div class="top">
        <input type="search" aria-label="Search catalog" placeholder="Search catalog…" autocomplete="off"
          spellcheck="false" .value=${typeof this.args.query === 'string' ? this.args.query : ''} @input=${this.onInput} />
        ${words.length
          ? html`<div class="filters"><span>Filtered: ${words.join(' · ')}</span>
              <button type="button" class="clear" style=${BUTTON_STYLE} @click=${this.clear}>Clear filters</button></div>`
          : nothing}
      </div>
      ${this.failure
        ? html`<div class="after" role="alert"><span class="error">${this.failure}</span>
            <button type="button" style=${BUTTON_STYLE} @click=${() => void this.ask()}>Retry</button></div>`
        : html`${hits
            ? hits.length
              ? html`<ul data-own-paging>${hits.map((entity, i) => this.renderHit(entity, hidden && i >= SHOWN))}</ul>`
              : html`<p class="note">Nothing matches.</p>`
            : html`<p class="note">Loading…</p>`}
          <div class="after">
            ${hidden || this.next !== null
              ? html`<button type="button" style=${BUTTON_STYLE} @click=${this.more}>Show more</button>`
              : nothing}
            <button type="button" style=${BUTTON_STYLE}
              @click=${() => this.dispatchEvent(new CustomEvent('browse'))}>Browse by type</button>
          </div>`}`;
  }
}

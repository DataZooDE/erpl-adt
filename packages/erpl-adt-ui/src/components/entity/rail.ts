// The right column of an entity: where it comes from and what it is connected to.
import { consume } from '@lit/context';
import { css, html, LitElement, nothing, type PropertyValues, type TemplateResult } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import { routePath, type Route } from '../../shell/router';
import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import '../lineage';
import { neighbors, type Relation } from '../shared/edges';
import { errorMessage } from '../shared/error-message';
import '../shared/kv-table';
import type { KvEntry } from '../shared/kv-table';
import { followLink } from '../shared/navigate';
import '../shared/section-label';
import { transportContext } from '../shared/transport-context';
import { matches, missingSubtypes, related, type Related } from '../shared/related';
import '../shared/type-badge';
import { downstream, downstreamRows, edgeRows, provenance, type RailRow } from './rail-content';
import { allEdges } from '../shared/edges';

const PAGE = 500;
const DEPTH = 3;
/** Hops of the lineage thumbnail. */
const THUMBNAIL_DEPTH = 2;
/** Rows of a section before "Show all". */
const FIRST = 20;
/** Longer lists get a filter box. */
const FILTERED = 8;

type Section = 'provenance' | 'depends-on' | 'used-by' | 'downstream' | 'drivers';

interface Loaded {
  provenance?: KvEntry[];
  'depends-on'?: Related[];
  'used-by'?: Related[];
  downstream?: ReturnType<typeof downstream>;
  drivers?: RailRow[];
}

@customElement('erpl-entity-rail')
export class ErplEntityRail extends LitElement {
  @property({ attribute: 'entity-id' }) entityId: string = '';
  /** Without the thumbnail: an MCP app has nowhere to lead from it. */
  @property({ type: Boolean, attribute: 'no-lineage' }) noLineage = false;
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;

  /** Sections appear as they arrive. */
  @state() private loaded: Loaded = {};
  @state() private failures: Partial<Record<Section, string>> = {};
  @state() private expanded = new Set<Section>();
  /** The data flow goes on behind what DOWNSTREAM shows. */
  @state() private truncated = false;

  /** The thumbnail has something to show; until then its block stays out of sight. */
  @state() private pictured = false;
  /** Subtypes of ends the server named by type only. */
  @state() private subtypes = new Map<string, string>();
  @state() private filters: Partial<Record<Section, string>> = {};

  private request = 0;

  static override styles = [
    base,
    css`
      :host { display: flex; flex-direction: column; gap: var(--space-sm); min-width: 0; }
      section { --kv-key-width: 80px; padding: var(--space-sm); border: 1px solid var(--line);
        border-radius: var(--radius-md); }
      erpl-section-label { margin-bottom: var(--space-xs); }
      ul { margin: 0; padding: 0; list-style: none; }
      li { padding: 3px 0; overflow-wrap: anywhere; }
      li + li { border-top: 1px solid var(--line); }
      .line { display: flex; justify-content: space-between; align-items: baseline; gap: var(--space-xs); }
      .name { min-width: 0; }
      .unsure { font-style: italic; }
      .what { flex: none; font-size: var(--text-meta-size); color: var(--ink-subtle); }
      .formula .line { display: block; }
      .formula .what { display: block; font-family: var(--font-mono); }
      .error { color: var(--danger); overflow-wrap: anywhere; }
      button { margin-top: var(--space-xs); padding: 0; border: 0; background: none; color: var(--primary);
        font: inherit; cursor: pointer; }
      button:hover { text-decoration: underline; }
      .name erpl-type-badge, li erpl-type-badge { margin-left: 6px; }
      input { width: 100%; margin-bottom: var(--space-xxs); padding: 3px 8px; border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm); background: var(--canvas-bg); color: var(--ink); font: inherit; }
      .who { min-width: 0; }
      .pointer { margin: var(--space-xxs) 0 0; }
    `,
  ];

  protected override willUpdate(changed: PropertyValues): void {
    if (changed.has('entityId') || changed.has('transport')) this.load();
  }

  private load(): void {
    const request = ++this.request;
    this.loaded = {};
    this.failures = {};
    this.expanded = new Set();
    this.truncated = false;
    this.pictured = false;
    this.filters = {};
    this.subtypes = new Map();
    const { transport, entityId: id } = this;
    if (!transport || !id) return;

    const fetch = async <K extends Section>(section: K, work: () => Promise<Loaded[K]>) => {
      try {
        const value = await work();
        if (request === this.request) this.loaded = { ...this.loaded, [section]: value };
      } catch (error) {
        const message = errorMessage(error);
        if (request === this.request) this.failures = { ...this.failures, [section]: message };
      }
    };

    void fetch('provenance', async () => provenance(await transport.callTool('catalog_get', { id, sections: ['all'] })));
    // Both sections read both directions: which end depends is a matter of the edge kind.
    const edges = Promise.all([
      allEdges((cursor) => transport.edgesFrom(id, { maxResults: PAGE, cursor })),
      allEdges((cursor) => transport.whereUsed(id, { maxResults: PAGE, cursor })),
    ]);
    const typed = async (rows: Related[]) => {
      const found = await missingSubtypes(transport, rows);
      if (request === this.request && found.size) this.subtypes = new Map([...this.subtypes, ...found]);
    };
    const listed = async (relation: Relation) => {
      const rows = related(neighbors(relation, ...(await edges)));
      void typed(rows);
      return rows;
    };
    void fetch('depends-on', () => listed('depends-on'));
    void fetch('used-by', () => listed('used-by'));
    void fetch('downstream', async () => {
      const lineage = await transport.lineage(id, { maxDepth: DEPTH });
      if (request === this.request) this.truncated = lineage.truncated;
      const found = downstream(lineage.chain, id);
      void typed(found.rows);
      return found;
    });
    void fetch('drivers', async () =>
      (await transport.driverTree(id))
        .filter((field) => field.formula)
        .map((field) => ({ id: null, name: field.name, what: field.formula, mono: true })));
  }

  private renderRow(row: RailRow) {
    const route: Route | null = row.id === null ? null : { name: 'entity', id: row.id };
    const name = route
      ? html`<a class="name mono" href=${routePath(route)}
          @click=${(event: MouseEvent) => followLink(this, event, route)}>${row.name}</a>`
      : html`<span class="name mono ${row.mono ? '' : 'muted'} ${row.unsure ? 'unsure' : ''}">${row.name}</span>`;
    return html`<li class=${row.mono ? 'formula' : ''}>
      <div class="line"><span class="who">${name} ${row.code
        ? html`<erpl-type-badge code=${row.code}></erpl-type-badge>`
        : nothing}</span><span class="what">${row.what}</span></div>
      ${row.title ? html`<div class="meta">${row.title}</div>` : nothing}
    </li>`;
  }

  private renderList(section: Section, rows: RailRow[]) {
    if (!rows.length) return html`<p class="muted">None</p>`;
    const all = this.expanded.has(section) || rows.length <= FIRST;
    return html`<ul>${(all ? rows : rows.slice(0, FIRST)).map((row) => this.renderRow(row))}</ul>
      ${all
        ? nothing
        : html`<button @click=${() => (this.expanded = new Set(this.expanded).add(section))}>
            Show all ${rows.length}</button>`}`;
  }

  /** A list of related objects, with a filter box when it is long. */
  private renderRelated(section: Section, label: string, list: Related[], rows: (of: Related[]) => RailRow[]) {
    const needle = this.filters[section] ?? '';
    const found = needle ? list.filter((row) => matches(row, this.subtypes, needle)) : list;
    return html`${list.length > FILTERED
        ? html`<input type="search" aria-label="Filter ${label}" placeholder="Filter ${list.length} by name or type"
            .value=${needle} @input=${(event: Event) =>
              (this.filters = { ...this.filters, [section]: (event.target as HTMLInputElement).value })} />`
        : nothing}
      ${list.length && !found.length ? html`<p class="muted">No match</p>` : this.renderList(section, rows(found))}`;
  }

  private renderSection<T>(section: Section, label: string, value: T | undefined, body: (value: T) => unknown) {
    const failure = this.failures[section];
    return html`<section data-section=${section}>
      <erpl-section-label text=${label}></erpl-section-label>
      ${failure !== undefined
        ? html`<p class="error" role="alert">Could not load: ${failure}</p>`
        : value === undefined
          ? html`<p class="muted">Loading…</p>`
          : body(value)}
    </section>`;
  }

  private renderEdges(section: 'depends-on' | 'used-by', label: string): TemplateResult {
    return this.renderSection(section, label, this.loaded[section], (list) =>
      this.renderRelated(section, label, list, (of) => edgeRows(of, this.subtypes)));
  }

  private renderDownstream() {
    const users = this.loaded['used-by']?.length ?? 0;
    return this.renderSection('downstream', 'Downstream', this.loaded.downstream, (found) =>
      html`${this.renderRelated('downstream', 'Downstream', found.rows, (rows) =>
        downstreamRows({ rows, hops: found.hops }, this.subtypes))}
      ${this.truncated ? html`<p class="meta">The data flow continues beyond ${DEPTH} hops.</p>` : nothing}
      ${!found.rows.length && users
        ? html`<p class="meta pointer">No data flows on from here; see Used by (${users}) above.</p>`
        : nothing}`);
  }

  override render() {
    if (!this.entityId || !this.transport) return nothing;
    const drivers = this.loaded.drivers?.length || this.failures.drivers !== undefined;
    return html`${this.renderSection('provenance', 'Provenance', this.loaded.provenance, (entries) =>
        html`<erpl-kv-table .entries=${entries}></erpl-kv-table>`)}
      ${this.noLineage
        ? nothing
        : html`<section data-section="lineage" ?hidden=${!this.pictured}>
            ${this.pictured ? html`<erpl-section-label text="Lineage"></erpl-section-label>` : nothing}
            <erpl-lineage-graph thumbnail entity-id=${this.entityId} direction="both" depth=${THUMBNAIL_DEPTH}
              .transport=${this.transport}
              @erpl-graph-state=${(event: CustomEvent<string>) => (this.pictured = event.detail === 'ready')}
            ></erpl-lineage-graph>
          </section>`}
      ${this.renderEdges('depends-on', 'Depends on')} ${this.renderEdges('used-by', 'Used by')}
      ${this.renderDownstream()}
      ${drivers
        ? this.renderSection('drivers', 'Drivers', this.loaded.drivers, (rows) => this.renderList('drivers', rows))
        : nothing}`;
  }
}

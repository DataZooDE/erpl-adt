// The right column of an entity: where it comes from and what it is connected to.
import { consume } from '@lit/context';
import { css, html, LitElement, nothing, type PropertyValues, type TemplateResult } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import { routePath, type Route } from '../../shell/router';
import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import '../lineage';
import { neighbors, type Relation } from '../shared/edges';
import '../shared/kv-table';
import type { KvEntry } from '../shared/kv-table';
import { followLink } from '../shared/navigate';
import '../shared/section-label';
import { transportContext } from '../shared/transport-context';
import { allEdges, downstreamRows, edgeRows, provenance, type RailRow } from './rail-content';

const PAGE = 500;
const DEPTH = 3;
/** Hops of the lineage thumbnail. */
const THUMBNAIL_DEPTH = 2;
/** Rows of a section before "Show all". */
const FIRST = 20;

type Section = 'provenance' | 'depends-on' | 'used-by' | 'downstream' | 'drivers';

interface Loaded {
  provenance?: KvEntry[];
  'depends-on'?: RailRow[];
  'used-by'?: RailRow[];
  downstream?: RailRow[];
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
    const { transport, entityId: id } = this;
    if (!transport || !id) return;

    const fetch = async <K extends Section>(section: K, work: () => Promise<Loaded[K]>) => {
      try {
        const value = await work();
        if (request === this.request) this.loaded = { ...this.loaded, [section]: value };
      } catch (error) {
        const message = error instanceof Error ? error.message : String(error);
        if (request === this.request) this.failures = { ...this.failures, [section]: message };
      }
    };

    void fetch('provenance', async () => provenance(await transport.callTool('catalog_get', { id, sections: ['all'] })));
    // Both sections read both directions: which end depends is a matter of the edge kind.
    const edges = Promise.all([
      allEdges((cursor) => transport.edgesFrom(id, { maxResults: PAGE, cursor })),
      allEdges((cursor) => transport.whereUsed(id, { maxResults: PAGE, cursor })),
    ]);
    const related = async (relation: Relation) => edgeRows(neighbors(relation, ...(await edges)));
    void fetch('depends-on', () => related('depends-on'));
    void fetch('used-by', () => related('used-by'));
    void fetch('downstream', async () => {
      const lineage = await transport.lineage(id, { maxDepth: DEPTH });
      if (request === this.request) this.truncated = lineage.truncated;
      return downstreamRows(lineage.chain, id);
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
      <div class="line">${name}<span class="what">${row.what}</span></div>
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

  private renderRows(section: Exclude<Section, 'provenance'>, label: string): TemplateResult {
    return this.renderSection(section, label, this.loaded[section], (rows) => this.renderList(section, rows));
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
      ${this.renderRows('depends-on', 'Depends on')} ${this.renderRows('used-by', 'Used by')}
      ${this.renderSection('downstream', 'Downstream', this.loaded.downstream, (rows) =>
        html`${this.renderList('downstream', rows)}
          ${this.truncated ? html`<p class="meta">The data flow continues beyond ${DEPTH} hops.</p>` : nothing}`)}
      ${drivers ? this.renderRows('drivers', 'Drivers') : nothing}`;
  }
}

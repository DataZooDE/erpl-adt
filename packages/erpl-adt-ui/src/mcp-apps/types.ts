// What catalog_object_types and catalog_object_subtypes answered: a list of types with their
// counts. Choosing one shows its entities.
import '../components/shared/section-label';

import { css, html, LitElement, nothing, type PropertyValues } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import { parseObjectSubtypes, parseObjectTypes } from '../models';
import type { JsonObject } from '../models/values';
import { base } from '../theme/shared';
import type { CatalogTransport } from '../transport/types';
import { BUTTON_STYLE } from './notice';

export interface TypeRow {
  domain: string;
  objectType: string;
  objectSubtype?: string;
  count: number;
}

@customElement('erpl-mcp-types')
export class ErplMcpTypes extends LitElement {
  @property({ attribute: false }) transport?: CatalogTransport;
  /** The arguments of the tool call: a query narrows the counts. */
  @property({ attribute: false }) args: JsonObject = {};
  /** Its result; absent: the element asks for the types. */
  @property({ attribute: false }) answer?: JsonObject;

  @state() private rows?: TypeRow[];
  @state() private failure = '';

  static override styles = [
    base,
    css`
      :host { padding: var(--space-sm) var(--space-md) var(--space-md); }
      .note { color: var(--ink-muted); overflow-wrap: anywhere; }
      erpl-section-label { padding: var(--space-sm) 0 var(--space-xxs); border-bottom: 1px solid var(--line); }
      button.type { display: flex; justify-content: space-between; gap: var(--space-sm); width: 100%;
        padding: 4px var(--space-xs); border: 0; background: none; color: var(--ink); font: inherit;
        text-align: left; cursor: pointer; }
      button.type:hover { background: var(--inset-bg); }
      .error { color: var(--danger); }
    `,
  ];

  protected override willUpdate(changed: PropertyValues): void {
    if (changed.has('answer') || changed.has('args')) void this.load();
  }

  private async load(): Promise<void> {
    this.failure = '';
    try {
      const query = typeof this.args.query === 'string' ? this.args.query : undefined;
      const data = this.answer ?? (await this.transport?.callTool('catalog_object_types', query ? { query } : {}));
      if (!data) return;
      this.rows = 'subtypes' in data ? parseObjectSubtypes(data) : parseObjectTypes(data);
    } catch (error) {
      this.failure = (error as Error).message;
    }
  }

  private pick(row: TypeRow): void {
    this.dispatchEvent(new CustomEvent<TypeRow>('pick', { detail: row }));
  }

  override render() {
    if (this.failure) {
      return html`<p role="alert" class="error">${this.failure}</p>
        <button type="button" style=${BUTTON_STYLE} @click=${() => void this.load()}>Retry</button>`;
    }
    const rows = this.rows;
    if (!rows) return html`<p class="note">Loading…</p>`;
    const query = typeof this.args.query === 'string' ? this.args.query : '';
    return html`${query ? html`<p class="note">Object types matching “${query}”</p>` : nothing}
      ${rows.length ? nothing : html`<p class="note">${query ? 'Nothing matches.' : 'The catalog is empty'}</p>`}
      ${[...new Set(rows.map((row) => row.domain))].map(
        (domain) => html`<erpl-section-label text=${domain}></erpl-section-label>
          ${rows.filter((row) => row.domain === domain).map(
            (row) => html`<button type="button" class="type" @click=${() => this.pick(row)}>
              <span>${row.objectSubtype ? `${row.objectType} ${row.objectSubtype}` : row.objectType}</span>
              <span class="meta">${row.count}</span>
            </button>`,
          )}`,
      )}`;
  }
}

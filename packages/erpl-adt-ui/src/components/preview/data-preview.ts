// The "Data preview" section of an object page: the first rows, read live from SAP on request.
// Needs a server with the adt_data_preview tool (`catalog webui --live`).
import { consume } from '@lit/context';
import { css, html, LitElement, nothing, type PropertyValues } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import type { CatalogEntity } from '../../models';
import { parsePreview, previewKind, type DataPreview, type PreviewKind } from '../../models/preview';
import { base, capsLabel } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import { errorMessage } from '../shared/error-message';
import '../shared/section-label';
import { transportContext } from '../shared/transport-context';

const TOOL = 'adt_data_preview';
const ROW_COUNTS = [10, 100, 500, 1000];

/** The parts of a kind, the usual one first. */
const PARTS: Partial<Record<PreviewKind, [value: string, label: string][]>> = {
  adso: [['', 'Active data'], ['inbound', 'Inbound data'], ['changelog', 'Change log']],
  infoobject: [['', 'Attributes'], ['time-dependent', 'Time-dependent'], ['texts', 'Texts']],
};

@customElement('erpl-data-preview')
export class ErplDataPreview extends LitElement {
  @property({ attribute: false }) entity?: CatalogEntity;
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;

  /** Undefined until the server has said whether it can. */
  @state() private available?: boolean;
  @state() private loading = false;
  @state() private failure = '';
  @state() private data?: DataPreview;
  @state() private rowCount = 100;
  @state() private selected = '';

  private request = 0;

  static override styles = [
    base,
    capsLabel,
    css`
      erpl-section-label { display: block; padding-bottom: var(--space-xs); border-bottom: 1px solid var(--line);
        margin-bottom: var(--space-xs); }
      .bar { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-xs); margin-bottom: var(--space-xs); }
      button, select { height: 28px; padding: 0 var(--space-sm); border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm); background: var(--canvas-bg); color: var(--ink); font: inherit; cursor: pointer; }
      button:hover:enabled { background: var(--inset-bg); }
      button:disabled { cursor: default; color: var(--ink-subtle); }
      .scroll { max-height: 420px; overflow: auto; border: 1px solid var(--line); border-radius: var(--radius-sm); }
      table { border-collapse: collapse; width: 100%; white-space: pre; }
      th, td { padding: 4px var(--space-sm); text-align: left; border-bottom: 1px solid var(--line);
        max-width: 40ch; overflow: hidden; text-overflow: ellipsis; }
      th { position: sticky; top: 0; background: var(--inset-bg); font-weight: 600; }
    `,
  ];

  protected override willUpdate(changed: PropertyValues): void {
    const other = changed.has('entity') &&
      (changed.get('entity') as CatalogEntity | undefined)?.id !== this.entity?.id;
    if (!other && !changed.has('transport')) return;
    this.request += 1;
    this.data = undefined;
    this.failure = '';
    this.loading = false;
    this.selected = '';
    void this.check();
  }

  private async check(): Promise<void> {
    this.available = undefined;
    const transport = this.transport;
    let names: string[] = [];
    try {
      names = (await transport?.toolArguments?.(TOOL)) ?? [];
    } catch {
      // Not offered, as far as the reader is concerned.
    }
    if (transport === this.transport) this.available = names.length > 0;
  }

  private async load(): Promise<void> {
    const entity = this.entity;
    const kind = entity && previewKind(entity);
    if (!entity || !kind || !this.transport) return;
    const request = ++this.request;
    this.loading = true;
    this.failure = '';
    try {
      const answer = await this.transport.callTool(TOOL, {
        object: entity.technicalName,
        object_type: kind,
        part: (kind === 'datasource' ? entity.bw?.rsds?.sourceSystem : this.selected) || undefined,
        rows: this.rowCount,
        format: 'json',
      });
      if (request !== this.request) return;
      this.data = parsePreview(answer);
    } catch (error) {
      if (request !== this.request) return;
      this.data = undefined;
      this.failure = errorMessage(error);
    }
    this.loading = false;
  }

  private choose(event: Event, apply: (value: string) => void): void {
    apply((event.target as HTMLSelectElement).value);
    if (this.data || this.failure || this.loading) void this.load();
  }

  private renderBar(kind: PreviewKind) {
    const parts = PARTS[kind];
    return html`<div class="bar">
      ${parts
        ? html`<select aria-label="Which data" @change=${(e: Event) => this.choose(e, (v) => (this.selected = v))}>
            ${parts.map(([value, label]) => html`<option value=${value} ?selected=${value === this.selected}>${label}</option>`)}
          </select>`
        : nothing}
      <select aria-label="Rows" @change=${(e: Event) => this.choose(e, (v) => (this.rowCount = Number(v)))}>
        ${ROW_COUNTS.map((n) => html`<option value=${n} ?selected=${n === this.rowCount}>${n} rows</option>`)}
      </select>
      <button ?disabled=${this.loading} @click=${() => void this.load()}>
        ${this.data || this.failure ? 'Refresh' : 'Load preview'}
      </button>
      ${this.loading ? html`<span class="muted" role="status">Reading from SAP…</span>` : nothing}
    </div>`;
  }

  private renderData(data: DataPreview) {
    const count = `${data.rows.length} ${data.rows.length === 1 ? 'row' : 'rows'}`;
    return html`<p class="meta">
        ${count} from <span class="mono">${data.table}</span> (${data.what})${data.limitReached
          ? ', the limit: there may be more'
          : ''}${data.system ? ` · live from ${data.system}` : ''}
      </p>
      ${data.notes.map((note) => html`<p class="meta">${note}</p>`)}
      ${data.rows.length === 0
        ? html`<p class="muted">The table has no rows.</p>`
        : html`<div class="scroll" tabindex="0" aria-label="Preview rows">
            <table class="mono">
              <thead>
                <tr>${data.columns.map((c) => html`<th title=${c.description ?? ''}>${c.name}</th>`)}</tr>
              </thead>
              <tbody>
                ${data.rows.map((row) => html`<tr>${row.map((cell) => html`<td title=${cell}>${cell}</td>`)}</tr>`)}
              </tbody>
            </table>
          </div>`}`;
  }

  override render() {
    const kind = this.entity && previewKind(this.entity);
    if (!kind) return nothing;
    return html`<section>
      <erpl-section-label text="Data preview"></erpl-section-label>
      ${this.available === undefined
        ? nothing
        : !this.available
          ? html`<p class="muted">Data preview needs a live SAP connection. Start the server with
              <span class="mono">erpl-adt catalog webui &lt;catalog&gt; --live</span> and your connection
              flags or profile.</p>`
          : html`${this.renderBar(kind)}
              ${this.failure ? html`<p role="alert">Could not read the data: ${this.failure}</p>` : nothing}
              ${this.data ? this.renderData(this.data) : nothing}`}
    </section>`;
  }
}

// "Run query" on a BW query's page: the variables to fill, and the result table. It only works
// when the server offers `bw_run_query` (`erpl-adt catalog webui --live`).
import { css, html, LitElement, nothing, type PropertyValues } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import type { BwQueryVariable } from '../../models';
import { boolean, integer, rows, text, type JsonObject } from '../../models/values';
import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import '../shared/section-label';

const TOOL = 'bw_run_query';
const MAX_ROWS = 1000;
const NUMERIC = /^(U?(TINY|SMALL|BIG|HUGE)?INT(EGER)?|FLOAT|DOUBLE|DECIMAL.*)$/;

interface Table {
  columns: { name: string; id: string; numeric: boolean }[];
  rows: unknown[][];
  truncated: boolean;
}

function parseTable(data: JsonObject): Table {
  return {
    columns: rows(data.columns).map((c) => ({ name: text(c.name) ?? '', id: text(c.id) ?? '', numeric: NUMERIC.test(text(c.type) ?? '') })),
    rows: Array.isArray(data.rows) ? (data.rows.filter(Array.isArray) as unknown[][]) : [],
    truncated: boolean(data.truncated) ?? false,
  };
}

const mandatory = (v: BwQueryVariable) => v.inputType?.startsWith('Mandatory') ?? false;

@customElement('erpl-bw-run-query')
export class ErplBwRunQuery extends LitElement {
  @property() query = '';
  @property({ attribute: false }) variables: BwQueryVariable[] = [];
  @property({ attribute: false }) transport?: CatalogTransport;

  /** Undefined while the server is asked. */
  @state() private live?: boolean;
  @state() private typed = new Map<string, string>();
  @state() private running = false;
  @state() private failure = '';
  @state() private result?: Table;

  private request = 0;

  static override styles = [
    base,
    css`
      :host { display: block; margin-bottom: var(--space-section-gap); }
      erpl-section-label { display: block; padding-bottom: var(--space-xs); border-bottom: 1px solid var(--line);
        margin-bottom: var(--space-xs); }
      form { display: grid; gap: var(--space-xs); justify-items: start; }
      label { display: grid; grid-template-columns: minmax(12ch, 24ch) minmax(12ch, 32ch); gap: var(--space-sm);
        align-items: center; }
      input { height: 28px; padding: 0 var(--space-xs); border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm); background: var(--canvas-bg); color: var(--ink); font: inherit; }
      button { height: 28px; padding: 0 var(--space-md, 16px); border: 1px solid var(--primary);
        border-radius: var(--radius-sm); background: var(--primary); color: var(--on-primary); font: inherit;
        cursor: pointer; }
      button:disabled { opacity: 0.6; cursor: progress; }
      [role='alert'] { color: var(--danger); white-space: pre-wrap; overflow-wrap: anywhere; }
      .scroll { max-height: 420px; overflow: auto; margin-top: var(--space-xs); }
      table { border-collapse: collapse; min-width: 100%; }
      th, td { padding: 4px var(--space-sm) 4px 0; border-bottom: 1px solid var(--line); text-align: left;
        white-space: nowrap; }
      th { position: sticky; top: 0; background: var(--canvas-bg); }
      .numeric { text-align: right; font-variant-numeric: tabular-nums; }
    `,
  ];

  protected override willUpdate(changed: PropertyValues): void {
    if (changed.has('query')) {
      this.request++;
      this.typed = new Map();
      this.running = false;
      this.failure = '';
      this.result = undefined;
    }
    if (changed.has('transport')) void this.ask();
  }

  private async ask(): Promise<void> {
    this.live = undefined;
    const transport = this.transport;
    let offered: string[] = [];
    try {
      offered = (await transport?.toolArguments?.(TOOL)) ?? [];
    } catch {
      // a host that cannot list tools cannot run queries either
    }
    if (transport === this.transport) this.live = offered.length > 0;
  }

  private get inputs(): BwQueryVariable[] {
    return this.variables.filter((v) => v.readyForInput);
  }

  private value(variable: BwQueryVariable): string {
    return this.typed.get(variable.name) ?? variable.input;
  }

  private async run(event: Event): Promise<void> {
    event.preventDefault();
    if (!this.transport || this.running) return;
    const variables = this.inputs.flatMap((v) =>
      this.value(v).split(';').map((value) => value.trim()).filter(Boolean)
        .map((value) => `${v.name}=${value}`));
    const request = ++this.request;
    this.running = true;
    this.failure = '';
    this.result = undefined;
    try {
      const data = await this.transport.callTool(TOOL, {
        query: this.query,
        variables: variables.length ? variables : undefined,
        max_rows: MAX_ROWS,
      });
      if (request === this.request) this.result = parseTable(data);
    } catch (error) {
      if (request === this.request) this.failure = error instanceof Error ? error.message : String(error);
    }
    if (request === this.request) this.running = false;
  }

  private field(v: BwQueryVariable) {
    return html`<label>
      <span><span class="mono">${v.name}</span>${mandatory(v) ? html` <abbr title="mandatory">*</abbr>` : nothing}
        ${v.description ? html`<span class="meta">${v.description}</span>` : nothing}</span>
      <input
        name=${v.name}
        ?required=${mandatory(v) && v.inputType !== 'MandatoryWithInitial'}
        placeholder=${v.represents === 'Interval' ? 'low..high' : ''}
        .value=${this.value(v)}
        @input=${(event: Event) => {
          this.typed = new Map(this.typed).set(v.name, (event.target as HTMLInputElement).value);
        }}
      />
    </label>`;
  }

  private table(result: Table) {
    if (!result.rows.length) return html`<p class="muted" role="status">The query returned no data.</p>`;
    const count = integer(result.rows.length) ?? 0;
    return html`<p class="meta" role="status">
        ${result.truncated ? `Showing the first ${count} rows.` : `${count} ${count === 1 ? 'row' : 'rows'}.`}
      </p>
      <div class="scroll">
        <table>
          <thead><tr>${result.columns.map((c) => html`<th class=${c.numeric ? 'numeric' : ''} title=${c.id || nothing}>${c.name}</th>`)}</tr></thead>
          <tbody>${result.rows.map((row) => html`<tr>${result.columns.map(
            (c, i) => html`<td class=${c.numeric ? 'numeric' : ''}>${row[i] ?? ''}</td>`)}</tr>`)}</tbody>
        </table>
      </div>`;
  }

  private body() {
    if (this.live === undefined) return nothing;
    if (!this.live) {
      return html`<p class="muted">Not connected to SAP. Start
        <span class="mono">erpl-adt catalog webui --live</span> to run this query.</p>`;
    }
    return html`<form @submit=${(event: Event) => void this.run(event)}>
        ${this.inputs.map((v) => this.field(v))}
        ${this.inputs.length
          ? html`<span class="meta">Values in SAP's internal format (date YYYYMMDD); several with “;”.</span>`
          : nothing}
        <button type="submit" ?disabled=${this.running}>${this.running ? 'Running…' : 'Run'}</button>
      </form>
      ${this.failure ? html`<p role="alert">${this.failure}</p>` : nothing}
      ${this.result ? this.table(this.result) : nothing}`;
  }

  override render() {
    return html`<section data-block="run-query">
      <erpl-section-label text="Run query"></erpl-section-label>
      ${this.body()}
    </section>`;
  }
}

// What one arrow of the lineage graph stands for: the target fields with their source fields and
// the rule behind each, a DTP's settings, or why there is no field table. A field row starts the
// trace of that field.
import { consume } from '@lit/context';
import { css, html, LitElement, nothing, type PropertyValues } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import { ruleWord, RULE_SIGNS, type FieldMappingRow, type LineageEdgeDetail, type Routine } from '../../models';
import { humanize } from '../../models/values';
import { routePath, type Route } from '../../shell/router';
import { base, capsLabel } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import { errorMessage } from '../shared/error-message';
import { emitNavigate, followLink } from '../shared/navigate';
import { transportContext } from '../shared/transport-context';
import { entityLabel } from '../shared/types';

export const EDGE_CLOSE_EVENT = 'erpl-edge-close';
/** Asks the graph to show another arrow, e.g. the transformation behind a DTP. */
export const EDGE_OPEN_EVENT = 'erpl-edge-open';

export interface EdgeRef {
  fromId: string;
  toId: string;
}

const name = (technicalName: string, displayName: string) => entityLabel(technicalName, displayName).title;

/** The field route a row leads to: the trace of the target field in the target object. */
export const traceRoute = (id: string, field: string): Route => ({ name: 'relate', id, lens: 'fields', field });

@customElement('erpl-edge-panel')
export class ErplEdgePanel extends LitElement {
  @property({ attribute: 'from-id' }) fromId = '';
  @property({ attribute: 'to-id' }) toId = '';
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;

  @state() private detail?: LineageEdgeDetail;
  @state() private failure = '';
  private request = 0;

  static override styles = [
    base,
    capsLabel,
    css`
      :host { display: block; min-width: 0; }
      header { display: flex; align-items: flex-start; gap: var(--space-xs); }
      h3 { flex: 1; margin: 0; font-size: var(--text-page-title-size); font-weight: 600; overflow-wrap: anywhere; }
      .close { flex: none; width: 28px; height: 28px; border: 1px solid var(--line-strong); border-radius: var(--radius-sm);
        background: var(--canvas-bg); color: var(--ink); font: inherit; cursor: pointer; }
      .close:hover { background: var(--inset-bg); }
      .ends { margin: var(--space-xxs) 0 var(--space-sm); color: var(--ink-muted); overflow-wrap: anywhere; }
      .ends .type { color: var(--ink-subtle); font-size: var(--text-meta-size); }
      section { margin-top: var(--space-sm); }
      .label { margin-bottom: var(--space-xxs); }
      table { width: 100%; border-collapse: collapse; table-layout: fixed; }
      th { text-align: left; font-weight: 600; color: var(--ink-muted); font-size: var(--text-meta-size);
        padding: 4px 6px 4px 0; border-bottom: 1px solid var(--line); }
      td { padding: 5px 6px 5px 0; vertical-align: top; border-bottom: 1px solid var(--line); overflow-wrap: anywhere; }
      tr.field { cursor: pointer; }
      tr.field:hover, tr.field:focus-within { background: var(--inset-bg); }
      tr.field button.trace { all: unset; cursor: pointer; color: var(--primary); font-family: var(--font-mono);
        font-size: var(--text-mono-size); overflow-wrap: anywhere; }
      tr.field button.trace:focus-visible { outline: 2px solid var(--primary); outline-offset: 2px; border-radius: 2px; }
      .sign { display: inline-block; min-width: 1.4em; padding: 0 3px; margin-right: 4px; border: 1px solid var(--line-strong);
        border-radius: var(--radius-xs); text-align: center; font-family: var(--font-mono); font-size: var(--text-meta-size); }
      .changes .sign { border-color: var(--primary); color: var(--primary); font-weight: 700; }
      .rule-detail { margin-top: 2px; }
      pre { margin: var(--space-xxs) 0 0; padding: var(--space-xs); max-height: 320px; overflow: auto;
        background: var(--inset-bg); border-radius: var(--radius-xs); font-family: var(--font-mono);
        font-size: var(--text-mono-size); white-space: pre; }
      details > summary { cursor: pointer; color: var(--primary); }
      .note { color: var(--ink-muted); }
      .error { color: var(--danger); }
      dl { display: grid; grid-template-columns: minmax(0, 40%) minmax(0, 1fr); margin: 0; }
      dt, dd { margin: 0; padding: 3px 0; overflow-wrap: anywhere; }
      dt { color: var(--ink-muted); }
      .link { all: unset; cursor: pointer; color: var(--primary); }
      .link:hover { text-decoration: underline; }
      .link:focus-visible { outline: 2px solid var(--primary); outline-offset: 2px; }
    `,
  ];

  protected override willUpdate(changed: PropertyValues): void {
    if (['fromId', 'toId', 'transport'].some((key) => changed.has(key))) void this.load();
  }

  private async load(): Promise<void> {
    const request = ++this.request;
    this.detail = undefined;
    this.failure = '';
    if (!this.transport || !this.fromId || !this.toId) return;
    try {
      const detail = await this.transport.lineageEdge(this.fromId, this.toId);
      if (request === this.request) this.detail = detail;
    } catch (error) {
      if (request === this.request) this.failure = errorMessage(error);
    }
  }

  /** Puts the keyboard on the panel's heading, for a reader who opened it from the graph. */
  override focus(): void {
    // The heading is drawn anew once the arrow has loaded: keep the keyboard on it until then.
    this.wantsFocus = true;
    this.renderRoot.querySelector<HTMLElement>('h3')?.focus();
  }

  private wantsFocus = false;

  protected override updated(): void {
    if (!this.wantsFocus) return;
    this.renderRoot.querySelector<HTMLElement>('h3')?.focus();
    if (this.detail || this.failure) this.wantsFocus = false;
  }

  private close(): void {
    this.dispatchEvent(new CustomEvent(EDGE_CLOSE_EVENT, { bubbles: true, composed: true }));
  }

  private trace(field: string): void {
    emitNavigate(this, traceRoute(this.toId, field));
  }

  private link(route: Route, label: unknown) {
    return html`<a href=${routePath(route)} @click=${(event: MouseEvent) => followLink(this, event, route)}>${label}</a>`;
  }

  private renderRoutine(routine: Routine, title: string) {
    const head = [routine.className, routine.method].filter(Boolean).join('=>');
    if (!routine.code) {
      return html`<div class="meta">${title}${head ? html`: <span class="mono">${head}</span>` : nothing} · code not in the catalog</div>`;
    }
    return html`<details><summary>${title}${head ? html`: <span class="mono">${head}</span>` : nothing}</summary>
      <pre>${routine.code}</pre></details>`;
  }

  private renderRule(row: FieldMappingRow) {
    const sign = RULE_SIGNS[row.kind];
    return html`<div class=${row.changes ? 'changes' : ''}>
        ${sign ? html`<span class="sign" aria-hidden="true">${sign}</span>` : nothing}${ruleWord(row.kind)}
        ${row.changes ? html`<span class="meta"> · changes the value</span>` : nothing}
      </div>
      ${row.formula ? html`<div class="rule-detail mono">${row.formula}</div>` : nothing}
      ${row.constant !== null ? html`<div class="rule-detail">Constant <span class="mono">${row.constant || '(empty)'}</span></div>` : nothing}
      ${row.lookup ? html`<div class="rule-detail">Reads <span class="mono">${row.lookup.object}</span>${row.lookup.type ? ` (${row.lookup.type})` : ''}</div>` : nothing}
      ${row.steps.length ? html`<div class="rule-detail meta">then ${row.steps.join(', ')}</div>` : nothing}
      ${row.routine ? html`<div class="rule-detail">${this.renderRoutine(row.routine, 'Routine')}</div>` : nothing}
      ${row.role ? html`<div class="rule-detail meta">${humanize(row.role)}</div>` : nothing}`;
  }

  private renderFields(detail: LineageEdgeDetail) {
    if (!detail.fields.length) return nothing;
    const onKey = (event: KeyboardEvent, field: string) => {
      if (event.key === 'Enter' && event.target === event.currentTarget) this.trace(field);
    };
    return html`<section aria-label="Fields">
      <table>
        <colgroup><col style="width:30%" /><col style="width:28%" /><col /></colgroup>
        <thead><tr><th scope="col">Target field</th><th scope="col">← Source field</th><th scope="col">Rule</th></tr></thead>
        <tbody>
          ${detail.fields.map(
            (row) => html`<tr class="field" @click=${(event: Event) => {
                if ((event.target as Element).closest('details, a')) return;
                this.trace(row.toField);
              }} @keydown=${(event: KeyboardEvent) => onKey(event, row.toField)}>
              <td><button class="trace" title="Trace ${row.toField}"
                aria-label="Trace ${row.toField} in ${detail.to.technicalName}"
                @click=${(event: Event) => {
                  event.stopPropagation();
                  this.trace(row.toField);
                }}>${row.toField}</button></td>
              <td class="mono">${row.fromFields.length ? row.fromFields.join(', ') : html`<span class="meta">none</span>`}</td>
              <td>${this.renderRule(row)}</td>
            </tr>`,
          )}
        </tbody>
      </table>
      <p class="meta">Select a field to trace it hop by hop.</p>
    </section>`;
  }

  private renderDtp(detail: LineageEdgeDetail) {
    const dtp = detail.dtp;
    if (!dtp) return nothing;
    const entries: [string, unknown][] = [
      ['DTP', this.link({ name: 'entity', id: dtp.id }, name(dtp.technicalName, dtp.displayName))],
      ['Type', dtp.type],
      ['Source', [dtp.source, dtp.sourceType && `(${dtp.sourceType})`].filter(Boolean).join(' ')],
      ['Target', [dtp.target, dtp.targetType && `(${dtp.targetType})`].filter(Boolean).join(' ')],
      ['Source system', dtp.sourceSystem],
      ['Extraction mode', dtp.extractionMode && humanize(dtp.extractionMode)],
      ['Filter', dtp.filters.length
        ? html`${dtp.filters.map((f) => html`<div><span class="mono">${f.field}</span> ${f.text}</div>`)}`
        : html`<span class="note">${dtp.filterNote ?? 'none'}</span>`],
    ];
    const settings = Object.entries(dtp.settings);
    return html`<section aria-label="Data transfer process">
      <div class="label caps">Data transfer process</div>
      <dl>${entries.filter(([, v]) => v).map(([k, v]) => html`<dt>${k}</dt><dd>${v}</dd>`)}</dl>
      ${settings.length
        ? html`<details><summary>All settings</summary><dl>
            ${settings.map(([k, v]) => html`<dt>${humanize(k)}</dt><dd class="mono">${typeof v === 'object' ? JSON.stringify(v) : String(v)}</dd>`)}
          </dl></details>`
        : nothing}
      ${detail.transformations.length
        ? html`<p>The fields are mapped by ${detail.transformations.map(
            (t, i) => html`${i ? ', ' : ''}<button class="link" @click=${() => this.dispatchEvent(new CustomEvent<EdgeRef>(
              EDGE_OPEN_EVENT, { detail: { fromId: t.id, toId: t.toId }, bubbles: true, composed: true }))}>
              ${name(t.technicalName, t.displayName)}</button>`)}.</p>`
        : nothing}
    </section>`;
  }

  override render() {
    if (this.failure) {
      return html`<header><h3 tabindex="-1">Arrow</h3>${this.renderClose()}</header>
        <p class="error" role="alert">Could not load this arrow: ${this.failure}</p>`;
    }
    const detail = this.detail;
    if (!detail) return html`<header><h3 tabindex="-1">Arrow</h3>${this.renderClose()}</header><p class="meta">Loading…</p>`;
    const end = (e: LineageEdgeDetail['from']) =>
      html`${this.link({ name: 'entity', id: e.id }, name(e.technicalName, e.displayName))} <span class="type">${e.objectType}</span>`;
    return html`<header><h3 tabindex="-1">${detail.label || 'Link'}</h3>${this.renderClose()}</header>
      <p class="ends">${end(detail.from)} → ${end(detail.to)}</p>
      ${detail.routines.length
        ? html`<section aria-label="Routines">${detail.routines.map((r) => this.renderRoutine(r, `${humanize(r.kind)} routine`))}</section>`
        : nothing}
      ${this.renderFields(detail)}
      ${detail.note ? html`<p class="note">${detail.note}</p>` : nothing}
      ${this.renderDtp(detail)}`;
  }

  private renderClose() {
    return html`<button class="close" aria-label="Close the arrow's details" title="Close (Escape)" @click=${() => this.close()}>×</button>`;
  }
}

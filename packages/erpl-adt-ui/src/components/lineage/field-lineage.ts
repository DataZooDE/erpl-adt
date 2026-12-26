// The Field lineage view of an object: pick one of its fields, see where its value comes from and
// where it goes, hop by hop, as the server draws it, and the same hops as a table under it. Where
// there is no picture the table stands alone.
import { consume } from '@lit/context';
import { css, html, LitElement, nothing, type PropertyValues } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import {
  ruleWord,
  RULE_SIGNS,
  type CatalogEntity,
  type FieldLineageDiagram,
  type FieldNode,
  type LineageDirection,
} from '../../models';
import { humanize } from '../../models/values';
import { routePath, type Route } from '../../shell/router';
import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import { errorMessage } from '../shared/error-message';
import { emitNavigate, followLink } from '../shared/navigate';
import { sanitizeSvg } from '../shared/svg';
import { transportContext } from '../shared/transport-context';
import { entityLabel } from '../shared/types';
import { variant } from './index';

const DARK = '(prefers-color-scheme: dark)';

/** The roles of a query's and a provider's fields, in the order a reader looks for them. */
const ROLE_ORDER = ['row', 'column', 'free', 'key_figure', 'characteristic', 'time_characteristic', 'unit',
  'navigation_attribute'];
const ROLE_NAMES: Record<string, string> = {
  row: 'Rows', column: 'Columns', free: 'Free characteristics', key_figure: 'Key figures',
  characteristic: 'Characteristics', time_characteristic: 'Time characteristics', unit: 'Units',
  navigation_attribute: 'Navigation attributes',
};

const DIRECTIONS: { value: LineageDirection; label: string }[] = [
  { value: 'both', label: 'Both ways' },
  { value: 'up', label: 'Where it comes from' },
  { value: 'down', label: 'Where it goes' },
];

interface Picture {
  diagram: FieldLineageDiagram;
  svg: SVGSVGElement | null;
}

const objectName = (node: FieldNode) => entityLabel(node.technicalName, node.displayName).title;

@customElement('erpl-field-lineage')
export class ErplFieldLineage extends LitElement {
  @property({ attribute: 'entity-id' }) entityId = '';
  /** The field traced; empty: the reader picks one. */
  @property() field = '';
  @property() direction: LineageDirection = 'both';
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;

  @state() private entity?: CatalogEntity | null;
  @state() private picture?: Picture;
  @state() private failure = '';
  @state() private typed = '';

  private request = 0;
  private entityRequest = 0;
  private scheme?: MediaQueryList;
  private readonly onScheme = () => void this.load();

  static override styles = [
    base,
    css`
      :host { display: block; }
      .pick { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-xs); margin-bottom: var(--space-sm); }
      select, input { height: 28px; padding: 0 6px; border: 1px solid var(--line-strong); border-radius: var(--radius-sm);
        background: var(--canvas-bg); color: var(--ink); font: inherit; max-width: 100%; }
      button { height: 28px; padding: 0 var(--space-sm); border: 1px solid var(--line-strong); border-radius: var(--radius-sm);
        background: var(--canvas-bg); color: var(--ink); font: inherit; cursor: pointer; }
      button:hover { background: var(--inset-bg); }
      button[aria-pressed='true'] { border-color: var(--primary); color: var(--primary); font-weight: 600; }
      .ways { display: flex; gap: var(--space-xxs); margin-left: auto; }
      .canvas { overflow: auto; max-height: var(--erpl-graph-max-height, 75vh); border: 1px solid var(--line);
        border-radius: var(--radius-sm); }
      .canvas > svg { display: block; height: auto; margin: 0 auto; }
      .dp-node-badge { font-size: 10px; }
      rect[data-node] { cursor: pointer; }
      rect[data-node]:hover { stroke: var(--primary); stroke-width: 2px; }
      rect[data-node]:focus-visible { outline: none; stroke: var(--primary); stroke-width: 4px; }
      .legend { display: flex; flex-wrap: wrap; gap: var(--space-sm); margin: var(--space-xs) 0; color: var(--ink-muted);
        font-size: var(--text-meta-size); }
      .legend .thin, .legend .thick { display: inline-block; width: 24px; vertical-align: middle; border-top: 2px solid var(--primary); }
      .legend .thick { border-top-width: 5px; }
      .sign { display: inline-block; min-width: 1.4em; padding: 0 3px; margin-right: 4px; border: 1px solid var(--line-strong);
        border-radius: var(--radius-xs); text-align: center; font-family: var(--font-mono); font-size: var(--text-meta-size); }
      .changes .sign { border-color: var(--primary); color: var(--primary); font-weight: 700; }
      table { width: 100%; border-collapse: collapse; margin-top: var(--space-sm); }
      th { text-align: left; font-weight: 600; color: var(--ink-muted); font-size: var(--text-meta-size);
        padding: 4px 8px 4px 0; border-bottom: 1px solid var(--line); }
      td { padding: 5px 8px 5px 0; vertical-align: top; border-bottom: 1px solid var(--line); overflow-wrap: anywhere; }
      tr.start td { background: var(--primary-soft); }
      .type { color: var(--ink-subtle); font-size: var(--text-meta-size); }
      .link { all: unset; cursor: pointer; color: var(--primary); font-family: var(--font-mono); font-size: var(--text-mono-size); }
      .link:hover { text-decoration: underline; }
      .link:focus-visible { outline: 2px solid var(--primary); outline-offset: 2px; }
      .note { color: var(--ink-muted); margin: var(--space-xs) 0; }
      .error { color: var(--danger); }
    `,
  ];

  override connectedCallback(): void {
    super.connectedCallback();
    this.scheme = window.matchMedia?.(DARK);
    this.scheme?.addEventListener('change', this.onScheme);
  }

  override disconnectedCallback(): void {
    this.scheme?.removeEventListener('change', this.onScheme);
    super.disconnectedCallback();
  }

  protected override willUpdate(changed: PropertyValues): void {
    if (changed.has('entityId') || changed.has('transport')) void this.loadEntity();
    if (['entityId', 'field', 'direction', 'transport'].some((key) => changed.has(key))) {
      this.picture = undefined;
      this.failure = '';
      void this.load();
    }
  }

  private async loadEntity(): Promise<void> {
    const request = ++this.entityRequest;
    this.entity = undefined;
    if (!this.transport || !this.entityId) return;
    try {
      const entity = await this.transport.getEntity(this.entityId);
      if (request === this.entityRequest) this.entity = entity;
    } catch {
      if (request === this.entityRequest) this.entity = null;
    }
  }

  private async load(): Promise<void> {
    const request = ++this.request;
    const { transport, entityId, field, direction } = this;
    if (!transport || !entityId || !field) return;
    try {
      const diagram = await transport.fieldLineageDiagram(entityId, field, { direction, variant: variant() });
      if (request !== this.request) return;
      const drawn = diagram.renderer !== 'none' && diagram.svg ? sanitizeSvg(diagram.svg) : null;
      this.picture = { diagram, svg: drawn ? this.prepare(drawn, diagram) : null };
    } catch (error) {
      if (request === this.request) this.failure = errorMessage(error);
    }
  }

  private prepare(svg: SVGSVGElement, diagram: FieldLineageDiagram): SVGSVGElement {
    const natural = Number.parseFloat(svg.getAttribute('width') ?? '') || 0;
    svg.removeAttribute('height');
    svg.setAttribute('width', '100%');
    if (natural) svg.style.maxWidth = `${natural}px`;
    svg.setAttribute('role', 'group');
    svg.setAttribute('aria-label', svg.getAttribute('data-summary') ?? 'Field lineage diagram');
    const known = new Map(diagram.nodes.map((node) => [node.id, node]));
    for (const rect of svg.querySelectorAll('rect[data-node]')) {
      const node = known.get(rect.getAttribute('data-node')!);
      if (!node) continue;
      rect.setAttribute('tabindex', '0');
      rect.setAttribute('role', 'link');
      rect.setAttribute('aria-label', `${node.field} in ${objectName(node)}, ${node.subtype || node.objectType}. Open the object`);
    }
    // Labels and lines say the rule; the table below says it in full.
    for (const line of svg.querySelectorAll('polyline.dp-edge')) line.setAttribute('aria-hidden', 'true');
    return svg;
  }

  private choose(field: string): void {
    const chosen = field.trim();
    if (!chosen) return;
    this.field = chosen;
    emitNavigate(this, { name: 'relate', id: this.entityId, lens: 'fields', field: chosen });
  }

  private openNode(event: Event): void {
    const id = (event.target as Element).closest('rect[data-node]')?.getAttribute('data-node');
    const node = this.picture?.diagram.nodes.find((n) => n.id === id);
    if (!node) return;
    event.preventDefault();
    emitNavigate(this, { name: 'entity', id: node.entityId });
  }

  private onCanvasKey(event: KeyboardEvent): void {
    if (event.key === 'Enter' || event.key === ' ') this.openNode(event);
  }

  private renderPicker() {
    const fields = this.entity?.fields ?? [];
    const groups = new Map<string, string[]>();
    for (const f of fields) {
      const role = f.role ?? '';
      if (!groups.has(role)) groups.set(role, []);
      if (!groups.get(role)!.includes(f.name)) groups.get(role)!.push(f.name);
    }
    const order = [...groups.keys()].sort((a, b) => {
      const ia = ROLE_ORDER.indexOf(a);
      const ib = ROLE_ORDER.indexOf(b);
      return (ia < 0 ? 99 : ia) - (ib < 0 ? 99 : ib);
    });
    const known = fields.some((f) => f.name === this.field);
    return html`<div class="pick">
      ${fields.length
        ? html`<label>Field
            <select aria-label="Field to trace" @change=${(e: Event) => this.choose((e.target as HTMLSelectElement).value)}>
              <option value="" ?selected=${!this.field} disabled>Pick a field…</option>
              ${!known && this.field ? html`<option selected value=${this.field}>${this.field}</option>` : nothing}
              ${order.map((role) => html`<optgroup label=${ROLE_NAMES[role] ?? (role ? humanize(role) : 'Fields')}>
                ${groups.get(role)!.map((name) => html`<option value=${name} ?selected=${name === this.field}>${name}</option>`)}
              </optgroup>`)}
            </select></label>`
        : html`<form @submit=${(e: Event) => {
            e.preventDefault();
            this.choose(this.typed);
          }}><label>Field <input aria-label="Field to trace" placeholder="Field name" .value=${this.typed || this.field}
            @input=${(e: Event) => (this.typed = (e.target as HTMLInputElement).value)} /></label>
            <button type="submit">Trace</button></form>`}
      <div class="ways" role="group" aria-label="Direction">
        ${DIRECTIONS.map((d) => html`<button type="button" aria-pressed=${String(d.value === this.direction)}
          @click=${() => (this.direction = d.value)}>${d.label}</button>`)}
      </div>
    </div>`;
  }

  private link(route: Route, label: unknown) {
    return html`<a href=${routePath(route)} @click=${(event: MouseEvent) => followLink(this, event, route)}>${label}</a>`;
  }

  private rule(edge: FieldLineageDiagram['edges'][number]) {
    const sign = RULE_SIGNS[edge.rule];
    return html`<div class=${edge.changes ? 'changes' : ''}>${sign ? html`<span class="sign" aria-hidden="true">${sign}</span>` : nothing}${ruleWord(edge.rule)}${edge.changes ? html`<span class="meta"> · changes the value</span>` : nothing}</div>
      ${edge.formula ? html`<div class="mono">${edge.formula}</div>` : nothing}
      ${edge.constant !== null ? html`<div>Constant <span class="mono">${edge.constant || '(empty)'}</span></div>` : nothing}`;
  }

  private renderTable(diagram: FieldLineageDiagram) {
    const nodes = new Map(diagram.nodes.map((n) => [n.id, n]));
    const ordered = [...diagram.nodes].sort((a, b) => a.depth - b.depth || a.technicalName.localeCompare(b.technicalName));
    const step = (depth: number) => (depth === 0 ? 'Start' : depth < 0 ? `${-depth} up` : `${depth} down`);
    return html`<table aria-label="Hops of ${diagram.field}">
      <thead><tr><th scope="col">Step</th><th scope="col">Object</th><th scope="col">Field</th>
        <th scope="col">Comes from</th><th scope="col">Rule</th></tr></thead>
      <tbody>${ordered.map((node) => {
        const into = diagram.edges.filter((e) => e.toId === node.id);
        const constants = diagram.constants.filter((c) => c.toId === node.id);
        const start = node.depth === 0;
        return html`<tr class=${start ? 'start' : ''}>
          <td>${step(node.depth)}</td>
          <td>${this.link({ name: 'entity', id: node.entityId }, objectName(node))} <span class="type">${node.subtype || node.objectType}</span></td>
          <td>${start ? html`<span class="mono">${node.field}</span>`
            : html`<button class="link" title="Trace ${node.field} in ${objectName(node)}"
                @click=${() => emitNavigate(this, { name: 'relate', id: node.entityId, lens: 'fields', field: node.field })}>${node.field}</button>`}</td>
          <td>${constants.map((c) => html`<div>Constant <span class="mono">${c.constant || '(empty)'}</span></div>`)}${into.length
            ? into.map((e) => {
                const from = nodes.get(e.fromId);
                return html`<div><span class="mono">${from?.field ?? e.fromId}</span>${from ? html` <span class="type">in ${objectName(from)}</span>` : nothing}</div>`;
              })
            : constants.length ? nothing : html`<span class="meta">${node.depth < 0 || (start && this.direction !== 'down') ? 'origin: no mapping leads further' : '—'}</span>`}</td>
          <td>${constants.length ? html`<div class="changes"><span class="sign" aria-hidden="true">1</span>Constant</div>` : nothing}${into.map((e) => this.rule(e))}</td>
        </tr>`;
      })}</tbody>
    </table>`;
  }

  private renderTrace() {
    if (this.failure) return html`<p class="error" role="alert">Could not trace this field: ${this.failure}</p>`;
    if (!this.field) return html`<p class="note">Pick a field to see where its value comes from and where it goes.</p>`;
    const picture = this.picture;
    if (!picture) return html`<p class="meta">Loading…</p>`;
    const { diagram, svg } = picture;
    return html`
      ${svg
        ? html`<div class="canvas" @click=${this.openNode} @keydown=${this.onCanvasKey}>${svg}</div>
          <div class="legend" aria-label="Key">
            <span><span class="thin"></span> passed on</span><span><span class="thick"></span> value changed</span>
            <span><span class="sign">=</span>copied</span><span><span class="sign">N</span>renamed</span>
            <span><span class="sign">ƒ</span>formula</span><span><span class="sign">1</span>constant</span>
            <span>Select a box to open its object</span>
          </div>`
        : html`<p class="meta note">No picture: ${diagram.reason ?? 'the server sent none'}. The hops are listed below.</p>`}
      ${diagram.note ? html`<p class="note">${diagram.note}</p>` : nothing}
      ${diagram.truncated ? html`<p class="note">The way goes on beyond what is shown.</p>` : nothing}
      ${this.renderTable(diagram)}`;
  }

  override render() {
    if (!this.entityId) return nothing;
    return html`${this.renderPicker()}${this.renderTrace()}`;
  }
}

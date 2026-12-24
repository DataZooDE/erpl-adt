// The data flow around an entity as the server draws it. Where there is no picture, whatever is
// slotted into `fallback` (a table) stands in, under one line that says why.
import { consume } from '@lit/context';
import { css, html, LitElement, nothing, type PropertyValues } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import type { LineageDiagram, LineageDirection } from '../../models';
import { routePath, type Route } from '../../shell/router';
import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import { emitNavigate, followLink } from '../shared/navigate';
import { sanitizeSvg } from '../shared/svg';
import { transportContext } from '../shared/transport-context';

interface Picture {
  diagram: LineageDiagram;
  svg: SVGSVGElement;
}

export const GRAPH_STATE_EVENT = 'erpl-graph-state';

const DARK = '(prefers-color-scheme: dark)';

/** Fitting never shrinks a drawing below this: its labels stay readable and the canvas scrolls. */
const MIN_FIT = 0.6;
/** Fitting never blows a small drawing up further. */
const MAX_FIT = 1.25;
const STEP = 1.25;

/** The colour scheme on screen: the one the host set (tokens.css), else the system's. */
function variant(): 'light' | 'dark' {
  const set = document.documentElement.dataset.theme;
  if (set === 'light' || set === 'dark') return set;
  return window.matchMedia?.(DARK).matches ? 'dark' : 'light';
}

@customElement('erpl-lineage-graph')
export class ErplLineageGraph extends LitElement {
  @property({ attribute: 'entity-id' }) entityId: string = '';
  @property() direction: LineageDirection = 'both';
  @property({ type: Number }) depth = 3;
  /** A small picture that links to the graph; its nodes lead nowhere themselves. */
  @property({ type: Boolean, reflect: true }) thumbnail = false;
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;

  @state() private picture?: Picture;
  /** Why there is no picture; empty while there is, or may be, one. */
  @state() private unavailable = '';
  /** Null: fitted to the width. */
  @state() private zoom: number | null = null;

  /** The drawing's own width. */
  private natural = 0;
  private resize?: ResizeObserver;
  /** The current node is brought into view once per picture. */
  private centred?: Picture;

  // Answers to an earlier question are dropped.
  private request = 0;
  private scheme?: MediaQueryList;
  private readonly onScheme = () => void this.load();

  static override styles = [
    base,
    css`
      .canvas { overflow: auto; max-height: var(--erpl-graph-max-height, 75vh); }
      .tools { display: flex; justify-content: flex-end; gap: var(--space-xxs); margin-bottom: var(--space-xs); }
      .tools button { min-width: 28px; height: 26px; border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm); background: var(--canvas-bg); color: var(--ink); font: inherit; cursor: pointer; }
      .tools button:hover { background: var(--inset-bg); }
      /* The renderer sizes a type pill by its own font metrics; a browser's run a little wider. */
      .dp-node-badge { font-size: 10px; }
      .canvas > svg { display: block; height: auto; margin: 0 auto; }
      rect[data-node] { cursor: pointer; }
      rect[data-node]:hover { stroke: var(--primary); stroke-width: 2px; }
      rect[data-node].current { fill: var(--primary-soft); stroke: var(--primary); stroke-width: 2.5px; }
      rect[data-node]:focus-visible { outline: none; stroke: var(--primary); stroke-width: 4px; }
      :host([thumbnail]) rect[data-node] { pointer-events: none; }
      a { display: block; }
      .note { margin-top: var(--space-xs); }
    `,
  ];

  override connectedCallback(): void {
    super.connectedCallback();
    this.scheme = window.matchMedia?.(DARK);
    this.scheme?.addEventListener('change', this.onScheme);
  }

  override disconnectedCallback(): void {
    this.scheme?.removeEventListener('change', this.onScheme);
    this.resize?.disconnect();
    this.resize = undefined;
    super.disconnectedCallback();
  }

  protected override willUpdate(changed: PropertyValues): void {
    if (['entityId', 'direction', 'depth', 'transport'].some((key) => changed.has(key))) {
      this.picture = undefined;
      this.unavailable = '';
      this.zoom = null;
      void this.load();
    }
  }

  /** `data-state`: loading, ready, empty (a picture without any flow) or none. */
  protected override updated(): void {
    this.size();
    const next = this.unavailable ? 'none' : !this.picture ? 'loading'
      : this.picture.diagram.edges.length ? 'ready' : 'empty';
    if (this.dataset.state === next) return;
    this.dataset.state = next;
    this.dispatchEvent(new CustomEvent(GRAPH_STATE_EVENT, { detail: next }));
  }

  /** Width of the drawing on screen, from its own width, the zoom and the room there is. */
  private size(): void {
    const canvas = this.renderRoot.querySelector<HTMLElement>('.canvas');
    const svg = this.picture?.svg;
    if (!canvas || !svg || this.thumbnail || !this.natural) return;
    if (!this.resize && typeof ResizeObserver !== 'undefined') {
      this.resize = new ResizeObserver(() => this.zoom === null && this.size());
      this.resize.observe(this);
    }
    const room = canvas.clientWidth;
    const scale = this.scale(room);
    svg.style.width = `${Math.round(this.natural * scale)}px`;
    if (room && this.centred !== this.picture) {
      this.centred = this.picture;
      this.centre(canvas);
    }
  }

  private scale(room: number): number {
    return this.zoom ?? (room ? Math.min(MAX_FIT, Math.max(MIN_FIT, room / this.natural)) : 1);
  }

  /** Scrolls the canvas, not the page, to put a current node that is out of sight in its middle. */
  private centre(canvas: HTMLElement): void {
    const node = canvas.querySelector('rect.current');
    if (!node) return;
    const at = node.getBoundingClientRect();
    const box = canvas.getBoundingClientRect();
    if (at.left >= box.left && at.right <= box.right && at.top >= box.top && at.bottom <= box.bottom) return;
    canvas.scrollLeft += at.left + at.width / 2 - (box.left + box.width / 2);
    canvas.scrollTop += at.top + at.height / 2 - (box.top + box.height / 2);
  }

  private zoomBy(factor: number): void {
    const canvas = this.renderRoot.querySelector<HTMLElement>('.canvas');
    const scale = this.scale(canvas?.clientWidth ?? 0) * factor;
    this.zoom = Math.min(4, Math.max(0.2, Math.round(scale * 100) / 100));
  }

  private fit(): void {
    this.zoom = null;
    this.centred = undefined;
  }

  /** The picture on screen stays until the next one is there (a change of the colour scheme). */
  private async load(): Promise<void> {
    const request = ++this.request;
    const { transport, entityId: id, direction, depth: maxDepth } = this;
    if (!transport || !id) return;
    try {
      const diagram = await transport.lineageDiagram(id, { direction, maxDepth, variant: variant() });
      if (request !== this.request) return;
      const drawn = diagram.renderer !== 'none' && diagram.svg ? sanitizeSvg(diagram.svg) : null;
      if (!drawn) {
        this.picture = undefined;
        this.unavailable = diagram.reason ?? 'the server sent no picture';
        return;
      }
      this.unavailable = '';
      this.picture = { diagram, svg: this.prepare(drawn, diagram) };
    } catch (error) {
      if (request !== this.request) return;
      this.picture = undefined;
      this.unavailable = error instanceof Error ? error.message : String(error);
    }
  }

  /** Makes the drawing sizeable and its nodes reachable; `size` sets the width of the full graph. */
  private prepare(svg: SVGSVGElement, diagram: LineageDiagram): SVGSVGElement {
    this.natural = Number.parseFloat(svg.getAttribute('width') ?? '') || 0;
    svg.removeAttribute('height');
    svg.setAttribute('width', '100%');
    svg.setAttribute('role', 'group');
    svg.setAttribute('aria-label', svg.getAttribute('data-summary') ?? 'Lineage diagram');

    const known = new Map(diagram.nodes.map((node) => [node.id, node]));
    for (const rect of svg.querySelectorAll('rect[data-node]')) {
      const node = known.get(rect.getAttribute('data-node')!);
      if (!node) continue;
      if (node.id === this.entityId) {
        rect.classList.add('current');
        rect.setAttribute('aria-current', 'true');
      }
      if (this.thumbnail) continue;
      rect.setAttribute('tabindex', '0');
      rect.setAttribute('role', 'link');
      const name = node.displayName === node.technicalName ? '' : node.displayName;
      rect.setAttribute('aria-label', [node.technicalName, node.objectType, name].filter(Boolean).join(', '));
    }
    return svg;
  }

  private open(event: Event): void {
    const node = (event.target as Element).closest('rect[data-node]');
    const id = node?.getAttribute('data-node');
    if (this.thumbnail || !id || !this.picture?.diagram.nodes.some((n) => n.id === id)) return;
    event.preventDefault();
    emitNavigate(this, { name: 'entity', id });
  }

  private onKey(event: KeyboardEvent): void {
    if (event.key === 'Enter' || event.key === ' ') this.open(event);
    else if (event.key === '+' || event.key === '=') this.zoomBy(STEP);
    else if (event.key === '-') this.zoomBy(1 / STEP);
    else if (event.key === '0') this.fit();
  }

  override render() {
    if (this.unavailable) {
      return this.thumbnail
        ? nothing
        : html`<p class="meta note">No graph: ${this.unavailable}</p><slot name="fallback"></slot>`;
    }
    const picture = this.picture;
    if (!picture) return this.transport && this.entityId ? html`<p class="meta">Loading…</p>` : nothing;
    const { diagram, svg } = picture;
    if (this.thumbnail) {
      const route: Route = { name: 'relate', id: this.entityId, lens: 'lineage', view: 'graph' };
      return html`<a href=${routePath(route)} aria-label="Open the lineage graph"
        @click=${(event: MouseEvent) => followLink(this, event, route)}><div class="canvas">${svg}</div>
        ${diagram.truncated ? html`<span class="meta">Cut off: open the full graph</span>` : nothing}</a>`;
    }
    return html`<div class="tools" role="group" aria-label="Zoom">
        <button type="button" aria-label="Zoom out" title="Zoom out (-)" @click=${() => this.zoomBy(1 / STEP)}>−</button>
        <button type="button" aria-label="Zoom in" title="Zoom in (+)" @click=${() => this.zoomBy(STEP)}>+</button>
        <button type="button" aria-label="Fit to width" title="Fit to width (0)" @click=${() => this.fit()}>Fit</button>
      </div>
      <div class="canvas" tabindex="0" aria-label="Lineage graph; plus, minus and 0 zoom"
        @click=${this.open} @keydown=${this.onKey}>${svg}</div>
      ${diagram.edges.length ? nothing : html`<p class="meta note">No data flow is recorded for this entity.</p>`}
      ${diagram.truncated
        ? html`<p class="meta note">Not everything is shown: the lineage goes on beyond this graph.</p>`
        : nothing}`;
  }
}

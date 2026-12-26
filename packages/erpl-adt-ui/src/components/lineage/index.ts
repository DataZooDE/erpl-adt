// The data flow around an entity as the server draws it. Where there is no picture, whatever is
// slotted into `fallback` (a table) stands in, under one line that says why. A click on an arrow
// opens what it carries, field by field, in a panel beside the picture.
import { consume } from '@lit/context';
import { css, html, LitElement, nothing, type PropertyValues } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import type { LineageDiagram, LineageDirection } from '../../models';
import { PanelSize } from '../../shell/panel-size';
import { routePath, type Route } from '../../shell/router';
import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import { emitNavigate, followLink } from '../shared/navigate';
import { isOpaqueName } from '../shared/types';
import { PanelsController } from '../shared/panels';
import '../shared/splitter';
import { sanitizeSvg } from '../shared/svg';
import { transportContext } from '../shared/transport-context';
import type { EdgeRef } from './edge-panel';
import './edge-panel';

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

/** The least height of a canvas inside a host's frame, and the room kept under it. */
const FRAME_MIN = 240;
const FRAME_MARGIN = 16;

/** What a cut picture says: how much of it is missing on which side, when the server counted. */
function cutNote({ upstream, downstream }: { upstream: number; downstream: number }): string {
  if (!upstream && !downstream) return 'Not everything is shown: the lineage goes on beyond this graph.';
  const sides = [upstream && `${upstream} upstream`, downstream && `${downstream} downstream`];
  return `Not everything is shown: ${sides.filter(Boolean).join(' and ')} objects are left out.`;
}

/** The colour scheme on screen: the one the host set (tokens.css), else the system's. */
export function variant(): 'light' | 'dark' {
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
  /** A handle under the graph sets its height (the web and desktop UI; an MCP app has no room). */
  @property({ type: Boolean, reflect: true }) resizable = false;
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;

  @state() private picture?: Picture;
  /** Why there is no picture; empty while there is, or may be, one. */
  @state() private unavailable = '';
  /** Null: fitted to the width. */
  @state() private zoom: number | null = null;
  /** The arrow whose fields the panel shows. */
  @state() private arrow?: EdgeRef;

  /** The drawing's own size. */
  private natural = 0;
  private naturalHeight = 0;
  private resize?: ResizeObserver;
  private observed?: HTMLElement;
  /** The picture, width and height the current node was last brought into view for. */
  private centred = '';
  private shown?: Picture;
  /** The canvas's height on screen: where a drag of its handle starts. */
  @state() private tall = 0;
  private readonly height = new PanelSize({ name: 'height.lineage', min: 200, max: () => window.innerHeight * 3 });

  // Answers to an earlier question are dropped.
  private request = 0;
  private scheme?: MediaQueryList;
  private readonly onScheme = () => void this.load();

  static override styles = [
    base,
    css`
      .canvas { overflow: auto; max-height: var(--erpl-graph-max-height, 75vh); }
      :host([data-sized]) .canvas { height: var(--graph-height); max-height: none; }
      :host([thumbnail]) .canvas { max-height: none; }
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
      /* An arrow is clicked anywhere near its line, on its head or on its label. */
      polyline.edge-hit { stroke: transparent; fill: none; pointer-events: stroke; cursor: pointer; }
      polyline.dp-edge[data-arrow], polygon[data-arrow], text[data-arrow] { cursor: pointer; }
      polyline.edge-hit:hover + polyline.dp-edge, polyline.dp-edge[data-arrow]:hover,
      polyline.dp-edge.selected { stroke: var(--primary); stroke-width: 3.5px; }
      polyline.dp-edge[data-arrow]:focus { outline: none; }
      polyline.dp-edge[data-arrow]:focus-visible { stroke: var(--primary); stroke-width: 5px; }
      text[data-arrow]:hover, text[data-arrow].selected { fill: var(--primary); text-decoration: underline; }
      polygon[data-arrow].selected { fill: var(--primary); stroke: var(--primary); }
      .body.with-panel { display: grid; grid-template-columns: minmax(0, 1fr) minmax(300px, 36%);
        gap: var(--space-sm); align-items: start; }
      .body > erpl-edge-panel { max-height: var(--erpl-graph-max-height, 75vh); overflow: auto;
        padding: var(--space-sm); border: 1px solid var(--line-strong); border-radius: var(--radius-sm);
        background: var(--canvas-bg); }
      :host { display: block; container-type: inline-size; }
      @container (max-width: 760px) {
        .body.with-panel { grid-template-columns: minmax(0, 1fr); }
        .body > erpl-edge-panel { max-height: none; }
      }
      a { display: block; }
      .note { margin-top: var(--space-xs); }
    `,
  ];

  constructor() {
    super();
    new PanelsController(this, [this.height]);
  }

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
      this.arrow = undefined;
      void this.load();
    }
  }

  /** `data-state`: loading, ready, empty (a picture without any flow) or none. */
  protected override updated(): void {
    const height = this.resizable ? this.height.size : undefined;
    this.toggleAttribute('data-sized', height !== undefined);
    if (height !== undefined) this.style.setProperty('--graph-height', `${height}px`);
    this.size();
    if (this.resizable) this.tall = this.renderRoot.querySelector<HTMLElement>('.canvas')?.offsetHeight ?? 0;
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
      // In a frame, what loads above the graph moves it down: its view grows then.
      const view = (this.getRootNode() as ShadowRoot).host;
      if (view) this.resize.observe(view);
    }
    // The arrow's panel takes room beside the canvas: the drawing fits again then.
    if (this.resize && this.observed !== canvas) {
      if (this.observed) this.resize.unobserve(this.observed);
      this.resize.observe(canvas);
      this.observed = canvas;
    }
    this.fitFrame(canvas);
    const room = canvas.clientWidth;
    const scale = this.scale(canvas);
    svg.style.width = `${Math.round(this.natural * scale)}px`;
    // Once per picture, and again after a fit: a change of the room loses the scroll position.
    const fitted = this.zoom === null ? `${room}x${this.highest(canvas)}` : this.centred;
    if (room && (this.shown !== this.picture || this.centred !== fitted)) {
      this.shown = this.picture;
      this.centred = fitted;
      this.centre(canvas);
    }
  }

  /**
   * A host may limit the height of an app's frame (`--erpl-frame-height`). The canvas ends inside
   * it, under what stands above, so that what it scrolls into view is in view.
   */
  private fitFrame(canvas: HTMLElement): void {
    const style = getComputedStyle(this);
    const frame = Number.parseFloat(style.getPropertyValue('--erpl-frame-height'));
    if (!frame) {
      canvas.style.maxHeight = '';
      return;
    }
    // Read from the variable: taking the inline height off to measure would lose the scroll position.
    const cap = Number.parseFloat(style.getPropertyValue('--erpl-graph-max-height')) || Infinity;
    const under = frame - canvas.getBoundingClientRect().top - FRAME_MARGIN;
    canvas.style.maxHeight = `${Math.round(Math.max(FRAME_MIN, Math.min(cap, under)))}px`;
  }

  /** The most the canvas can show: the height the reader gave it, else its cap. */
  private highest(canvas: HTMLElement): number {
    return (this.resizable ? this.height.size : undefined)
      ?? (Number.parseFloat(getComputedStyle(canvas).maxHeight) || 0);
  }

  /** Fitted: as wide as the room, and no taller than the canvas, so that the current node shows. */
  private scale(canvas: HTMLElement | null): number {
    if (this.zoom !== null) return this.zoom;
    const room = canvas?.clientWidth ?? 0;
    if (!room) return 1;
    let high = this.highest(canvas!);
    // A canvas made taller than the window still fits its drawing into the part that shows.
    const visible = this.resizable ? window.innerHeight - canvas!.getBoundingClientRect().top : 0;
    if (visible > this.height.min) high = Math.min(high || visible, visible);
    const tallest = high && this.naturalHeight ? high / this.naturalHeight : Infinity;
    return Math.min(MAX_FIT, Math.max(MIN_FIT, Math.min(room / this.natural, tallest)));
  }

  /**
   * Scrolls the canvas, not the page, to put the arrow whose fields are open, else the current
   * node, in its middle when it is out of sight.
   */
  private centre(canvas: HTMLElement): void {
    const node = canvas.querySelector('polyline.dp-edge.selected') ?? canvas.querySelector('rect.current');
    if (!node) return;
    const at = node.getBoundingClientRect();
    const box = canvas.getBoundingClientRect();
    if (at.left >= box.left && at.right <= box.right && at.top >= box.top && at.bottom <= box.bottom) return;
    canvas.scrollLeft += at.left + at.width / 2 - (box.left + box.width / 2);
    canvas.scrollTop += at.top + at.height / 2 - (box.top + box.height / 2);
  }

  private zoomBy(factor: number): void {
    const canvas = this.renderRoot.querySelector<HTMLElement>('.canvas');
    const scale = this.scale(canvas) * factor;
    this.zoom = Math.min(4, Math.max(0.2, Math.round(scale * 100) / 100));
  }

  private fit(): void {
    this.zoom = null;
    this.centred = '';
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
    this.naturalHeight = Number.parseFloat(svg.getAttribute('height') ?? '') || 0;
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
      rect.setAttribute('aria-label', [node.technicalName, node.subtype || node.objectType, name].filter(Boolean).join(', '));
    }
    if (!this.thumbnail) this.prepareArrows(svg, diagram);
    return svg;
  }

  /**
   * Makes each arrow a button: a wide, invisible line under it takes the pointer, its head and its
   * label take a click too, and the line itself takes the keyboard.
   */
  private prepareArrows(svg: SVGSVGElement, diagram: LineageDiagram): void {
    // A generated name says nothing when read aloud: its description does.
    const names = new Map(diagram.nodes.map((node) => [node.id,
      isOpaqueName(node.technicalName) && node.displayName ? node.displayName : node.technicalName]));
    const drawn = new Set(diagram.edges.map((e) => `${e.fromId}>${e.toId}`));
    const label = new Map<string, string>();
    for (const text of svg.querySelectorAll('text.dp-edge-label')) {
      label.set(`${text.getAttribute('data-from')}>${text.getAttribute('data-to')}`, text.textContent ?? '');
    }
    for (const part of svg.querySelectorAll('[data-from][data-to]')) {
      const key = `${part.getAttribute('data-from')}>${part.getAttribute('data-to')}`;
      if (!drawn.has(key)) continue;
      part.setAttribute('data-arrow', key);
      if (part.localName === 'text') part.removeAttribute('pointer-events');
      if (part.localName !== 'polyline' || !part.classList.contains('dp-edge')) continue;
      const hit = part.cloneNode(false) as SVGPolylineElement;
      hit.removeAttribute('class');
      hit.classList.add('edge-hit');
      hit.removeAttribute('tabindex');
      hit.setAttribute('stroke-width', '14');
      hit.setAttribute('aria-hidden', 'true');
      part.before(hit);
      const [from, to] = [part.getAttribute('data-from')!, part.getAttribute('data-to')!];
      const said = label.get(key) || 'link';
      part.setAttribute('tabindex', '0');
      part.setAttribute('role', 'button');
      part.setAttribute('aria-label', `${said}: ${names.get(from) ?? from} to ${names.get(to) ?? to}. Show its fields`);
    }
    this.markArrow(svg);
  }

  /** Marks the arrow the panel shows. */
  private markArrow(svg = this.picture?.svg): void {
    if (!svg) return;
    const key = this.arrow ? `${this.arrow.fromId}>${this.arrow.toId}` : '';
    for (const part of svg.querySelectorAll('[data-arrow]')) {
      part.classList.toggle('selected', part.getAttribute('data-arrow') === key);
    }
  }

  private async showArrow(arrow: EdgeRef | undefined, focusPanel: boolean): Promise<void> {
    this.arrow = arrow;
    this.markArrow();
    if (!arrow || !focusPanel) return;
    await this.updateComplete;
    const panel = this.renderRoot.querySelector<HTMLElement & { updateComplete: Promise<unknown> }>('erpl-edge-panel');
    await panel?.updateComplete;
    panel?.focus();
  }

  private closeArrow(): void {
    const key = this.arrow && `${this.arrow.fromId}>${this.arrow.toId}`;
    void this.showArrow(undefined, false);
    if (!key) return;
    const line = [...(this.picture?.svg.querySelectorAll<SVGElement>('polyline.dp-edge[data-arrow]') ?? [])]
      .find((p) => p.getAttribute('data-arrow') === key);
    line?.focus();
  }

  private open(event: Event): void {
    const part = (event.target as Element).closest('[data-arrow]');
    if (part && !this.thumbnail) {
      const [fromId, toId] = [part.getAttribute('data-from')!, part.getAttribute('data-to')!];
      event.preventDefault();
      void this.showArrow({ fromId, toId }, event instanceof KeyboardEvent);
      return;
    }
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
    else if (event.key === 'Escape' && this.arrow) this.closeArrow();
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
        <button type="button" aria-label="Fit to view" title="Fit to view (0)" @click=${() => this.fit()}>Fit</button>
      </div>
      <div class="body ${this.arrow ? 'with-panel' : ''}">
        <div class="canvas" tabindex="0" aria-label="Lineage graph; plus, minus and 0 zoom; select an arrow for its fields"
          @click=${this.open} @keydown=${this.onKey}>${svg}</div>
        ${this.arrow
          ? html`<erpl-edge-panel role="region" aria-label="Fields of the arrow" from-id=${this.arrow.fromId}
              to-id=${this.arrow.toId} .transport=${this.transport}
              @keydown=${(event: KeyboardEvent) => event.key === 'Escape' && this.closeArrow()}
              @erpl-edge-close=${() => this.closeArrow()}
              @erpl-edge-open=${(event: CustomEvent<EdgeRef>) => void this.showArrow(event.detail, true)}></erpl-edge-panel>`
          : nothing}
      </div>
      ${this.resizable
        ? html`<erpl-splitter pane="above" label="Resize lineage graph height" .panel=${this.height}
            .now=${this.tall} .limit=${this.height.max}></erpl-splitter>`
        : nothing}
      ${diagram.edges.length ? nothing : html`<p class="meta note">No data flow is recorded for this entity.</p>`}
      ${diagram.truncated
        ? html`<p class="meta note">${cutNote(diagram.omitted)}</p>`
        : nothing}`;
  }
}

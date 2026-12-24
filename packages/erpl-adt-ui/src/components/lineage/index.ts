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

  // Answers to an earlier question are dropped.
  private request = 0;
  private scheme?: MediaQueryList;
  private readonly onScheme = () => void this.load();

  static override styles = [
    base,
    css`
      .canvas { overflow: auto; }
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
    super.disconnectedCallback();
  }

  protected override willUpdate(changed: PropertyValues): void {
    if (['entityId', 'direction', 'depth', 'transport'].some((key) => changed.has(key))) {
      this.picture = undefined;
      this.unavailable = '';
      void this.load();
    }
  }

  /** `data-state`: loading, ready, empty (a picture without any flow) or none. */
  protected override updated(): void {
    const next = this.unavailable ? 'none' : !this.picture ? 'loading'
      : this.picture.diagram.edges.length ? 'ready' : 'empty';
    if (this.dataset.state === next) return;
    this.dataset.state = next;
    this.dispatchEvent(new CustomEvent(GRAPH_STATE_EVENT, { detail: next }));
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

  /** Fits the drawing to the width (scrolling below its own size) and makes its nodes reachable. */
  private prepare(svg: SVGSVGElement, diagram: LineageDiagram): SVGSVGElement {
    const width = Number.parseFloat(svg.getAttribute('width') ?? '') || 0;
    svg.removeAttribute('height');
    svg.setAttribute('width', '100%');
    if (width && !this.thumbnail) {
      svg.style.minWidth = `${width}px`;
      svg.style.maxWidth = `${width * 1.25}px`;
    }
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
        @click=${(event: MouseEvent) => followLink(this, event, route)}><div class="canvas">${svg}</div></a>`;
    }
    return html`<div class="canvas" @click=${this.open} @keydown=${this.onKey}>${svg}</div>
      ${diagram.edges.length ? nothing : html`<p class="meta note">No data flow is recorded for this entity.</p>`}
      ${diagram.truncated
        ? html`<p class="meta note">Not everything is shown: the lineage goes on beyond this graph.</p>`
        : nothing}`;
  }
}

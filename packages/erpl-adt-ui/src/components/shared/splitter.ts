// The line between a resizable panel and its neighbour: drag it, or focus it and use the keys.
// It is one pixel wide in its owner's grid; what the pointer can hit reaches a few beyond that.
import { css, html, LitElement, nothing, svg } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import { keySize, type PanelSize } from '../../shell/panel-size';
import { base } from '../../theme/shared';

interface Drag {
  pointer: number;
  from: number;
  size: number;
  moved: boolean;
}

@customElement('erpl-splitter')
export class ErplSplitter extends LitElement {
  @property({ attribute: false }) panel?: PanelSize;
  @property() label = '';
  /** Where the panel is that it resizes: before or after the line, or above it. */
  @property({ reflect: true }) pane: 'before' | 'after' | 'above' = 'before';
  /** Names the panel in the collapse button, e.g. "details panel"; empty: no button. */
  @property() collapsible = '';
  /** The owner's, so that a change of either draws the splitter again. */
  @property({ attribute: false }) now?: number;
  @property({ attribute: false }) limit?: number;

  @state() private dragging = false;
  private drag: Drag | undefined;
  private unsubscribe: (() => void) | undefined;

  static override styles = [
    base,
    css`
      :host { position: relative; display: block; width: 1px; min-height: 0; background: var(--line); z-index: 3; }
      :host([pane='above']) { width: auto; height: 9px; background: none; }
      .handle { position: absolute; inset: 0 -4px; cursor: col-resize; touch-action: none; user-select: none; }
      :host([pane='above']) .handle { inset: 0; cursor: row-resize; }
      .handle::before { content: ''; position: absolute; top: 0; bottom: 0; left: 3px; width: 3px; }
      :host([pane='above']) .handle::before { top: 3px; bottom: auto; left: 0; right: 0; width: auto; height: 3px;
        background: var(--line-strong); border-radius: 2px; }
      .handle:hover::before, .handle.dragging::before,
      :host([pane='above']) .handle:hover::before, :host([pane='above']) .handle.dragging::before,
      .handle:focus-visible::before { background: var(--primary); }
      /* Low on the line, out of the way of a grab in its middle. */
      button { position: absolute; bottom: var(--space-md); left: -8px; width: 17px; height: 32px; padding: 0; z-index: 1;
        display: grid; place-items: center; border: 1px solid var(--line-strong); border-radius: var(--radius-xs);
        background: var(--canvas-bg); color: var(--ink-muted); cursor: pointer; }
      button:hover { border-color: var(--primary); color: var(--primary); }
      /* A folded panel leaves its line at the edge of the window: the button stays inside. */
      :host([data-collapsed][pane='after']) button { left: -16px; }
      :host([data-collapsed][pane='before']) button { left: 0; }
      svg { width: 10px; height: 10px; fill: none; stroke: currentColor; stroke-width: 1.8; }
    `,
  ];

  override connectedCallback(): void {
    super.connectedCallback();
    this.follow();
  }

  override disconnectedCallback(): void {
    this.unsubscribe?.();
    this.unsubscribe = undefined;
    super.disconnectedCallback();
  }

  protected override willUpdate(changed: Map<PropertyKey, unknown>): void {
    if (changed.has('panel')) this.follow();
  }

  /** The panel changes in place: draw again when it says so. */
  private follow(): void {
    this.unsubscribe?.();
    this.unsubscribe = this.panel?.subscribe(() => this.requestUpdate());
  }

  private get grows() {
    return this.pane === 'above' ? 'ArrowDown' : this.pane === 'before' ? 'ArrowRight' : 'ArrowLeft';
  }

  /** The size on screen; a panel that sizes itself is measured. */
  private current(): number {
    return this.panel?.size ?? this.now ?? this.panel?.min ?? 0;
  }

  private at(event: PointerEvent): number {
    return this.pane === 'above' ? event.clientY : event.clientX;
  }

  private down(event: PointerEvent): void {
    if (event.button !== 0 || !this.panel) return;
    // No text selection while dragging; this also leaves the focus, and so the ring, where it is.
    event.preventDefault();
    const handle = event.currentTarget as HTMLElement;
    handle.setPointerCapture?.(event.pointerId);
    const size = this.panel.collapsed ? this.panel.min : this.current();
    this.drag = { pointer: event.pointerId, from: this.at(event), size, moved: false };
    this.dragging = true;
  }

  private move(event: PointerEvent): void {
    const drag = this.drag;
    if (!drag || event.pointerId !== drag.pointer || !this.panel) return;
    const delta = this.at(event) - drag.from;
    if (!delta && !drag.moved) return;
    drag.moved = true;
    if (this.panel.collapsed) this.panel.collapse(false);
    this.panel.set(drag.size + (this.pane === 'after' ? -delta : delta), false);
  }

  private up(event: PointerEvent): void {
    const drag = this.drag;
    if (!drag || event.pointerId !== drag.pointer) return;
    this.drag = undefined;
    this.dragging = false;
    // A click without a movement changes nothing.
    if (drag.moved && this.panel) this.panel.set(this.current());
  }

  private key(event: KeyboardEvent): void {
    const panel = this.panel;
    if (!panel || event.altKey || event.ctrlKey || event.metaKey) return;
    if (event.key === 'Enter') {
      event.preventDefault();
      panel.reset();
      return;
    }
    const size = keySize(event.key,
      { shift: event.shiftKey, grows: this.grows, size: this.current(), min: panel.min, max: panel.max });
    if (size === undefined) return;
    event.preventDefault();
    if (panel.collapsed) panel.collapse(false);
    else panel.set(size);
  }

  private renderToggle(panel: PanelSize) {
    if (!this.collapsible) return nothing;
    const words = `${panel.collapsed ? 'Expand' : 'Collapse'} ${this.collapsible}`;
    // The chevron points where the line would go.
    const left = (this.pane === 'before') !== panel.collapsed;
    return html`<button type="button" aria-label=${words} title=${words} aria-expanded=${String(!panel.collapsed)}
      @click=${() => panel.collapse(!panel.collapsed)}>
      <svg viewBox="0 0 10 10" aria-hidden="true">${svg`<path d=${left ? 'M6.5 1.5L3 5l3.5 3.5' : 'M3.5 1.5L7 5L3.5 8.5'} />`}</svg>
    </button>`;
  }

  override render() {
    const panel = this.panel;
    if (!panel) return nothing;
    this.toggleAttribute('data-collapsed', panel.collapsed);
    const now = panel.collapsed ? 0 : this.current();
    return html`<div
        class="handle ${this.dragging ? 'dragging' : ''}"
        role="separator"
        tabindex="0"
        aria-orientation=${this.pane === 'above' ? 'horizontal' : 'vertical'}
        aria-label=${this.label}
        aria-valuenow=${now}
        aria-valuemin=${panel.min}
        aria-valuemax=${panel.max}
        title="Drag to resize, double-click to reset"
        @pointerdown=${this.down}
        @pointermove=${this.move}
        @pointerup=${this.up}
        @pointercancel=${this.up}
        @lostpointercapture=${this.up}
        @dblclick=${() => panel.reset()}
        @keydown=${this.key}
      ></div>
      ${this.renderToggle(panel)}`;
  }
}

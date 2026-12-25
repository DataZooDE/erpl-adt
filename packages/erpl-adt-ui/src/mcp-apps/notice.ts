// The one message of an app (loading, cancelled, failed), with the way to try again.
import { css, html, LitElement, nothing } from 'lit';
import { customElement, property } from 'lit/decorators.js';

import { base } from '../theme/shared';

/** A button as the kit draws them. */
export const BUTTON_STYLE =
  'height:28px;padding:0 var(--space-sm);border:1px solid var(--line-strong);border-radius:var(--radius-sm);' +
  'background:var(--canvas-bg);color:var(--ink);font:inherit;cursor:pointer';

/** Emits `retry` when its button is used; without `action` there is none. */
@customElement('erpl-mcp-notice')
export class ErplMcpNotice extends LitElement {
  @property() message = '';
  /** An error is announced at once and shown as one. */
  @property({ type: Boolean }) error = false;
  /** The label of the button. */
  @property() action = '';

  static override styles = [
    base,
    css`
      :host { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-sm);
        padding: var(--space-md); color: var(--ink-muted); overflow-wrap: anywhere; }
      .error { color: var(--danger); }
    `,
  ];

  override render() {
    return html`<span role=${this.error ? 'alert' : 'status'} class=${this.error ? 'error' : ''}>${this.message}</span>
      ${this.action
        ? html`<button type="button" style=${BUTTON_STYLE}
            @click=${() => this.dispatchEvent(new CustomEvent('retry'))}>${this.action}</button>`
        : nothing}`;
  }
}

export function notice(message: string, options: { error?: boolean; action?: string; retry?: () => void } = {}) {
  const element = new ErplMcpNotice();
  element.message = message;
  element.error = options.error ?? false;
  if (options.retry) {
    element.action = options.action ?? 'Retry';
    element.addEventListener('retry', options.retry);
  }
  return element;
}

export const CANCELLED = 'The tool call was cancelled.';
export const SILENT = 'No result came from the host.';

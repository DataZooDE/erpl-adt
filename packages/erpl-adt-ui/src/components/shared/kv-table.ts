import { css, html, LitElement } from 'lit';
import { customElement, property } from 'lit/decorators.js';

import { base } from '../../theme/shared';

export interface KvEntry {
  label: string;
  /** Text or a lit template. */
  value?: unknown;
  /** Technical identifiers are shown in the monospace face. */
  mono?: boolean;
}

/** Key/value lines: muted keys, primary values. Callers leave out the entries they do not have. */
@customElement('erpl-kv-table')
export class ErplKvTable extends LitElement {
  @property({ attribute: false }) entries: KvEntry[] = [];

  static override styles = [
    base,
    css`
      dl { display: grid; grid-template-columns: var(--kv-key-width, 160px) minmax(0, 1fr); margin: 0; }
      dt, dd { margin: 0; padding: 3px 0; overflow-wrap: anywhere; }
    `,
  ];

  override render() {
    return html`<dl>
      ${this.entries.map(
        (e) => html`<dt class="muted">${e.label}</dt><dd class=${e.mono ? 'mono' : ''}>${e.value ?? ''}</dd>`,
      )}
    </dl>`;
  }
}

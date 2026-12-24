import { css, html, LitElement } from 'lit';
import { customElement } from 'lit/decorators.js';

import { base } from '../../theme/shared';

/** Secondary information: timestamps, counts, identifiers under a title. */
@customElement('erpl-meta')
export class ErplMeta extends LitElement {
  static override styles = [
    base,
    css`:host { font-size: var(--text-meta-size); color: var(--ink-subtle); }`,
  ];

  override render() {
    return html`<slot></slot>`;
  }
}

import { css, html, LitElement } from 'lit';
import { customElement, property } from 'lit/decorators.js';

import { base, capsLabel } from '../../theme/shared';

/** The small caps heading of a section, e.g. "USED BY". `on-sidebar` keeps it readable there. */
@customElement('erpl-section-label')
export class ErplSectionLabel extends LitElement {
  @property() text = '';
  @property({ type: Boolean, reflect: true, attribute: 'on-sidebar' }) onSidebar = false;

  static override styles = [
    base,
    capsLabel,
    css`
      h2 { margin: 0; }
      :host([on-sidebar]) .caps { color: var(--ink-subtle-on-sidebar); }
    `,
  ];

  override render() {
    return html`<h2 class="caps">${this.text.toUpperCase()}</h2>`;
  }
}

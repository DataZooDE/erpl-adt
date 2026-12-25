import { css, html, LitElement, nothing } from 'lit';
import { customElement, property } from 'lit/decorators.js';

import { base } from '../../theme/shared';

/** Title, optional subtitle, a status pill (slot `pill`) and actions (slot `actions`). */
@customElement('erpl-page-header')
export class ErplPageHeader extends LitElement {
  @property() override title = '';
  @property() subtitle = '';
  /** An entity page uses the larger title. */
  @property({ type: Boolean, reflect: true }) entity = false;

  static override styles = [
    base,
    css`
      .header { display: flex; align-items: flex-start; gap: var(--space-xs); }
      .main { flex: 1; min-width: 0; }
      .line { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-xxs) var(--space-sm); }
      h1 { font-size: var(--text-page-title-size); font-weight: var(--text-page-title-weight); overflow-wrap: anywhere; }
      :host([entity]) h1 { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
    `,
  ];

  override render() {
    // title="" stops the host's `title` attribute from showing as a tooltip over the header.
    return html`<div class="header" title="">
      <div class="main">
        <div class="line"><h1>${this.title}</h1><slot name="pill"></slot></div>
        ${this.subtitle ? html`<div class="meta">${this.subtitle}</div>` : nothing}
      </div>
      <slot name="actions"></slot>
    </div>`;
  }
}

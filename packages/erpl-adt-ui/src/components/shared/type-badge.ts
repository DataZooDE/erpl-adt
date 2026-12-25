import { css, html, LitElement } from 'lit';
import { customElement, property } from 'lit/decorators.js';

import { base } from '../../theme/shared';
import { typeMeaning } from './types';

/** The short type code of an object, with what it stands for as a tooltip. */
@customElement('erpl-type-badge')
export class ErplTypeBadge extends LitElement {
  @property() code = '';

  static override styles = [
    base,
    css`
      :host { display: inline-block; flex: none; padding: 0 5px; border: 1px solid var(--line-strong);
        border-radius: var(--radius-xs); font-size: 10px; font-weight: 600; line-height: 1.6;
        letter-spacing: 0.02em; color: var(--ink-muted); white-space: nowrap; vertical-align: 1px; }
      :host([code='']) { display: none; }
    `,
  ];

  protected override updated(): void {
    this.title = typeMeaning(this.code);
  }

  override render() {
    return html`${this.code}`;
  }
}

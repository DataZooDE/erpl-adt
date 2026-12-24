// Stub of the Discover view: its tag and properties are fixed, its content is not built yet.
import { consume } from '@lit/context';
import { html, LitElement } from 'lit';
import { customElement, property } from 'lit/decorators.js';

import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import { transportContext } from '../shared/transport-context';

@customElement('erpl-discover')
export class ErplDiscover extends LitElement {
  @property({ attribute: 'selected-id' }) selectedId: string = '';
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;

  static override styles = [base];

  override render() {
    return html`<p class="meta">Discover: not built yet</p>`;
  }
}

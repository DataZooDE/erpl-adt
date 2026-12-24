// Stub of the Sync status view: its tag and properties are fixed, its content is not built yet.
import { consume } from '@lit/context';
import { html, LitElement } from 'lit';
import { customElement, property } from 'lit/decorators.js';

import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import { transportContext } from '../shared/transport-context';

@customElement('erpl-sync-status')
export class ErplSyncStatus extends LitElement {
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;

  static override styles = [base];

  override render() {
    return html`<p class="meta">Sync status: not built yet</p>`;
  }
}

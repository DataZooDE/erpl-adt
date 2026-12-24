// Stub of the Relationships view: its tag and properties are fixed, its content is not built yet.
import { consume } from '@lit/context';
import { html, LitElement } from 'lit';
import { customElement, property } from 'lit/decorators.js';

import type { RelationLens } from '../../shell/router';
import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import { transportContext } from '../shared/transport-context';

@customElement('erpl-relationships')
export class ErplRelationships extends LitElement {
  @property({ attribute: 'entity-id' }) entityId: string = '';
  @property() lens: RelationLens = 'used-by';
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;

  static override styles = [base];

  override render() {
    return html`<p class="meta">Relationships: not built yet</p>`;
  }
}

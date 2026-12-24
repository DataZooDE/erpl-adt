// Stub of the shell and sidebar: their tags and properties are fixed, the layout is not built yet.
import '../shared/meta';
import '../shared/page-header';

import { provide } from '@lit/context';
import { css, html, LitElement } from 'lit';
import { customElement, property } from 'lit/decorators.js';

import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import { transportContext } from '../shared/transport-context';

@customElement('erpl-sidebar')
export class ErplSidebar extends LitElement {
  static override styles = [base];

  override render() {
    return html`<p class="meta">Sidebar: not built yet</p>`;
  }
}

@customElement('erpl-app-shell')
export class ErplAppShell extends LitElement {
  /** Provided to every view inside the shell. */
  @provide({ context: transportContext })
  @property({ attribute: false }) transport?: CatalogTransport;

  static override styles = [base, css`:host { padding: var(--space-page-padding); }`];

  override render() {
    return html`<erpl-page-header title="erpl-adt catalog"></erpl-page-header>
      <erpl-meta>The catalog views are not built yet.</erpl-meta>`;
  }
}

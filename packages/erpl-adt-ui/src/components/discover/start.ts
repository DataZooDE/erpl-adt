// What Discover shows before anything is selected: what the catalog is, what it holds and what the
// type names mean.
import '../shared/section-label';
import '../shared/type-badge';

import { consume } from '@lit/context';
import { css, html, LitElement, nothing, type PropertyValues } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import type { CatalogStats } from '../../models';
import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import { scopeLabel } from '../shared/scope';
import { transportContext } from '../shared/transport-context';
import { GLOSSARY } from '../shared/types';

@customElement('erpl-catalog-start')
export class ErplCatalogStart extends LitElement {
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;

  @state() private stats?: CatalogStats;

  static override styles = [
    base,
    css`
      :host { max-width: 640px; padding: var(--space-page-padding); }
      p { margin-bottom: var(--space-sm); }
      erpl-section-label { margin: var(--space-lg) 0 var(--space-xs); }
      dl { display: grid; grid-template-columns: 80px minmax(0, 1fr); gap: var(--space-xs) var(--space-sm); margin: 0; }
      dd { margin: 0; color: var(--ink-muted); }
    `,
  ];

  protected override willUpdate(changed: PropertyValues): void {
    if (changed.has('transport')) void this.load();
  }

  private async load(): Promise<void> {
    this.stats = undefined;
    try {
      this.stats = await this.transport?.stats();
    } catch {
      // The explorer beside it reports what is wrong with the server.
    }
  }

  override render() {
    const stats = this.stats;
    const scope = scopeLabel(stats?.cacheSyncedScope);
    return html`
      <p class="muted">Select an object to see its details.</p>
      <p>This catalog is a local, read-only copy of the metadata of your SAP system: what each object is,
        where its data comes from, what uses it, and the business context added here.</p>
      ${stats
        ? html`<p class="muted">${stats.entityCount} objects${stats.systemSid ? ` from ${stats.systemSid}` : ''}${scope
            ? ` · synced: ${scope}`
            : nothing}</p>`
        : nothing}
      <erpl-section-label text="Glossary"></erpl-section-label>
      <dl>
        ${GLOSSARY.map(
          (term) => html`<dt><erpl-type-badge code=${term.code}></erpl-type-badge></dt><dd>${term.meaning}</dd>`,
        )}
      </dl>`;
  }
}

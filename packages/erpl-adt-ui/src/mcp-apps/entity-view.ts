// One entity in an app: page and rail in one column, or one message when there is nothing to show.
import '../components/entity/page';
import '../components/entity/rail';

import { css, html, LitElement, nothing, type PropertyValues } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';
import { keyed } from 'lit/directives/keyed.js';

import { base } from '../theme/shared';
import type { McpAppCallFailure, McpAppTransport } from '../transport/mcp-app';
import type { CatalogTransport } from '../transport/types';
import './notice';

@customElement('erpl-mcp-entity')
export class ErplMcpEntity extends LitElement {
  @property({ attribute: 'entity-id' }) entityId = '';
  @property({ attribute: false }) transport?: CatalogTransport;

  @state() private found: 'loading' | 'yes' | 'no' = 'loading';
  @state() private failure = '';
  /** Why the related objects could not be read. */
  @state() private railFailure = '';
  @state() private attempt = 0;

  private stop?: () => void;

  static override styles = [
    base,
    css`
      erpl-entity-rail { padding: 0 var(--space-md) var(--space-md); }
    `,
  ];

  override disconnectedCallback(): void {
    this.stop?.();
    this.stop = undefined;
    super.disconnectedCallback();
  }

  protected override willUpdate(changed: PropertyValues): void {
    if (!changed.has('entityId') && !changed.has('transport')) return;
    this.stop?.();
    this.stop = (this.transport as Partial<McpAppTransport> | undefined)?.onCallFailure?.call(
      this.transport,
      (failure: McpAppCallFailure) => this.onFailure(failure),
    );
    void this.load();
  }

  private onFailure({ name, args, message }: McpAppCallFailure): void {
    // The entity itself is reported by load(); a picture that fails has its table.
    if (args.id !== this.entityId || name === 'catalog_get' || name === 'catalog_lineage_diagram') return;
    this.railFailure = message;
  }

  private async load(): Promise<void> {
    const { transport, entityId: id } = this;
    this.found = 'loading';
    this.failure = '';
    this.railFailure = '';
    if (!transport || !id) return;
    try {
      const entity = await transport.getEntity(id);
      if (id !== this.entityId) return;
      this.found = entity ? 'yes' : 'no';
      if (entity) this.dispatchEvent(new CustomEvent<string>('found', { detail: id }));
    } catch (error) {
      if (id === this.entityId) this.failure = (error as Error).message;
    }
  }

  private retryRail(): void {
    this.railFailure = '';
    this.attempt++;
  }

  override render() {
    if (this.failure) {
      return html`<erpl-mcp-notice error message=${`Could not load this entity: ${this.failure}`} action="Retry"
        @retry=${() => void this.load()}></erpl-mcp-notice>`;
    }
    if (this.found === 'loading') return html`<erpl-mcp-notice message="Loading…"></erpl-mcp-notice>`;
    if (this.found === 'no') {
      return html`<erpl-mcp-notice message=${`No entity with id ${this.entityId} is in the catalog.`}></erpl-mcp-notice>`;
    }
    return html`<erpl-entity-page read-only entity-id=${this.entityId} .transport=${this.transport}></erpl-entity-page>
      ${this.railFailure
        ? html`<erpl-mcp-notice error message=${`Could not load the related objects: ${this.railFailure}`}
            action="Retry" @retry=${this.retryRail}></erpl-mcp-notice>`
        : nothing}
      ${keyed(
        this.attempt,
        html`<erpl-entity-rail no-lineage ?hidden=${Boolean(this.railFailure)} entity-id=${this.entityId}
          .transport=${this.transport}></erpl-entity-rail>`,
      )}`;
  }
}

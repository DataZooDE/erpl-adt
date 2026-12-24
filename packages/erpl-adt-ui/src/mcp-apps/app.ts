// What the search and entity MCP apps share: one compact column with the explorer as home (search)
// or with one entity (entity). Following a link loads the next entity in the app; Back returns.
import '../components/discover/explorer';
import '../components/entity/page';
import '../components/entity/rail';

import { css, html, LitElement, nothing } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import { NAVIGATE_EVENT, type NavigateEvent } from '../components/shared/navigate';
import { isObject, type JsonObject } from '../models/values';
import { base } from '../theme/shared';
import { McpAppTransport, type McpAppTransportOptions } from '../transport/mcp-app';
import type { CatalogTransport } from '../transport/types';

export type AppKind = 'search' | 'entity';

const APP_VERSION = '1';

@customElement('erpl-mcp-app')
export class ErplMcpApp extends LitElement {
  @property() kind: AppKind = 'entity';
  @property({ attribute: false }) transport?: CatalogTransport;

  /** The entities opened, the current one last. */
  @state() private trail: string[] = [];
  @state() private searchText = '';
  @state() private domain = '';
  @state() private failure = '';

  static override styles = [
    base,
    css`
      :host { --space-page-padding: var(--space-md); max-width: 960px; }
      nav { padding: var(--space-xs) var(--space-md) 0; }
      .back { padding: 0; border: 0; background: none; color: var(--primary); font: inherit; cursor: pointer; }
      .back:hover { text-decoration: underline; }
      erpl-entity-rail { padding: 0 var(--space-md) var(--space-md); }
      .note { padding: var(--space-md); color: var(--ink-muted); overflow-wrap: anywhere; }
      .error { color: var(--danger); }
    `,
  ];

  override connectedCallback(): void {
    super.connectedCallback();
    this.addEventListener(NAVIGATE_EVENT, this.onNavigate as EventListener);
  }

  override disconnectedCallback(): void {
    this.removeEventListener(NAVIGATE_EVENT, this.onNavigate as EventListener);
    super.disconnectedCallback();
  }

  /** The arguments of the tool call this app shows. */
  showInput(args: JsonObject): void {
    if (this.kind === 'search') {
      this.searchText = typeof args.query === 'string' ? args.query : '';
      this.domain = typeof args.domain === 'string' ? args.domain : '';
    } else {
      this.showEntity(args.id);
    }
  }

  /** What the tool answered. The search app asks for itself, so it needs nothing from it. */
  showResult(data: JsonObject): void {
    if (this.kind === 'entity') this.showEntity(data.id);
  }

  showFailure(message: string): void {
    this.failure = message;
  }

  /** The entity of the tool call: it starts the trail and never replaces what the user opened. */
  private showEntity(id: unknown): void {
    if (typeof id === 'string' && id && !this.trail.length) this.trail = [id];
  }

  private readonly onNavigate = (event: NavigateEvent): void => {
    const { route } = event.detail;
    if (route.name === 'discover') this.domain = route.domain ?? '';
    if (route.name !== 'entity' || route.id === this.trail.at(-1)) return;
    this.trail = [...this.trail, route.id];
    window.scrollTo?.(0, 0);
  };

  private back(): void {
    this.trail = this.trail.slice(0, -1);
  }

  private renderEntity(id: string) {
    return html`<erpl-entity-page read-only entity-id=${id} .transport=${this.transport}></erpl-entity-page>
      <erpl-entity-rail no-lineage entity-id=${id} .transport=${this.transport}></erpl-entity-rail>`;
  }

  override render() {
    const id = this.trail.at(-1);
    const search = this.kind === 'search';
    const canGoBack = this.trail.length > (search ? 0 : 1);
    return html`${canGoBack
        ? html`<nav><button class="back" type="button" @click=${this.back}>← Back</button></nav>`
        : nothing}
      ${this.failure && (search || !id)
        ? html`<p class="note error" role="alert">${this.failure}</p>`
        : nothing}
      ${search
        ? html`<erpl-catalog-explorer
            ?hidden=${id !== undefined}
            query=${this.searchText}
            domain=${this.domain}
            selected-id=${id ?? ''}
            .transport=${this.transport}
          ></erpl-catalog-explorer>`
        : !id && !this.failure
          ? html`<p class="note">Loading…</p>`
          : nothing}
      ${id === undefined ? nothing : this.renderEntity(id)}`;
  }
}

/** The height of an app is that of its content, and the host is told when it changes. */
function reportSize(view: Element, transport: McpAppTransport): void {
  if (typeof ResizeObserver === 'undefined') return;
  new ResizeObserver(() => {
    const { width, height } = view.getBoundingClientRect();
    transport.notifySizeChange(Math.ceil(width), Math.ceil(height));
  }).observe(view);
}

/** Puts the app on the page and connects it to the host. */
export async function startApp(kind: AppKind, options: McpAppTransportOptions = {}): Promise<ErplMcpApp> {
  const transport = new McpAppTransport(options);
  const view = document.createElement('erpl-mcp-app') as ErplMcpApp;
  view.kind = kind;
  (document.getElementById('app') ?? document.body).append(view);

  transport.onToolInput((params) => view.showInput(isObject(params.arguments) ? params.arguments : {}));
  transport.onToolResult((result) => {
    if (result.error) view.showFailure(result.error.message);
    else view.showResult(result.data);
  });
  try {
    const { hostContext } = await transport.initialize({ name: `erpl-adt-${kind}`, version: APP_VERSION });
    const theme = hostContext?.theme;
    if (theme === 'light' || theme === 'dark') document.documentElement.dataset.theme = theme;
    // Only now: the tools are reached through the host, which answers after the handshake.
    view.transport = transport;
    reportSize(view, transport);
  } catch (error) {
    view.showFailure(error instanceof Error ? error.message : String(error));
  }
  return view;
}

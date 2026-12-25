// What the search and entity MCP apps share: one compact column that shows what the tool call
// answered (hits, types) or one entity. Following a link loads the next entity in the app, its
// lineage is a switch away, and Back returns.
import { css, html, LitElement, nothing } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import { NAVIGATE_EVENT, type NavigateEvent } from '../components/shared/navigate';
import type { JsonObject } from '../models/values';
import { base } from '../theme/shared';
import { McpAppTransport, type McpAppToolResult, type McpAppTransportOptions } from '../transport/mcp-app';
import { collapseLong } from './collapse';
import './entity-view';
import { BUTTON_STYLE, CANCELLED, SILENT } from './notice';
import { relationsView } from './relations';
import './results';
import './types';
import type { TypeRow } from './types';
import { connectView, hostToolName, tellModel, watchToolCall } from './view-frame';

export type AppKind = 'search' | 'entity';

/** An entity the user opened, or its relationships. */
type Step = { id: string; lineage?: HTMLElement };

/** What the search app lists under the entities. */
type Listing = { show: 'results' | 'types'; args: JsonObject; answer?: JsonObject };

/** The app's one message instead of content. */
interface Message {
  text: string;
  error?: boolean;
  action?: string;
  retry?: () => void;
}

@customElement('erpl-mcp-app')
export class ErplMcpApp extends LitElement {
  @property() kind: AppKind = 'entity';
  /** Set once the host has answered the handshake. */
  @property({ attribute: false }) transport?: McpAppTransport;

  /** The entities opened, the current one last. */
  @state() private trail: Step[] = [];
  /** The lists of the search app, the shown one last. */
  @state() private lists: Listing[] = [];
  @state() message?: Message;
  /** The entity on screen that the catalog has: only that one has a lineage to show. */
  @state() private found = '';
  private args: JsonObject = {};

  static override styles = [
    base,
    css`
      :host { --space-page-padding: var(--space-md); max-width: 960px; }
      nav { display: flex; flex-wrap: wrap; gap: var(--space-xs); padding: var(--space-xs) var(--space-md) 0; }
      .lineage { padding: var(--space-md); }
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

  protected override firstUpdated(): void {
    collapseLong(this.renderRoot as ShadowRoot);
  }

  /** The arguments of the tool call this app shows. */
  showInput(args: JsonObject): void {
    this.args = args;
    // An entity can be shown from its id; a list waits for what the tool answered.
    if (this.kind === 'entity') this.showEntity(args.id);
  }

  showResult(result: McpAppToolResult): void {
    this.message = undefined;
    if (result.error) return this.fail(result.error.message);
    const { data } = result;
    if (this.kind === 'entity') return this.showEntity(data.id);
    const show = 'types' in data || 'subtypes' in data ? 'types' : 'results';
    this.lists = [{ show, args: this.args, answer: data }];
  }

  cancelled(): void {
    this.trail = [];
    this.lists = [];
    const retry = this.again();
    this.message = { text: CANCELLED, ...(retry && { action: 'Load anyway', retry }) };
  }

  silent(): void {
    // An entity app that has its id shows it already.
    if (this.trail.length || this.lists.length) return;
    this.message = { text: SILENT, error: true, retry: this.again() };
  }

  private fail(error: string): void {
    // The entity on screen says itself what is wrong with it.
    if (this.kind === 'entity' && this.trail.length) return;
    const text = `Could not load this: ${error}`;
    this.message = { text, error: true, retry: this.again() };
  }

  /** How to get what the tool call would have shown; undefined when that is not known. */
  private again(): (() => void) | undefined {
    const args = this.args;
    if (this.kind === 'entity') {
      const id = args.id;
      return typeof id === 'string' ? () => ((this.message = undefined), this.showEntity(id)) : undefined;
    }
    const tool = hostToolName(this.transport?.hostContext ?? {});
    const show = tool === 'catalog_object_types' || tool === 'catalog_object_subtypes' ? 'types' : 'results';
    return () => {
      this.message = undefined;
      this.lists = [{ show, args: { ...args } }];
    };
  }

  /** The entity of the tool call: it starts the trail and never replaces what the user opened. */
  private showEntity(id: unknown): void {
    if (typeof id === 'string' && id && !this.trail.length) this.trail = [{ id }];
  }

  private tell(id: string, view = 'entity'): void {
    if (this.transport) void tellModel(this.transport, id, view);
  }

  private readonly onNavigate = (event: NavigateEvent): void => {
    const { route } = event.detail;
    if (route.name !== 'entity' || route.id === this.trail.at(-1)?.id) return;
    this.trail = [...this.trail, { id: route.id }];
    this.tell(route.id);
    window.scrollTo?.(0, 0);
  };

  private back(): void {
    this.trail = this.trail.slice(0, -1);
    const step = this.trail.at(-1);
    if (step && !step.lineage) this.tell(step.id);
  }

  private showLineage(id: string): void {
    const lineage = relationsView(this.transport!, { id, lens: 'lineage' });
    lineage.className = 'lineage';
    this.trail = [...this.trail, { id, lineage }];
    this.tell(id, 'lineage');
  }

  private browse(): void {
    const { query } = this.lists.at(-1)?.args ?? {};
    this.lists = [...this.lists, { show: 'types', args: typeof query === 'string' && query ? { query } : {} }];
  }

  private pick({ detail }: CustomEvent<TypeRow>): void {
    const { domain, objectType, objectSubtype } = detail;
    const { query } = this.lists.at(-1)!.args;
    const args: JsonObject = {
      query: typeof query === 'string' ? query : '',
      domain,
      object_type: objectType,
      ...(objectSubtype && { subtype: objectSubtype }),
    };
    this.lists = [...this.lists, { show: 'results', args }];
  }

  private renderLists(hidden: boolean) {
    return this.lists.map((list, i) => {
      const off = hidden || i !== this.lists.length - 1;
      return list.show === 'types'
        ? html`<erpl-mcp-types ?hidden=${off} .transport=${this.transport} .args=${list.args}
            .answer=${list.answer} @pick=${this.pick}></erpl-mcp-types>`
        : html`<erpl-mcp-results ?hidden=${off} .transport=${this.transport} .args=${list.args}
            .answer=${list.answer} @browse=${this.browse}></erpl-mcp-results>`;
    });
  }

  private renderNav(step: Step | undefined) {
    const lists = !step && this.lists.length > 1;
    const back = lists || this.trail.length > (this.kind === 'search' ? 0 : 1);
    const lineage = step && !step.lineage && step.id === this.found;
    if (!back && !lineage) return nothing;
    return html`<nav>
      ${back
        ? html`<button class="back" type="button" style=${BUTTON_STYLE}
            @click=${lists ? () => (this.lists = this.lists.slice(0, -1)) : this.back}>← Back</button>`
        : nothing}
      ${lineage
        ? html`<button class="to-lineage" type="button" style=${BUTTON_STYLE}
            @click=${() => this.showLineage(step.id)}>Show lineage</button>`
        : nothing}
    </nav>`;
  }

  override render() {
    const step = this.trail.at(-1);
    const message = this.message;
    const waiting = !message && !step && !this.lists.length;
    return html`${this.renderNav(step)}
      ${message
        ? html`<erpl-mcp-notice ?error=${message.error} message=${message.text}
            action=${message.retry ? (message.action ?? 'Retry') : ''} @retry=${() => message.retry?.()}></erpl-mcp-notice>`
        : nothing}
      ${waiting ? html`<erpl-mcp-notice message="Loading…"></erpl-mcp-notice>` : nothing}
      ${this.kind === 'search' && this.transport ? this.renderLists(step !== undefined) : nothing}
      ${!step ? nothing
        : step.lineage ?? html`<erpl-mcp-entity entity-id=${step.id} .transport=${this.transport}
            @found=${({ detail }: CustomEvent<string>) => (this.found = detail)}></erpl-mcp-entity>`}`;
  }
}

/** Puts the app on the page and connects it to the host. */
export async function startApp(kind: AppKind, options: McpAppTransportOptions = {}): Promise<ErplMcpApp> {
  const transport = new McpAppTransport(options);
  const view = document.createElement('erpl-mcp-app') as ErplMcpApp;
  view.kind = kind;
  const root = document.getElementById('app') ?? document.body;
  root.append(view);

  const wait = watchToolCall(transport, {
    input: (args) => view.showInput(args),
    result: (result) => view.showResult(result),
    cancelled: () => view.cancelled(),
    silent: () => view.silent(),
  });
  const connect = async (): Promise<void> => {
    try {
      await connectView(transport, kind, view);
      // Only now: the tools are reached through the host, which answers after the handshake.
      view.transport = transport;
      wait();
    } catch (error) {
      view.message = {
        text: (error as Error).message,
        error: true,
        retry: () => {
          view.message = undefined;
          void connect();
        },
      };
    }
  };
  await connect();
  return view;
}

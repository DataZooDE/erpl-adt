// The Feed export view: a scope of the catalog, a format, and the command that exports it. Export
// reads SAP live, so the view writes the command and does not run it.
import { consume } from '@lit/context';
import { css, html, LitElement, nothing } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import { base, capsLabel } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import '../shared/page-header';
import '../shared/pill';
import '../shared/section-label';
import { transportContext } from '../shared/transport-context';
import { buildCommand, FORMATS, hitsPage, scopesOf, type Format, type Scope } from './command';

const PAGE = 500;

@customElement('erpl-feed-export')
export class ErplFeedExport extends LitElement {
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;

  @state() private scopes?: Scope[];
  @state() private error = '';
  @state() private selected = '';
  @state() private format: Format = 'json';
  /** Typed by the user, for a server that does not name the system. */
  @state() private typedSid = '';
  @state() private copied: 'no' | 'yes' | 'failed' = 'no';

  static override styles = [
    base,
    capsLabel,
    css`
      :host { padding: var(--space-lg) var(--space-xl); }
      section { margin-top: var(--space-lg); }
      erpl-section-label { margin-bottom: var(--space-xs); }
      input[type="radio"] { position: absolute; opacity: 0; pointer-events: none; }
      label { position: relative; cursor: pointer; }
      label:has(:checked) { background: var(--primary-soft); }
      label:has(:focus-visible) { outline: 2px solid var(--primary); outline-offset: -2px; }
      .scopes { max-height: 280px; overflow-y: auto; border-block: 1px solid var(--line); }
      .scope { display: flex; align-items: center; gap: var(--space-sm); min-height: 34px; padding: 5px var(--space-sm); }
      .scope + .scope { border-top: 1px solid var(--line); }
      .scope:hover { background: var(--inset-bg); }
      .scope:has(:checked) { background: var(--primary-soft); box-shadow: inset 2px 0 0 var(--primary); }
      .scope:has(:checked) .meta { color: var(--ink-muted); }
      .name { flex: 1; min-width: 0; overflow-wrap: anywhere; }
      .tiles { display: grid; grid-template-columns: repeat(auto-fit, minmax(220px, 1fr)); gap: var(--space-sm); }
      .tile { display: block; padding: var(--space-md); border: 1px solid var(--line-strong); border-radius: var(--radius-md); }
      .tile:has(:checked) { border-color: var(--primary); box-shadow: 0 0 0 1px var(--primary); }
      .top { display: flex; flex-wrap: wrap; align-items: center; justify-content: space-between; gap: var(--space-xs); }
      .title { font-weight: 600; }
      .tile p { margin-top: var(--space-xs); }
      .command {
        display: flex;
        align-items: center;
        gap: var(--space-sm);
        padding: var(--space-xs) var(--space-xs) var(--space-xs) var(--space-sm);
        background: var(--inset-bg);
        border: 1px solid var(--line);
        border-radius: var(--radius-sm);
      }
      code { flex: 1; min-width: 0; overflow-wrap: anywhere; user-select: all; }
      button {
        flex: none;
        padding: 5px var(--space-md);
        border: 0;
        border-radius: var(--radius-sm);
        background: var(--primary);
        color: var(--on-primary);
        font: inherit;
        font-weight: 600;
        cursor: pointer;
      }
      button:hover:not(:disabled) { background: var(--primary-hover); }
      button:disabled { opacity: 0.5; cursor: default; }
      .system { display: flex; align-items: center; gap: var(--space-sm); margin-bottom: var(--space-xs); }
      .system label { cursor: text; }
      .sid {
        width: 80px;
        padding: 4px var(--space-xs);
        border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm);
        background: var(--canvas-bg);
        color: var(--ink);
      }
      .note { margin-top: var(--space-xs); }
      .warn { color: var(--warning-ink); }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `,
  ];

  override willUpdate(changed: Map<PropertyKey, unknown>): void {
    if (changed.has('transport')) void this.load();
  }

  // No tool lists the scopes, so they are read off all entities of the catalog.
  private async load(): Promise<void> {
    const transport = this.transport;
    this.scopes = undefined;
    this.error = '';
    if (!transport) return;
    try {
      const hits = [];
      let cursor: number | undefined;
      do {
        const page = hitsPage(
          await transport.callTool('catalog_search', { query: '', max_results: PAGE, cursor }),
        );
        hits.push(...page.hits);
        cursor = page.next ?? undefined;
      } while (cursor !== undefined && transport === this.transport);
      if (transport === this.transport) this.scopes = scopesOf(hits);
    } catch (error) {
      if (transport === this.transport) this.error = error instanceof Error ? error.message : String(error);
    }
  }

  private async copy(command: string): Promise<void> {
    try {
      // Absent outside a secure context, e.g. a webui reached by plain http over the network.
      await navigator.clipboard.writeText(command);
      this.copied = 'yes';
    } catch {
      this.copied = 'failed';
    }
  }

  private renderScopes(scopes: Scope[], current: Scope) {
    const systems = new Set(scopes.map((s) => s.sid)).size > 1;
    return html`<section>
      <erpl-section-label text="Scope"></erpl-section-label>
      <div class="scopes" role="radiogroup" aria-label="Scope">
        ${scopes.map(
          (s) => html`<label class="scope">
            <input
              type="radio"
              name="scope"
              .value=${s.key}
              .checked=${s.key === current.key}
              @change=${() => {
                this.selected = s.key;
                this.copied = 'no';
              }}
            />
            <span class="name mono">${s.name}</span>
            <span class="meta">${s.infoarea ? 'InfoArea' : 'Package'}</span>
            <span class="meta">${s.domains.join(', ')}</span>
            <span class="meta">${s.count} ${s.count === 1 ? 'object' : 'objects'}</span>
            ${systems ? html`<span class="meta mono">${s.sid}</span>` : nothing}
          </label>`,
        )}
      </div>
    </section>`;
  }

  private renderFormats() {
    return html`<section>
      <erpl-section-label text="Format"></erpl-section-label>
      <div class="tiles" role="radiogroup" aria-label="Format">
        ${FORMATS.map(
          (f) => html`<label class="tile">
            <input
              type="radio"
              name="format"
              .value=${f.key}
              .checked=${f.key === this.format}
              @change=${() => {
                this.format = f.key;
                this.copied = 'no';
              }}
            />
            <div class="top"><span class="title">${f.title}</span><erpl-pill>${f.badge}</erpl-pill></div>
            <p class="muted">${f.text}</p>
          </label>`,
        )}
      </div>
    </section>`;
  }

  private renderCommand(scope: Scope) {
    const sid = scope.sid || this.typedSid;
    const command = buildCommand(scope, sid, this.format);
    const noTables = this.format === 'openmetadata' && !scope.domains.some((d) => d === 'DDIC' || d === 'CDS');
    return html`<section>
      <erpl-section-label text="Command"></erpl-section-label>
      ${scope.sid
        ? nothing
        : html`<div class="system">
            <label for="sid">System ID</label>
            <input
              id="sid"
              class="sid mono"
              maxlength="3"
              size="3"
              autocomplete="off"
              spellcheck="false"
              placeholder="A4H"
              .value=${this.typedSid}
              @input=${(event: Event) => {
                const input = event.target as HTMLInputElement;
                this.typedSid = input.value.trim().toUpperCase();
                this.copied = 'no';
              }}
            />
          </div>`}
      <div class="command">
        <code class="mono">${command}</code>
        <button type="button" class="primary" ?disabled=${!sid} @click=${() => this.copy(command)}>
          ${this.copied === 'yes' ? 'Copied' : 'Copy'}
        </button>
      </div>
      ${this.copied === 'failed'
        ? html`<p class="note warn" role="alert">Copying is not available here. Select the command and copy it.</p>`
        : nothing}
      ${noTables
        ? html`<p class="note warn">OpenMetadata covers DDIC and CDS only: this scope exports no tables.</p>`
        : nothing}
      <p class="note meta">
        Run it on a machine that reaches the system. It uses the connection saved by
        <span class="mono">erpl-adt login</span> and prints the export.
      </p>
    </section>`;
  }

  override render() {
    const scopes = this.scopes;
    const current = scopes?.find((s) => s.key === this.selected) ?? scopes?.[0];
    return html`
      <erpl-page-header title="Export" subtitle="Build a fresh feed from SAP with the command line"></erpl-page-header>
      ${this.error ? html`<p class="error" role="alert">${this.error}</p>` : nothing}
      ${scopes && current ? [this.renderScopes(scopes, current), this.renderFormats(), this.renderCommand(current)] : nothing}
      ${scopes && !current
        ? html`<p class="meta">
            No package or InfoArea in the catalog yet. Fill it with <span class="mono">erpl-adt catalog sync</span>.
          </p>`
        : nothing}
      ${this.transport && !scopes && !this.error ? html`<p class="meta">Loading…</p>` : nothing}
    `;
  }
}

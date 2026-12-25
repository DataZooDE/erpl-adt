// The Export view: a scope of the catalog and a format, downloaded from the catalog itself with the
// business context added here. The `catalog build` command, which reads SAP again, is the second way.
import { consume } from '@lit/context';
import { css, html, LitElement, nothing } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import { rows, type JsonObject } from '../../models/values';
import { base, capsLabel } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import '../shared/page-header';
import '../shared/pill';
import '../shared/section-label';
import { transportContext } from '../shared/transport-context';
import { buildCommand, FORMATS, hitsPage, scopesOf, type Format, type Scope } from './command';
import { exportPages } from './pages';

const PAGE = 500;
const KINDS: Record<Scope['kind'], string> = {
  infoarea: 'InfoArea',
  package: 'Package',
  all: 'all objects, also those without package or InfoArea',
};

function download(name: string, text: string, type: string): void {
  const url = URL.createObjectURL(new Blob([text], { type }));
  const link = document.createElement('a');
  link.href = url;
  link.download = name;
  link.click();
  // The browser has taken its copy by the next turn.
  setTimeout(() => URL.revokeObjectURL(url));
}

@customElement('erpl-feed-export')
export class ErplFeedExport extends LitElement {
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;
  /** Preselects the package or InfoArea that holds this entity. */
  @property({ attribute: 'entity-id' }) entityId: string = '';

  @state() private curation = true;
  @state() private saving = false;
  /** How far a large download is. */
  @state() private progress = '';
  /** What the last download did, or why it did not. */
  @state() private outcome?: { ok: boolean; text: string };
  @state() private scopes?: Scope[];
  @state() private error = '';
  /** The server can export one system's part of a scope. */
  private bySystem = false;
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
      .curation, .curation:has(:checked) { display: flex; align-items: center; gap: var(--space-xs); background: none; }
      .go { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-sm); margin-top: var(--space-sm); }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `,
  ];

  override willUpdate(changed: Map<PropertyKey, unknown>): void {
    if (changed.has('transport')) void this.load();
  }

  // catalog_stats counts the scopes; a server without that is read object by object.
  private async hits(transport: CatalogTransport): Promise<{ hits: JsonObject[]; totals?: JsonObject[] }> {
    const takes = await transport.toolArguments?.('catalog_stats').catch((): string[] => []);
    if (takes?.includes('scopes')) {
      const stats = await transport.callTool('catalog_stats', { scopes: true });
      return { hits: rows(stats.scopes), totals: rows(stats.scope_totals) };
    }
    const hits: JsonObject[] = [];
    let cursor: number | undefined;
    do {
      const page = hitsPage(
        await transport.callTool('catalog_search', { query: '', max_results: PAGE, cursor }),
      );
      hits.push(...page.hits);
      cursor = page.next ?? undefined;
    } while (cursor !== undefined && transport === this.transport);
    return { hits };
  }

  private async load(): Promise<void> {
    const transport = this.transport;
    this.scopes = undefined;
    this.error = '';
    if (!transport) return;
    try {
      const { hits, totals } = await this.hits(transport);
      if (transport !== this.transport) return;
      // Before the rows are made: it decides whether two systems share one.
      const takes = await transport.toolArguments?.('catalog_export').catch((): string[] => []);
      this.bySystem = !!takes?.includes('system_sid');
      const scopes = scopesOf(hits, this.bySystem, totals);
      await this.preselect(transport, scopes);
      this.scopes = scopes;
    } catch (error) {
      if (transport === this.transport) this.error = error instanceof Error ? error.message : String(error);
    }
  }

  private async preselect(transport: CatalogTransport, scopes: Scope[]): Promise<void> {
    if (!this.entityId) return;
    try {
      const entity = await transport.getEntity(this.entityId);
      const kind = entity?.domain === 'BW' ? 'infoarea' : 'package';
      const own = entity && scopes.find((s) => s.name === entity.packageOrInfoarea && s.kind === kind);
      if (own) this.selected = own.key;
    } catch {
      // The first scope stays selected.
    }
  }

  private async download(scope: Scope): Promise<void> {
    const transport = this.transport;
    if (!transport || this.saving) return;
    this.saving = true;
    this.outcome = undefined;
    try {
      const format = this.format;
      const takes = await transport.toolArguments?.('catalog_export').catch((): string[] => []);
      // A diagram cannot be put together from parts.
      const paged = format !== 'mermaid' && !!takes?.includes('limit') && takes.includes('offset');
      const result = await exportPages(
        (args) => transport.callTool('catalog_export', args),
        {
          ...(scope.kind !== 'all' && { scope: { [scope.kind]: scope.name } }),
          ...(this.bySystem && scope.kind !== 'all' && scope.sid && { system_sid: scope.sid }),
          format,
          include_curation: this.curation,
          // All of it: by default the server cuts the text to what a model can read.
          max_chars: 0,
        },
        paged,
        (done, total) => (this.progress = ` ${done} of ${total}`),
      );
      const count = result.count;
      const stem = scope.kind === 'all' ? 'catalog' : `catalog-${scope.name}`;
      const name = result.filename ?? `${stem}.${format}`;
      const text = result.text;
      let saved: string | null = name;
      if (transport.saveFile) saved = await transport.saveFile(name, text);
      else download(name, text, result.mimeType ?? 'text/plain');
      const holds = count === undefined ? '' : ` with ${count} ${count === 1 ? 'object' : 'objects'}`;
      this.outcome = saved === null
        ? { ok: true, text: 'Not saved' }
        : { ok: true, text: `Saved ${saved}${holds}` };
    } catch (error) {
      const why = error instanceof Error ? error.message : String(error);
      this.outcome = {
        ok: false,
        text: /unknown tool|tool not found/i.test(why)
          ? 'This server cannot export the catalog itself; update erpl-adt, or use the command below.'
          : `Export failed: ${why}`,
      };
    } finally {
      this.saving = false;
      this.progress = '';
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
    const systems = new Set(scopes.flatMap((s) => s.sids)).size > 1;
    return html`<section>
      <erpl-section-label text="Scope"></erpl-section-label>
      <div class="scopes" role="radiogroup" aria-label="Scope">
        ${scopes.map(
          (s) => html`<label class="scope ${s.kind === 'all' ? 'whole' : ''}">
            <input
              type="radio"
              name="scope"
              .value=${s.key}
              .checked=${s.key === current.key}
              @change=${() => {
                this.selected = s.key;
                this.copied = 'no';
                this.outcome = undefined;
              }}
            />
            <span class="name ${s.kind === 'all' ? '' : 'mono'}">${s.name}</span>
            <span class="meta">${KINDS[s.kind]}</span>
            <span class="meta">${s.domains.join(', ')}</span>
            <span class="meta">${s.count} ${s.count === 1 ? 'object' : 'objects'}${s.count > s.members
              ? `, ${s.members} listed in it`
              : ''}</span>
            ${systems
              ? html`<span class="meta mono">${s.sid || (s.sids.length > 1 ? 'all systems' : '')}</span>`
              : nothing}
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
                this.outcome = undefined;
              }}
            />
            <div class="top"><span class="title">${f.title}</span><erpl-pill>${f.badge}</erpl-pill></div>
            <p class="muted">${f.text}</p>
          </label>`,
        )}
      </div>
    </section>`;
  }

  private noTables(scope: Scope): boolean {
    return this.format === 'openmetadata' && !scope.domains.some((d) => d === 'DDIC' || d === 'CDS');
  }

  private renderDownload(scope: Scope) {
    const noTables = this.noTables(scope);
    return html`<section>
      <erpl-section-label text="Download"></erpl-section-label>
      <label class="curation">
        <input type="checkbox" .checked=${this.curation}
          @change=${(e: Event) => (this.curation = (e.target as HTMLInputElement).checked)} />
        Include business context (definitions, owners, confidentiality)
      </label>
      <div class="go">
        <button type="button" class="download primary" ?disabled=${noTables || this.saving}
          @click=${() => void this.download(scope)}>${this.saving ? `Exporting…${this.progress}` : 'Download'}</button>
        ${this.outcome
          ? html`<span role=${this.outcome.ok ? 'status' : 'alert'} class=${this.outcome.ok ? 'muted' : 'warn'}>
              ${this.outcome.text}</span>`
          : nothing}
      </div>
      ${noTables
        ? html`<p class="note warn">OpenMetadata covers DDIC and CDS only: this scope exports no tables.</p>`
        : nothing}
    </section>`;
  }

  private renderCommand(scope: Scope) {
    // No command builds a CSV, and `catalog build` needs a package or InfoArea.
    if (this.format === 'csv' || scope.kind === 'all') return nothing;
    const sid = scope.sid || this.typedSid;
    const command = buildCommand(scope, sid, this.format);
    return html`<section>
      <erpl-section-label text="Reproduce from SAP"></erpl-section-label>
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
      <p class="note meta">
        This reads the system again and leaves out what was added here. Run it on a machine that reaches the system. It uses the connection saved by
        <span class="mono">erpl-adt login</span> and prints the export.
      </p>
    </section>`;
  }

  override render() {
    const scopes = this.scopes;
    const current = scopes?.find((s) => s.key === this.selected) ?? scopes?.[0];
    return html`
      <erpl-page-header title="Export" subtitle="Download what the catalog holds"></erpl-page-header>
      ${this.error ? html`<p class="error" role="alert">${this.error}</p>` : nothing}
      ${scopes && current ? [this.renderScopes(scopes, current), this.renderFormats(), this.renderDownload(current), this.renderCommand(current)] : nothing}
      ${scopes && !current
        ? html`<p class="meta">
            No package or InfoArea in the catalog yet. Fill it with <span class="mono">erpl-adt catalog sync</span>.
          </p>`
        : nothing}
      ${this.transport && !scopes && !this.error ? html`<p class="meta">Loading…</p>` : nothing}
    `;
  }
}

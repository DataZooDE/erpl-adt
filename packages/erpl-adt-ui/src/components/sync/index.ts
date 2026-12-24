// The Sync status view: what the catalog holds, and what each sync run did to it.
import { consume } from '@lit/context';
import { css, html, LitElement, nothing } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import type { CatalogStats, CatalogSyncRun } from '../../models';
import { base, capsLabel } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import '../shared/divided-table';
import type { DividedRow } from '../shared/divided-table';
import { changeLabel, formatRelative } from '../shared/format';
import '../shared/page-header';
import '../shared/pill';
import '../shared/section-label';
import { transportContext } from '../shared/transport-context';

// The server writes its times without a zone; they are shown as written, to the minute.
const minute = (at: string) => at.slice(0, 16);

/** "today 09:10", from the text of a server time. */
function when(at: string): string {
  const [year, month, day] = at.slice(0, 10).split('-').map(Number);
  if (!year || !month || !day) return minute(at);
  return `${formatRelative(new Date(year, month - 1, day), new Date())} ${at.slice(11, 16)}`;
}

/** The pill of a run that did not do all it set out to; nothing for one that did. */
function statusPill(status: string, slot?: string) {
  if (status === 'ok' || status === '') return nothing;
  const word = status.charAt(0).toUpperCase() + status.slice(1);
  return html`<erpl-pill slot=${slot ?? nothing} kind="warning">${word}</erpl-pill>`;
}

const finished = (run: CatalogSyncRun) => run.finishedAt || run.startedAt;

@customElement('erpl-sync-status')
export class ErplSyncStatus extends LitElement {
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;

  @state() private data?: { stats: CatalogStats; runs: CatalogSyncRun[] };
  @state() private error = '';

  static override styles = [
    base,
    capsLabel,
    css`
      :host { padding: var(--space-lg) var(--space-xl); }
      .strip { display: flex; flex-wrap: wrap; margin: var(--space-lg) 0; border-block: 1px solid var(--line); }
      .stat { flex: 1 1 100px; padding: var(--space-sm) var(--space-md); }
      .stat + .stat { border-left: 1px solid var(--line); }
      .stat:first-child { padding-left: 0; }
      .value { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
      .warn { color: var(--warning-ink); }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `,
  ];

  override willUpdate(changed: Map<PropertyKey, unknown>): void {
    if (changed.has('transport')) void this.load();
  }

  private async load(): Promise<void> {
    const transport = this.transport;
    this.data = undefined;
    this.error = '';
    if (!transport) return;
    try {
      const [stats, runs] = await Promise.all([transport.stats(), transport.syncStatus()]);
      if (transport === this.transport) this.data = { stats, runs };
    } catch (error) {
      if (transport === this.transport) this.error = error instanceof Error ? error.message : String(error);
    }
  }

  private renderStrip(stats: CatalogStats) {
    const entries: [string, number, boolean?][] = [
      ['Entities', stats.entityCount],
      ['Fields', stats.fieldCount],
      ['Edges', stats.edgeCount],
      ['Unresolved', stats.unresolvedEdgeCount, stats.unresolvedEdgeCount > 0],
      ['Curated', stats.curatedEntityCount],
    ];
    return html`<div class="strip">
      ${entries.map(
        ([label, value, warn]) => html`<div class="stat">
          <div class="caps">${label.toUpperCase()}</div>
          <div class="value ${warn ? 'warn' : ''}">${value}</div>
        </div>`,
      )}
    </div>`;
  }

  private renderRuns(runs: CatalogSyncRun[]) {
    const rows: DividedRow[] = runs.map((run) => ({
      id: run.id,
      cells: [
        html`<span class="mono">${minute(finished(run))}</span>`,
        run.scope,
        html`<span class="muted">${run.mode}</span>`,
        // Styled inline: a cell is rendered inside the table, out of reach of this element's styles.
        html`<div style="display:flex;flex-wrap:wrap;align-items:center;gap:var(--space-xs)">
          <span>${changeLabel(run)}</span>${statusPill(run.status)}
        </div>`,
      ],
    }));
    return html`<erpl-section-label text="Runs"></erpl-section-label>
      <erpl-divided-table
        .header=${['Finished', 'Scope', 'Mode', 'Result']}
        .columns=${[2, 3, 2, 4]}
        .rows=${rows}
        empty-text="No sync runs yet"
      ></erpl-divided-table>`;
  }

  override render() {
    const last = this.data?.runs[0];
    return html`
      <erpl-page-header title="Sync status" subtitle=${last ? `Last run ${when(finished(last))} · ${last.scope}` : ''}>
        ${last ? statusPill(last.status, 'pill') : nothing}
      </erpl-page-header>
      ${this.error ? html`<p class="error" role="alert">${this.error}</p>` : nothing}
      ${this.data ? [this.renderStrip(this.data.stats), this.renderRuns(this.data.runs)] : nothing}
      ${this.transport && !this.data && !this.error ? html`<p class="meta">Loading…</p>` : nothing}
    `;
  }
}

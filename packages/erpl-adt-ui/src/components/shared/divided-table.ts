import { css, html, LitElement, nothing } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';
import { repeat } from 'lit/directives/repeat.js';

import { base, capsLabel } from '../../theme/shared';

/**
 * One row. Cells and detail are text or lit templates; they are rendered inside the table, so they
 * can use the shared classes (`mono`, `muted`, `meta`) but not their author's styles. A row with a
 * `detail` expands; otherwise a click calls `onClick`.
 */
export interface DividedRow {
  cells: unknown[];
  detail?: unknown;
  onClick?: () => void;
  /** Identifies the row, so an open detail stays with its data when rows are re-sorted. */
  id?: string;
}

/** A dense table with 1px dividers and no card around it. */
@customElement('erpl-divided-table')
export class ErplDividedTable extends LitElement {
  @property({ attribute: false }) header?: string[];
  @property({ attribute: false }) rows: DividedRow[] = [];
  /** Relative column widths; equal when omitted. */
  @property({ attribute: false }) columns?: number[];
  @property({ attribute: 'empty-text' }) emptyText = '';

  @state() private open = new Set<string>();

  static override styles = [
    base,
    capsLabel,
    css`
      :host { display: block; overflow-x: auto; }
      .line { display: flex; align-items: center; gap: var(--space-sm); min-height: 30px; padding: 5px 0; }
      /* The same least width in every row keeps the columns aligned; a narrow table scrolls. */
      .cell { flex-basis: 0; min-width: 11ch; overflow-wrap: break-word; hyphens: auto; }
      /* Names and ids have no places to break of their own. */
      .mono { overflow-wrap: anywhere; hyphens: manual; }
      .chevron { width: 12px; flex: none; color: var(--ink-subtle); }
      .head { border-bottom: 1px solid var(--line); }
      .item + .item { border-top: 1px solid var(--line); }
      .row[tabindex] { cursor: pointer; }
      .row[tabindex]:hover { background: var(--inset-bg); }
      .detail { background: var(--inset-bg); padding: var(--space-xs) var(--space-sm) var(--space-xs) 24px; }
      .empty { padding: var(--space-xs) 0; color: var(--ink-subtle); }
    `,
  ];

  private toggle(key: string): void {
    const open = new Set(this.open);
    if (!open.delete(key)) open.add(key);
    this.open = open;
  }

  private cells(cells: unknown[], className = '') {
    return cells.map(
      (cell, i) => html`<div class="cell ${className}" style="flex-grow:${this.columns?.[i] ?? 1}">${cell}</div>`,
    );
  }

  private renderRow(row: DividedRow, key: string, indent: boolean) {
    const expands = row.detail !== undefined && row.detail !== null;
    const open = expands && this.open.has(key);
    const activate = expands ? () => this.toggle(key) : row.onClick;
    const onKey = (event: KeyboardEvent) => {
      if (event.target !== event.currentTarget || (event.key !== 'Enter' && event.key !== ' ')) return;
      event.preventDefault();
      activate?.();
    };
    return html`<div class="item">
      <div
        class="line row"
        role=${activate ? 'button' : nothing}
        tabindex=${activate ? '0' : nothing}
        aria-expanded=${expands ? String(open) : nothing}
        @click=${activate ?? nothing}
        @keydown=${activate ? onKey : nothing}
      >
        ${indent ? html`<span class="chevron" aria-hidden="true">${expands ? (open ? '▾' : '▸') : ''}</span>` : nothing}
        ${this.cells(row.cells)}
      </div>
      ${open ? html`<div class="detail">${row.detail}</div>` : nothing}
    </div>`;
  }

  override render() {
    const indent = this.rows.some((row) => row.detail !== undefined && row.detail !== null);
    return html`
      ${this.header
        ? html`<div class="line head">
            ${indent ? html`<span class="chevron"></span>` : nothing}
            ${this.cells(this.header.map((h) => h.toUpperCase()), 'caps')}
          </div>`
        : nothing}
      ${repeat(
        this.rows,
        (row, i) => row.id ?? `#${i}`,
        (row, i) => this.renderRow(row, row.id ?? `#${i}`, indent),
      )}
      ${this.rows.length === 0 && this.emptyText ? html`<div class="empty">${this.emptyText}</div>` : nothing}
    `;
  }
}

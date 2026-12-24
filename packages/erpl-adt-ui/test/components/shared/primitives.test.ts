import { html } from 'lit';
import { describe, expect, it, vi } from 'vitest';

import '../../../src/components/shared';
import type { ErplDividedTable } from '../../../src/components/shared';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';

const shadow = (el: Element) => el.shadowRoot!;
const styles = (tag: string) =>
  [(customElements.get(tag) as unknown as { elementStyles: { cssText: string }[] }).elementStyles]
    .flat()
    .map((s) => s.cssText)
    .join('');

describe('erpl-pill', () => {
  it('shows a dot and the slotted label', async () => {
    document.body.innerHTML = '<erpl-pill kind="warning">Incomplete</erpl-pill>';
    const pill = document.body.firstElementChild!;
    await settle(pill);
    expect(visibleText(pill)).toBe('Incomplete');
    expect(shadow(pill).querySelector('.dot')).not.toBeNull();
    expect(pill.getAttribute('kind')).toBe('warning');
  });

  it('is neutral by default and colours every kind from the tokens', async () => {
    const pill = await mount('erpl-pill');
    expect(pill.getAttribute('kind')).toBe('neutral');
    for (const kind of ['success', 'warning', 'danger', 'neutral', 'primary']) {
      expect(styles('erpl-pill')).toContain(`[kind="${kind}"]`);
    }
    expect(styles('erpl-pill')).toContain('var(--warning-soft)');
  });
});

describe('erpl-section-label', () => {
  it('renders the text in capitals', async () => {
    const label = await mount('erpl-section-label', { text: 'Used by' });
    expect(visibleText(label)).toBe('USED BY');
  });
});

describe('erpl-divided-table', () => {
  const rows = ['ZSDR01', 'ZSDR02', 'ZSDC01'].map((name) => ({ id: name, cells: [name, 'HCPR'] }));

  it('draws one row each, separated by 1px lines', async () => {
    const table = await mount('erpl-divided-table', { rows });
    expect(shadow(table).querySelectorAll('.row')).toHaveLength(3);
    expect(styles('erpl-divided-table')).toContain('border-top: 1px solid var(--line)');
    expect(visibleText(table)).toBe('ZSDR01 HCPR ZSDR02 HCPR ZSDC01 HCPR');
  });

  it('shows a header in capitals and the empty text without rows', async () => {
    const table = await mount('erpl-divided-table', {
      header: ['Name', 'Type'],
      rows: [],
      emptyText: 'Nothing uses this',
    });
    expect(visibleText(table)).toBe('NAME TYPE Nothing uses this');
  });

  it('expands and collapses a row with detail, by click and keyboard', async () => {
    const table = await mount<ErplDividedTable>('erpl-divided-table', {
      rows: [{ cells: ['2 parts not read'], detail: html`<span class="mono">newerFlag</span>` }],
    });
    const row = () => shadow(table).querySelector<HTMLElement>('.row')!;
    expect(row().getAttribute('aria-expanded')).toBe('false');
    expect(visibleText(table)).not.toContain('newerFlag');
    row().click();
    await settle(table);
    expect(row().getAttribute('aria-expanded')).toBe('true');
    expect(visibleText(table)).toContain('newerFlag');
    row().dispatchEvent(new KeyboardEvent('keydown', { key: 'Enter', bubbles: true }));
    await settle(table);
    expect(visibleText(table)).not.toContain('newerFlag');
  });

  it('keeps a row open with its id when the rows are reordered', async () => {
    const table = await mount<ErplDividedTable>('erpl-divided-table', {
      rows: [{ id: 'a', cells: ['a'], detail: 'detail of a' }, { id: 'b', cells: ['b'] }],
    });
    shadow(table).querySelector<HTMLElement>('.row')!.click();
    table.rows = [table.rows[1]!, table.rows[0]!];
    await settle(table);
    expect(visibleText(table)).toBe('b ▾ a detail of a');
  });

  it('calls a clickable row and leaves a plain one alone', async () => {
    const onClick = vi.fn();
    const table = await mount('erpl-divided-table', {
      rows: [{ cells: ['0CALDAY'], onClick }, { cells: ['plain'] }],
    });
    const [link, plain] = deepQueryAll<HTMLElement>(table, '.row');
    link!.click();
    expect(onClick).toHaveBeenCalledOnce();
    expect(link!.getAttribute('tabindex')).toBe('0');
    expect(plain!.hasAttribute('tabindex')).toBe(false);
  });
});

describe('erpl-kv-table', () => {
  it('lists muted keys with their values', async () => {
    const table = await mount('erpl-kv-table', {
      entries: [
        { label: 'Data type', value: 'CURR', mono: true },
        { label: 'Unit', value: html`<a href="/entity/x">0CURRENCY</a>` },
      ],
    });
    expect(visibleText(table)).toBe('Data type CURR Unit 0CURRENCY');
    expect(shadow(table).querySelector('dt')!.classList.contains('muted')).toBe(true);
    expect(shadow(table).querySelector('dd')!.classList.contains('mono')).toBe(true);
  });
});

describe('erpl-page-header', () => {
  it('shows title, subtitle, pill and actions', async () => {
    document.body.innerHTML = `
      <erpl-page-header title="Price per Unit" subtitle="BW · IOBJ · 0D_FC_PRICE">
        <erpl-pill slot="pill" kind="success">Curated</erpl-pill>
        <button slot="actions">Curate</button>
      </erpl-page-header>`;
    const header = document.body.firstElementChild!;
    await settle(header);
    expect(visibleText(header)).toBe('Price per Unit Curated BW · IOBJ · 0D_FC_PRICE Curate');
    // The `title` property is the heading, not a tooltip over the whole header.
    expect(shadow(header).firstElementChild!.getAttribute('title')).toBe('');
  });

  it('marks the larger title of an entity', async () => {
    const header = await mount('erpl-page-header', { title: 'ZSDC01', entity: true });
    expect(header.hasAttribute('entity')).toBe(true);
    expect(styles('erpl-page-header')).toContain('var(--text-entity-title-size)');
  });
});

describe('erpl-meta', () => {
  it('shows its content small and subtle', async () => {
    document.body.innerHTML = '<erpl-meta>extracted today</erpl-meta>';
    await settle(document.body.firstElementChild!);
    expect(visibleText(document.body)).toBe('extracted today');
    expect(styles('erpl-meta')).toContain('var(--ink-subtle)');
  });
});

describe('narrow tables', () => {
  const styles = (tag: string) =>
    (customElements.get(tag) as any).elementStyles.map((s: any) => s.cssText).join('');

  it('break words only where a token has nowhere else to break', () => {
    const table = styles('erpl-divided-table');
    expect(table).toMatch(/\.cell\s*\{[^}]*overflow-wrap:\s*break-word[^}]*hyphens:\s*auto/);
    expect(table).toMatch(/\.mono\s*\{[^}]*overflow-wrap:\s*anywhere/);
    expect(table).toMatch(/:host\s*\{[^}]*overflow-x:\s*auto/);
  });
});

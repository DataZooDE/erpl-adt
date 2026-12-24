// M3: the lineage MCP app shows the lens of the tool that was called, with what SQL says.
import { describe, expect, it } from 'vitest';

import { startLineageApp } from '../../src/mcp-apps/lineage-app';
import { kindLabel } from '../../src/components/shared/format';
import { deepQueryAll, settle, visibleText } from '../support/mount';
import { expected, replay } from '../support/replay';
import { viewHost } from './view-host';

type Row = Record<string, string | number>;

const cells = (root: Element) =>
  deepQueryAll(root, '.row').map((row) => [...row.querySelectorAll('.cell')].map(visibleText));
const selectedTab = (root: Element) => deepQueryAll(root, '[aria-selected="true"]').map(visibleText);

async function start(name: string, hostContext?: Record<string, unknown>) {
  const host = viewHost(replay(name), hostContext);
  await startLineageApp(host.transport, host.root);
  return host;
}

describe('lineage app', () => {
  it('shows what uses 0CURRENCY for catalog_where_used', async () => {
    const want = expected('m3_used_by');
    const host = await start('m3_used_by');
    await host.call('catalog_where_used', { id: want.id });
    expect(selectedTab(host.root)).toEqual(['Used by']);
    const rows = cells(host.root).map((row) => row.join(' | ')).sort();
    expect(rows).toEqual(
      want.rows
        .map((r: Row) =>
          [r.from_technical_name, r.from_object_type, r.from_display_name, kindLabel(String(r.kind))].join(' | '),
        )
        .sort(),
    );
    expect(rows).toHaveLength(2);
    expect(rows.map((row) => row.split(' | ').at(-1)).sort()).toEqual(['Unit', 'uses']);
  });

  it('shows the data flow of ZSDR01 for catalog_lineage', async () => {
    const want = expected('m3_downstream');
    const host = await start('m3_downstream');
    await host.call('catalog_lineage', { id: want.id });
    expect(selectedTab(host.root)).toEqual(['Downstream']);
    expect(cells(host.root).map((row) => [row[0], row.at(-1)])).toEqual(
      want.rows.map((r: Row) => [r.technical_name, String(r.depth)]),
    );
  });

  it.each([
    ['catalog_edges', 'v7_depends_on', {}, 'Depends on'],
    ['catalog_driver_tree', 'v7_drivers', {}, 'Drivers'],
  ])('opens the lens of %s from the result alone', async (tool, name, args, tab) => {
    const host = await start(name);
    await host.call(tool, { id: expected(name).id, ...args });
    expect(selectedTab(host.root)).toEqual([tab]);
  });

  it('takes the tool name of the host when an empty result does not tell', async () => {
    const host = await start('v7_depends_on', { toolInfo: { tool: { name: 'catalog_edges' } } });
    await host.call('catalog_edges', { id: expected('v7_depends_on').id },
      { structuredContent: { edges: [], has_more: false, next_cursor: null } });
    expect(selectedTab(host.root)).toEqual(['Depends on']);
  });

  it('loads a clicked entity in place and goes back', async () => {
    const want = expected('m3_used_by');
    const host = await start('m3_used_by');
    await host.call('catalog_where_used', { id: want.id });
    const view = host.root.querySelector<any>('erpl-relationships');
    deepQueryAll<HTMLElement>(host.root, '.row .cell')[0]!.click();
    await settle(host.root);
    expect(view.entityId).not.toBe(want.id);
    const back = deepQueryAll<HTMLButtonElement>(host.root, 'button.back')[0]!;
    expect(back.hidden).toBe(false);
    back.click();
    await settle(host.root);
    expect(view.entityId).toBe(want.id);
    expect(back.hidden).toBe(true);
  });

  it('asks for the depth the tool was called with', async () => {
    const want = expected('m3_downstream');
    const host = await start('m3_downstream');
    await host.call('catalog_lineage', { id: want.id, max_depth: 9 }, { structuredContent: { chain: [] } });
    const calls = host.sent.filter((m) => m.params?.name === 'catalog_lineage');
    expect(calls.map((m) => m.params!.arguments)).toEqual([{ id: want.id, max_depth: 9 }]);
  });

  it('reports the error of the tool call', async () => {
    const host = await start('m3_used_by');
    await host.call('catalog_where_used', { id: 'x' },
      { isError: true, content: [{ type: 'text', text: 'catalog is locked' }] });
    expect(visibleText(host.root)).toBe('Could not load this: catalog is locked');
  });
});

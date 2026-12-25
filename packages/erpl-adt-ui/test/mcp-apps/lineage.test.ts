// M3: the lineage MCP app shows the lens of the tool that was called, with what SQL says.
import { describe, expect, it } from 'vitest';

import { startLineageApp } from '../../src/mcp-apps/lineage-app';
import { ReplayTransport } from '../../src/transport/replay';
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
    expect(selectedTab(host.root)).toEqual(['Downstream', 'Graph']);
    expect(cells(host.root).map((row) => `${row[0]} ${row.at(-1)}`).sort()).toEqual(
      want.rows.map((r: Row) => `${r.technical_name} ${r.depth}`).sort(),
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

  it.each([
    ['down', 'x_graph_down_zsdr01', 'Downstream'],
    ['both', 'x_graph_both_zsdr01', 'Lineage'],
    ['up', 'x_graph_up_zsdc01', 'Lineage'],
  ])('draws the graph for catalog_lineage_diagram, direction %s', async (direction, name, tab) => {
    const { id, nodes } = expected(name);
    const host = await start(name);
    await host.call('catalog_lineage_diagram', { id, direction, max_depth: 5, variant: 'light' });
    expect(selectedTab(host.root)).toEqual([tab, 'Graph']);
    expect(deepQueryAll(host.root, 'rect[data-node]').map((n) => n.getAttribute('data-node')).sort()).toEqual(
      nodes.map((n: { id: string }) => n.id).sort(),
    );
    const asked = host.sent.filter((m) => m.params?.name === 'catalog_lineage_diagram').at(-1)!.params!.arguments;
    expect(asked).toEqual({ id, direction, max_depth: 5, variant: 'light', include_svg: true });
  });

  it('draws the graph for catalog_lineage when the server can', async () => {
    const { id, nodes } = expected('x_graph_down_zsdr01');
    const host = await start('x_graph_down_zsdr01');
    await host.call('catalog_lineage', { id }, { structuredContent: { chain: [] } });
    expect(deepQueryAll(host.root, 'rect[data-node]')).toHaveLength(nodes.length);
  });

  it('reports the error of the tool call', async () => {
    const host = await start('m3_used_by');
    await host.call('catalog_where_used', { id: 'x' },
      { isError: true, content: [{ type: 'text', text: 'catalog is locked' }] });
    expect(visibleText(host.root)).toBe('Could not load this: catalog is locked Retry');
  });
});

describe('lineage app, called by technical name', () => {
  const found = { id: 'e9', domain: 'BW', object_type: 'ADSO', technical_name: 'ZNAMED', display_name: 'Named' };
  const edges = { edges: [], has_more: false, next_cursor: null };
  const recorded = () => new ReplayTransport({
    calls: [
      { tool: 'catalog_get', arguments: { technical_name: 'ZNAMED', object_type: 'ADSO' }, structuredContent: found },
      { tool: 'catalog_get', arguments: { id: 'e9' }, structuredContent: found },
      { tool: 'catalog_where_used', arguments: { id: 'e9' }, structuredContent: edges },
      { tool: 'catalog_edges', arguments: { id: 'e9' }, structuredContent: edges },
    ],
  });

  it('finds the object and shows its lens', async () => {
    const host = viewHost(recorded());
    await startLineageApp(host.transport, host.root);
    await host.call('catalog_where_used', { technical_name: 'ZNAMED', object_type: 'ADSO' }, { structuredContent: edges });
    expect(host.root.querySelector<any>('erpl-relationships')?.entityId).toBe('e9');
    expect(selectedTab(host.root)).toEqual(['Used by']);
  });

  it('says so when there is no such object', async () => {
    const host = viewHost(recorded());
    await startLineageApp(host.transport, host.root);
    await host.call('catalog_where_used', { technical_name: 'ZNONE' }, { structuredContent: edges });
    expect(visibleText(host.root)).toContain('Could not load this');
  });
});

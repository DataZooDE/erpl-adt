// The "Run query" panel of a BW query page against a server with and without `bw_run_query`.
import { afterEach, describe, expect, it } from 'vitest';

import '../../../src/components/bw/run-query';
import type { ErplBwRunQuery } from '../../../src/components/bw/run-query';
import { parseBwQuery } from '../../../src/models/bw-query';
import { McpCatalogTransport } from '../../../src/transport/catalog';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';
import { fixture } from '../../support/replay';

class FakeServer extends McpCatalogTransport {
  readonly calls: { tool: string; arguments: Record<string, unknown> }[] = [];
  constructor(private readonly live: boolean, private readonly answer: unknown = {}) {
    super();
  }
  protected override async rpc(): Promise<unknown> {
    return { tools: this.live ? [{ name: 'bw_run_query', inputSchema: { properties: { query: {} } } }] : [] };
  }
  protected async toolsCall(tool: string, args: Record<string, unknown>): Promise<unknown> {
    this.calls.push({ tool, arguments: args });
    return this.answer;
  }
}

const variables = () => parseBwQuery(fixture<{ bw: Record<string, unknown> }>('queries/variables.json').bw)!.variables;

const show = (server: FakeServer) =>
  mount<ErplBwRunQuery>('erpl-bw-run-query', { query: 'ZQ', variables: variables() }, server);

const inputs = (el: Element) => deepQueryAll<HTMLInputElement>(el, 'input');

async function run(el: Element) {
  deepQueryAll<HTMLFormElement>(el, 'form')[0]!.dispatchEvent(new Event('submit', { cancelable: true }));
  await settle(el);
}

afterEach(() => document.body.replaceChildren());

describe('run query panel', () => {
  it('says how to connect when the server cannot run queries', async () => {
    const el = await show(new FakeServer(false));
    expect(visibleText(el)).toContain('catalog webui --live');
    expect(inputs(el)).toHaveLength(0);
  });

  it('offers the variables that take input, mandatory marked and defaults filled in', async () => {
    const el = await show(new FakeServer(true));
    const names = inputs(el).map((i) => i.name);
    expect(names).toContain('0D_FC_P21');
    expect(names).not.toContain('0D_FC_TR23');
    expect(inputs(el).find((i) => i.name === '0D_FC_P21')!.value).toBe('FC014');
    expect(visibleText(el)).toContain('0D_FC_P21 *');
  });

  it('sends the values and shows the result table', async () => {
    const server = new FakeServer(true, {
      structuredContent: {
        columns: [{ name: 'REGION', type: 'VARCHAR' }, { name: 'REVENUE', type: 'DOUBLE' }],
        rows: [['EMEA', 12.5], ['APJ', null]],
        truncated: true,
      },
    });
    const el = await show(server);
    const input = inputs(el).find((i) => i.name === '0D_FC_P21')!;
    input.value = 'FC001; FC002';
    input.dispatchEvent(new Event('input'));
    await run(el);
    expect(server.calls[0]!.arguments.query).toBe('ZQ');
    expect(server.calls[0]!.arguments.variables).toContain('0D_FC_P21=FC001');
    expect(server.calls[0]!.arguments.variables).toContain('0D_FC_P21=FC002');
    expect(deepQueryAll(el, 'tbody tr').map((r) => visibleText(r))).toEqual(['EMEA 12.5', 'APJ']);
    expect(visibleText(el)).toContain('Showing the first 2 rows.');
  });

  it('keeps the internal ID of a column headed by its description', async () => {
    const el = await show(new FakeServer(true, {
      structuredContent: {
        columns: [{ name: 'Key Figures', type: 'VARCHAR', id: '77XQU2PNZ6PN6OYPMQAKRILDV' }],
        rows: [['Net Sales']],
      },
    }));
    await run(el);
    const header = deepQueryAll<HTMLTableCellElement>(el, 'th')[0]!;
    expect(visibleText(header)).toBe('Key Figures');
    expect(header.title).toBe('77XQU2PNZ6PN6OYPMQAKRILDV');
  });

  it('shows the error of the server and an empty result', async () => {
    const failing = await show(new FakeServer(true, {
      isError: true, content: [{ type: 'text', text: '{"error":{"message":"no authorization"}}' }],
    }));
    await run(failing);
    expect(visibleText(failing)).toContain('no authorization');

    const empty = await show(new FakeServer(true, { structuredContent: { columns: [], rows: [] } }));
    await run(empty);
    expect(visibleText(empty)).toContain('The query returned no data.');
  });
});

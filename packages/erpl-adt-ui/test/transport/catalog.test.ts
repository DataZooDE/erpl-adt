// The tool names, arguments and error mapping every transport shares, seen through HttpTransport.
import { describe, expect, it } from 'vitest';

import { McpCatalogTransport } from '../../src/transport/catalog';
import { CatalogError } from '../../src/transport/errors';
import { HttpTransport } from '../../src/transport/http';
import { ok, toolError } from './fake-server';

function server(answer: (name: string, args: Record<string, unknown>) => unknown) {
  const calls: [string, Record<string, unknown>][] = [];
  const transport = new HttpTransport({
    fetch: async (_url, init) => {
      const { id, params } = JSON.parse(String(init!.body));
      calls.push([params.name, params.arguments]);
      return new Response(
        JSON.stringify({ jsonrpc: '2.0', id, result: answer(params.name, params.arguments) }),
      );
    },
  });
  return { transport, calls };
}

describe('CatalogTransport calls', () => {
  it('sends only what the caller asked for, in the server names', async () => {
    const { transport, calls } = server(() => ok({}));
    await transport.search('x');
    await transport.search('', {
      maxResults: 5,
      cursor: 10,
      domain: 'BW',
      objectType: 'ELEM',
      objectSubtype: 'REP',
      curatedOnly: true,
    });
    await transport.edgesTo('a', { maxResults: 20, cursor: 20 });
    await transport.edgesFrom('a', { kinds: ['unit_of'] });
    await transport.edgesFrom('a', { kinds: [] });
    await transport.lineage('a', { maxDepth: 3 });
    await transport.driverTree('a');
    await transport.syncStatus();
    await transport.stats();
    await transport.objectTypes('');
    await transport.objectSubtypes('price');
    await transport.annotate('a', { definition: 'd', confidentiality: 'Internal' });
    expect(calls).toEqual([
      ['catalog_search', { query: 'x' }],
      [
        'catalog_search',
        {
          query: '',
          max_results: 5,
          cursor: 10,
          domain: 'BW',
          object_type: 'ELEM',
          subtype: 'REP',
          curated_only: true,
        },
      ],
      ['catalog_edges', { id: 'a', direction: 'in', max_results: 20, cursor: 20 }],
      ['catalog_edges', { id: 'a', kinds: ['unit_of'] }],
      ['catalog_edges', { id: 'a' }],
      ['catalog_lineage', { id: 'a', max_depth: 3 }],
      ['catalog_driver_tree', { id: 'a' }],
      ['catalog_sync_status', {}],
      ['catalog_stats', {}],
      ['catalog_object_types', {}],
      ['catalog_object_subtypes', { query: 'price' }],
      ['catalog_annotate', { id: 'a', definition: 'd', confidentiality: 'Internal' }],
    ]);
  });

  it('reads edge pages and the lineage chain', async () => {
    const { transport } = server((name) =>
      name === 'catalog_lineage'
        ? ok({ chain: [{ kind: 'hcpr_input', depth: 1 }], truncated: true, truncated_by: 'max_depth' })
        : ok({ edges: [{ kind: 'uses' }], has_more: true, next_cursor: 50 }),
    );
    expect(await transport.edgesTo('a')).toMatchObject({
      edges: [{ kind: 'uses' }],
      hasMore: true,
      nextCursor: 50,
    });
    expect(await transport.lineage('a')).toMatchObject({
      chain: [{ kind: 'hcpr_input', depth: 1 }],
      truncated: true,
      truncatedBy: 'max_depth',
    });
  });

  it('reads the text block of a server without structuredContent', async () => {
    const { transport } = server(() => ({ content: [{ type: 'text', text: '{"entity_count":7}' }] }));
    expect((await transport.stats()).entityCount).toBe(7);
  });

  it('getEntity is null for an unknown id only', async () => {
    const unknown = server(() => toolError('No entity with id: a'));
    expect(await unknown.transport.getEntity('a')).toBeNull();
    const broken = server(() => toolError('{"message":"database is locked","category":"x"}'));
    await expect(broken.transport.getEntity('a')).rejects.toMatchObject({
      name: 'CatalogError',
      kind: 'tool',
      message: 'database is locked',
    });
  });

  it('rejects an answer without content', async () => {
    const { transport } = server(() => ({ content: [] }));
    await expect(transport.stats()).rejects.toMatchObject({ kind: 'protocol' });
    await expect(transport.stats()).rejects.toBeInstanceOf(CatalogError);
  });
});

describe('long answers', () => {
  it('reads every page of a lineage chain and asks for the whole picture', async () => {
    const calls: Record<string, unknown>[] = [];
    class Paged extends McpCatalogTransport {
      protected async toolsCall(name: string, args: Record<string, unknown>) {
        calls.push(args);
        const edges = [{ kind: 'lineage', from_id: String(args.cursor ?? 0) }];
        const structuredContent = name !== 'catalog_lineage' ? { nodes: [], edges: [] }
          : args.cursor === undefined ? { chain: edges, truncated: false, has_more: true, next_cursor: 1 }
          : { chain: edges, truncated: false };
        return { structuredContent };
      }
    }
    const transport = new Paged();
    expect((await transport.lineage('a')).chain.map((e) => e.fromId)).toEqual(['0', '1']);
    await transport.lineageDiagram('a');
    expect(calls.at(-1)).toMatchObject({ id: 'a', include_svg: true });
  });
});

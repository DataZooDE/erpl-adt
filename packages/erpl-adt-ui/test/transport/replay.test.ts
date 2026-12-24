import { readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { describe, expect, it } from 'vitest';

import { ReplayTransport, type ReplayPayload } from '../../src/transport/replay';

const here = dirname(fileURLToPath(import.meta.url));
const edges = JSON.parse(
  readFileSync(join(here, 'fixtures', 'edges_from_price.payload.json'), 'utf8'),
) as ReplayPayload;
const price = edges.calls[0]!.arguments.id as string;

describe('ReplayTransport', () => {
  it('answers edgesFrom with the recorded catalog_edges payload', async () => {
    const page = await new ReplayTransport(edges).edgesFrom(price);
    expect(page.edges.map((e) => [e.toTechnicalName, e.kind])).toEqual([
      ['0CURRENCY', 'unit_of'],
      ['0CALDAY', 'exception_ref'],
    ]);
    expect([page.hasMore, page.nextCursor]).toEqual([false, null]);
  });

  it('treats an argument left at the server default as left out', async () => {
    const transport = new ReplayTransport(edges);
    await expect(transport.edgesFrom(price, { maxResults: 50, cursor: 0 })).resolves.toBeDefined();
    const recorded = new ReplayTransport({
      calls: [
        { tool: 'catalog_sync_status', arguments: { max_results: 10 }, structuredContent: {} },
      ],
    });
    await expect(recorded.syncStatus()).resolves.toEqual([]);
  });

  it('names the missing call', async () => {
    const transport = new ReplayTransport(edges);
    await expect(transport.edgesFrom('nope', { kinds: ['uses'] })).rejects.toThrow(
      'no recorded call: catalog_edges {"id":"nope","kinds":["uses"]}',
    );
  });

  it('replays a recorded tool error and logs the calls made', async () => {
    const transport = new ReplayTransport([
      edges,
      {
        calls: [
          {
            tool: 'catalog_get',
            arguments: { id: 'x' },
            isError: true,
            text: 'No entity with id: x',
          },
        ],
      },
    ]);
    expect(await transport.getEntity('x')).toBeNull();
    expect(transport.requests).toEqual([{ tool: 'catalog_get', arguments: { id: 'x', sections: ['all'] } }]);
  });
});

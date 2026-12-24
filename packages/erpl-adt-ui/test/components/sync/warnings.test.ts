// A run shows what it could not do, and its scope in words.
import { describe, expect, it } from 'vitest';

import '../../../src/components/sync';
import { ReplayTransport } from '../../../src/transport/replay';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';

const run = {
  id: 'r1', finished_at: '2026-12-01 10:00:00', mode: 'full', scope: 'infoarea:ZA,infoarea:ZB', added: 1, status: 'ok',
  warnings: [{ message: 'objects have parts this erpl-adt does not know', count: 104 }, 'DTP list was cut'],
  incomplete_scopes: ['infoarea:ZB'], warning_count: 23,
};
const transport = () => new ReplayTransport({ calls: [
  { tool: 'catalog_stats', arguments: {}, structuredContent: { entity_count: 1 } },
  { tool: 'catalog_sync_status', arguments: {}, structuredContent: { runs: [run] } },
] });

describe('sync status', () => {
  it('words the scope and lists the warnings of a run', async () => {
    const view = await mount('erpl-sync-status', {}, transport());
    expect(visibleText(view)).toContain('InfoAreas ZA, ZB');
    // The server sends the first 20 at most, and says how many there were.
    expect(visibleText(view)).toContain('23 warnings');
    deepQueryAll<HTMLElement>(view, '.row')[0]!.click();
    await settle(view);
    const text = visibleText(view);
    expect(text).toContain('104 × objects have parts this erpl-adt does not know');
    expect(text).toContain('DTP list was cut');
    expect(text).toContain('Not read completely: InfoArea ZB');
    expect(text).toContain('21 more not listed');
  });
});

// What the sidebar shows for the recorded catalog is what SQL says about it.
import { describe, expect, it } from 'vitest';

import '../../../src/components/shell';
import { deepQueryAll, mount, visibleText } from '../../support/mount';
import { expected, replay } from '../../support/replay';

describe('sidebar equals SQL', () => {
  const links = async () => {
    const sidebar = await mount('erpl-sidebar', {}, replay('v1_sidebar'));
    return { sidebar, texts: deepQueryAll(sidebar, 'a').map(visibleText) };
  };

  it('counts per domain and in total', async () => {
    const want = expected('v1_sidebar');
    const { texts } = await links();
    expect(texts).toEqual([
      `Discover ${want.v1_footer[0].entity_count}`,
      'Sync status',
      'Export',
      ...want.v1_domain_counts.map((r: { domain: string; n: number }) => `${r.domain} ${r.n}`),
    ]);
  });

  it('footer: schema version and time of the last complete sync', async () => {
    const [want] = expected('v1_sidebar').v1_footer;
    const { sidebar } = await links();
    expect(deepQueryAll(sidebar, 'footer').map(visibleText)).toEqual([
      `A4H · schema v${want.schema_version} · synced ${want.synced} UTC`,
    ]);
  });
});

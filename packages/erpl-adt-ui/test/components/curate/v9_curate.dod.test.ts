// SQL DoD of the Curate form: what it shows is what SQL says about the fixture catalog.
import { describe, expect, it } from 'vitest';

import '../../../src/components/curate';
import { expected, replay } from '../../support/replay';
import { deepQueryAll, mount, visibleText } from '../../support/mount';

describe('erpl-curate against SQL', () => {
  it('heads the form with the entity and prefills its overlay', async () => {
    const { id, head, row } = expected('v9_curate');
    const view = await mount('erpl-curate', { entityId: id }, replay('v9_curate'));
    const [h] = head;
    expect(visibleText(deepQueryAll(view, 'erpl-page-header')[0]!)).toBe(
      `${h.display_name} ${h.domain} · ${h.object_type} · ${h.technical_name}`,
    );
    const values = deepQueryAll<HTMLInputElement>(view, 'input, textarea, select').map((c) => c.value);
    const [r] = row;
    expect(values).toEqual(
      [r.biz_definition, r.biz_owner, r.biz_lob, r.biz_confidentiality].map((v) => v ?? ''),
    );
  });
});

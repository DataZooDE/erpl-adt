// What is typed while a save is under way is not lost.
import { afterEach, describe, expect, it } from 'vitest';

import '../../../src/components/curate';
import { ReplayTransport } from '../../../src/transport/replay';
import { deepQueryAll, mount, settle } from '../../support/mount';

const entity = { id: 'x', domain: 'BW', object_type: 'ADSO', technical_name: 'ZDEMO', display_name: 'Demo' };

class Slow extends ReplayTransport {
  done!: () => void;
  constructor() {
    super({ calls: [{ tool: 'catalog_get', arguments: { id: 'x' }, structuredContent: entity }] });
  }
  override annotate(): Promise<void> {
    return new Promise((resolve) => (this.done = resolve));
  }
}

afterEach(() => document.body.replaceChildren());

describe('curate while saving', () => {
  it('takes no input until the save has ended', async () => {
    const transport = new Slow();
    const view = await mount('erpl-curate', { entityId: 'x' }, transport);
    const area = deepQueryAll<HTMLTextAreaElement>(view, 'textarea')[0]!;
    area.value = 'Draft';
    area.dispatchEvent(new Event('input'));
    await settle(view);
    const fields = () => deepQueryAll<HTMLFieldSetElement>(view, 'fieldset')[0]!;
    expect(fields().disabled).toBe(false);
    deepQueryAll<HTMLButtonElement>(view, 'button[type="submit"]')[0]!.click();
    await settle(view);
    expect(fields().disabled).toBe(true);
    for (const control of deepQueryAll(view, 'input, textarea, select')) {
      expect(fields().contains(control), control.id).toBe(true);
    }
    transport.done();
    await settle(view);
    expect(fields().disabled).toBe(false);
  });
});

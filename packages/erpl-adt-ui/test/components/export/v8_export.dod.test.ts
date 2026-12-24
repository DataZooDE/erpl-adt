// SQL DoD of the Feed export view: the scopes it offers are the ones SQL finds in the catalog.
import { describe, expect, it } from 'vitest';

import '../../../src/components/export';
import { expected, replay } from '../../support/replay';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';

const view = () => mount('erpl-feed-export', {}, replay('v8_export'));
const command = (el: Element) => deepQueryAll(el, '.command code').map(visibleText);

async function choose(el: Element, group: string, value: string) {
  const radio = deepQueryAll<HTMLInputElement>(el, `input[name="${group}"]`).find((i) => i.value.endsWith(value))!;
  radio.click();
  await settle(el);
}

/** The system id the server sends with its entities; typed by hand where it does not yet. */
async function nameSystem(el: Element, sid: string) {
  const input = deepQueryAll<HTMLInputElement>(el, 'input.sid')[0];
  if (!input) return;
  input.value = sid;
  input.dispatchEvent(new Event('input'));
  await settle(el);
}

describe('erpl-feed-export against SQL', () => {
  it('offers one row per scope of the catalog, with its object count', async () => {
    const { scopes } = expected('v8_export');
    expect(scopes).toEqual([{ domain: 'BW', scope: 'ZFIXTURES', n: 11 }]);
    const el = await view();
    expect(deepQueryAll(el, '.scope:not(.whole)').map(visibleText)).toEqual(
      scopes.map((s: { domain: string; scope: string; n: number }) => `${s.scope} InfoArea ${s.domain} ${s.n} objects`),
    );
  });

  it('writes the command for the BW scope with --infoarea, in the chosen format', async () => {
    const { scopes, systems } = expected('v8_export');
    const [{ system_sid: sid }] = systems;
    const el = await view();
    await nameSystem(el, sid);
    for (const format of ['json', 'openmetadata', 'mermaid']) {
      await choose(el, 'format', format);
      expect(command(el)).toEqual([
        `erpl-adt catalog build --sid ${sid} --infoarea ${scopes[0].scope} --format ${format}`,
      ]);
    }
  });
});

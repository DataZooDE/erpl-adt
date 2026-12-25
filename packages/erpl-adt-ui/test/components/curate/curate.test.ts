// The Curate form: what it prefills, what it writes and where it goes. Curated values are laid over
// the recorded answer: the fixture catalog holds none.
import { describe, expect, it } from 'vitest';

import '../../../src/components/curate';
import type { NavigateEvent } from '../../../src/components/shared/navigate';
import { ReplayTransport, type RecordedCall, type ReplayPayload } from '../../../src/transport/replay';
import { expected, fixture } from '../../support/replay';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';

const ID: string = expected('v9_curate').id;
const recorded = fixture<ReplayPayload>('v9_curate.payload.json').calls[0]!;

const entity = (overlay: Record<string, unknown> = {}): RecordedCall => ({
  ...recorded,
  structuredContent: { ...recorded.structuredContent, ...overlay },
});

const write = (changes: Record<string, unknown>): RecordedCall => ({
  tool: 'catalog_annotate',
  arguments: { id: ID, ...changes },
  structuredContent: { applied: 1 },
});

async function open(...calls: RecordedCall[]) {
  const transport = new ReplayTransport({ calls });
  const view = await mount('erpl-curate', { entityId: ID }, transport);
  const routes: unknown[] = [];
  view.addEventListener('erpl-navigate', (e) => routes.push((e as NavigateEvent).detail.route));
  const control = <T extends HTMLInputElement = HTMLInputElement>(name: string) =>
    deepQueryAll<T>(view, `[name="${name}"]`)[0]!;
  const enter = async (name: string, value: string) => {
    const field = control(name);
    field.value = value;
    field.dispatchEvent(new Event(field.localName === 'select' ? 'change' : 'input'));
    await settle(view);
  };
  const button = (label: string) =>
    deepQueryAll<HTMLButtonElement>(view, 'button').find((b) => visibleText(b) === label)!;
  const press = async (label: string) => {
    button(label).click();
    await settle(view);
  };
  const dirty = () => deepQueryAll(view, 'erpl-pill').map(visibleText);
  const writes = () => transport.requests.filter((r) => r.tool === 'catalog_annotate');
  return { view, routes, control, enter, button, press, dirty, writes };
}

describe('erpl-curate', () => {
  it('labels every control above it', async () => {
    const { view, control } = await open(entity());
    expect(deepQueryAll(view, 'label').map(visibleText)).toEqual([
      'Definition',
      'Owner',
      'Line of business',
      'Confidentiality',
    ]);
    for (const label of deepQueryAll<HTMLLabelElement>(view, 'label')) {
      expect(control(label.htmlFor).id).toBe(label.htmlFor);
    }
  });

  it('offers the canonical confidentiality values', async () => {
    const { control } = await open(entity());
    const options = [...control<HTMLInputElement & HTMLSelectElement>('confidentiality').options];
    expect(options.map((o) => o.value)).toEqual(['', 'Public', 'Internal', 'Confidential']);
  });

  it('maps a stored lowercase confidentiality to the canonical item, without a change', async () => {
    const { control, dirty } = await open(entity({ biz_confidentiality: 'confidential' }));
    expect(control('confidentiality').value).toBe('Confidential');
    expect(dirty()).toEqual([]);
  });

  it('keeps a stored value that is none of the canonical ones', async () => {
    const { control, dirty } = await open(entity({ biz_confidentiality: 'Restricted' }));
    expect(control('confidentiality').value).toBe('Restricted');
    expect(dirty()).toEqual([]);
  });

  it('shows the unsaved pill and allows Save only while something differs', async () => {
    const { enter, button, dirty } = await open(entity({ biz_owner: 'Sales Controlling' }));
    expect(dirty()).toEqual([]);
    expect(button('Save').disabled).toBe(true);
    await enter('owner', 'Finance');
    expect(dirty()).toEqual(['Unsaved changes']);
    expect(button('Save').disabled).toBe(false);
    await enter('owner', 'Sales Controlling ');
    expect(dirty()).toEqual([]);
  });

  it('writes only what was changed, then goes back to the entity', async () => {
    const changes = { definition: 'Price per base unit', confidentiality: 'Internal' };
    const { enter, press, routes, writes } = await open(entity({ biz_owner: 'Sales Controlling' }), write(changes));
    await enter('definition', '  Price per base unit ');
    await enter('confidentiality', 'Internal');
    await press('Save');
    expect(writes().map((w) => JSON.parse(JSON.stringify(w.arguments)))).toEqual([{ id: ID, ...changes }]);
    expect(routes).toEqual([{ name: 'entity', id: ID }]);
  });

  it('writes an emptied field as empty text', async () => {
    const { enter, press, routes } = await open(entity({ biz_lob: 'Sales' }), write({ lob: '' }));
    await enter('lob', '');
    await press('Save');
    expect(routes).toEqual([{ name: 'entity', id: ID }]);
  });

  it('stays with the input and says why when the save fails', async () => {
    const failing = { ...write({ owner: 'Finance' }), isError: true, text: 'catalog is read-only' };
    const { view, control, enter, press, routes, dirty } = await open(entity(), failing);
    await enter('owner', 'Finance');
    await press('Save');
    expect(visibleText(deepQueryAll(view, '[role="alert"]')[0]!)).toBe('Save failed: catalog is read-only');
    expect(control('owner').value).toBe('Finance');
    expect(dirty()).toEqual(['Unsaved changes']);
    expect(routes).toEqual([]);
  });

  it('goes back to the entity on Cancel without writing', async () => {
    const { enter, press, routes, writes } = await open(entity());
    await enter('owner', 'Finance');
    await press('Cancel');
    expect(writes()).toEqual([]);
    expect(routes).toEqual([{ name: 'entity', id: ID }]);
  });

  it('says so when the catalog has no such entity', async () => {
    const missing = { ...recorded, isError: true, text: `No entity with id: ${ID}`, structuredContent: undefined };
    const { view } = await open(missing);
    expect(visibleText(view)).toContain('Entity not found');
    expect(deepQueryAll(view, 'button')).toEqual([]);
  });
});

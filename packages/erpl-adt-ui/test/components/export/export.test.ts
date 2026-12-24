// The Feed export view on synthetic answers: the scopes and states the fixture catalog does not have.
import { afterEach, describe, expect, it, vi } from 'vitest';

import '../../../src/components/export';
import { ReplayTransport, type RecordedCall } from '../../../src/transport/replay';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';

const hit = (domain: string, scope: string | undefined, more: Record<string, string> = {}) => ({
  domain,
  ...(scope === undefined ? {} : { package_or_infoarea: scope }),
  ...more,
});

const page = (hits: unknown[], cursor?: number, next?: number): RecordedCall => ({
  tool: 'catalog_search',
  arguments: { query: '', max_results: 500, ...(cursor === undefined ? {} : { cursor }) },
  structuredContent: { hits, has_more: next !== undefined, next_cursor: next ?? null },
});

const view = (...calls: RecordedCall[]) => mount('erpl-feed-export', {}, new ReplayTransport({ calls }));

const sap = { system_sid: 'A4H' };
const mixed = [
  hit('BW', 'ZFIXTURES', sap),
  hit('DDIC', '$TMP', sap),
  hit('CDS', 'ZSALES', sap),
  hit('DDIC', 'ZSALES', sap),
  hit('DDIC', undefined, sap),
];

const rows = (el: Element) => deepQueryAll(el, '.scope').map(visibleText);
const command = (el: Element) => visibleText(deepQueryAll(el, '.command code')[0]!);
const copy = (el: Element) => deepQueryAll<HTMLButtonElement>(el, '.command button')[0]!;
const note = (el: Element) => deepQueryAll(el, '.note').map(visibleText);

async function choose(el: Element, group: string, ends: string) {
  deepQueryAll<HTMLInputElement>(el, `input[name="${group}"]`).find((i) => i.value.endsWith(ends))!.click();
  await settle(el);
}

afterEach(() => vi.unstubAllGlobals());

describe('erpl-feed-export', () => {
  it('lists every package and InfoArea once, BW first as SQL orders them', async () => {
    const el = await view(page(mixed));
    expect(rows(el)).toEqual([
      'ZFIXTURES InfoArea BW 1 object',
      'ZSALES Package CDS, DDIC 2 objects',
      '$TMP Package DDIC 1 object',
      'Whole catalog all objects, also those without package or InfoArea BW, CDS, DDIC 5 objects',
    ]);
  });

  it('uses --infoarea for an InfoArea and --package for a package, quoting what a shell would expand', async () => {
    const el = await view(page(mixed));
    expect(command(el)).toBe('erpl-adt catalog build --sid A4H --infoarea ZFIXTURES --format json');
    await choose(el, 'scope', '$TMP');
    await choose(el, 'format', 'mermaid');
    expect(command(el)).toBe("erpl-adt catalog build --sid A4H --package '$TMP' --format mermaid");
  });

  it('reads all pages of the catalog', async () => {
    const el = await view(page([hit('BW', 'ZONE', sap)], undefined, 500), page([hit('BW', 'ZTWO', sap)], 500));
    expect(rows(el).slice(0, -1)).toEqual(['ZONE InfoArea BW 1 object', 'ZTWO InfoArea BW 1 object']);
  });

  it('copies the command and says so', async () => {
    const writeText = vi.fn().mockResolvedValue(undefined);
    vi.stubGlobal('navigator', { clipboard: { writeText } });
    const el = await view(page(mixed));
    copy(el).click();
    await settle(el);
    expect(writeText).toHaveBeenCalledWith(command(el));
    expect(visibleText(copy(el))).toBe('Copied');
    await choose(el, 'format', 'mermaid');
    expect(visibleText(copy(el))).toBe('Copy');
  });

  it('asks to copy by hand where the clipboard is closed', async () => {
    vi.stubGlobal('navigator', {});
    const el = await view(page(mixed));
    copy(el).click();
    await settle(el);
    expect(note(el)).toContain('Copying is not available here. Select the command and copy it.');
  });

  it('asks for the system id the catalog answers do not name, and copies only then', async () => {
    const el = await view(page([hit('BW', 'ZFIXTURES')]));
    expect(command(el)).toBe('erpl-adt catalog build --sid \'<SID>\' --infoarea ZFIXTURES --format json');
    expect(copy(el).disabled).toBe(true);
    const input = deepQueryAll<HTMLInputElement>(el, 'input.sid')[0]!;
    input.value = ' a4h ';
    input.dispatchEvent(new Event('input'));
    await settle(el);
    expect(command(el)).toBe('erpl-adt catalog build --sid A4H --infoarea ZFIXTURES --format json');
    expect(copy(el).disabled).toBe(false);
  });

  it('has no system id field when the server names the system', async () => {
    const el = await view(page(mixed));
    expect(deepQueryAll(el, 'input.sid')).toEqual([]);
    expect(copy(el).disabled).toBe(false);
  });

  it('takes the system for the command from the reader where one scope holds two', async () => {
    const el = await view(page([hit('DDIC', 'ZSALES', sap), hit('DDIC', 'ZSALES', { system_sid: 'B4H' })]));
    expect(rows(el)[0]).toBe('ZSALES Package DDIC 2 objects all systems');
    expect(command(el)).toBe('erpl-adt catalog build --sid \'<SID>\' --package ZSALES --format json');
  });

  it('warns that OpenMetadata holds no tables of an InfoArea', async () => {
    const el = await view(page(mixed));
    const warning = 'OpenMetadata covers DDIC and CDS only: this scope exports no tables.';
    expect(note(el)).not.toContain(warning);
    await choose(el, 'format', 'openmetadata');
    expect(note(el)).toContain(warning);
    await choose(el, 'scope', 'ZSALES');
    expect(note(el)).not.toContain(warning);
  });

  it('says so when the catalog has nothing to export', async () => {
    const el = await view(page([]));
    expect(visibleText(el)).toContain('No package or InfoArea in the catalog yet');
    expect(deepQueryAll(el, '.command')).toEqual([]);
  });

  it('shows why the catalog could not be read', async () => {
    const el = await view({ tool: 'catalog_search', arguments: { query: '', max_results: 500 }, isError: true, text: 'database is locked' });
    expect(visibleText(deepQueryAll(el, '[role="alert"]')[0]!)).toBe('database is locked');
  });
});

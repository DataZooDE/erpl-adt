import { describe, expect, it } from 'vitest';

import '../../../src/components/preview/data-preview';
import { parseEntity } from '../../../src/models';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';

const entity = (objectType: string, extra: Record<string, unknown> = {}) =>
  parseEntity({ id: 'x', domain: 'bw', object_type: objectType, technical_name: 'ZSALES', ...extra });

const answer = {
  table: '/BIC/AZSALES2',
  what: 'active data',
  system: 'sap:44300, client 001',
  columns: [{ name: 'CUSTOMER', key: true }, { name: 'AMOUNT' }],
  rows: [['4711', '10.00'], ['4712', '']],
  limit_reached: false,
  notes: ['Filtered to OBJVERS = A.'],
};

function server(options: { live?: boolean; fail?: string; rows?: unknown[] } = {}) {
  const calls: Record<string, unknown>[] = [];
  return {
    calls,
    toolArguments: async () => (options.live === false ? [] : ['object', 'rows']),
    callTool: async (_name: string, args: Record<string, unknown>) => {
      calls.push(args);
      if (options.fail) throw new Error(options.fail);
      return options.rows ? { ...answer, rows: options.rows } : answer;
    },
  };
}

const open = (type: string, transport: ReturnType<typeof server>, extra = {}) =>
  mount('erpl-data-preview', { entity: entity(type, extra) }, transport as never);

const button = (el: Element) => deepQueryAll<HTMLButtonElement>(el, 'button')[0]!;

describe('erpl-data-preview', () => {
  it('says that a live connection is needed, and offers nothing', async () => {
    const el = await open('ADSO', server({ live: false }));
    expect(visibleText(el)).toContain('needs a live SAP connection');
    expect(visibleText(el)).toContain('--live');
    expect(deepQueryAll(el, 'button')).toHaveLength(0);
  });

  it('reads only when asked, then shows rows, their table and their system', async () => {
    const transport = server();
    const el = await open('ADSO', transport);
    expect(transport.calls).toHaveLength(0);
    button(el).click();
    await settle(el);
    expect(transport.calls[0]).toEqual({
      object: 'ZSALES', object_type: 'adso', part: undefined, rows: 100, format: 'json',
    });
    const text = visibleText(el);
    expect(text).toContain('2 rows from /BIC/AZSALES2 (active data) · live from sap:44300, client 001');
    expect(text).toContain('4712');
    expect(text).toContain('Filtered to OBJVERS = A.');
    expect(button(el).textContent!.trim()).toBe('Refresh');
  });

  it('reads again with the chosen row count and part', async () => {
    const transport = server();
    const el = await open('IOBJ', transport);
    button(el).click();
    await settle(el);
    for (const [label, value] of [['Rows', '500'], ['Which data', 'texts']]) {
      const select = deepQueryAll<HTMLSelectElement>(el, `select[aria-label="${label}"]`)[0]!;
      select.value = value!;
      select.dispatchEvent(new Event('change'));
      await settle(el);
    }
    expect(transport.calls.at(-1)).toMatchObject({ rows: 500, part: 'texts', object_type: 'infoobject' });
  });

  it('shows why a read failed, and an empty table as empty', async () => {
    const refused = await open('TABL/DT', server({ fail: 'No authorization to read ZSECRET' }));
    button(refused).click();
    await settle(refused);
    expect(visibleText(refused)).toContain('Could not read the data: No authorization to read ZSECRET');

    const empty = await open('TABL/DT', server({ rows: [] }));
    button(empty).click();
    await settle(empty);
    expect(visibleText(empty)).toContain('The table has no rows.');
  });

  it('is not there for objects without data', async () => {
    for (const [type, extra] of [['CLAS', {}], ['IOBJ', { object_subtype: 'KYF' }]] as const) {
      const el = await open(type, server(), extra);
      expect(visibleText(el)).toBe('');
    }
  });
});

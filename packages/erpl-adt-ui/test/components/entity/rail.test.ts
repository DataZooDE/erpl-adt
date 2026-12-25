// The entity rail: what it shows of one entity and where its rows lead.
import { describe, expect, it } from 'vitest';

import '../../../src/components/entity/rail';
import type { ErplEntityRail } from '../../../src/components/entity/rail';
import { ReplayTransport, type RecordedCall } from '../../../src/transport/replay';
import { mount, settle, visibleText } from '../../support/mount';
import { expected, replay } from '../../support/replay';
import { button, facts, headings, links, rows, section } from './rail.support';

const ID = 'x1';
const entity = { id: ID, domain: 'ABAP', technical_name: 'ZCL_DEMO', system_sid: 'A4H' };
const edge = (n: number, kind = 'uses_iobj') => ({
  id: `e${n}`, from_id: ID, to_id: `t${n}`, kind, resolution: 'resolved',
  to_technical_name: `ZOBJ${String(n).padStart(2, '0')}`, to_display_name: `Object ${n}`,
});

/** A rail over made-up answers; what is not given is empty. */
function synthetic(answers: Partial<Record<string, Record<string, unknown>>> = {}) {
  const call = (tool: string, args: Record<string, unknown>, empty: Record<string, unknown>): RecordedCall => ({
    tool,
    arguments: { id: ID, ...args },
    structuredContent: answers[tool] ?? empty,
  });
  return new ReplayTransport({
    calls: [
      call('catalog_get', {}, entity),
      call('catalog_edges', { max_results: 500 }, { edges: [] }),
      {
        ...call('catalog_edges', { direction: 'in', max_results: 500 }, { edges: [] }),
        structuredContent: answers.incoming ?? { edges: [] },
      },
      call('catalog_lineage', { max_depth: 3 }, { chain: [] }),
      call('catalog_driver_tree', {}, { fields: [] }),
    ],
  });
}

const rail = (transport: ReplayTransport) => mount('erpl-entity-rail', { entityId: ID }, transport);

describe('entity rail', () => {
  it('has its sections in order and no DRIVERS without a formula', async () => {
    const el = await rail(synthetic());
    expect(headings(el)).toEqual(['PROVENANCE', 'DEPENDS ON', 'USED BY', 'DOWNSTREAM']);
    expect(visibleText(section(el, 'depends-on')!)).toContain('None');
    expect(section(el, 'drivers')).toBeUndefined();
  });

  // catalog_get answers trimmed and paged unless the whole entity is asked for.
  it('asks for the whole entity', async () => {
    const transport = synthetic();
    await rail(transport);
    const gets = transport.requests.filter((request) => request.tool === 'catalog_get');
    expect(gets.map((request) => request.arguments)).toEqual([{ id: ID, sections: ['all'] }]);
  });

  it('states where the entity comes from, leaving out what the catalog does not say', async () => {
    const el = await rail(
      synthetic({
        catalog_get: { ...entity, package_or_infoarea: 'ZPKG', changed_by: 'DEVELOPER', changed_at: '2026-12-01 10:11:12' },
      }),
    );
    expect(facts(el)).toEqual({
      System: 'A4H',
      Package: 'ZPKG',
      'Changed by': 'DEVELOPER',
      'Changed at': '2026-12-01 10:11 UTC',
    });
  });

  it('shows the drivers of a calculated key figure', async () => {
    const el = await rail(
      synthetic({ catalog_driver_tree: { fields: [{ name: 'MARGIN', formula: 'REVENUE - COST' }] } }),
    );
    expect(headings(el)).toContain('DRIVERS');
    expect(rows(el, 'drivers')).toEqual(['MARGIN REVENUE - COST']);
  });

  it('lists each downstream entity once, with the fewest hops', async () => {
    const hop = (to: number, depth: number) => ({ ...edge(to, 'lineage'), depth });
    const el = await rail(
      synthetic({ catalog_lineage: { chain: [hop(1, 1), hop(2, 2), hop(1, 3)], truncated: true } }),
    );
    expect(rows(el, 'downstream')).toEqual(['ZOBJ01 1 hop', 'ZOBJ02 2 hops']);
    expect(visibleText(section(el, 'downstream')!)).toContain('continues');
  });

  it('keeps an end that is not in the catalog as text', async () => {
    const lost = { ...edge(1), resolution: 'unresolved', to_technical_name: null, to_display_name: null };
    const el = await rail(synthetic({ catalog_edges: { edges: [lost] } }));
    expect(rows(el, 'depends-on')).toEqual(['t1 uses']);
    expect(links(el, 'depends-on')).toEqual([]);
    expect(section(el, 'depends-on')!.querySelector('.name.muted.unsure')).not.toBeNull();
    expect(visibleText(section(el, 'depends-on')!)).toContain('Not in the catalog');
  });

  it('shows the first 20 and then all of a long list', async () => {
    const edges = Array.from({ length: 23 }, (_, i) => edge(i + 1));
    const el = await rail(synthetic({ catalog_edges: { edges } }));
    expect(rows(el, 'depends-on')).toHaveLength(20);
    const more = button(el, 'depends-on')!;
    expect(visibleText(more)).toBe('Show all 23');
    more.click();
    await settle(el);
    expect(rows(el, 'depends-on')).toHaveLength(23);
    expect(button(el, 'depends-on')).toBeUndefined();
  });

  it('asks the router to open the entity of a row', async () => {
    const want = expected('v5_0calday');
    const el = await mount('erpl-entity-rail', { entityId: want.id }, replay('v5_0calday'));
    const routes: unknown[] = [];
    el.addEventListener('erpl-navigate', (event) => routes.push((event as CustomEvent).detail.route));
    const [name, href] = links(el, 'used-by')[0]!;
    expect(name).toBe(want.used_by.map((r: { technical_name: string }) => r.technical_name).includes(name) ? name : '');
    expect(href).toMatch(/^\/entity\//);
    const anchor = section(el, 'used-by')!.querySelector('a')!;
    anchor.click();
    expect(routes).toEqual([{ name: 'entity', id: decodeURIComponent(href.split('/')[2]!) }]);
  });

  it('reads a data flow edge the other way: its target depends on its source', async () => {
    const flow = (n: number, kind: string) => ({
      ...edge(n, kind), from_id: `s${n}`, to_id: ID, from_technical_name: `ZSRC${n}`,
    });
    const el = await rail(
      synthetic({
        incoming: { edges: [flow(1, 'hcpr_input'), flow(2, 'lineage'), flow(3, 'attribute')] },
        catalog_edges: { edges: [edge(4, 'xref'), edge(5, 'elem-provider'), edge(6, 'trfn_lookup')] },
      }),
    );
    // In name order within one type.
    expect(rows(el, 'depends-on')).toEqual(['ZOBJ06 Lookup', 'ZSRC1 Input', 'ZSRC2 Data flow']);
    expect(rows(el, 'used-by')).toEqual(['ZOBJ04 Cross-reference', 'ZOBJ05 Query provider', 'ZSRC3 Attribute']);
  });

  it('takes "uses" as a dependency of a function module, else as a data flow', async () => {
    const el = await rail(
      synthetic({
        catalog_edges: {
          edges: [{ ...edge(1, 'uses'), from_object_type: 'FUGR/FF' }, { ...edge(2, 'uses'), from_object_type: 'ADSO' }],
        },
      }),
    );
    expect(rows(el, 'depends-on')).toEqual(['ZOBJ01 uses']);
    expect(rows(el, 'used-by')).toEqual(['ZOBJ02 uses']);
  });

  it('lists an object once with all its relations, grouped by type, with its subtype as a badge', async () => {
    const to = (n: number, type: string, more: Record<string, unknown> = {}) =>
      ({ ...edge(n, 'uses_iobj'), to_object_type: type, ...more });
    const el = await rail(
      synthetic({
        catalog_edges: {
          edges: [to(2, 'ELEM', { to_subtype: 'REP' }), to(3, 'ADSO'), to(1, 'ADSO', { kinds: ['uses_iobj', 'attribute'] }),
            to(3, 'ADSO', { id: 'e3b', kind: 'attribute' })],
        },
      }),
    );
    expect(rows(el, 'depends-on')).toEqual(['ZOBJ01 uses, Attribute', 'ZOBJ03 uses, Attribute', 'ZOBJ02 uses']);
    expect([...section(el, 'depends-on')!.querySelectorAll('erpl-type-badge')].map((b) => b.getAttribute('code') ?? (b as HTMLElement & { code: string }).code))
      .toEqual(['ADSO', 'ADSO', 'REP']);
  });

  it('narrows a long list by name or type', async () => {
    const el = await rail(synthetic({ catalog_edges: { edges: Array.from({ length: 12 }, (_, i) => edge(i + 1)) } }));
    const input = section(el, 'depends-on')!.querySelector('input')!;
    input.value = 'zobj07';
    input.dispatchEvent(new Event('input'));
    await settle(el);
    expect(rows(el, 'depends-on')).toEqual(['ZOBJ07 uses']);
  });

  it('points from an empty Downstream to Used by', async () => {
    const el = await rail(synthetic({ incoming: { edges: [{ ...edge(1, 'uses_iobj'), from_id: 't1', to_id: ID, from_technical_name: 'ZUSER' }] } }));
    expect(visibleText(section(el, 'downstream')!)).toContain('see Used by (1)');
  });

  it('says which section could not be loaded and keeps the others', async () => {
    const transport = synthetic({ catalog_edges: { edges: [edge(1)] } });
    transport.lineage = () => Promise.reject(new Error('boom'));
    const el = await rail(transport);
    expect(visibleText(section(el, 'downstream')!)).toContain('Could not load: boom');
    expect(rows(el, 'depends-on')).toEqual(['ZOBJ01 uses']);
  });

  it('follows the entity it is given', async () => {
    const el = await mount<ErplEntityRail>(
      'erpl-entity-rail',
      { entityId: expected('v5_0calday').id },
      replay('v5_0calday', 'v5_0currency'),
    );
    el.entityId = expected('v5_0currency').id;
    await settle(el);
    expect(rows(el, 'used-by').sort()).toEqual(['0D_FC_PRICE Unit', 'ZSDC01 uses']);
  });
});

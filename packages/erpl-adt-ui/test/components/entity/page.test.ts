import { describe, expect, it, vi } from 'vitest';

import '../../../src/components/entity/page';
import { NAVIGATE_EVENT, type NavigateEvent } from '../../../src/components/shared';
import { ReplayTransport, type ReplayPayload } from '../../../src/transport/replay';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';
import { expected, fixture } from '../../support/replay';

type Page = HTMLElement & {
  entityId: string;
  now?: Date;
  transport?: unknown;
  updateComplete: Promise<boolean>;
};

/** 09:00 is when the pinned fixture was extracted. */
const SAME_DAY = new Date('2026-12-24T12:00:00');

/** A recorded entity with some keys replaced, as a transport. */
function variant(name: string, changes: Record<string, unknown>): ReplayTransport {
  const payload = fixture<ReplayPayload>(`${name}.payload.json`);
  Object.assign(payload.calls[0]!.structuredContent!, changes);
  return new ReplayTransport(payload);
}

function open(name: string, changes: Record<string, unknown> = {}, now = SAME_DAY): Promise<Page> {
  return mount<Page>('erpl-entity-page', { entityId: expected(name).id, now }, variant(name, changes));
}

const pills = (el: Element) => deepQueryAll(el, 'erpl-pill').map(visibleText);
const one = (el: Element, selector: string) => deepQueryAll<HTMLElement>(el, selector)[0];
// The page's own fields section: the BW section inside the page has tables and labels of its own.
const fieldsTable = (page: Element) => page.shadowRoot!.querySelector<HTMLElement>('erpl-divided-table');
const sectionLabels = (page: Element) =>
  [...page.shadowRoot!.querySelectorAll('erpl-section-label')].map(visibleText);

describe('erpl-entity-page', () => {
  it('is one page without tabs: title, subtitle, business context, BW section, fields', async () => {
    const page = await open('v3_0d_fc_price');
    const text = visibleText(page);
    expect(text).toContain('Price per Unit of Measure (Analytic Engine - Demo)');
    expect(text).toContain('BW · IOBJ · 0D_FC_PRICE · extracted today');
    expect(deepQueryAll(page, '[role="tab"], [role="tablist"]')).toHaveLength(0);
    expect(deepQueryAll(page, 'erpl-bw-section')).toHaveLength(1);
    expect(text.indexOf('BUSINESS CONTEXT')).toBeLessThan(text.indexOf('FIELDS'));
    for (const removed of ['System-extracted', 'Fresh', 'Entity ID', 'Object type']) {
      expect(text).not.toContain(removed);
    }
  });

  it('hands the entity and the transport to the BW section', async () => {
    const page = await open('v3_zsdc01');
    const bw = one(page, 'erpl-bw-section') as HTMLElement & {
      entity?: { technicalName: string };
      transport?: unknown;
    };
    expect(bw.entity?.technicalName).toBe('ZSDC01');
    expect(bw.transport).toBe(page.transport);
  });

  it('says how long ago the entity was extracted, and calls it stale after a week', async () => {
    const week = await open('v3_zsdc01', {}, new Date('2026-12-31T12:00:00'));
    expect(visibleText(week)).toContain('extracted 7 days ago');
    expect(pills(week)).toEqual([]);
    const older = await open('v3_zsdc01', {}, new Date('2027-01-01T12:00:00'));
    expect(visibleText(older)).toContain('extracted 2026-12-24');
    expect(pills(older)).toEqual(['Stale']);
  });

  it('shows at most one pill: Incomplete before Curated before Stale', async () => {
    const late = new Date('2027-03-01T12:00:00');
    const curated = { biz_curated_at: '2026-12-24 10:00:00' };
    expect(pills(await open('v3_ztrfn_complex', curated, late))).toEqual(['Incomplete']);
    expect(pills(await open('v3_zsdc01', curated, late))).toEqual(['Curated']);
    expect(pills(await open('v3_zsdc01'))).toEqual([]);
  });

  it('counts an entity as curated by its attribution, not by a business field', async () => {
    expect(pills(await open('v3_zsdc01', { biz_owner: 'Sales Controlling' }))).toEqual([]);
    expect(pills(await open('v3_zsdc01', { biz_curated_by: 'steward' }))).toEqual(['Curated']);
  });

  it('shows the business context, with the confidentiality in its canonical spelling', async () => {
    const page = await open('v3_0d_fc_price', {
      biz_definition: 'Price per base unit, averaged per calendar day (AV0)',
      biz_owner: 'Sales Controlling',
      biz_lob: 'Sales',
      biz_confidentiality: 'internal',
      biz_curated_by: 'steward',
      biz_curated_at: '2026-12-24 11:30:43.272409',
    });
    const text = visibleText(page);
    expect(text).toContain('Definition Price per base unit, averaged per calendar day (AV0)');
    expect(text).toContain('Owner Sales Controlling');
    expect(text).toContain('Line of business Sales');
    expect(text).toContain('Confidentiality Internal');
    expect(text).toContain('Curated at 2026-12-24 11:30 UTC');
    expect(text).not.toContain('272409');
    expect(text).not.toContain('Not curated yet');
  });

  it('offers to curate an entity without business context', async () => {
    const page = await open('v3_zsdc01');
    expect(visibleText(page)).toContain('Not curated yet');
    const links = deepQueryAll<HTMLAnchorElement>(page, 'a').map((a) => a.getAttribute('href'));
    const curate = `/curate/${expected('v3_zsdc01').id}`;
    expect(links.filter((href) => href === curate)).toHaveLength(2); // the button and the link
  });

  it('read-only: no Curate, no menu, no offer to add context', async () => {
    const page = await mount(
      'erpl-entity-page',
      { entityId: expected('v3_zsdc01').id, readOnly: true, now: SAME_DAY },
      variant('v3_zsdc01', {}),
    );
    expect(visibleText(page)).toContain('Not curated yet');
    expect(visibleText(page)).not.toContain('Curate ');
    expect(visibleText(page)).not.toContain('Add business context');
    expect(one(page, 'a.primary')).toBeUndefined();
    expect(one(page, 'button[aria-label="More actions"]')).toBeUndefined();
  });

  it('curates, exports and relates from the header', async () => {
    const id = expected('v3_zsdc01').id as string;
    const page = await open('v3_zsdc01');
    const routes: unknown[] = [];
    const listen = (event: Event) => routes.push((event as NavigateEvent).detail.route);
    document.body.addEventListener(NAVIGATE_EVENT, listen);
    const more = () => one(page, 'button[aria-label="More actions"]')!;
    const items = () => deepQueryAll<HTMLElement>(page, '[role="menuitem"]');

    one(page, 'a.primary')!.click();
    expect(items()).toHaveLength(0);
    for (const label of ['Export', 'Relationships']) {
      more().click();
      await settle(page);
      expect(more().getAttribute('aria-expanded')).toBe('true');
      expect(items().map(visibleText)).toEqual(['Export', 'Relationships']);
      items().find((item) => visibleText(item) === label)!.click();
      await settle(page);
      expect(items()).toHaveLength(0);
    }
    document.body.removeEventListener(NAVIGATE_EVENT, listen);
    expect(routes).toEqual([{ name: 'curate', id }, { name: 'feed', entity: id }, { name: 'relate', id }]);
  });

  it('closes the menu with Escape and by a click elsewhere', async () => {
    const page = await open('v3_zsdc01');
    const more = () => one(page, 'button[aria-label="More actions"]')!;
    const items = () => deepQueryAll<HTMLElement>(page, '[role="menuitem"]');
    more().click();
    await settle(page);
    items()[0]!.dispatchEvent(new KeyboardEvent('keydown', { key: 'Escape', bubbles: true, composed: true }));
    await settle(page);
    expect(items()).toHaveLength(0);
    more().click();
    await settle(page);
    document.body.click();
    await settle(page);
    expect(items()).toHaveLength(0);
  });

  it('expands a field to its check table, fixed values and annotations', async () => {
    const field = {
      name: 'STATUS',
      data_type: 'CHAR',
      length: 1,
      check_table: 'ZSTATUS',
      fixed_values: [{ low: 'A', text: 'Active' }, { low: '1', high: '9', text: 'Numbered' }],
      annotations: ["@EndUserText.label: 'Status'"],
    };
    const page = await open('v3_zsdc01', { fields: [field, { name: 'PLAIN' }] });
    const table = fieldsTable(page)!;
    const rows = deepQueryAll<HTMLElement>(table, '.row');
    expect(rows.map((row) => row.getAttribute('aria-expanded'))).toEqual(['false', null]);
    expect(visibleText(table)).not.toContain('ZSTATUS');
    rows[0]!.click();
    await settle(page);
    const text = visibleText(table);
    expect(text).toContain('Check table ZSTATUS');
    expect(text).toContain('A Active');
    expect(text).toContain('1 – 9 Numbered');
    expect(text).toContain("@EndUserText.label: 'Status'");
  });

  it('expands a BW key figure to its aggregation, unit and exception aggregation', async () => {
    const page = await open('v3_0d_fc_price');
    const table = fieldsTable(page)!;
    deepQueryAll<HTMLElement>(table, '.row')[0]!.click();
    await settle(page);
    const text = visibleText(table);
    expect(text).toContain('Aggregation SUM');
    expect(text).toContain('Unit 0CURRENCY');
    expect(text).toContain('Exception aggregation AV0 by 0CALDAY');
    expect(text).not.toContain('media_type');
  });

  it('leaves the fields section out when there are none', async () => {
    const page = await open('v3_ztrfn_complex');
    expect(sectionLabels(page)).toEqual(['BUSINESS CONTEXT']);
    expect(fieldsTable(page)).toBeNull();
  });

  it('loads the next entity when the id changes, and drops a late answer', async () => {
    const transport = new ReplayTransport(
      ['v3_zsdc01', 'v3_zt133e1'].map((name) => fixture<ReplayPayload>(`${name}.payload.json`)),
    );
    const page = await mount<Page>('erpl-entity-page', { now: SAME_DAY }, transport);
    expect(visibleText(page)).toBe('Select an entity');
    page.entityId = expected('v3_zsdc01').id;
    await page.updateComplete;
    page.entityId = expected('v3_zt133e1').id;
    await settle(page);
    expect(visibleText(page)).toContain('BW · ADSO · ZT133E1');
    expect(visibleText(page)).not.toContain('ZSDC01');
  });

  it('says so when there is no such entity', async () => {
    const transport = new ReplayTransport({
      calls: [{ tool: 'catalog_get', arguments: { id: 'gone' }, isError: true, text: 'No entity with id gone' }],
    });
    const page = await mount<Page>('erpl-entity-page', { entityId: 'gone' }, transport);
    expect(visibleText(page)).toContain('This entity is not in the catalog.');
  });

  it('reports a failed load and tries again', async () => {
    const transport = variant('v3_zsdc01', {});
    const get = vi.spyOn(transport, 'getEntity').mockRejectedValueOnce(new Error('server is gone'));
    const page = await mount<Page>(
      'erpl-entity-page',
      { entityId: expected('v3_zsdc01').id, now: SAME_DAY },
      transport,
    );
    expect(visibleText(page)).toContain('Could not load this entity: server is gone');
    one(page, 'button')!.click();
    await settle(page);
    expect(get).toHaveBeenCalledTimes(2);
    expect(visibleText(page)).toContain('Sales: orders and billing');
  });

  it('leaves out the field list on a query page: the rows, columns and key figures say it better', async () => {
    const page = await open('x_query_customer');
    expect(one(page, 'erpl-bw-section')).toBeDefined();
    expect(sectionLabels(page)).not.toContain('FIELDS');
  });
});

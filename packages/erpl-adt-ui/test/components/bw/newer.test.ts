// Exceptions in words, definitions a system cannot deliver, unread parts and setting names.
import { describe, expect, it } from 'vitest';

import '../../../src/components/bw';
import { parseEntity } from '../../../src/models';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';
import { tableRows } from './support';

const show = (objectType: string, bw: unknown) =>
  mount('erpl-bw-section', { entity: parseEntity({ id: 'q', domain: 'BW', object_type: objectType, bw }) });

const query = (definition: unknown) => ({
  query_components: [{ role: 'component', ordinal: 0, definition }],
});

describe('query exceptions', () => {
  it('reads the structured exceptions of a newer server', async () => {
    const el = await show('ELEM', query({ exceptions: [{
      description: 'Total', active: true, key_figures: [{ id: 'M', name: 'Revenue', key_figure: 'ZREV' }],
      levels: [
        { level: 'Critical1', severity: 'critical', rank: 4, grade: 1, color: 'yellow', operator: 'Between', low: '5', high: '30' },
        { level: 'Bad1', severity: 'bad', rank: 7, grade: 1, color: 'red', operator: 'Between', low: '30' },
      ],
    }] }));
    expect(tableRows(el, 'exceptions')).toEqual([['Total', 'Revenue', 'Level 4 (critical): 5 to 30 Level 7 (bad): from 30']]);
  });

  it('reads the raw ones of an older server', async () => {
    const el = await show('ELEM', query({ main_component: {
      rows: [{ kind: 'CustomDimension', info_object_name: 'S', members: [{ id: 'M1', description: { value: 'Revenue' } }] }],
      exceptions: [{ description: { value: 'Low' }, defined_cell_first_struc: { member: 'M1' },
        tokens: [{ alert_level: 'Good2', operator: 'LessThan', from_value: { value: '10' } }] }],
    } }));
    expect(tableRows(el, 'exceptions')).toEqual([['Low', 'Revenue', 'Level 2 (good): < 10']]);
  });
});

describe('definitions a reader can follow', () => {
  it('says why there are no details', async () => {
    const el = await show('TRFN', { details_unavailable: { reason: 'the system has no REST resource' } });
    expect(visibleText(el)).toContain('Details not available from this system: the system has no REST resource');
  });

  it('says that a transformation or load without a definition has none read', async () => {
    const el = await show('DTPA', {});
    expect(visibleText(el)).toContain('No definition of this object was read');
  });

  it('words the unread parts', async () => {
    const el = await show('ADSO', { schema_complete: false, unknown_parts: ['source.segment.element@newAttr', 'newerFlag'] });
    deepQueryAll<HTMLButtonElement>(el, 'button')[0]!.click();
    await settle(el);
    expect(visibleText(el)).toContain('Attribute newAttr of source › segment › element');
    expect(visibleText(el)).toContain('Element newerFlag');
  });

  it('labels raw settings in words', async () => {
    const el = await show('ADSO', { adso_settings: { settings: { extendedAqTable: false, checkDeltaConsistency: true } } });
    const text = visibleText(el);
    expect(text).toContain('Extended AQ table No');
    expect(text).toContain('Check delta consistency Yes');
  });
});

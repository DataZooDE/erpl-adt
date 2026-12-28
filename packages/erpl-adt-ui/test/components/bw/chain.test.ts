// The page of a process chain: when it starts, and its steps in order.
import { afterEach, describe, expect, it } from 'vitest';

import '../../../src/components/bw';
import type { ErplBwSection } from '../../../src/components/bw';
import { parseEntity } from '../../../src/models';
import { mount, visibleText } from '../../support/mount';
import { block, facts, tableRows } from './support';

const chain = (settings: Record<string, unknown>, steps: Record<string, unknown>[] = []) =>
  mount<ErplBwSection>('erpl-bw-section', {
    entity: parseEntity({
      id: 'E1', domain: 'BW', object_type: 'RSPC', technical_name: 'ZLOAD',
      bw: { chain_settings: settings, chain_steps: steps },
    }),
  });

afterEach(() => document.body.replaceChildren());

describe('a process chain', () => {
  it('lists its steps, what they run and what they wait for', async () => {
    const el = await chain({ start_type: 'scheduled', start_date: '2026-12-01', start_time: '04:00:00', repeats_every: '1 days' }, [
      { ordinal: 1, position: 2, step_type: 'DTP_LOAD', variant: 'DTP_1', objects: [{ type: 'DTPA', name: 'DTP_1' }],
        load_source: 'ZSRC', load_target: 'ZTGT', after_success: [{ type: 'TRIGGER', variant: 'ZSTART', number: 1 }] },
      { ordinal: 0, position: 1, step_type: 'TRIGGER', variant: 'ZSTART' },
      { ordinal: 2, position: 3, step_type: 'ZOWN', variant: 'ZREPAIR', after_failure: [{ type: 'DTP_LOAD', variant: 'DTP_1', number: 1 }] },
    ]);
    expect(facts(el, 'chain')).toEqual({ Starts: 'Scheduled from 2026-12-01 04:00:00', 'Repeats every': '1 days' });
    expect(tableRows(el, 'chain-steps')).toEqual([
      ['1', 'Start (TRIGGER)', 'ZSTART', ''],
      ['2', 'Data transfer (DTP_LOAD)', 'DTP_1 (ZSRC → ZTGT)', 'ZSTART'],
      ['3', 'ZOWN', 'ZREPAIR', 'if failed: DTP_1'],
    ]);
    expect(block(el, 'other')).toBeUndefined();
  });

  it('says what starts it', async () => {
    expect(facts(await chain({ start_type: 'by_chain_or_program' }), 'chain').Starts).toBe('By another chain or a program');
    expect(facts(await chain({ start_type: 'event', start_event: 'ZFILE_IN' }), 'chain').Starts).toBe('Event ZFILE_IN');
    expect(visibleText(await chain({ start_type: 'immediate' }))).toContain('Immediately');
  });
});

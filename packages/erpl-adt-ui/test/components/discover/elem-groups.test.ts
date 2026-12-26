// The tree names the groups of query elements by BW element kind, the code beside the name.
import { describe, expect, it } from 'vitest';

import { groupName, subtypeName, subtypeOrder } from '../../../src/components/shared/types';

describe('query element groups', () => {
  it('names the type and its subtypes', () => {
    expect(groupName('ELEM')).toBe('Query elements');
    expect(groupName('ADSO')).toBe('ADSO');
    expect(subtypeName('ELEM', 'REP')).toBe('Queries');
    expect(subtypeName('ELEM', 'CKF')).toBe('Calculated key figures');
    expect(subtypeName('ELEM', 'RKF')).toBe('Restricted key figures');
    expect(subtypeName('ELEM', 'STR')).toBe('Structures');
    expect(subtypeName('ELEM', 'VAR')).toBe('Variables');
    expect(subtypeName('ELEM', 'XYZ')).toBeNull();
    expect(subtypeName('IOBJ', 'CHA')).toBeNull();
  });

  it('puts queries first, then the other named kinds, then the rest by code', () => {
    expect(['RKF', 'ZZZ', 'CKF', 'REP', 'AAA'].sort((a, b) => subtypeOrder('ELEM', a, b)))
      .toEqual(['REP', 'CKF', 'RKF', 'AAA', 'ZZZ']);
    expect(['KYF', 'CHA'].sort((a, b) => subtypeOrder('IOBJ', a, b))).toEqual(['CHA', 'KYF']);
  });
});

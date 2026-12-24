import { describe, expect, it } from 'vitest';

import { base, tokens } from '../../src/theme';
import source from '../../../../design/tokens.json';

describe('tokens', () => {
  it('carry every colour of design/tokens.json', () => {
    const names: Record<string, string> = source.cssName;
    for (const [key, value] of Object.entries(source.color)) {
      const name = names[key] ?? key.replace(/[A-Z]/g, (c) => `-${c.toLowerCase()}`);
      const want = value.startsWith('#') ? value.toUpperCase() : value.replace(/,\s*/g, ', ');
      expect(tokens.cssText).toContain(`--${name}: ${want};`);
    }
  });

  it('give components the type scale by variable, not by literal colour', () => {
    expect(base.cssText).toContain('var(--text-body-size)');
    expect(base.cssText).not.toMatch(/#[0-9A-Fa-f]{6}/);
  });
});

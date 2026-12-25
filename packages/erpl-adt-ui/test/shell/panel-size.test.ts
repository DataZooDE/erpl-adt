// The logic of a resizable panel: clamping, keys, persistence.
import { beforeEach, describe, expect, it } from 'vitest';

import { clampSize, keySize, loadSize, PanelSize } from '../../src/shell/panel-size';

const KEY = 'erpl-adt-ui.width.rail';
let max = 800;
const rail = () => new PanelSize({ name: 'width.rail', initial: 300, min: 220, max: () => max });

beforeEach(() => {
  localStorage.clear();
  max = 800;
});

describe('clampSize', () => {
  it('keeps a size between its bounds, and at the minimum when the room is smaller than that', () => {
    expect(clampSize(100, 220, 800)).toBe(220);
    expect(clampSize(900, 220, 800)).toBe(800);
    expect(clampSize(300.6, 220, 800)).toBe(301);
    expect(clampSize(300, 220, 100)).toBe(220);
  });
});

describe('loadSize', () => {
  it.each(['', 'wide', '-5', '0', '1e999', 'NaN', '300px'])('ignores the stored value %j', (stored) => {
    localStorage.setItem(KEY, stored);
    expect(loadSize('width.rail')).toBeUndefined();
    expect(rail().size).toBe(300);
  });

  it('reads a stored size', () => {
    localStorage.setItem(KEY, '444');
    expect(rail().size).toBe(444);
  });

  it('survives a browser without storage', () => {
    const broken = { getItem: () => { throw new Error('blocked'); } } as unknown as Storage;
    expect(loadSize('width.rail', broken)).toBeUndefined();
  });
});

describe('PanelSize', () => {
  it('stores only when the change is final, one key per panel', () => {
    const panel = rail();
    panel.set(400, false);
    expect(localStorage.getItem(KEY)).toBeNull();
    panel.set(410);
    expect(localStorage.getItem(KEY)).toBe('410');
    expect(localStorage.length).toBe(1);
  });

  it('clamps to the room there is, and remembers what was wanted', () => {
    const panel = rail();
    panel.set(700);
    max = 500; // the window shrinks
    expect(panel.size).toBe(500);
    max = 800;
    expect(panel.size).toBe(700);
  });

  it('reset goes back to the default and forgets the stored value', () => {
    const panel = rail();
    panel.set(500);
    panel.reset();
    expect(panel.size).toBe(300);
    expect(localStorage.getItem(KEY)).toBeNull();
  });

  it('remembers being collapsed', () => {
    const panel = rail();
    panel.collapse(true);
    expect(rail().collapsed).toBe(true);
    panel.collapse(false);
    expect(rail().collapsed).toBe(false);
    expect(localStorage.length).toBe(0);
  });
});

describe('keySize', () => {
  const at = (key: string, shift = false, grows: 'ArrowLeft' | 'ArrowRight' | 'ArrowDown' = 'ArrowRight') =>
    keySize(key, { shift, grows, size: 300, min: 220, max: 800 });

  it('moves in steps, larger ones with Shift', () => {
    expect(at('ArrowRight')).toBe(310);
    expect(at('ArrowLeft')).toBe(290);
    expect(at('ArrowRight', true)).toBe(350);
    // A panel to the right of its splitter grows when the splitter moves left.
    expect(at('ArrowLeft', false, 'ArrowLeft')).toBe(310);
    expect(at('ArrowDown', false, 'ArrowDown')).toBe(310);
    expect(at('ArrowUp', false, 'ArrowDown')).toBe(290);
  });

  it('jumps to the ends with Home and End, and leaves other keys alone', () => {
    expect(at('Home')).toBe(220);
    expect(at('End')).toBe(800);
    expect(at('ArrowUp')).toBeUndefined();
    expect(at('a')).toBeUndefined();
  });
});

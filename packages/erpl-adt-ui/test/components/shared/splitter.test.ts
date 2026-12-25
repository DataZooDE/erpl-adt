// <erpl-splitter> over a PanelSize: what the keyboard and the pointer do, and what it says of itself.
import { beforeEach, describe, expect, it } from 'vitest';

import '../../../src/components/shared/splitter';
import { PanelSize } from '../../../src/shell/panel-size';
import { mount, settle } from '../../support/mount';

let panel: PanelSize;

async function open(props: Record<string, unknown> = {}) {
  const view = await mount('erpl-splitter', { panel, label: 'Resize details', pane: 'after', ...props });
  const separator = view.shadowRoot!.querySelector<HTMLElement>('[role="separator"]')!;
  const key = async (name: string, shiftKey = false) => {
    separator.dispatchEvent(new KeyboardEvent('keydown', { key: name, shiftKey, bubbles: true }));
    await settle(view);
  };
  const pointer = async (type: string, clientX: number) => {
    separator.dispatchEvent(Object.assign(new Event(type, { bubbles: true, cancelable: true }),
      { clientX, clientY: 0, button: 0, pointerId: 1 }));
    await settle(view);
  };
  return { view, separator, key, pointer };
}

beforeEach(() => {
  localStorage.clear();
  panel = new PanelSize({ name: 'width.rail', initial: 300, min: 220, max: () => 800 });
});

const aria = (el: Element) =>
  ['aria-orientation', 'aria-valuenow', 'aria-valuemin', 'aria-valuemax', 'tabindex', 'aria-label']
    .map((name) => el.getAttribute(name));

describe('erpl-splitter', () => {
  it('is a focusable vertical separator that states its value and bounds', async () => {
    const { separator } = await open();
    expect(aria(separator)).toEqual(['vertical', '300', '220', '800', '0', 'Resize details']);
  });

  it('resizes with the keyboard and resets with Enter', async () => {
    const { separator, key } = await open();
    await key('ArrowLeft', true);
    expect(separator.getAttribute('aria-valuenow')).toBe('350');
    expect(localStorage.getItem('erpl-adt-ui.width.rail')).toBe('350');
    await key('End');
    expect(panel.size).toBe(800);
    await key('Home');
    expect(panel.size).toBe(220);
    await key('Enter');
    expect(panel.size).toBe(300);
    expect(localStorage.length).toBe(0);
  });

  it('follows a drag, stores it at the end, and a click stores nothing', async () => {
    const { pointer } = await open();
    await pointer('pointerdown', 1000);
    await pointer('pointerup', 1000);
    expect(localStorage.length).toBe(0);
    await pointer('pointerdown', 1000);
    await pointer('pointermove', 900);
    expect(panel.size).toBe(400);
    expect(localStorage.length).toBe(0);
    await pointer('pointerup', 900);
    expect(localStorage.getItem('erpl-adt-ui.width.rail')).toBe('400');
    await pointer('pointermove', 500);
    expect(panel.size).toBe(400);
  });

  it('resets on a double click', async () => {
    panel.set(500);
    const { view, separator } = await open();
    separator.dispatchEvent(new MouseEvent('dblclick', { bubbles: true }));
    await settle(view);
    expect(panel.size).toBe(300);
  });

  it('collapses and expands with its button', async () => {
    const { view, separator } = await open({ collapsible: 'details' });
    const button = () => view.shadowRoot!.querySelector('button')!;
    expect(button().getAttribute('aria-label')).toBe('Collapse details');
    button().click();
    await settle(view);
    expect(panel.collapsed).toBe(true);
    expect(button().getAttribute('aria-label')).toBe('Expand details');
    expect(button().getAttribute('aria-expanded')).toBe('false');
    expect(separator.getAttribute('aria-valuenow')).toBe('0');
    button().click();
    await settle(view);
    expect(panel.collapsed).toBe(false);
  });
});

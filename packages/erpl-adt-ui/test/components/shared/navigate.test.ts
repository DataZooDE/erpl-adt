import { describe, expect, it, vi } from 'vitest';

import { followLink } from '../../../src/components/shared/navigate';

const click = (init: MouseEventInit = {}) => new MouseEvent('click', { cancelable: true, button: 0, ...init });

describe('followLink', () => {
  it('turns a plain click into an erpl-navigate event that crosses shadow roots', () => {
    const host = document.createElement('div');
    const inner = document.createElement('span');
    host.attachShadow({ mode: 'open' }).append(inner);
    const heard = vi.fn();
    host.addEventListener('erpl-navigate', (e) => heard((e as CustomEvent).detail.route));
    const event = click();
    followLink(inner, event, { name: 'entity', id: 'a' });
    expect(event.defaultPrevented).toBe(true);
    expect(heard).toHaveBeenCalledWith({ name: 'entity', id: 'a' });
  });

  it('leaves modified clicks to the browser', () => {
    const event = click({ ctrlKey: true });
    followLink(document.body, event, { name: 'sync' });
    expect(event.defaultPrevented).toBe(false);
  });
});

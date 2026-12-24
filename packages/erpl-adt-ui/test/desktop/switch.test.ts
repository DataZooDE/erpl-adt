// The desktop app asks before another catalog takes an unsaved draft with it.
import { afterEach, describe, expect, it, vi } from 'vitest';

import '../../src/desktop-entry';
import { deepQueryAll, mount, settle, visibleText } from '../support/mount';

const running = { state: 'running', mode: 'spawn', catalog_path: '/a.duckdb', catalog_name: 'a.duckdb',
  sid: 'A4H', object_count: 1, error: null };
const entity = { id: 'x', domain: 'BW', object_type: 'ADSO', technical_name: 'ZDEMO', display_name: 'Demo' };

const globals = globalThis as unknown as { __ERPL_MOCK_TAURI__?: unknown };

function host() {
  const listeners = new Map<string, (event: { payload: unknown }) => void>();
  const invoke = vi.fn(async (command: string) => {
    if (command === 'get_status_cmd') return running;
    if (command === 'pick_catalog_cmd') return '/b.duckdb';
    if (command === 'open_catalog_cmd') return { ...running, state: 'starting', catalog_path: '/b.duckdb' };
    return { structuredContent: entity };
  });
  globals.__ERPL_MOCK_TAURI__ = {
    invoke,
    listen: async (name: string, handler: (event: { payload: unknown }) => void) => {
      listeners.set(name, handler);
      return () => listeners.delete(name);
    },
  };
  const opened = () => invoke.mock.calls.filter(([command]) => command === 'open_catalog_cmd').length;
  return { invoke, listeners, opened };
}

const button = (el: Element, label: string) =>
  deepQueryAll<HTMLButtonElement>(el, 'button').find((b) => visibleText(b) === label)!;

async function draft() {
  window.history.replaceState(null, '', '/curate/x');
  const desktop = await mount('erpl-desktop');
  await settle(desktop);
  const area = deepQueryAll<HTMLTextAreaElement>(desktop, 'textarea')[0]!;
  area.value = 'Draft';
  area.dispatchEvent(new Event('input'));
  await settle(desktop);
  return desktop;
}

afterEach(() => {
  document.body.replaceChildren();
  window.history.replaceState(null, '', '/');
  delete globals.__ERPL_MOCK_TAURI__;
});

describe('opening another catalog with an unsaved draft', () => {
  for (const how of ['footer', 'tray']) {
    it(`asks first (${how})`, async () => {
      const app = host();
      const desktop = await draft();
      const open = async () => {
        if (how === 'footer') button(desktop, 'Open catalog…').click();
        else app.listeners.get('erpl-adt://open-catalog')!({ payload: null });
        await settle(desktop);
      };
      await open();
      expect(app.opened()).toBe(0);
      button(desktop, 'Keep editing').click();
      await settle(desktop);
      expect(app.opened()).toBe(0);
      expect(deepQueryAll<HTMLTextAreaElement>(desktop, 'textarea')[0]!.value).toBe('Draft');
      await open();
      button(desktop, 'Discard changes').click();
      await settle(desktop);
      expect(app.opened()).toBe(1);
    });
  }
});

// Unsaved curation is not thrown away without asking; the tab is named after what is shown.
import { afterEach, describe, expect, it } from 'vitest';

import '../../../src/components/shell';
import { ReplayTransport } from '../../../src/transport/replay';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';

const entity = { id: 'x', domain: 'BW', object_type: 'ADSO', technical_name: 'ZDEMO', display_name: 'Demo' };
const transport = () => new ReplayTransport({ calls: [{ tool: 'catalog_get', arguments: { id: 'x' }, structuredContent: entity }] });

const one = <T extends Element = HTMLElement>(el: Element, selector: string) => deepQueryAll<T>(el, selector)[0]!;
const button = (el: Element, label: string) =>
  deepQueryAll<HTMLButtonElement>(el, 'button').find((b) => visibleText(b) === label)!;

async function curate() {
  window.history.replaceState(null, '', '/curate/x');
  const shell = await mount('erpl-app-shell', {}, transport());
  await settle(shell);
  return shell;
}

async function type(shell: Element, text: string) {
  const area = one<HTMLTextAreaElement>(shell, 'textarea');
  area.value = text;
  area.dispatchEvent(new Event('input'));
  await settle(shell);
}

const asked = (shell: Element) => deepQueryAll(shell, '[role="alertdialog"]').length > 0;

afterEach(() => {
  document.body.replaceChildren();
  window.history.replaceState(null, '', '/');
});

describe('leave guard of the shell', () => {
  it('names the tab after the object', async () => {
    await curate();
    expect(document.title).toBe('ZDEMO · erpl-adt catalog');
  });

  it('asks before Cancel drops an edit, and keeps it on request', async () => {
    const shell = await curate();
    await type(shell, 'Draft');
    button(shell, 'Cancel').click();
    await settle(shell);
    expect(asked(shell)).toBe(true);
    button(shell, 'Keep editing').click();
    await settle(shell);
    expect(window.location.pathname).toBe('/curate/x');
    expect(one<HTMLTextAreaElement>(shell, 'textarea').value).toBe('Draft');
    button(shell, 'Cancel').click();
    await settle(shell);
    button(shell, 'Discard changes').click();
    await settle(shell);
    expect(window.location.pathname).toBe('/entity/x');
  });

  it('asks when the sidebar or the Back button leads away', async () => {
    const shell = await curate();
    await type(shell, 'Draft');
    one<HTMLAnchorElement>(shell, 'a[href="/admin/sync"]').click();
    await settle(shell);
    expect(asked(shell)).toBe(true);
    button(shell, 'Keep editing').click();
    await settle(shell);
    window.history.replaceState(null, '', '/');
    window.dispatchEvent(new PopStateEvent('popstate'));
    await settle(shell);
    expect(asked(shell)).toBe(true);
    expect(window.location.pathname).toBe('/curate/x');
    expect(one<HTMLTextAreaElement>(shell, 'textarea').value).toBe('Draft');
  });

  it('warns when the page is closed with an edit, and not without one', async () => {
    const shell = await curate();
    const close = () => {
      const event = new Event('beforeunload', { cancelable: true });
      window.dispatchEvent(event);
      return event.defaultPrevented;
    };
    expect(close()).toBe(false);
    await type(shell, 'Draft');
    expect(close()).toBe(true);
  });
});

describe('the discard question', () => {
  const dialog = (shell: Element) => one<HTMLDialogElement>(shell, 'dialog');

  it('is a modal dialog that starts on Keep editing and gives the focus back', async () => {
    const shell = await curate();
    await type(shell, 'Draft');
    const cancel = button(shell, 'Cancel');
    cancel.focus();
    cancel.click();
    await settle(shell);
    expect(dialog(shell).open).toBe(true);
    expect(shell.shadowRoot!.activeElement).toBe(button(shell, 'Keep editing'));
    // Escape of a modal dialog arrives as `cancel`.
    dialog(shell).dispatchEvent(new Event('cancel', { cancelable: true }));
    await settle(shell);
    expect(asked(shell)).toBe(false);
    const curating = one(shell, 'erpl-curate');
    expect(curating.shadowRoot!.activeElement).toBe(cancel);
  });
});

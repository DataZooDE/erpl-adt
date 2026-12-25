// The access token of `catalog webui --auth-token`. It arrives in the fragment of the address
// (#token=…, which a browser never sends to a server), is kept for this tab only and is taken
// out of the address at once. Without it, or with a wrong one, the page asks.

export interface TokenSource {
  /** The token to send; empty when none is known. */
  get(): string;
  /** The server refused `refused`. Resolves to another token to try, or null to give up. */
  ask(refused: string): Promise<string | null>;
}

const KEY = 'erpl-adt.token';

export class PageTokenSource implements TokenSource {
  private memory = '';
  private asking: Promise<string | null> | undefined;

  constructor(private readonly page: Window & typeof globalThis = window) {
    this.takeFromAddress();
  }

  get(): string {
    this.takeFromAddress();
    try {
      return this.page.sessionStorage.getItem(KEY) ?? this.memory;
    } catch {
      return this.memory; // storage is switched off
    }
  }

  ask(refused: string): Promise<string | null> {
    // Another call may have got a new one in the meantime.
    const current = this.get();
    if (current && current !== refused) return Promise.resolve(current);
    // Calls refused together share one question.
    this.asking ??= this.prompt(refused !== '').finally(() => {
      this.asking = undefined;
    });
    return this.asking;
  }

  private keep(token: string): void {
    this.memory = token;
    try {
      this.page.sessionStorage.setItem(KEY, token);
    } catch {
      // this page load only
    }
  }

  private takeFromAddress(): void {
    const { pathname, search, hash } = this.page.location;
    const parts = hash.replace(/^#/, '').split('&');
    const found = parts.find((part) => part.startsWith('token='));
    if (found === undefined) return;
    const rest = parts.filter((part) => !part.startsWith('token=')).join('&');
    this.page.history.replaceState(
      this.page.history.state,
      '',
      `${pathname}${search}${rest ? `#${rest}` : ''}`,
    );
    let token = found.slice('token='.length);
    try {
      token = decodeURIComponent(token);
    } catch {
      // not percent-encoded after all
    }
    if (token) this.keep(token);
  }

  private prompt(wrong: boolean): Promise<string | null> {
    const doc = this.page.document;
    const dialog = doc.createElement('dialog');
    dialog.setAttribute('data-erpl-token', '');
    dialog.setAttribute('aria-label', 'Access token');
    const form = doc.createElement('form');
    const text = doc.createElement('p');
    text.textContent = wrong
      ? 'That access token was not accepted. Enter the one the server was started with.'
      : 'This catalog needs an access token. Enter the one the server was started with.';
    const input = doc.createElement('input');
    input.type = 'password';
    input.required = true;
    input.autocomplete = 'off';
    input.setAttribute('aria-label', 'Access token');
    const submit = doc.createElement('button');
    submit.type = 'submit';
    submit.textContent = 'Open catalog';
    form.append(text, input, submit);
    dialog.append(form);
    doc.body.append(dialog);
    return new Promise((resolve) => {
      let over = false;
      const done = (token: string | null) => {
        if (over) return;
        over = true;
        dialog.remove();
        if (token) this.keep(token);
        resolve(token);
      };
      form.addEventListener('submit', (event) => {
        event.preventDefault();
        const token = input.value.trim();
        if (token) done(token);
      });
      dialog.addEventListener('cancel', () => done(null));
      // A browser may close a dialog without `cancel`; the waiting calls must still hear.
      dialog.addEventListener('close', () => done(null));
      if (typeof dialog.showModal === 'function') dialog.showModal();
      else dialog.setAttribute('open', '');
      input.focus();
    });
  }
}

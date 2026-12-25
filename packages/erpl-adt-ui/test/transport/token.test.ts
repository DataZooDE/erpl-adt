// @vitest-environment happy-dom
import { beforeEach, describe, expect, it, vi } from 'vitest';
import { HttpTransport } from '../../src/transport/http';
import { PageTokenSource, type TokenSource } from '../../src/transport/token';

const ok = () =>
  new Response(JSON.stringify({ jsonrpc: '2.0', id: 1, result: { structuredContent: {} } }));
const refused = () => new Response('{}', { status: 401 });

function authorization(init: RequestInit | undefined): string | undefined {
  return (init?.headers as Record<string, string>).Authorization;
}

beforeEach(() => {
  sessionStorage.clear();
  document.body.replaceChildren();
  history.replaceState(null, '', '/');
});

describe('PageTokenSource', () => {
  it('takes the token from the fragment and removes it from the address', () => {
    history.replaceState(null, '', '/?a=1#token=s%20cret');
    const tokens = new PageTokenSource(window);
    expect(location.hash).toBe('');
    expect(location.search).toBe('?a=1');
    expect(tokens.get()).toBe('s cret');
    expect(sessionStorage.getItem('erpl-adt.token')).toBe('s cret');
  });

  it('leaves the rest of the fragment alone', () => {
    history.replaceState(null, '', '/#view=x&token=abc');
    new PageTokenSource(window);
    expect(location.hash).toBe('#view=x');
  });

  it('asks once for calls refused together and keeps the answer', async () => {
    const tokens = new PageTokenSource(window);
    const first = tokens.ask('');
    const second = tokens.ask('');
    expect(document.querySelectorAll('[data-erpl-token]')).toHaveLength(1);
    const input = document.querySelector('input')!;
    input.value = ' typed ';
    document.querySelector('form')!.dispatchEvent(new Event('submit', { cancelable: true }));
    expect(await first).toBe('typed');
    expect(await second).toBe('typed');
    expect(document.querySelector('[data-erpl-token]')).toBeNull();
    expect(tokens.get()).toBe('typed');
  });
});

describe('HttpTransport with a token', () => {
  it('sends it as a bearer token', async () => {
    history.replaceState(null, '', '/#token=abc');
    const fetch = vi.fn(async (_: unknown, _init?: RequestInit) => ok());
    const tokens = new PageTokenSource(window);
    await new HttpTransport({ tokens, fetch: fetch as typeof globalThis.fetch }).syncStatus();
    expect(authorization(fetch.mock.calls[0]?.[1])).toBe('Bearer abc');
  });

  it('asks after a 401 and repeats the call', async () => {
    const tokens: TokenSource = { get: () => '', ask: vi.fn(async () => 'right') };
    const fetch = vi.fn(async (_: unknown, init?: RequestInit) =>
      authorization(init) === 'Bearer right' ? ok() : refused(),
    );
    const transport = new HttpTransport({ tokens, fetch: fetch as typeof globalThis.fetch });
    await transport.syncStatus();
    expect(tokens.ask).toHaveBeenCalledWith('');
    expect(fetch).toHaveBeenCalledTimes(2);
  });

  it('says what is missing when the reader gives up', async () => {
    const tokens: TokenSource = { get: () => '', ask: async () => null };
    const transport = new HttpTransport({
      tokens,
      fetch: (async () => refused()) as typeof globalThis.fetch,
    });
    await expect(transport.syncStatus()).rejects.toThrow('needs an access token');
  });
});

describe('a token question closed by the browser', () => {
  it('gives up instead of leaving every call waiting', async () => {
    const tokens = new PageTokenSource(window);
    const answer = tokens.ask('');
    document.querySelector('dialog')!.dispatchEvent(new Event('close'));
    expect(await answer).toBeNull();
    expect(document.querySelector('[data-erpl-token]')).toBeNull();
  });
});

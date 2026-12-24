// Entry of the desktop bundle. <erpl-desktop> is the app's window: the catalog UI of the web in a
// fresh <erpl-app-shell> per catalog, and under it the status of the server that the app runs.
// Everything goes through Tauri commands; the page knows no URL and no token.

import { css, html, LitElement, nothing } from 'lit';
import { customElement, state } from 'lit/decorators.js';

import { base } from './theme/shared';
import { ErplAppShell } from './components/shell';
import { TauriTransport, type TauriInvoke } from './transport/tauri';

const STATUS_EVENT = 'erpl-adt://status-changed';
/** The tray's "Open catalog…": asked of the page, which may hold an unsaved edit. */
const OPEN_EVENT = 'erpl-adt://open-catalog';

/** `Status` of the app (apps/erpl-adt-desktop/src/main.rs). */
interface DesktopStatus {
  state: 'stopped' | 'starting' | 'running' | 'error';
  mode: 'spawn' | 'attach';
  catalog_path: string | null;
  catalog_name: string | null;
  sid: string | null;
  object_count: number | null;
  error: string | null;
}

type Listen = (event: string, handler: (event: { payload: unknown }) => void) => Promise<() => void>;

interface Host {
  core?: { invoke: TauriInvoke };
  invoke?: TauriInvoke;
  event?: { listen: Listen };
  listen?: Listen;
}

/** Tauri, or the mock that browser tests put in its place. */
function host(): { invoke: TauriInvoke; listen: Listen | undefined } {
  const g = globalThis as unknown as { __TAURI__?: Host; __ERPL_MOCK_TAURI__?: Host };
  const found = g.__TAURI__ ?? g.__ERPL_MOCK_TAURI__;
  const invoke = found?.core?.invoke ?? found?.invoke;
  if (!invoke) throw new Error('This page only works inside the erpl-adt Catalog app.');
  return { invoke, listen: found?.event?.listen ?? found?.listen };
}

const WORDS = { stopped: 'Stopped', starting: 'Starting', running: 'Running', error: 'Error' } as const;
const message = (error: unknown) => (error instanceof Error ? error.message : String(error));

@customElement('erpl-desktop')
export class ErplDesktop extends LitElement {
  @state() private status?: DesktopStatus;
  /** Why the last command failed. */
  @state() private failure = '';
  @state() private copied = false;

  private shell: ErplAppShell | undefined;
  /** The catalog the last shell showed. */
  private shown: string | undefined;
  private unlisten: (() => void) | undefined;

  static override styles = [
    base,
    css`
      :host {
        display: grid;
        grid-template-rows: minmax(0, 1fr) auto;
        height: 100vh;
        background: var(--canvas-bg);
        color: var(--ink);
      }
      erpl-app-shell { height: 100%; }
      .panel { align-self: center; justify-self: center; max-width: 32rem; padding: var(--space-xl); text-align: center; }
      .panel h1 { margin: 0 0 var(--space-xs); font-size: var(--text-page-title-size); }
      .panel p { margin: 0 0 var(--space-md); overflow-wrap: anywhere; }
      footer {
        display: flex;
        align-items: center;
        gap: var(--space-sm);
        padding: var(--space-xxs) var(--space-md);
        background: var(--sidebar-bg);
        border-top: 1px solid var(--line);
        font-size: var(--text-meta-size);
        font-variant-numeric: tabular-nums;
        color: var(--ink-subtle-on-sidebar);
        white-space: nowrap;
      }
      .state { display: flex; align-items: center; gap: var(--space-xs); }
      .state::before { content: ''; width: 8px; height: 8px; border-radius: 50%; background: var(--line-strong); }
      .state[data-state="running"]::before { background: var(--primary); }
      .state[data-state="starting"]::before { background: var(--warning-dot); }
      .state[data-state="error"]::before { background: var(--danger); }
      .catalog { overflow: hidden; text-overflow: ellipsis; color: var(--ink); font-weight: 600; }
      .failure { overflow: hidden; text-overflow: ellipsis; color: var(--danger); }
      .actions { display: flex; gap: var(--space-xs); margin-left: auto; }
      button {
        padding: 3px var(--space-sm);
        border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm);
        background: var(--canvas-bg);
        color: var(--ink);
        font: inherit;
        cursor: pointer;
      }
      button:hover { border-color: var(--primary); color: var(--primary); }
      .panel button { padding: 6px var(--space-md); background: var(--primary); border-color: var(--primary); color: var(--on-primary); font-weight: 600; }
      .panel button:focus-visible { outline-offset: 2px; }
    `,
  ];

  override connectedCallback(): void {
    super.connectedCallback();
    void this.follow();
  }

  override disconnectedCallback(): void {
    this.unlisten?.();
    this.unlisten = undefined;
    super.disconnectedCallback();
  }

  /** Listens first, so that no change falls between asking and listening. */
  private async follow(): Promise<void> {
    try {
      const { invoke, listen } = host();
      let changed = false;
      const stops = [
        await listen?.(STATUS_EVENT, (event) => {
          changed = true;
          this.show(event.payload as DesktopStatus);
        }),
        await listen?.(OPEN_EVENT, () => void this.open()),
      ];
      this.unlisten = () => stops.forEach((stop) => stop?.());
      const status = (await invoke('get_status_cmd')) as DesktopStatus;
      if (!changed) this.show(status);
    } catch (error) {
      this.failure = message(error);
    }
  }

  private show(status: DesktopStatus): void {
    if (status.state !== 'running') {
      this.shell = undefined;
    } else if (!this.shell || this.shown !== (status.catalog_path ?? '')) {
      const catalog = status.catalog_path ?? '';
      // A route names an entity of one catalog; it means nothing in another.
      if (this.shown !== undefined && this.shown !== catalog) history.replaceState(null, '', '/');
      this.shown = catalog;
      this.shell = new ErplAppShell();
      this.shell.transport = new TauriTransport({ invoke: host().invoke });
    }
    if (status.catalog_path !== this.status?.catalog_path) this.copied = false;
    this.status = status;
  }

  private async open(path?: string): Promise<void> {
    this.failure = '';
    try {
      const { invoke } = host();
      const chosen = path ?? ((await invoke('pick_catalog_cmd')) as string | null);
      // Opening replaces the shell, and an unsaved edit with it.
      if (chosen && this.shell && !(await this.shell.confirmLeave())) return;
      // The outcome arrives as status events; the answer is the last of them.
      if (chosen) this.show((await invoke('open_catalog_cmd', { path: chosen })) as DesktopStatus);
    } catch (error) {
      this.failure = message(error);
    }
  }

  private async copyConfig(): Promise<void> {
    this.failure = '';
    try {
      await host().invoke('copy_claude_config_cmd');
      this.copied = true;
    } catch (error) {
      this.failure = message(error);
    }
  }

  private openButton() {
    return html`<button type="button" @click=${() => this.open()}>Open catalog…</button>`;
  }

  private panel(status: DesktopStatus | undefined) {
    if (!status) return html`<div class="panel"></div>`;
    if (status.state === 'starting') {
      return html`<div class="panel"><p class="muted">Opening ${status.catalog_name ?? 'the catalog'}…</p></div>`;
    }
    const failed = status.state === 'error';
    const path = status.catalog_path;
    return html`<div class="panel">
      <h1>${failed ? 'The catalog is not available' : 'No catalog open'}</h1>
      <p class="muted">
        ${failed ? status.error : html`Choose a <span class="mono">.duckdb</span> file written by <span class="mono">erpl-adt catalog sync</span>.`}
      </p>
      ${failed && path ? html`<button type="button" @click=${() => this.open(path)}>Try again</button>` : nothing}
      ${this.openButton()}
    </div>`;
  }

  private footer(status: DesktopStatus | undefined) {
    if (!status) return html`<footer><span class="failure" role="alert">${this.failure}</span></footer>`;
    const count = status.object_count;
    const name = status.mode === 'attach' ? 'Attached server' : status.catalog_name;
    return html`<footer>
      <span class="state" data-state=${status.state} role="status">${WORDS[status.state]}</span>
      ${name ? html`<span class="catalog" title=${status.catalog_path ?? nothing}>${name}</span>` : nothing}
      ${status.sid ? html`<span>${status.sid}</span>` : nothing}
      ${count === null || count === undefined ? nothing : html`<span>${count} ${count === 1 ? 'object' : 'objects'}</span>`}
      ${this.failure ? html`<span class="failure" role="alert" title=${this.failure}>${this.failure}</span>` : nothing}
      <span class="actions">
        ${this.openButton()}
        ${status.mode === 'spawn' && status.catalog_path
          ? html`<button type="button" @click=${() => this.copyConfig()}>${this.copied ? 'Copied' : 'Copy Claude config'}</button>`
          : nothing}
      </span>
    </footer>`;
  }

  override render() {
    return html`${this.shell ?? this.panel(this.status)}${this.footer(this.status)}`;
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'erpl-desktop': ErplDesktop;
  }
}

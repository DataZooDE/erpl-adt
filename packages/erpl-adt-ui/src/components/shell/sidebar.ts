// The sidebar: where to go, how much the catalog holds per domain and how fresh it is.
import '../shared/section-label';

import { consume } from '@lit/context';
import { css, html, LitElement, nothing, svg, type TemplateResult } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import type { CatalogObjectTypeCount, CatalogStats } from '../../models';
import { routePath, type Route } from '../../shell/router';
import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import { localClock, localTime } from '../shared/format';
import { followLink } from '../shared/navigate';
import { transportContext } from '../shared/transport-context';

const DOMAINS = ['ABAP', 'DDIC', 'CDS', 'BW'];

const icon = (path: string) =>
  html`<svg class="icon" viewBox="0 0 16 16" aria-hidden="true">${svg`<path d=${path} />`}</svg>`;

const ICONS = {
  discover: 'M7 2.5a4.5 4.5 0 1 1 0 9a4.5 4.5 0 0 1 0-9M10.3 10.3L14 14',
  sync: 'M13.5 8a5.5 5.5 0 0 1-9.6 3.7M2.5 8a5.5 5.5 0 0 1 9.6-3.7M12.5 1.5v3h-3M3.5 14.5v-3h3',
  feed: 'M8 10V2.5M5 5l3-3l3 3M2.5 10v3.5h11V10',
};

@customElement('erpl-sidebar')
export class ErplSidebar extends LitElement {
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;

  /** Marks the current place. */
  @property({ attribute: false }) route: Route = { name: 'discover' };

  @state() private stats?: CatalogStats;
  @state() private types?: CatalogObjectTypeCount[];
  @state() private failure = '';

  static override styles = [
    base,
    css`
      :host {
        display: flex;
        flex-direction: column;
        min-height: 0;
        background: var(--sidebar-bg);
        border-right: 1px solid var(--line);
        user-select: none;
      }
      .brand {
        display: flex;
        align-items: center;
        gap: var(--space-xs);
        padding: var(--space-md) var(--space-md) var(--space-sm);
        font-size: var(--text-page-title-size);
        font-weight: var(--text-entity-title-weight);
      }
      .mark { width: 26px; height: 26px; flex-shrink: 0; }
      .mark rect { fill: var(--primary); }
      .mark path { stroke: var(--on-primary); stroke-width: 1.5; stroke-linecap: round; fill: none; }
      nav { flex: 1; overflow-y: auto; padding: var(--space-xxs) var(--space-sm); }
      section { margin-bottom: var(--space-lg); }
      erpl-section-label { padding: 0 var(--space-xs) var(--space-xs); }
      a {
        display: flex;
        align-items: center;
        gap: var(--space-xs);
        min-height: 30px;
        padding: var(--space-xxs) var(--space-xs);
        border-radius: var(--radius-sm);
        color: var(--ink);
        font-weight: 500;
      }
      a:hover { background: var(--line); text-decoration: none; }
      a[aria-current="page"] { background: var(--primary-nav); color: var(--primary); font-weight: 600; }
      a.empty { color: var(--ink-subtle-on-sidebar); }
      /* Subtle ink is too faint on the hover tint. */
      a:hover, a:hover .count { color: var(--ink-muted); }
      a:not(.empty):hover { color: var(--ink); }
      .icon {
        width: 16px;
        height: 16px;
        flex-shrink: 0;
        fill: none;
        stroke: currentColor;
        stroke-width: 1.4;
        stroke-linecap: round;
        stroke-linejoin: round;
      }
      .label { flex: 1; }
      .count {
        font-size: var(--text-meta-size);
        font-variant-numeric: tabular-nums;
        color: var(--ink-subtle-on-sidebar);
      }
      a[aria-current="page"], a[aria-current="page"]:hover { color: var(--primary); }
      a[aria-current="page"] .count { color: inherit; }
      .alert { width: 7px; height: 7px; border-radius: 50%; background: var(--warning-dot); }
      footer {
        padding: var(--space-sm) var(--space-md);
        border-top: 1px solid var(--line);
        font-size: var(--text-meta-size);
        font-variant-numeric: tabular-nums;
        color: var(--ink-subtle-on-sidebar);
      }
      @media (max-width: 899px) {
        :host { flex-direction: row; flex-wrap: wrap; align-items: center; border-right: 0;
          border-bottom: 1px solid var(--line); }
        .brand { padding: var(--space-xs) var(--space-sm); }
        nav { display: flex; flex-wrap: wrap; flex: 1; overflow: visible; padding: var(--space-xxs); }
        section { display: flex; flex-wrap: wrap; margin: 0; }
        erpl-section-label, footer { display: none; }
        a.empty { display: none; }
      }
    `,
  ];

  // Answers to an earlier question are dropped.
  private request = 0;
  // A sync runs outside the page: coming back to it is when the counts may have moved.
  private readonly onFocus = () => void this.load();

  override connectedCallback() {
    super.connectedCallback();
    window.addEventListener('focus', this.onFocus);
  }

  override disconnectedCallback() {
    window.removeEventListener('focus', this.onFocus);
    super.disconnectedCallback();
  }

  protected override updated(changed: Map<PropertyKey, unknown>) {
    if (changed.has('transport')) {
      this.stats = undefined;
      this.types = undefined;
      this.failure = '';
    }
    // Also after a navigation; what is shown stays until the new answer is there.
    if (changed.has('transport') || changed.has('route')) void this.load();
  }

  private async load() {
    const transport = this.transport;
    const request = ++this.request;
    if (!transport) return;
    try {
      const [stats, types] = await Promise.all([transport.stats(), transport.objectTypes()]);
      if (request !== this.request) return;
      this.stats = stats;
      this.types = types;
      this.failure = '';
    } catch (error) {
      if (request !== this.request) return;
      this.failure = error instanceof Error ? error.message : String(error);
    }
  }

  override render() {
    const { route, stats } = this;
    return html`<div class="brand">
        <svg class="mark" viewBox="0 0 16 16" aria-hidden="true">
          ${svg`<rect width="16" height="16" rx="4" /><path d="M4 5h8M4 8h8M4 11h5" />`}
        </svg>
        erpl-adt catalog
      </div>
      <nav>
        <section>
          <erpl-section-label on-sidebar text="Navigate"></erpl-section-label>
          ${this.link({ name: 'discover' }, 'Discover', {
            icon: ICONS.discover,
            current: route.name === 'entity' || (route.name === 'discover' && !route.domain),
            count: stats?.entityCount,
          })}
          ${this.link({ name: 'sync' }, 'Sync status', {
            icon: ICONS.sync,
            current: route.name === 'sync',
            extra: this.alert(),
          })}
          ${this.link({ name: 'feed' }, 'Export', { icon: ICONS.feed, current: route.name === 'feed' })}
        </section>
        <section>
          <erpl-section-label on-sidebar text="Domains"></erpl-section-label>
          ${DOMAINS.map((domain) => {
            const count = this.count(domain);
            return this.link({ name: 'discover', domain }, domain, {
              current: route.name === 'discover' && route.domain === domain,
              count,
              empty: count === 0,
            });
          })}
        </section>
      </nav>
      ${this.footer()}`;
  }

  private count(domain: string): number | undefined {
    return this.types?.filter((t) => t.domain === domain).reduce((sum, t) => sum + t.count, 0);
  }

  private link(
    target: Route,
    label: string,
    options: { icon?: string; current: boolean; count?: number; empty?: boolean; extra?: unknown },
  ): TemplateResult {
    return html`<a
      href=${routePath(target)}
      class=${options.empty ? 'empty' : ''}
      aria-current=${options.current ? 'page' : nothing}
      @click=${(event: MouseEvent) => followLink(this, event, target)}
    >
      ${options.icon ? icon(options.icon) : nothing}
      <span class="label">${label}</span>
      ${options.count === undefined ? nothing : html`<span class="count">${options.count}</span>`}
      ${options.extra ?? nothing}
    </a>`;
  }

  /** A dot when the latest run did not read its whole scope. */
  private alert() {
    const status = this.stats?.cacheLastRun?.status;
    if (!status || status === 'ok') return nothing;
    const words = `Last sync ${status}`;
    return html`<span class="alert" role="img" aria-label=${words} title=${words}></span>`;
  }

  private footer() {
    if (this.failure) return html`<footer title=${this.failure}>Catalog unavailable</footer>`;
    if (!this.stats) return nothing;
    const { systemSid, systemSids, schemaVersion, cacheSyncedAt } = this.stats;
    const parts = [
      systemSid ?? (systemSids.length > 1 ? `${systemSids.length} systems` : ''),
      schemaVersion ? `schema v${schemaVersion}` : '',
      cacheSyncedAt ? `synced ${localClock(cacheSyncedAt)}` : '',
    ].filter(Boolean);
    if (parts.length === 0) return nothing;
    return html`<footer title=${cacheSyncedAt ? localTime(cacheSyncedAt) : nothing}>${parts.join(' · ')}</footer>`;
  }
}

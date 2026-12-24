// The Curate view: the business overlay of one entity. It writes to the catalog only, never to SAP.
import { consume } from '@lit/context';
import { css, html, LitElement, nothing } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';
import { live } from 'lit/directives/live.js';

import type { CatalogEntity } from '../../models';
import { base } from '../../theme/shared';
import type { Annotation, CatalogTransport } from '../../transport/types';
import { emit, TITLE_EVENT } from '../shared/events';
import { emitNavigate } from '../shared/navigate';
import '../shared/page-header';
import '../shared/pill';
import { transportContext } from '../shared/transport-context';

const CONFIDENTIALITY = ['Public', 'Internal', 'Confidential'];

const FIELDS = ['definition', 'owner', 'lob', 'confidentiality'] as const;
type Field = (typeof FIELDS)[number];
type Values = Record<Field, string>;

/** The canonical item of a stored value, whatever its case; another value is kept as it is. */
const canonical = (value: string) =>
  CONFIDENTIALITY.find((item) => item.toLowerCase() === value.toLowerCase()) ?? value;

const stored = (entity: CatalogEntity): Values => ({
  definition: entity.bizDefinition ?? '',
  owner: entity.bizOwner ?? '',
  lob: entity.bizLob ?? '',
  confidentiality: canonical(entity.bizConfidentiality ?? ''),
});

const message = (error: unknown) => (error instanceof Error ? error.message : String(error));

@customElement('erpl-curate')
export class ErplCurate extends LitElement {
  @property({ attribute: 'entity-id' }) entityId: string = '';
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;

  /** Undefined while loading, null when the catalog does not have it. */
  @state() private entity?: CatalogEntity | null;
  @state() private initial: Values = { definition: '', owner: '', lob: '', confidentiality: '' };
  @state() private draft: Values = this.initial;
  @state() private saving = false;
  @state() private error = '';

  static override styles = [
    base,
    css`
      :host { max-width: 720px; }
      form { margin-top: var(--space-lg); }
      .panel {
        margin: 0;
        min-width: 0;
        display: flex;
        flex-direction: column;
        gap: var(--space-md);
        padding: var(--space-md);
        border: 1px solid var(--line);
        border-radius: var(--radius-lg);
      }
      label { display: block; margin-bottom: var(--space-xxs); font-weight: 600; }
      input, textarea, select {
        display: block;
        width: 100%;
        padding: 7px 10px;
        border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm);
        background: var(--canvas-bg);
        color: var(--ink);
        font: inherit;
      }
      textarea { resize: vertical; }
      .actions { display: flex; align-items: center; gap: var(--space-xs); margin-top: var(--space-md); }
      .spacer { flex: 1; }
      button {
        padding: 7px 14px;
        border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm);
        background: var(--canvas-bg);
        color: var(--ink);
        font: inherit;
        font-weight: 600;
        cursor: pointer;
      }
      button.primary { border-color: var(--primary); background: var(--primary); color: var(--on-primary); }
      button:hover:not(:disabled) { background: var(--inset-bg); }
      button.primary:hover:not(:disabled) { background: var(--primary-hover); }
      button:disabled { opacity: 0.5; cursor: default; }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `,
  ];

  /** There are edits that leaving would lose. */
  get dirty(): boolean {
    return !this.saved && !!this.entity && Object.keys(this.changes()).length > 0;
  }

  private saved = false;

  private readonly onUnload = (event: Event) => {
    if (this.dirty) event.preventDefault();
  };

  override connectedCallback(): void {
    super.connectedCallback();
    window.addEventListener('beforeunload', this.onUnload);
  }

  override disconnectedCallback(): void {
    window.removeEventListener('beforeunload', this.onUnload);
    super.disconnectedCallback();
  }

  override willUpdate(changed: Map<PropertyKey, unknown>): void {
    if (changed.has('transport') || changed.has('entityId')) void this.load();
  }

  // A select takes its value only once its options exist.
  override updated(): void {
    const select = this.renderRoot.querySelector('select');
    if (select) select.value = this.draft.confidentiality;
  }

  private async load(): Promise<void> {
    const { transport, entityId } = this;
    this.entity = undefined;
    this.saved = false;
    this.saving = false;
    this.error = '';
    if (!transport || !entityId) return;
    const current = () => transport === this.transport && entityId === this.entityId;
    try {
      const entity = await transport.getEntity(entityId);
      if (!current()) return;
      if (entity) this.initial = this.draft = stored(entity);
      this.entity = entity;
      if (entity) emit(this, TITLE_EVENT, { title: entity.technicalName });
    } catch (error) {
      if (current()) this.error = message(error);
    }
  }

  /** What differs from the stored values: the only thing a save writes. */
  private changes(): Annotation {
    const changes: Annotation = {};
    for (const field of FIELDS) {
      const value = this.draft[field].trim();
      if (value !== this.initial[field].trim()) changes[field] = value;
    }
    return changes;
  }

  private back(): void {
    emitNavigate(this, { name: 'entity', id: this.entityId });
  }

  private async save(event: Event): Promise<void> {
    event.preventDefault();
    const { transport, entityId } = this;
    const changes = this.changes();
    if (!transport || this.saving || Object.keys(changes).length === 0) return;
    this.saving = true;
    this.error = '';
    try {
      await transport.annotate(entityId, changes);
      // The view may show another entity by now.
      if (entityId === this.entityId) {
        this.saved = true;
        this.back();
      }
    } catch (error) {
      if (entityId === this.entityId) this.error = `Save failed: ${message(error)}`;
    } finally {
      if (entityId === this.entityId) this.saving = false;
    }
  }

  private edit(field: Field) {
    return (event: Event) => {
      this.draft = { ...this.draft, [field]: (event.target as HTMLInputElement).value };
    };
  }

  private line(field: Field, label: string) {
    return html`<div>
      <label for=${field}>${label}</label>
      <input id=${field} name=${field} autocomplete="off" .value=${live(this.draft[field])} @input=${this.edit(field)} />
    </div>`;
  }

  private renderSelect() {
    const own = this.initial.confidentiality;
    const items = ['', ...CONFIDENTIALITY, ...(own && !CONFIDENTIALITY.includes(own) ? [own] : [])];
    return html`<div>
      <label for="confidentiality">Confidentiality</label>
      <select id="confidentiality" name="confidentiality" @change=${this.edit('confidentiality')}>
        ${items.map((item) => html`<option value=${item}>${item || '(unset)'}</option>`)}
      </select>
    </div>`;
  }

  private renderForm() {
    const dirty = Object.keys(this.changes()).length > 0;
    return html`<form @submit=${this.save}>
      <fieldset class="panel" ?disabled=${this.saving}>
        <div>
          <label for="definition">Definition</label>
          <textarea
            id="definition"
            name="definition"
            rows="4"
            .value=${live(this.draft.definition)}
            @input=${this.edit('definition')}
          ></textarea>
        </div>
        ${this.line('owner', 'Owner')} ${this.line('lob', 'Line of business')} ${this.renderSelect()}
      </fieldset>
      <div class="actions">
        ${dirty ? html`<erpl-pill kind="warning">Unsaved changes</erpl-pill>` : nothing}
        <span class="spacer"></span>
        <button type="button" ?disabled=${this.saving} @click=${this.back}>Cancel</button>
        <button type="submit" class="primary" ?disabled=${!dirty || this.saving}>Save</button>
      </div>
    </form>`;
  }

  override render() {
    const { entity } = this;
    const subtitle = entity ? [entity.domain, entity.objectType, entity.technicalName].join(' · ') : '';
    return html`
      ${entity
        ? html`<erpl-page-header entity title=${entity.displayName || entity.technicalName} subtitle=${subtitle}>
            </erpl-page-header>
            ${this.renderForm()}`
        : nothing}
      ${entity === null ? html`<p class="muted">Entity not found</p>` : nothing}
      ${this.error ? html`<p class="error" role="alert">${this.error}</p>` : nothing}
      ${this.transport && this.entityId && entity === undefined && !this.error
        ? html`<p class="meta">Loading…</p>`
        : nothing}
    `;
  }
}

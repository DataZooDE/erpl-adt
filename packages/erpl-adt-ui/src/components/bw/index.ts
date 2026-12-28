// What the BW definition of an entity says: one flat block per part present, on the entity page.
import { consume } from '@lit/context';
import { css, html, LitElement, nothing, type PropertyValues } from 'lit';
import { customElement, property, state } from 'lit/decorators.js';

import type { BwDetails, BwHcpr, BwInfoObject, CatalogEntity } from '../../models';
import { routePath } from '../../shell/router';
import { base } from '../../theme/shared';
import type { CatalogTransport } from '../../transport/types';
import '../shared/divided-table';
import '../shared/kv-table';
import '../shared/section-label';
import type { DividedRow } from '../shared/divided-table';
import type { KvEntry } from '../shared/kv-table';
import { followLink } from '../shared/navigate';
import { transportContext } from '../shared/transport-context';
import { chainBlocks, dtpBlocks, rsdsBlocks } from './flow';
import { joinText, mappingValue, objectText, present, routineText, ruleDetail, yesNo } from './format';
import { queryBlocks } from './query';
import './run-query';
import { loadReferences, noReferences, type BwReferences } from './references';

/** Large views have thousands of mappings; a table that long stalls the page. */
const MAX_MAPPINGS = 200;
const MAX_FIELDS = 200;

/** `a.b.c@d` as "Attribute d of a › b › c". */
function partText(path: string): string {
  const [element = '', attribute] = path.split('@');
  const where = element.split('.').join(' › ');
  return attribute ? `Attribute ${attribute} of ${where}` : `Element ${where}`;
}

const ATTRIBUTE_KINDS: Record<string, string> = { NAV: 'navigation', DIS: 'display' };

@customElement('erpl-bw-section')
export class ErplBwSection extends LitElement {
  @property({ attribute: false }) entity?: CatalogEntity | null;
  @consume({ context: transportContext, subscribe: true })
  @property({ attribute: false }) transport?: CatalogTransport;

  @state() private references: BwReferences = noReferences();
  @state() private filter = '';
  @state() private showUnread = false;

  static override styles = [
    base,
    css`
      section { margin-top: var(--space-section-gap); }
      section:first-of-type { margin-top: 0; }
      erpl-section-label { margin-bottom: var(--space-xs); }
      p.join { margin-bottom: var(--space-xxs); overflow-wrap: anywhere; }
      .unread { margin-bottom: var(--space-md); }
      button {
        padding: 0;
        border: 0;
        background: none;
        font: inherit;
        color: var(--ink-muted);
        cursor: pointer;
      }
      button:hover { text-decoration: underline; }
      ul { margin: var(--space-xxs) 0 0; padding-left: var(--space-md); color: var(--ink-muted); }
      input {
        width: 100%;
        max-width: 320px;
        margin-bottom: var(--space-xs);
        padding: 4px 8px;
        border: 1px solid var(--line-strong);
        background: var(--canvas-bg);
        color: var(--ink);
        font: inherit;
      }
    `,
  ];

  override willUpdate(changed: PropertyValues<this>) {
    if (changed.has('entity')) {
      this.filter = '';
      this.showUnread = false;
    }
    if (changed.has('entity') || changed.has('transport')) void this.resolve();
  }

  private async resolve() {
    const { entity, transport } = this;
    this.references = noReferences();
    if (!entity || !transport) return;
    const found = await loadReferences(transport, entity);
    // A later entity may have overtaken this answer.
    if (entity === this.entity && transport === this.transport) this.references = found;
  }

  /** The name, as a link when it leads somewhere. */
  private name(name: string | null | undefined, ids: Map<string, string> = this.references.refs) {
    if (!name) return name;
    const id = ids.get(name);
    if (!id) return name;
    const route = { name: 'entity', id } as const;
    return html`<a href=${routePath(route)} @click=${(e: MouseEvent) => followLink(this, e, route)}>${name}</a>`;
  }

  private block(name: string, label: string, content: unknown) {
    return html`<section data-block=${name}>
      <erpl-section-label .text=${label}></erpl-section-label>
      ${content}
    </section>`;
  }

  private unread(bw: BwDetails) {
    if (bw.schemaComplete) return nothing;
    const total = Math.max(bw.unknownPartsTotal, bw.unknownParts.length);
    const text = total ? `${total} ${total === 1 ? 'part' : 'parts'} not read` : 'Some parts not read';
    const more = total - bw.unknownParts.length;
    return html`<div class="unread" data-block="unread">
      <button
        type="button"
        aria-expanded=${String(this.showUnread)}
        title="Parts of the definition this erpl-adt version does not know"
        @click=${() => (this.showUnread = !this.showUnread)}
      >${text} ${this.showUnread ? '▾' : '▸'}</button>
      ${this.showUnread
        ? html`<ul>${bw.unknownParts.map((part) => html`<li>${partText(part)} <span class="mono meta">${part}</span></li>`)}</ul>
            ${more > 0 ? html`<p class="meta">… and ${more} more</p>` : nothing}`
        : nothing}
    </div>`;
  }

  /** A definition the system could not give, or that was never read. */
  private missing(bw: BwDetails) {
    const type = this.entity?.objectType;
    const flow = type === 'TRFN' || type === 'DTPA';
    if (bw.detailsUnavailable === null && !(flow && !bw.trfn && !bw.dtp)) return nothing;
    return this.block('unavailable', 'Definition', html`<p class="muted" role="note">
      ${bw.detailsUnavailable === null
        ? 'No definition of this object was read, so its fields and rules are not shown.'
        : `Details not available from this system: ${bw.detailsUnavailable}`}
    </p>`);
  }

  private infoObject(io: BwInfoObject) {
    const coverage = io.stockCoverage;
    const textTraits = [
      io.textsLanguageDependent ? 'language-dependent' : '',
      io.textsTimeDependent ? 'time-dependent' : '',
    ].filter(Boolean).join(', ');
    const ref = (label: string, name: string | null): KvEntry =>
      ({ label, value: name && this.name(name), mono: true });
    const exception: KvEntry = io.exceptionAggregation
      ? {
          label: 'Exception aggregation',
          value: io.exceptionRefIobj
            ? html`${io.exceptionAggregation} by ${this.name(io.exceptionRefIobj)}`
            : io.exceptionAggregation,
        }
      : ref('Reference characteristic', io.exceptionRefIobj);
    const entries = present([
      { label: 'Type', value: io.iobjType },
      { label: 'Aggregation', value: io.aggregation },
      exception,
      ref('Unit', io.unitIobj),
      { label: 'Fixed unit', value: io.fixedUnit },
      { label: 'Fixed currency', value: io.fixedCurrency },
      { label: 'Decimals', value: io.decimals },
      { label: 'Non-cumulative', value: io.isNonCumulative ? 'Yes' : null },
      ref('Inflow', io.inflowIobj),
      ref('Outflow', io.outflowIobj),
      ref('Value change', io.valueChangeIobj),
      { label: 'Stock coverage periods', value: coverage?.periods },
      { label: 'Stock coverage calculation', value: coverage?.calculationType },
      ref('Stock key figure', coverage?.stockKeyfigure ?? null),
      ref('Demand key figure', coverage?.demandKeyfigure ?? null),
      { label: 'Time granularity', value: coverage?.timeGranularity },
      {
        label: 'Compounded with',
        value: io.compounding.length
          ? io.compounding.map((c, i) => html`${i ? ', ' : ''}${this.name(c)}`)
          : null,
        mono: true,
      },
      { label: 'Master data', value: yesNo(io.hasMasterData) },
      { label: 'Texts', value: yesNo(io.hasTexts, textTraits) },
      { label: 'Hierarchies', value: yesNo(io.hasHierarchies, io.hierarchyTimeDependency) },
    ]);
    const attributes: DividedRow[] = io.attributes.map((a) => ({
      id: a.name,
      cells: [
        html`<span class="mono">${this.name(a.name)}</span>`,
        [a.type && (ATTRIBUTE_KINDS[a.type] ?? a.type), a.timeDependent && 'time-dependent'].filter(Boolean).join(' · '),
        html`<span class="mono">${a.navName}</span>`,
      ],
    }));
    return html`
      ${this.block('iobj', 'InfoObject', html`<erpl-kv-table .entries=${entries}></erpl-kv-table>`)}
      ${attributes.length
        ? this.block('attributes', 'Attributes', html`<erpl-divided-table
            .header=${['Attribute', 'Kind', 'Navigation name']}
            .rows=${attributes}
          ></erpl-divided-table>`)
        : nothing}
    `;
  }

  private nodes(hcpr: BwHcpr) {
    // The nodes the view states, plus any an input names without one.
    const nodes = [...hcpr.nodes];
    for (const { node } of hcpr.inputs) {
      if (!nodes.some((n) => n.name === node)) nodes.push({ name: node, type: null, isDefault: false, joins: [] });
    }
    return nodes.map((node) => {
      const inputs: DividedRow[] = hcpr.inputs
        .filter((i) => i.node === node.name)
        .map((i) => ({
          id: i.input,
          cells: [
            html`<span class="mono">${this.name(i.provider ?? i.input, this.references.inputs)}</span>`,
            i.providerType,
            html`<span class="mono">${i.alias}</span>`,
            String(hcpr.mappings.filter((m) => m.node === node.name && m.input === i.input).length),
          ],
        }));
      return this.block(`node-${node.name}`, `${node.type ?? 'node'} ${node.name}`, html`
        ${node.joins.map((join) => html`<p class="join mono">Join: ${joinText(join)}</p>`)}
        ${inputs.length
          ? html`<erpl-divided-table
              .header=${['Provider', 'Type', 'Alias', 'Mappings']}
              .columns=${[2, 1, 2, 1]}
              .rows=${inputs}
            ></erpl-divided-table>`
          : nothing}
      `);
    });
  }

  private mappings(hcpr: BwHcpr) {
    if (!hcpr.mappings.length) return nothing;
    const needle = this.filter.trim().toLowerCase();
    const matches = needle
      ? hcpr.mappings.filter((m) =>
          [m.target, mappingValue(m), m.input, m.node].some((s) => s.toLowerCase().includes(needle)))
      : hcpr.mappings;
    const severalNodes = new Set(hcpr.mappings.map((m) => m.node)).size > 1;
    const rows: DividedRow[] = matches.slice(0, MAX_MAPPINGS).map((m) => ({
      id: `${m.node}/${m.input}/${m.target}`,
      cells: [
        html`<span class="mono">${this.name(m.target)}</span>`,
        html`<span class="mono">← ${mappingValue(m)}</span>`,
        html`<span class="mono muted">${m.input}</span>`,
        ...(severalNodes ? [html`<span class="mono muted">${m.node}</span>`] : []),
      ],
    }));
    const more = matches.length - rows.length;
    return this.block('mappings', 'Mappings', html`
      <input
        type="search"
        aria-label="Filter mappings"
        placeholder="Filter ${hcpr.mappings.length} mappings by field or input"
        .value=${this.filter}
        @input=${(e: Event) => (this.filter = (e.target as HTMLInputElement).value)}
      />
      <erpl-divided-table
        .header=${['Target', 'Source', 'Input', ...(severalNodes ? ['Node'] : [])]}
        .rows=${rows}
        empty-text="No mapping matches"
      ></erpl-divided-table>
      ${more > 0 ? html`<p class="meta">${more} more — narrow the filter.</p>` : nothing}
    `);
  }

  private transformation(trfn: NonNullable<BwDetails['trfn']>) {
    const ends = present([
      { label: 'Source', value: objectText(this.name(trfn.sourceName), trfn.sourceType), mono: true },
      { label: 'Target', value: objectText(this.name(trfn.targetName), trfn.targetType), mono: true },
    ]);
    const rules: DividedRow[] = trfn.rules.map((r, i) => ({
      id: `rule-${i}`,
      cells: [
        html`<span class="mono">${r.targetFields.join(', ')}</span>`,
        html`<span class="mono">${r.sourceFields.join(', ')}</span>`,
        r.kind ?? r.ruleType,
        html`<span class="mono">${ruleDetail(r, (n) => this.name(n))}</span>`,
      ],
    }));
    const routines: DividedRow[] = trfn.routines.map((r, i) => ({
      id: `routine-${i}`,
      cells: [html`<span class="mono">${routineText(r)}</span>`],
      detail: r.source
        ? html`<pre class="mono" style="margin:0;overflow-x:auto">${r.source}</pre>`
        : undefined,
    }));
    return html`
      ${this.block('trfn', 'Transformation', html`<erpl-kv-table .entries=${ends}></erpl-kv-table>`)}
      ${rules.length
        ? this.block('rules', 'Rules', html`<erpl-divided-table
            .header=${['Target', 'Source', 'Rule', 'Formula / constant / lookup']}
            .columns=${[2, 2, 1, 3]}
            .rows=${rules}
          ></erpl-divided-table>`)
        : nothing}
      ${routines.length
        ? this.block('routines', 'Routines', html`<erpl-divided-table .rows=${routines}></erpl-divided-table>`)
        : nothing}
    `;
  }

  /** The only definition some older providers have: their fields. */
  private providerFields(bw: BwDetails) {
    if (!bw.providerFields.length || this.viewed(bw)) return nothing;
    const rows: DividedRow[] = bw.providerFields.slice(0, MAX_FIELDS).map((f, i) => ({
      id: `field-${i}`,
      cells: [
        html`<span class="mono">${f.name}</span>`,
        html`<span class="mono">${this.name(f.infoObject)}</span>`,
        html`<span class="mono">${f.dimension}</span>`,
        [f.role?.replaceAll('_', ' '), f.aggregation].filter(Boolean).join(' · '),
      ],
    }));
    const more = bw.providerFields.length - rows.length;
    return this.block('fields', 'Provider fields', html`
      <erpl-divided-table .header=${['Field', 'InfoObject', 'Dimension', 'Role']} .columns=${[2, 2, 2, 2]}
        .rows=${rows}></erpl-divided-table>
      ${more > 0 ? html`<p class="meta">${more} more — <span class="mono">erpl-adt catalog get</span> shows all.</p>` : nothing}
    `);
  }

  /** Whether one of the other views shows the object. */
  private viewed(bw: BwDetails): boolean {
    return !!(bw.infoObject || bw.adso || bw.hcpr || bw.trfn || bw.query || bw.dtp || bw.rsds || bw.chain);
  }

  /** Blocks of a kind this kit has no view for. */
  private other(bw: BwDetails) {
    if (this.viewed(bw)) return nothing;
    const keys = Object.keys(bw.raw).filter(
      (k) => k !== 'schema_complete' && k !== 'details_unavailable' && !k.startsWith('unknown_parts') &&
        !(k === 'provider_fields' && bw.providerFields.length));
    if (!keys.length) return nothing;
    return this.block('other', 'BW details', html`<p class="muted">
      No view for these blocks yet: ${keys.join(', ')}. <span class="mono">erpl-adt catalog get</span> shows them.
    </p>`);
  }

  override render() {
    const bw = this.entity?.bw;
    if (!bw) return nothing;
    const settings = bw.adso
      ? present([{ label: 'Model type', value: bw.adso.modelType }, ...bw.adso.rows])
      : [];
    const blocks = {
      block: (id: string, label: string, content: unknown) => this.block(id, label, content),
      name: (n: string | null | undefined) => this.name(n),
    };
    return html`
      ${this.missing(bw)}
      ${this.unread(bw)}
      ${bw.query && this.entity?.objectType === 'ELEM'
        ? html`<erpl-bw-run-query
            query=${this.entity.technicalName}
            .variables=${bw.query.variables}
            .transport=${this.transport}
          ></erpl-bw-run-query>`
        : nothing}
      ${bw.query ? queryBlocks(bw.query, blocks) : nothing}
      ${bw.dtp ? dtpBlocks(bw.dtp, blocks) : nothing}
      ${bw.rsds ? rsdsBlocks(bw.rsds, blocks) : nothing}
      ${bw.chain ? chainBlocks(bw.chain, blocks) : nothing}
      ${bw.infoObject ? this.infoObject(bw.infoObject) : nothing}
      ${bw.adso ? this.block('settings', 'Settings', html`<erpl-kv-table .entries=${settings}></erpl-kv-table>`) : nothing}
      ${bw.hcpr ? [this.nodes(bw.hcpr), this.mappings(bw.hcpr)] : nothing}
      ${bw.trfn ? this.transformation(bw.trfn) : nothing}
      ${this.providerFields(bw)}
      ${this.other(bw)}
    `;
  }
}

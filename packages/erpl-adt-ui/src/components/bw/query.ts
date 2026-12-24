// The blocks of a BW query.
import { html, nothing } from 'lit';

import type { BwQuery, BwQueryAlert, BwQueryVariable } from '../../models';
import '../shared/divided-table';
import '../shared/kv-table';
import type { DividedRow } from '../shared/divided-table';
import type { BwBlocks } from './format';

const AXES = { rows: 'Rows', columns: 'Columns', free: 'Free' } as const;

const WORDS: Record<string, string> = {
  CharacteristicValue: 'characteristic value',
  HierarchyNodes: 'hierarchy nodes',
  Hierarchy: 'hierarchy',
  Formula: 'formula',
  Text: 'text',
  SingleValue: 'single value',
  SeveralSingleValues: 'several single values',
  Interval: 'interval',
  SelectionOption: 'selection option',
  Optional: 'optional',
  Mandatory: 'mandatory',
  MandatoryWithInitial: 'mandatory, initial allowed',
  UserEntry: 'manual entry',
  SAPExit: 'SAP exit',
  CustomerExit: 'customer exit',
  ReplacementPath: 'replacement path',
  Authorization: 'authorization',
};

const words = (...values: (string | null)[]) =>
  values.filter(Boolean).map((v) => WORDS[v!] ?? v).join(' · ');

// Styled inline: a cell is rendered inside the table, out of reach of the section's styles.
const DOTS: Record<string, string> = { good: '--success-dot', critical: '--warning-dot', bad: '--danger' };

const alert = ({ rank, severity, range }: BwQueryAlert) => html`<div>
  <span aria-hidden="true" style="display:inline-block;width:8px;height:8px;margin-right:6px;border-radius:50%;
    background:var(${DOTS[severity ?? ''] ?? '--ink-subtle'})"></span>Level ${rank ?? '?'}${severity
    ? ` (${severity})`
    : ''}: ${range}</div>`;

const mono = (value: unknown) => html`<span class="mono">${value}</span>`;

const variableRow = (v: BwQueryVariable, { name }: BwBlocks): DividedRow => ({
  id: v.name,
  cells: [
    html`<div class="mono">${v.name}</div>${v.description ? html`<div class="meta">${v.description}</div>` : nothing}`,
    mono(name(v.infoObject)),
    words(v.type, v.represents),
    words(v.inputType, v.processing),
    mono(v.defaults.join(', ')),
  ],
});

export function queryBlocks(query: BwQuery, blocks: BwBlocks) {
  const { block, name } = blocks;
  const table = (id: string, label: string, header: string[], columns: number[], rows: DividedRow[]) =>
    rows.length
      ? block(id, label, html`<erpl-divided-table
          .header=${header}
          .columns=${columns}
          .rows=${rows}
        ></erpl-divided-table>`)
      : nothing;

  return [
    block('query', 'Query', html`<erpl-kv-table
      .entries=${query.infoProvider ? [{ label: 'Provider', value: name(query.infoProvider), mono: true }] : []}
    ></erpl-kv-table>`),
    table('axes', 'Rows, columns, free characteristics', ['Axis', 'Characteristic', 'Description'], [1, 3, 4],
      query.characteristics.map((c) => ({
        id: `${c.axis}/${c.name}`,
        cells: [AXES[c.axis], mono(c.structure ? c.name : name(c.name)), c.title],
      }))),
    table('filters', 'Filters and default values', ['Characteristic', 'Selection', 'Kind'], [2, 5, 1],
      query.filters.map((f, i) => ({
        id: `${i}/${f.name}`,
        cells: [mono(name(f.name)), mono(f.condition), f.kind],
      }))),
    table('variables', 'Variables', ['Variable', 'InfoObject', 'Type', 'Entry', 'Default'], [6, 5, 5, 5, 3],
      query.variables.map((v) => variableRow(v, blocks))),
    table('keyfigures', 'Key figures', ['Key figure', 'Kind', 'Definition'], [6, 3, 10],
      query.keyFigures.map((k, i) => ({
        id: `${i}/${k.name}`,
        cells: [
          k.name,
          k.kind,
          mono(k.exception && !k.definition?.includes('[exception')
            ? `${k.definition ?? ''} [exception: ${k.exception}]`
            : k.definition),
        ],
      }))),
    table('conditions', 'Conditions', ['Condition', 'Rule'], [3, 5],
      query.conditions.map((c, i) => ({
        id: `${i}/${c.name}`,
        cells: [c.active ? c.name : `${c.name} (inactive)`, mono(c.rules.join('; '))],
      }))),
    table('exceptions', 'Exceptions', ['Exception', 'Key figure', 'Alert levels'], [3, 3, 5],
      query.exceptions.map((e, i) => ({
        id: `${i}/${e.name}`,
        cells: [e.active ? e.name : `${e.name} (inactive)`, e.keyFigures.join(', '), e.levels.map(alert)],
      }))),
  ];
}

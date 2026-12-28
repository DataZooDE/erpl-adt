// The blocks of a data transfer process, of a DataSource and of a process chain.
import { html, nothing } from 'lit';

import type { BwChain, BwDtp, BwRsds } from '../../models';
import '../shared/divided-table';
import '../shared/kv-table';
import type { DividedRow } from '../shared/divided-table';
import { objectText, present, type BwBlocks } from './format';

export function dtpBlocks(dtp: BwDtp, { block, name }: BwBlocks) {
  const facts = present([
    { label: 'Type', value: dtp.type },
    { label: 'Source', value: objectText(name(dtp.sourceName), dtp.sourceType), mono: true },
    { label: 'Source system', value: dtp.sourceSystem, mono: true },
    { label: 'Target', value: objectText(name(dtp.targetName), dtp.targetType), mono: true },
    { label: 'Update mode', value: dtp.updateMode },
    { label: 'Semantic group', value: dtp.semanticGroup.join(', '), mono: true },
    { label: 'Filter routine', value: dtp.filterRoutine, mono: true },
    ...dtp.settings.map(([label, value]) => ({ label, value, mono: true })),
    { label: 'Program flow', value: dtp.flow.join(' → ') },
  ]);
  const filters: DividedRow[] = dtp.filters.map((f, i) => ({
    id: `filter-${i}`,
    cells: [
      html`<span class="mono">${f.field}</span>`,
      html`<span class="mono">${f.condition}</span>`,
      f.selected ? 'Yes' : '',
    ],
    detail: f.routine
      ? html`<pre class="mono" style="margin:0;overflow-x:auto">${f.routine}</pre>`
      : undefined,
  }));
  return [
    block('dtp', 'Data transfer process', html`<erpl-kv-table .entries=${facts}></erpl-kv-table>`),
    filters.length
      ? block('dtp-filters', 'Filters', html`<erpl-divided-table
          .header=${['Field', 'Selection', 'Selected']}
          .columns=${[2, 4, 1]}
          .rows=${filters}
        ></erpl-divided-table>`)
      : nothing,
  ];
}

export function rsdsBlocks(rsds: BwRsds, { block }: BwBlocks) {
  const facts = present([
    { label: 'Source system', value: rsds.sourceSystem, mono: true },
    { label: 'Type', value: rsds.type },
    { label: 'Delta process', value: rsds.deltaProcess, mono: true },
    { label: 'Application component', value: rsds.applicationComponent, mono: true },
    { label: 'Adapter', value: rsds.adapter, mono: true },
    ...rsds.delta.map(([label, value]) => ({ label, value, mono: true })),
  ]);
  const segments: DividedRow[] = rsds.segments.map((s) => ({
    id: s.id,
    cells: [
      html`<span class="mono">${s.id}</span>`,
      s.description,
      [
        s.psaVersion && `PSA version ${s.psaVersion}`,
        (s.dateFrom || s.dateTo) && `valid ${s.dateFrom ?? ''} – ${s.dateTo ?? ''}`,
        s.language && `language ${s.language}`,
      ].filter(Boolean).join(' · '),
    ],
  }));
  const fields: DividedRow[] = rsds.fields.map((f) => ({
    id: f.name,
    cells: [
      html`<span class="mono">${f.name}</span>`,
      f.dataType,
      html`<span class="mono">${f.conversion}</span>`,
      f.transfer === null ? '' : f.transfer ? 'Yes' : 'No',
    ],
  }));
  return [
    block('rsds', 'DataSource', html`<erpl-kv-table .entries=${facts}></erpl-kv-table>`),
    segments.length
      ? block('segments', 'Segments', html`<erpl-divided-table
          .header=${['Segment', 'Description', 'Technical']}
          .columns=${[1, 2, 4]}
          .rows=${segments}
        ></erpl-divided-table>`)
      : nothing,
    fields.length
      ? block('rsds-fields', 'Transfer and conversion', html`<erpl-divided-table
          .header=${['Field', 'Type', 'Conversion', 'Transfer']}
          .columns=${[3, 1, 1, 1]}
          .rows=${fields}
        ></erpl-divided-table>`)
      : nothing,
  ];
}

export function chainBlocks(chain: BwChain, { block, name }: BwBlocks) {
  const facts = present([
    { label: 'Starts', value: chain.start },
    { label: 'Repeats every', value: chain.repeatsEvery },
  ]);
  const steps: DividedRow[] = chain.steps.map((s, i) => {
    const load = [s.loadSource, s.loadTarget].some(Boolean);
    return {
      id: `step-${i}`,
      cells: [
        s.position ?? '',
        s.type,
        html`<span class="mono">${s.objects.length
          ? s.objects.map((o, k) => html`${k ? ', ' : ''}${name(o.name)}`)
          : s.variant}${load ? html` (${name(s.loadSource)} → ${name(s.loadTarget)})` : nothing}</span>`,
        html`<span class="mono">${s.afterSuccess.join(', ')}</span>${s.afterFailure.length
          ? html` if failed: <span class="mono">${s.afterFailure.join(', ')}</span>`
          : nothing}`,
      ],
    };
  });
  return [
    facts.length
      ? block('chain', 'Process chain', html`<erpl-kv-table .entries=${facts}></erpl-kv-table>`)
      : nothing,
    steps.length
      ? block('chain-steps', 'Steps', html`<erpl-divided-table
          .header=${['Order', 'Step', 'Runs', 'After']}
          .columns=${[1, 2, 5, 3]}
          .rows=${steps}
        ></erpl-divided-table>`)
      : nothing,
  ];
}

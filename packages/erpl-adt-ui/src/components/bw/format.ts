// The words for the parts of a BW definition.
import { html } from 'lit';

import type { BwHcprMapping, BwJoin, BwTrfnRoutine, BwTrfnRule } from '../../models';
import type { KvEntry } from '../shared/kv-table';

/** What the views of one kind draw with: a flat block, and a name linked when it leads somewhere. */
export interface BwBlocks {
  block(id: string, label: string, content: unknown): unknown;
  name(name: string | null | undefined): unknown;
}

/** The entries that have a value. */
export const present = (entries: KvEntry[]): KvEntry[] =>
  entries.filter((e) => e.value !== null && e.value !== undefined && e.value !== '');

export function yesNo(value: boolean | null, detail?: string | null): string | null {
  if (value === null) return null;
  if (!value) return 'No';
  return detail ? `Yes (${detail})` : 'Yes';
}

/** What a CompositeProvider mapping takes its value from. */
export function mappingValue(m: BwHcprMapping): string {
  if (m.constant !== null) return `constant '${m.constant}'`;
  return m.source ?? (m.isNull ? 'null' : '');
}

export function joinText(join: BwJoin): string {
  const pairs = Array.from(
    { length: Math.max(join.leftFields.length, join.rightFields.length) },
    (_, i) => `${join.leftFields[i] ?? '?'} = ${join.rightFields[i] ?? '?'}`,
  ).join(', ');
  const traits = Object.entries(join.properties).map(([key, value]) => `${key} ${value}`);
  return [pairs, ...traits].filter(Boolean).join(' · ');
}

/** "NAME (TYPE)"; `name` may be a link. */
export function objectText(name: unknown, type: string | null): unknown {
  if (!name) return null;
  return type ? html`${name} (${type})` : name;
}

/** Formula, constant, lookup or routine: what the rule computes with. `name` may link a name. */
export function ruleDetail(r: BwTrfnRule, name: (n: string) => unknown): unknown {
  const parts = [
    r.formula,
    r.constant !== null ? `constant '${r.constant}'` : null,
    r.lookupObject !== null
      ? html`${['lookup', r.lookupType].filter(Boolean).join(' ')} ${name(r.lookupObject)}`
      : null,
    [r.routineClass, r.routineMethod].filter(Boolean).join('=>'),
  ].filter(Boolean);
  return parts.map((part, i) => html`${i ? ' · ' : ''}${part}`);
}

export function routineText(r: BwTrfnRoutine): string {
  const language = r.language === 'sqlscript' ? 'SQLScript' : null;
  return [r.kind, [r.className, r.method].filter(Boolean).join('=>'), r.field, language].filter(Boolean).join(' · ');
}

// The words for the parts of a BW definition.
import { html } from 'lit';

import type { BwHcprMapping, BwJoin, BwTrfnRoutine, BwTrfnRule } from '../../models';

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
  return [r.kind, [r.className, r.method].filter(Boolean).join('=>'), r.field].filter(Boolean).join(' · ');
}

// What the entity page says about an entity, as plain functions of the catalog model.
import { html } from 'lit';

import type { CatalogEntity, CatalogField } from '../../models';
import { isObject } from '../../models/values';
import { formatRelative } from '../shared/format';
import type { KvEntry } from '../shared/kv-table';
import type { PillKind } from '../shared/pill';

const STALE_AFTER_DAYS = 7;

/** The server's timestamps are `YYYY-MM-DD HH:MM:SS`. */
function timestamp(text: string | null): Date | null {
  if (!text) return null;
  const date = new Date(text.replace(' ', 'T'));
  return Number.isNaN(date.getTime()) ? null : date;
}

export function subtitle(entity: CatalogEntity, now: Date): string {
  const extracted = timestamp(entity.extractedAt);
  return [
    entity.domain,
    entity.objectType,
    entity.technicalName,
    extracted && `extracted ${formatRelative(extracted, now)}`,
  ]
    .filter(Boolean)
    .join(' · ');
}

/** The one status worth a pill: what is missing, else who vouches for it, else its age. */
export function status(entity: CatalogEntity, now: Date): { kind: PillKind; label: string } | null {
  if (entity.bw && (!entity.bw.schemaComplete || entity.bw.unknownPartsTotal > 0)) {
    return { kind: 'warning', label: 'Incomplete' };
  }
  if (entity.isCurated) return { kind: 'success', label: 'Curated' };
  const extracted = timestamp(entity.extractedAt);
  const day = (d: Date) => Date.UTC(d.getFullYear(), d.getMonth(), d.getDate());
  if (extracted && (day(now) - day(extracted)) / 86_400_000 > STALE_AFTER_DAYS) {
    return { kind: 'neutral', label: 'Stale' };
  }
  return null;
}

const CONFIDENTIALITY = ['Public', 'Internal', 'Confidential'];

/** Older curations may have stored the level in another case. */
function confidentiality(stored: string | null): string | null {
  const level = CONFIDENTIALITY.find((c) => c.toLowerCase() === stored?.toLowerCase());
  return level ?? stored;
}

const present = (entries: KvEntry[]): KvEntry[] => entries.filter((entry) => !!entry.value);

export function businessContext(entity: CatalogEntity): KvEntry[] {
  return present([
    { label: 'Definition', value: entity.bizDefinition },
    { label: 'Owner', value: entity.bizOwner },
    { label: 'Line of business', value: entity.bizLob },
    { label: 'Confidentiality', value: confidentiality(entity.bizConfidentiality) },
    { label: 'Curated by', value: entity.bizCuratedBy },
    { label: 'Curated at', value: entity.bizCuratedAt?.slice(0, 16) },
  ]);
}

/** `CURR(17,2)`; a BW field without a length states its precision in the notes. */
export function fieldType(field: CatalogField): string {
  if (!field.dataType) return '';
  const precision = field.notes?.precision;
  const length = field.length ?? (typeof precision === 'number' ? precision : null);
  if (length === null) return field.dataType;
  return `${field.dataType}(${field.decimals ? `${length},${field.decimals}` : length})`;
}

function fixedValue(value: unknown): string {
  if (!isObject(value)) return String(value);
  const range = [value.low, value.high].filter((v) => v !== undefined && v !== '').join(' – ');
  return [range, value.text].filter(Boolean).join(' ');
}

// Said elsewhere in the row or its detail, or of no interest to a reader.
const HIDDEN_NOTES = new Set(['media_type', 'precision', 'scale', 'exception_aggregation', 'non_cumulative']);

function annotationLines(field: CatalogField): string[] {
  if (field.annotations) return field.annotations.map(String);
  return Object.entries(field.notes ?? {})
    .filter(([key, value]) => !HIDDEN_NOTES.has(key) && !(key === 'info_object' && value === field.name))
    .map(([key, value]) => `${key}: ${typeof value === 'object' ? JSON.stringify(value) : value}`);
}

const lines = (values: string[]) =>
  values.length ? html`${values.map((value) => html`<div>${value}</div>`)}` : null;

/** What a field row expands to; empty: the row does not expand. */
export function fieldDetail(field: CatalogField): KvEntry[] {
  return present([
    { label: 'Check table', value: field.checkTable, mono: true },
    { label: 'Fixed values', value: lines((field.fixedValues ?? []).map(fixedValue)) },
    { label: 'Aggregation', value: field.aggregation },
    { label: 'Unit', value: field.unit, mono: true },
    { label: 'Exception aggregation', value: field.exceptionAggregation },
    { label: 'Non-cumulative', value: field.nonCumulative ? 'Yes' : null },
    { label: 'Formula', value: field.formula, mono: true },
    { label: 'Source expression', value: field.sourceExpression, mono: true },
    { label: 'Annotations', value: lines(annotationLines(field)), mono: true },
  ]);
}

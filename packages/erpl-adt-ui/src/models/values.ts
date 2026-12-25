// Tolerant reads of the server's JSON: unknown keys are ignored, and a missing or unexpected value
// is null (or empty) rather than an error. The readers behind the catalog grow.

export type JsonObject = Record<string, unknown>;

export const isObject = (value: unknown): value is JsonObject =>
  typeof value === 'object' && value !== null && !Array.isArray(value);

export const object = (value: unknown): JsonObject | null => (isObject(value) ? value : null);

/** The objects of a list; anything else in it is dropped. */
export const rows = (value: unknown): JsonObject[] =>
  Array.isArray(value) ? value.filter(isObject) : [];

/** A string, or null. */
export const string = (value: unknown): string | null => (typeof value === 'string' ? value : null);

/** A string, number or boolean as text; null when missing, empty or not a scalar. */
export function text(value: unknown): string | null {
  if (typeof value === 'string') return value === '' ? null : value;
  return typeof value === 'number' || typeof value === 'boolean' ? String(value) : null;
}

export const texts = (value: unknown): string[] =>
  Array.isArray(value) ? value.map(text).filter((v): v is string => v !== null) : [];

export const integer = (value: unknown): number | null =>
  typeof value === 'number' ? Math.trunc(value) : null;

export const boolean = (value: unknown): boolean | null =>
  typeof value === 'boolean' ? value : null;

const ACRONYMS = new Set(['aq', 'id', 'sap', 'psa', 'dtp', 'ods', 'odp', 'sid', 'abap', 'hana', 'bw', 'ncum', 'url']);

/** `checkDeltaConsistency` or `check_delta_consistency` as "Check delta consistency". */
export function humanize(key: string): string {
  const words = key.replace(/([a-z0-9])([A-Z])/g, '$1 $2').split(/[\s_]+/).filter(Boolean)
    .map((word) => (ACRONYMS.has(word.toLowerCase()) ? word.toUpperCase() : word.toLowerCase()));
  const text = words.join(' ');
  return text.charAt(0).toUpperCase() + text.slice(1);
}

/** `true` and `false` as the reader says them. */
export const yesNoText = (value: string): string => (value === 'true' ? 'Yes' : value === 'false' ? 'No' : value);

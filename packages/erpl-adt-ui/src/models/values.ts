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

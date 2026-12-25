// The answer of adt_data_preview (format json) and which catalog objects have data to preview.
import type { CatalogEntity } from './entity';
import { boolean, integer, isObject, rows, string, texts, type JsonObject } from './values';

export type PreviewKind = 'table' | 'adso' | 'infoobject' | 'datasource';

export interface PreviewColumn {
  name: string;
  description: string | null;
  key: boolean;
}

export interface DataPreview {
  table: string;
  what: string;
  system: string | null;
  columns: PreviewColumn[];
  rows: string[][];
  totalRows: number | null;
  limitReached: boolean;
  notes: string[];
}

/** Null: the object holds no data of its own (a query, a class, a key figure, …). */
export function previewKind(entity: CatalogEntity): PreviewKind | null {
  const type = entity.objectType.split('/')[0];
  if (type === 'ADSO') return 'adso';
  // Only characteristics have master data.
  if (type === 'IOBJ') return ['KYF', 'UNI'].includes(entity.objectSubtype ?? '') ? null : 'infoobject';
  if (type === 'RSDS') return 'datasource';
  return type === 'TABL' || type === 'DDLS' || type === 'VIEW' ? 'table' : null;
}

export function parsePreview(j: JsonObject): DataPreview {
  const columns = rows(j.columns).map((c) => ({
    name: string(c.name) ?? '',
    description: string(c.description),
    key: boolean(c.key) ?? false,
  }));
  return {
    table: string(j.table) ?? '',
    what: string(j.what) ?? '',
    system: string(j.system),
    columns,
    rows: (Array.isArray(j.rows) ? j.rows : [])
      .filter(Array.isArray)
      .map((row: unknown[]) => row.map((cell) => (isObject(cell) ? JSON.stringify(cell) : String(cell ?? '')))),
    totalRows: integer(j.total_rows),
    limitReached: boolean(j.limit_reached) ?? false,
    notes: texts(j.notes),
  };
}

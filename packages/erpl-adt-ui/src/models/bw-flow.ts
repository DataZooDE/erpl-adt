// The `bw` blocks of a data transfer process and of a DataSource.
import { boolean, humanize, integer, object, rows, text, texts, yesNoText, type JsonObject } from './values';

export interface BwDtpFilter {
  field: string;
  condition: string;
  selected: boolean;
  routine: string | null;
}

export interface BwDtp {
  type: string | null;
  sourceName: string | null;
  sourceType: string | null;
  sourceSystem: string | null;
  targetName: string | null;
  targetType: string | null;
  updateMode: string | null;
  semanticGroup: string[];
  filterRoutine: string | null;
  /** Extraction, execution, runtime and error handling settings, by their SAP names. */
  settings: [string, string][];
  /** The names of the program flow's nodes, in document order. */
  flow: string[];
  filters: BwDtpFilter[];
}

export interface BwSegment {
  id: string;
  description: string | null;
  psaVersion: string | null;
  dateFrom: string | null;
  dateTo: string | null;
  language: string | null;
}

export interface BwRsdsField {
  name: string;
  dataType: string | null;
  conversion: string | null;
  transfer: boolean | null;
}

export interface BwRsds {
  sourceSystem: string | null;
  type: string | null;
  deltaProcess: string | null;
  applicationComponent: string | null;
  adapter: string | null;
  delta: [string, string][];
  segments: BwSegment[];
  fields: BwRsdsField[];
}

/** The scalars of a map, as label/value pairs. */
const scalars = (value: unknown): [string, string][] =>
  Object.entries(object(value) ?? {}).flatMap(([key, v]) => {
    const found = text(v);
    return found === null ? [] : [[key, found] as [string, string]];
  });

function parseDtpFilter(r: JsonObject): BwDtpFilter {
  const low = text(r.low);
  const high = text(r.high);
  const range = [low, high].filter(Boolean).join(' – ');
  const selection = [text(r.op), range].filter(Boolean).join(' ');
  return {
    field: text(r.field) ?? text(r.name) ?? '',
    condition: selection && `${boolean(r.excluding) ? 'not ' : ''}${selection}`,
    selected: boolean(r.selected) ?? false,
    routine: text(r.routine),
  };
}

export function parseBwDtp(bw: JsonObject): BwDtp | null {
  const j = object(bw.dtp_settings);
  if (!j) return null;
  return {
    type: text(j.dtp_type),
    sourceName: text(j.source_name),
    sourceType: text(j.source_type),
    sourceSystem: text(j.source_system),
    targetName: text(j.target_name),
    targetType: text(j.target_type),
    updateMode: text(j.request_selection_mode),
    semanticGroup: texts(j.semantic_groups),
    filterRoutine: text(j.filter_routine),
    settings: [j.extraction, j.execution, j.runtime, j.error_handling, j.dtp_execution, j.settings]
      .flatMap(scalars)
      .map(([key, value]) => [humanize(key), yesNoText(value)]),
    flow: rows(object(j.definition)?.program_flow).map((n) => text(n.name) ?? text(n.id) ?? '').filter(Boolean),
    filters: rows(bw.dtp_filters)
      .sort((a, b) => (integer(a.ordinal) ?? 0) - (integer(b.ordinal) ?? 0))
      .map(parseDtpFilter),
  };
}

const YES_NO: Record<string, string> = { true: 'Yes', false: 'No' };

const DELTA_LABELS: Record<string, string> = {
  real_time: 'Real-time delta',
  gen_delta_field: 'Generic delta field',
  gen_delta_type: 'Generic delta type',
  decimal_character: 'Decimal character',
};

const RSDS_TYPES = new Map([
  ['D', 'Transaction data'], ['TRAN', 'Transaction data'], ['ATTR', 'Master data attributes'],
  ['TEXT', 'Texts'], ['HIER', 'Hierarchies'],
]);
const ADAPTERS = new Map([['ASCIICONV', 'Text file']]);

/** The code in words with the code, or the code alone where its meaning is not known. */
const worded = (code: string | null, words: Map<string, string>) =>
  code && words.has(code) ? `${words.get(code)} (${code})` : code;

/** "#///0001/MATNR" names the field MATNR of segment 0001. */
const fieldName = (value: string) => value.replace(/^#\/\/\/[^/]*\//, '');

export function parseBwRsds(bw: JsonObject): BwRsds | null {
  const j = object(bw.rsds_settings);
  if (!j) return null;
  const adapter = object(j.adapter);
  const delta = object(j.delta);
  const properties = rows(adapter?.generic_property)
    .map((p) => `${text(p.attribute)}=${text(p.value) ?? ''}`);
  return {
    sourceSystem: text(j.source_system),
    type: worded(text(j.rsds_type), RSDS_TYPES),
    deltaProcess: text(j.delta_process),
    applicationComponent: text(j.application_component),
    adapter: adapter && ([worded(text(adapter.name) ?? text(adapter.kind), ADAPTERS), ...properties].filter(Boolean).join(' · ') || null),
    delta: [delta?.properties, delta?.generic_delta, delta?.conversion]
      .flatMap(scalars)
      // The delta process has a line of its own.
      .filter(([key, value]) => !(key === 'delta' && value === j.delta_process))
      .map(([key, value]) => [DELTA_LABELS[key] ?? humanize(key), YES_NO[value] ?? fieldName(value)]),
    segments: rows(j.segments).map((s) => ({
      id: text(s.id) ?? '',
      description: text(s.description),
      psaVersion: text(object(s.technical_segment_info)?.psa_version),
      dateFrom: text(s.date_from_field),
      dateTo: text(s.date_to_field),
      language: text(s.language_field),
    })),
    fields: rows(bw.rsds_fields).map((f) => ({
      name: text(f.name) ?? '',
      dataType: text(f.data_type),
      conversion: text(f.conversion_routine),
      transfer: boolean(f.transfer),
    })),
  };
}

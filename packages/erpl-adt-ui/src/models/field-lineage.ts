// What an arrow of the lineage diagram stands for (catalog_lineage_edge), and one field's way
// (catalog_field_lineage_diagram).
import { boolean, integer, isObject, object, rows, string, text, texts, type JsonObject } from './values';

export interface EdgeEnd {
  id: string;
  technicalName: string;
  objectType: string;
  displayName: string;
}

export interface Routine {
  kind: string;
  className: string;
  method: string;
  /** ABAP source; null where the catalog has none. */
  code: string | null;
}

/** One target field of an arrow and where its value comes from. */
export interface FieldMappingRow {
  toField: string;
  fromFields: string[];
  /** direct, formula, constant, routine, read, time, conversion, ..., copied, renamed. */
  kind: string;
  /** The value is changed on this step. */
  changes: boolean;
  ruleType: string | null;
  rule: string | null;
  formula: string | null;
  constant: string | null;
  lookup: { object: string; type: string } | null;
  routine: Routine | null;
  /** Steps after the rule, e.g. a conversion. */
  steps: string[];
  /** A query's row, column or key figure. */
  role: string | null;
  /** Of an arrow made of several edges: the edge the row comes from. */
  edgeKind: string | null;
}

export interface DtpFilter {
  field: string;
  text: string;
}

export interface DtpSummary {
  id: string;
  technicalName: string;
  displayName: string;
  type: string;
  source: string;
  sourceType: string;
  target: string;
  targetType: string;
  sourceSystem: string;
  extractionMode: string;
  /** The other settings, as the server groups them. */
  settings: JsonObject;
  filters: DtpFilter[];
  filterNote: string | null;
}

export interface LineageEdgeDetail {
  from: EdgeEnd;
  to: EdgeEnd;
  kinds: string[];
  label: string;
  fields: FieldMappingRow[];
  transformation: EdgeEnd | null;
  /** Start, end and expert routines of the transformation. */
  routines: Routine[];
  dtp: DtpSummary | null;
  /** The transformations that map the fields a DTP moves, with the arrow they sit on. */
  transformations: (EdgeEnd & { fromId: string; toId: string })[];
  note: string | null;
}

const end = (j: unknown): EdgeEnd => {
  const o = object(j) ?? {};
  return {
    id: string(o.id) ?? '',
    technicalName: string(o.technical_name) ?? '',
    objectType: string(o.object_type) ?? '',
    displayName: string(o.display_name) ?? '',
  };
};

const routine = (j: unknown): Routine | null => {
  const o = object(j);
  if (!o) return null;
  return {
    kind: string(o.kind) ?? '',
    className: string(o.class) ?? '',
    method: string(o.method) ?? '',
    code: string(o.code),
  };
};

/** A step after a rule in words: its kind, e.g. "conversion". */
const stepName = (j: unknown): string | null =>
  isObject(j) ? (text(j.kind) ?? text(j.type)) : text(j);

function filterText(f: JsonObject): string {
  const op = text(f.op) ?? '';
  const low = text(f.low) ?? '';
  const high = text(f.high) ?? '';
  const value = high ? `${low} – ${high}` : low;
  const routine = text(f.routine);
  const said = [f.excluding === true ? 'not' : '', op && op !== 'EQ' && op !== 'BT' ? op : '', value]
    .filter(Boolean)
    .join(' ');
  return routine ? `${said ? `${said}; ` : ''}routine ${routine}` : said || 'any value';
}

export function parseLineageEdge(j: JsonObject): LineageEdgeDetail {
  const dtp = object(j.dtp);
  return {
    from: end(j.from),
    to: end(j.to),
    kinds: texts(j.kinds),
    label: string(j.label) ?? '',
    fields: rows(j.fields).map((f) => {
      const lookup = object(f.lookup);
      return {
        toField: string(f.to_field) ?? '',
        fromFields: texts(f.from_fields),
        kind: string(f.kind) ?? '',
        changes: boolean(f.changes) ?? false,
        ruleType: string(f.rule_type),
        rule: text(f.rule),
        formula: text(f.formula),
        constant: typeof f.constant === 'string' ? f.constant : null,
        lookup: lookup ? { object: string(lookup.object) ?? '', type: string(lookup.type) ?? '' } : null,
        routine: routine(f.routine),
        steps: (Array.isArray(f.steps) ? f.steps : []).map(stepName).filter((s): s is string => !!s),
        role: string(f.role),
        edgeKind: string(f.edge_kind),
      };
    }),
    transformation: object(j.transformation) ? end(j.transformation) : null,
    routines: (Array.isArray(j.routines) ? j.routines : []).map(routine).filter((r): r is Routine => !!r),
    dtp: dtp
      ? {
          id: string(dtp.id) ?? '',
          technicalName: string(dtp.technical_name) ?? '',
          displayName: string(dtp.display_name) ?? '',
          type: string(dtp.type) ?? '',
          source: string(object(dtp.source)?.name) ?? '',
          sourceType: string(object(dtp.source)?.type) ?? '',
          target: string(object(dtp.target)?.name) ?? '',
          targetType: string(object(dtp.target)?.type) ?? '',
          sourceSystem: string(dtp.source_system) ?? '',
          extractionMode: string(dtp.extraction_mode) ?? '',
          settings: object(dtp.settings) ?? {},
          filters: rows(dtp.filters).map((f) => ({
            field: text(f.field) ?? text(f.name) ?? '',
            text: filterText(f),
          })),
          filterNote: string(dtp.filter_note),
        }
      : null,
    transformations: rows(j.transformations).map((t) => ({
      ...end(t),
      fromId: string(t.from_id) ?? '',
      toId: string(t.to_id) ?? '',
    })),
    note: string(j.note),
  };
}

export interface FieldNode {
  /** `<entity id>#<field>`, as data-node in the picture. */
  id: string;
  entityId: string;
  field: string;
  technicalName: string;
  objectType: string;
  subtype: string;
  displayName: string;
  /** What the box calls the object: its technical name, or its description for a generated one. */
  objectLabel: string;
  lane: string;
  /** Negative upstream. */
  depth: number;
}

export interface FieldStep {
  fromId: string;
  toId: string;
  kind: string;
  label: string;
  rule: string;
  changes: boolean;
  ruleType: string | null;
  formula: string | null;
  constant: string | null;
}

export interface FieldLineageDiagram {
  id: string;
  field: string;
  svg: string | null;
  renderer: string;
  reason: string | null;
  nodes: FieldNode[];
  edges: FieldStep[];
  /** Constants written into a field on the way up: they have no source field. */
  constants: { toId: string; constant: string }[];
  /** The way upstream; the first hop is the field asked about. */
  hops: { id: string; field: string; technicalName: string; objectType: string }[];
  complete: boolean;
  truncated: boolean;
  note: string | null;
}

export function parseFieldDiagram(j: JsonObject): FieldLineageDiagram {
  return {
    id: string(j.id) ?? '',
    field: string(j.field) ?? '',
    svg: string(j.svg),
    renderer: string(j.renderer) ?? 'none',
    reason: string(j.reason),
    nodes: rows(j.nodes).map((n) => ({
      id: string(n.id) ?? '',
      entityId: string(n.entity_id) ?? '',
      field: string(n.field) ?? '',
      technicalName: string(n.technical_name) ?? '',
      objectType: string(n.object_type) ?? '',
      subtype: string(n.subtype) ?? '',
      displayName: string(n.display_name) ?? '',
      objectLabel: string(n.object_label) ?? string(n.technical_name) ?? '',
      lane: string(n.lane) ?? '',
      depth: integer(n.depth) ?? 0,
    })),
    edges: rows(j.edges).map((e) => ({
      fromId: string(e.from_id) ?? '',
      toId: string(e.to_id) ?? '',
      kind: string(e.kind) ?? '',
      label: string(e.label) ?? '',
      rule: string(e.rule) ?? '',
      changes: boolean(e.changes) ?? false,
      ruleType: string(e.rule_type),
      formula: text(e.formula),
      constant: typeof e.constant === 'string' ? e.constant : null,
    })),
    constants: rows(j.constants).map((c) => ({ toId: string(c.to_id) ?? '', constant: string(c.constant) ?? '' })),
    hops: rows(j.hops).map((h) => ({
      id: string(h.id) ?? '',
      field: string(h.field) ?? '',
      technicalName: string(h.technical_name) ?? '',
      objectType: string(h.object_type) ?? '',
    })),
    complete: boolean(j.complete) ?? true,
    truncated: boolean(j.truncated) ?? false,
    note: string(j.note),
  };
}

/** A rule in words, for a table cell. */
export const RULE_WORDS: Record<string, string> = {
  direct: 'Direct',
  copied: 'Copied',
  renamed: 'Renamed',
  formula: 'Formula',
  constant: 'Constant',
  routine: 'Routine',
  read: 'Lookup',
  time: 'Time conversion',
  conversion: 'Conversion',
  initial: 'Initial value',
  noupdate: 'No update',
  hierarchy: 'Hierarchy',
};

/** The sign of a rule, as on the arrows of the field picture. */
export const RULE_SIGNS: Record<string, string> = {
  direct: '=',
  copied: '=',
  renamed: 'N',
  formula: 'ƒ',
  constant: '1',
};

export const ruleWord = (kind: string): string => RULE_WORDS[kind] ?? (kind ? kind.charAt(0).toUpperCase() + kind.slice(1) : '—');

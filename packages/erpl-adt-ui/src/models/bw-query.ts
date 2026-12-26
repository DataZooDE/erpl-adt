// The `bw.query_components` rows of a BW query (and of its reusable parts) read into what a query
// designer shows: layout, filters, variables, key figures, conditions and exceptions. The rows are
// what the sync derived; the `definition` of the row with role `component` is the whole document.
import { boolean, integer, object, rows, text, type JsonObject } from './values';

export type BwAxis = 'rows' | 'columns' | 'free';

export interface BwQueryCharacteristic {
  axis: BwAxis;
  name: string;
  /** The description, or for a structure its members. */
  title: string | null;
  /** A structure (key figures, or a custom one), not an InfoObject. */
  structure: boolean;
}

export interface BwQueryFilter {
  name: string;
  condition: string;
  /** A filter cannot be changed at runtime; a default value can. */
  kind: 'Fixed' | 'Default';
}

export interface BwQueryVariable {
  name: string;
  description: string | null;
  infoObject: string | null;
  type: string | null;
  represents: string | null;
  inputType: string | null;
  processing: string | null;
  /** The default values of the definition, or empty. */
  defaults: string[];
  /** Whether a value can be given at execution. */
  readyForInput: boolean;
  /** The default as it is typed to run the query: `value`, `low..high`, several with `;`. */
  input: string;
}

export interface BwQueryKeyFigure {
  name: string;
  kind: 'basic' | 'restricted' | 'calculated';
  definition: string | null;
  exception: string | null;
}

export interface BwQueryCondition {
  name: string;
  active: boolean;
  rules: string[];
}

export interface BwQueryAlert {
  /** The BEx alert level 1-9: good 1-3, critical 4-6, bad 7-9. */
  rank: number | null;
  severity: string | null;
  /** "5 to 30", "< 10". */
  range: string;
}

export interface BwQueryException {
  name: string;
  active: boolean;
  keyFigures: string[];
  levels: BwQueryAlert[];
}

export interface BwQuery {
  infoProvider: string | null;
  characteristics: BwQueryCharacteristic[];
  filters: BwQueryFilter[];
  variables: BwQueryVariable[];
  keyFigures: BwQueryKeyFigure[];
  conditions: BwQueryCondition[];
  exceptions: BwQueryException[];
}

const AXES: BwAxis[] = ['rows', 'columns', 'free'];
const OPERATORS: Record<string, string> = {
  Equal: '=', NotEqual: '<>', GreaterThan: '>', GreaterEqual: '>=', LessThan: '<', LessEqual: '<=',
  TopN: 'top', BottomN: 'bottom', TopPercent: 'top %', BottomPercent: 'bottom %',
};

const description = (node: JsonObject): string | null => text(object(node.description)?.value);

/** A structure's members, and theirs, in document order. */
function members(node: JsonObject): JsonObject[] {
  return [...rows(node.members), ...rows(node.child_members)].flatMap((m) => [m, ...members(m)]);
}

/** "value", "value (what it stands for)" or, for a range, "low – high". */
function valueText(token: JsonObject): string {
  const side = (key: 'from' | 'to') => {
    const value = text(object(token[`${key}_value`])?.value);
    if (value === null) return null;
    const meaning = text(token[`${key}_value_desc`]);
    return meaning && meaning !== value ? `${value} (${meaning})` : value;
  };
  return [side('from'), side('to')].filter(Boolean).join(' – ');
}

function selectionText(token: JsonObject): string {
  const operator = text(token.operator) ?? 'Equal';
  const value = valueText(token);
  const sign = operator === 'Between' ? '' : (OPERATORS[operator] ?? operator);
  const excluded = boolean(token.exclude) ? 'not ' : '';
  return `${excluded}${[sign, value].filter(Boolean).join(' ')}`;
}

function defaultValues(variable: JsonObject): string[] {
  const selections = rows(object(variable.default_values)?.selections);
  return selections.flatMap((s) => rows(s.tokens).map(selectionText));
}

function inputValue(variable: JsonObject): string {
  const selections = rows(object(variable.default_values)?.selections);
  const literal = (side: unknown) => {
    const value = object(side);
    // A value that is another variable cannot be typed.
    return text(value?.type) === 'Value' ? text(value?.value) : null;
  };
  return selections.flatMap((s) => rows(s.tokens)).flatMap((token) => {
    if (boolean(token.exclude)) return [];
    const operator = text(token.operator) ?? 'Equal';
    const from = literal(token.from_value);
    if (!from) return [];
    if (operator === 'Equal') return [from];
    const to = literal(token.to_value);
    return operator === 'Between' && to ? [`${from}..${to}`] : [];
  }).join(';');
}

/** What a condition or exception compares, e.g. "Revenue < 10 (alert 3)". */
function thresholdText(token: JsonObject, names: Map<string, string>): string {
  const member = text(object(token.first_member)?.member);
  const level = integer(token.alert_level);
  return [member && names.get(member), selectionText(token), level === null ? null : `(alert ${level})`]
    .filter(Boolean).join(' ');
}

function conditions(main: JsonObject, names: Map<string, string>): BwQueryCondition[] {
  return rows(main.conditions).map((c, i) => ({
    name: description(c) ?? `Condition ${i + 1}`,
    active: boolean(c.active) ?? true,
    rules: rows(c.tokens).map((t) => thresholdText(t, names)),
  }));
}

const SEVERITIES = ['good', 'critical', 'bad'];

function range(operator: string | null, low: string | null, high: string | null): string {
  // "#" stands for no bound.
  const [from, to] = [low, high].map((v) => (v === '#' ? null : v));
  if (operator === 'Between') return from && to ? `${from} to ${to}` : from ? `from ${from}` : `up to ${to ?? ''}`;
  return `${OPERATORS[operator ?? 'Equal'] ?? operator} ${from ?? ''}`.trim();
}

/** "Critical1" of an older server; a number where the definition has one. */
function alertLevel(value: unknown): { rank: number | null; severity: string | null } {
  const word = /^([a-z]+)([1-3])$/i.exec(text(value) ?? '');
  const band = word ? SEVERITIES.indexOf(word[1]!.toLowerCase()) : -1;
  if (word && band >= 0) return { rank: band * 3 + Number(word[2]), severity: SEVERITIES[band]! };
  const rank = integer(value);
  return { rank, severity: rank === null ? null : (SEVERITIES[Math.floor((rank - 1) / 3)] ?? null) };
}

/** The server's structured exceptions; an older server only sends the raw definition. */
function exceptions(definition: JsonObject, main: JsonObject, names: Map<string, string>): BwQueryException[] {
  if (Array.isArray(definition.exceptions)) {
    return rows(definition.exceptions).map((e, i) => ({
      name: text(e.description) ?? `Exception ${i + 1}`,
      active: boolean(e.active) ?? true,
      keyFigures: rows(e.key_figures).map((k) => text(k.name) ?? text(k.key_figure) ?? text(k.id) ?? ''),
      levels: rows(e.levels).map((l) => ({
        rank: integer(l.rank),
        severity: text(l.severity),
        range: range(text(l.operator), text(l.low), text(l.high)),
      })),
    }));
  }
  return rows(main.exceptions).map((e, i) => {
    const tokens = rows(e.tokens);
    const members = [object(e.defined_cell_first_struc), ...tokens.map((t) => object(t.first_member))]
      .map((cell) => names.get(text(cell?.member) ?? ''))
      .filter((name): name is string => !!name);
    return {
      name: description(e) ?? `Exception ${i + 1}`,
      active: boolean(e.active) ?? true,
      keyFigures: [...new Set(members)],
      levels: tokens.map((t) => ({
        ...alertLevel(t.alert_level),
        range: range(text(t.operator), text(object(t.from_value)?.value), text(object(t.to_value)?.value)),
      })),
    };
  });
}

export function parseBwQuery(bw: JsonObject): BwQuery | null {
  if (!Array.isArray(bw.query_components)) return null;
  const all = rows(bw.query_components)
    .sort((a, b) => (integer(a.ordinal) ?? 0) - (integer(b.ordinal) ?? 0));
  const definition = object(all.find((r) => r.role === 'component')?.definition) ?? {};
  const main = object(definition.main_component) ?? {};
  const subs = rows(definition.sub_components);
  const type = (r: JsonObject) => text(r.component_type) ?? '';

  const dimensions = new Map<string, JsonObject>();
  const names = new Map<string, string>();
  for (const axis of AXES) {
    for (const dimension of rows(main[axis])) {
      const key = text(dimension.info_object_name);
      if (key) dimensions.set(`${axis}/${key}`, dimension);
      for (const member of members(dimension)) {
        const id = text(member.id);
        const name = description(member);
        if (id && name) names.set(id, name);
      }
    }
  }

  const characteristics = AXES.flatMap((axis) =>
    all.filter((r) => r.role === axis).map((r) => {
      const name = text(r.name) ?? '';
      const node = dimensions.get(`${axis}/${name}`);
      const structure = node?.kind === 'CustomDimension';
      const parts = node && structure ? members(node).map(description).filter(Boolean).join(', ') : '';
      const title = node ? description(node) : null;
      return { axis, name, structure, title: parts ? [title, parts].filter(Boolean).join(': ') : title };
    }));

  const filters = all
    .filter((r) => r.role === 'filter' && text(r.formula) !== null)
    .map((r) => ({
      name: text(r.name) ?? '',
      condition: text(r.formula)!,
      kind: object(r.attributes)?.usageType === 'asFilter' ? 'Fixed' as const : 'Default' as const,
    }));

  const variables = all.filter((r) => type(r) === 'VARIABLE').map((r): BwQueryVariable => {
    const name = text(r.name) ?? '';
    const v = subs.find((s) => s.technical_name === name) ?? {};
    return {
      name,
      description: description(v),
      infoObject: text(v.info_object) ?? text(object(r.attributes)?.infoObject),
      type: text(v.type),
      represents: text(v.represents),
      inputType: text(v.input_type),
      processing: text(v.proc_type),
      defaults: defaultValues(v),
      readyForInput: boolean(v.ready_for_input) ?? false,
      input: inputValue(v),
    };
  });

  const keyFigures = all
    .filter((r) =>
      type(r) === 'RESTRICTEDMEASURE' || type(r) === 'CALCULATEDMEASURE' ||
      ((r.role === 'member' || r.role === 'definition') && (type(r) === 'selection' || type(r) === 'formula')))
    .map((r): BwQueryKeyFigure => {
      const formula = text(r.formula);
      const restricted = type(r) === 'RESTRICTEDMEASURE' ||
        (type(r) === 'selection' && (Array.isArray(r.restrictions) || !!formula?.includes(' WHERE ')));
      const aggregation = text(r.exception_aggregation);
      const reference = text(r.exception_ref_iobj);
      return {
        name: text(r.name) ?? '',
        kind: restricted ? 'restricted' : type(r) === 'selection' ? 'basic' : 'calculated',
        definition: formula,
        exception: aggregation && [aggregation, reference].filter(Boolean).join(' by '),
      };
    });

  return {
    infoProvider: text(definition.info_provider),
    characteristics,
    filters,
    variables,
    keyFigures,
    conditions: conditions(main, names),
    exceptions: exceptions(definition, main, names),
  };
}

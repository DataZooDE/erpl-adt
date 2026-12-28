// Read-only views of the `bw` block of `catalog_get` (src/adt/catalog_bw.cpp, CatalogBwToJson:
// one key per bw_* table).
import { parseBwChain, parseBwDtp, parseBwRsds, type BwChain, type BwDtp, type BwRsds } from './bw-flow';
import { parseBwQuery, type BwQuery } from './bw-query';
import { boolean, humanize, integer, isObject, object, rows, text, texts, yesNoText, type JsonObject } from './values';

export interface BwStockCoverage {
  periods: number | null;
  calculationType: string | null;
  stockKeyfigure: string | null;
  demandKeyfigure: string | null;
  timeGranularity: string | null;
}

export interface BwAttribute {
  name: string;
  type: string | null;
  timeDependent: boolean | null;
  navName: string | null;
}

export interface BwInfoObject {
  iobjType: string | null;
  aggregation: string | null;
  exceptionAggregation: string | null;
  exceptionRefIobj: string | null;
  unitIobj: string | null;
  fixedUnit: string | null;
  fixedCurrency: string | null;
  decimals: number | null;
  inventoryType: string | null;
  inflowIobj: string | null;
  outflowIobj: string | null;
  valueChangeIobj: string | null;
  stockCoverage: BwStockCoverage | null;
  hasMasterData: boolean | null;
  hasTexts: boolean | null;
  textsLanguageDependent: boolean | null;
  textsTimeDependent: boolean | null;
  hasHierarchies: boolean | null;
  hierarchyTimeDependency: string | null;
  compounding: string[];
  attributes: BwAttribute[];
  isKeyFigure: boolean;
  /** Inventory types 1 and 2 are the non-cumulative key figures. */
  isNonCumulative: boolean;
}

export interface BwSetting {
  label: string;
  value: string;
}

export interface BwAdso {
  modelType: string | null;
  /** The flags first, then what else the definition says. */
  rows: BwSetting[];
}

export interface BwJoin {
  leftFields: string[];
  rightFields: string[];
  /** Every scalar the join states (type, cardinality, inputs). */
  properties: Record<string, string>;
}

export interface BwHcprNode {
  name: string;
  type: string | null;
  isDefault: boolean;
  joins: BwJoin[];
}

export interface BwHcprInput {
  node: string;
  input: string;
  alias: string | null;
  provider: string | null;
  providerType: string | null;
}

export interface BwHcprMapping {
  node: string;
  input: string;
  target: string;
  source: string | null;
  /** May be empty: an empty constant is a constant, too. */
  constant: string | null;
  isNull: boolean;
}

export interface BwHcpr {
  nodes: BwHcprNode[];
  inputs: BwHcprInput[];
  mappings: BwHcprMapping[];
}

export interface BwTrfnRule {
  ruleId: string | null;
  groupId: string | null;
  ruleType: string | null;
  kind: string | null;
  sourceFields: string[];
  targetFields: string[];
  formula: string | null;
  constant: string | null;
  lookupObject: string | null;
  lookupType: string | null;
  routineClass: string | null;
  routineMethod: string | null;
}

export interface BwTrfnRoutine {
  kind: string | null;
  className: string | null;
  method: string | null;
  field: string | null;
  /** abap or sqlscript; null in a catalog of an older version. */
  language: string | null;
  /** The source code, when the sync read it. */
  source: string | null;
}

export interface BwTrfn {
  sourceName: string | null;
  sourceType: string | null;
  targetName: string | null;
  targetType: string | null;
  rules: BwTrfnRule[];
  routines: BwTrfnRoutine[];
}

/** A field of a MultiProvider or InfoCube, as the provider defines it. */
export interface BwProviderField {
  name: string;
  infoObject: string | null;
  dimension: string | null;
  role: string | null;
  aggregation: string | null;
}

export interface BwDetails {
  /** The block as the server sent it. */
  raw: JsonObject;
  infoObject: BwInfoObject | null;
  adso: BwAdso | null;
  hcpr: BwHcpr | null;
  trfn: BwTrfn | null;
  query: BwQuery | null;
  dtp: BwDtp | null;
  rsds: BwRsds | null;
  chain: BwChain | null;
  providerFields: BwProviderField[];
  /** Why the system could not deliver the definition; null when it did. */
  detailsUnavailable: string | null;
  /** False when the definition has parts this erpl-adt version does not know. */
  schemaComplete: boolean;
  unknownParts: string[];
  /** May exceed the number of paths listed. */
  unknownPartsTotal: number;
}

function parseStockCoverage(j: JsonObject): BwStockCoverage {
  return {
    periods: integer(j.periods),
    calculationType: text(j.calculation_type),
    stockKeyfigure: text(j.stock_keyfigure),
    demandKeyfigure: text(j.demand_keyfigure),
    timeGranularity: text(j.time_granularity),
  };
}

function parseInfoObject(bw: JsonObject): BwInfoObject | null {
  const j = object(bw.infoobject);
  if (!j) return null;
  const coverage = object(j.stock_coverage);
  const iobjType = text(j.iobj_type);
  const inventoryType = text(j.inventory_type);
  return {
    iobjType,
    aggregation: text(j.aggregation),
    exceptionAggregation: text(j.exception_aggregation),
    exceptionRefIobj: text(j.exception_ref_iobj),
    unitIobj: text(j.unit_iobj),
    fixedUnit: text(j.fixed_unit),
    fixedCurrency: text(j.fixed_currency),
    decimals: integer(j.decimals),
    inventoryType,
    inflowIobj: text(j.inflow_iobj),
    outflowIobj: text(j.outflow_iobj),
    valueChangeIobj: text(j.value_change_iobj),
    stockCoverage: coverage && parseStockCoverage(coverage),
    hasMasterData: boolean(j.has_master_data),
    hasTexts: boolean(j.has_texts),
    textsLanguageDependent: boolean(j.texts_language_dependent),
    textsTimeDependent: boolean(j.texts_time_dependent),
    hasHierarchies: boolean(j.has_hierarchies),
    hierarchyTimeDependency: text(object(j.hierarchy_props)?.time_dependency),
    compounding: texts(rows(bw.iobj_compounding).map((r) => r.compound_iobj)),
    attributes: rows(bw.iobj_attributes).map((r) => ({
      name: text(r.attribute_iobj) ?? '',
      type: text(r.attr_type),
      timeDependent: boolean(r.time_dependent),
      navName: text(r.nav_name),
    })),
    isKeyFigure: iobjType === 'KYF',
    isNonCumulative: inventoryType === '1' || inventoryType === '2',
  };
}

// column of bw_adso_settings -> [label, key of the same flag in `settings`]
const ADSO_FLAGS: Record<string, [string, string]> = {
  activate_data: ['Activate data', 'activateData'],
  write_changelog: ['Write change log', 'writeChangelog'],
  unique_records: ['Unique data records', 'uniqueDataRecords'],
  direct_update: ['Direct update', 'directUpdate'],
  planning_mode: ['Planning mode', 'planningMode'],
  is_ncum: ['Non-cumulative key figures', 'isNcum'],
  snapshot: ['Snapshot scenario', 'snapShotScenario'],
  cube_delta_only: ['Cube delta only', 'cubeDeltaOnly'],
};

function parseAdso(bw: JsonObject): BwAdso | null {
  const j = object(bw.adso_settings);
  if (!j) return null;
  const shown = new Set(['ncumtim', ...Object.values(ADSO_FLAGS).map(([, key]) => key)]);
  const settings: BwSetting[] = [];
  for (const [column, [label]] of Object.entries(ADSO_FLAGS)) {
    const flag = boolean(j[column]);
    if (flag !== null) settings.push({ label, value: flag ? 'Yes' : 'No' });
  }
  const ncumTime = text(j.ncum_time);
  if (ncumTime !== null) {
    settings.push({ label: 'Non-cumulative time characteristic', value: ncumTime });
  }
  for (const [key, other] of Object.entries(object(j.settings) ?? {})) {
    const value = text(other);
    if (!shown.has(key) && value !== null) settings.push({ label: humanize(key), value: yesNoText(value) });
  }
  return { modelType: text(j.model_type), rows: settings };
}

function parseJoin(j: JsonObject): BwJoin {
  const properties: Record<string, string> = {};
  for (const [key, raw] of Object.entries(j)) {
    const value = text(raw);
    if (value !== null) properties[key] = value;
  }
  // The server adds its typed `join_type` next to the definition's own `joinType`.
  if (properties.join_type === properties.joinType) delete properties.join_type;
  return { leftFields: texts(j.left_fields), rightFields: texts(j.right_fields), properties };
}

function parseHcpr(bw: JsonObject): BwHcpr | null {
  const keys = ['hcpr_settings', 'hcpr_nodes', 'hcpr_inputs', 'hcpr_mappings'];
  if (!keys.some((key) => key in bw)) return null;
  return {
    nodes: rows(bw.hcpr_nodes).map((r) => ({
      name: text(r.node) ?? '',
      type: text(r.node_type),
      isDefault: boolean(r.is_default) ?? false,
      joins: rows(r.joins).map(parseJoin),
    })),
    inputs: rows(bw.hcpr_inputs).map((r) => ({
      node: text(r.node) ?? '',
      input: text(r.input) ?? '',
      alias: text(r.alias),
      provider: text(r.provider),
      providerType: text(r.provider_type),
    })),
    mappings: rows(bw.hcpr_mappings).map((r) => ({
      node: text(r.node) ?? '',
      input: text(r.input) ?? '',
      target: text(r.target_field) ?? '',
      source: text(r.source_field),
      constant: typeof r.constant === 'string' ? r.constant : null,
      isNull: boolean(r.is_null) ?? false,
    })),
  };
}

function parseTrfn(bw: JsonObject): BwTrfn | null {
  const keys = ['trfn_settings', 'trfn_rules', 'trfn_routines'];
  if (!keys.some((key) => key in bw)) return null;
  const settings = object(bw.trfn_settings);
  return {
    sourceName: text(settings?.source_name),
    sourceType: text(settings?.source_type),
    targetName: text(settings?.target_name),
    targetType: text(settings?.target_type),
    rules: rows(bw.trfn_rules).map((r) => ({
      ruleId: text(r.rule_id),
      groupId: text(r.group_id),
      ruleType: text(r.rule_type),
      kind: text(r.kind),
      sourceFields: texts(r.source_fields),
      targetFields: texts(r.target_fields),
      formula: text(r.formula),
      constant: text(r.constant),
      lookupObject: text(r.lookup_object),
      lookupType: text(r.lookup_type),
      routineClass: text(r.routine_class),
      routineMethod: text(r.routine_method),
    })),
    routines: rows(bw.trfn_routines).map((r) => ({
      kind: text(r.kind),
      className: text(r.class_name),
      method: text(r.method),
      field: text(r.field),
      language: text(r.language),
      source: text(r.abap_source),
    })),
  };
}

function unavailable(value: unknown): string | null {
  const j = object(Array.isArray(value) ? value[0] : value);
  return j ? (text(j.reason) ?? 'the system does not serve it') : null;
}

/** The `bw` block of an entity; null when there is none. */
export function parseBwDetails(value: unknown): BwDetails | null {
  if (!isObject(value)) return null;
  const unknownParts = texts(value.unknown_parts);
  return {
    raw: value,
    infoObject: parseInfoObject(value),
    adso: parseAdso(value),
    hcpr: parseHcpr(value),
    trfn: parseTrfn(value),
    query: parseBwQuery(value),
    dtp: parseBwDtp(value),
    rsds: parseBwRsds(value),
    chain: parseBwChain(value),
    providerFields: rows(value.provider_fields).map((r) => ({
      name: text(r.name) ?? '',
      infoObject: text(r.info_object),
      dimension: text(r.dimension),
      role: text(r.role),
      aggregation: text(r.aggregation),
    })),
    detailsUnavailable: unavailable(value.details_unavailable),
    schemaComplete: boolean(value.schema_complete) ?? true,
    unknownParts,
    unknownPartsTotal: integer(value.unknown_parts_total) ?? unknownParts.length,
  };
}

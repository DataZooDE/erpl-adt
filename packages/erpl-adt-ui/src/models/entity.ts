// The entity shapes of catalog_get and catalog_search (src/mcp/catalog_tool_handlers.cpp).
import { parseBwDetails, type BwDetails } from './bw';
import { boolean, integer, object, rows, string, text, texts, type JsonObject } from './values';

export interface CatalogField {
  name: string;
  dataType: string | null;
  role: string | null;
  description: string | null;
  length: number | null;
  decimals: number | null;
  aggregation: string | null;
  unit: string | null;
  formula: string | null;
  isKey: boolean;
  checkTable: string | null;
  /** [{low, high, text}, ...] */
  fixedValues: unknown[] | null;
  sourceExpression: string | null;
  /** CDS fields: raw "@Foo.bar: value" lines. */
  annotations: unknown[] | null;
  /** BW fields: the annotations as an object. */
  notes: JsonObject | null;
  /** "LAST by 0CALDAY", for a BW key figure with exception aggregation. */
  exceptionAggregation: string | null;
  nonCumulative: boolean;
}

export interface CatalogEntity {
  id: string;
  domain: string;
  objectType: string;
  objectSubtype: string | null;
  technicalName: string;
  displayName: string;
  packageOrInfoarea: string | null;
  bizDefinition: string | null;
  bizOwner: string | null;
  bizLob: string | null;
  bizConfidentiality: string | null;
  bizCuratedBy: string | null;
  bizCuratedAt: string | null;
  extractedAt: string | null;
  changedAt: string | null;
  sourceTable: string | null;
  fields: CatalogField[];
  /** BW details from catalog_get; null for everything else. */
  bw: BwDetails | null;
  /**
   * A steward has curated this entity: derived from the curation attribution, not from any one
   * business field (an entity might have an owner but no definition).
   */
  isCurated: boolean;
}

function exceptionAggregation(notes: JsonObject | null): string | null {
  const exception = object(notes?.exception_aggregation);
  const type = text(exception?.type);
  if (!exception || type === null) return null;
  const several = texts(exception.ref_characteristics);
  const by = several.length ? several.join(', ') : text(exception.ref_characteristic);
  return by === null ? type : `${type} by ${by}`;
}

export function parseField(j: JsonObject): CatalogField {
  const notes = object(j.annotations);
  return {
    name: string(j.name) ?? '',
    dataType: string(j.data_type),
    role: string(j.role),
    description: string(j.description),
    length: integer(j.length),
    decimals: integer(j.decimals),
    aggregation: string(j.aggregation),
    unit: string(j.unit),
    formula: string(j.formula),
    isKey: boolean(j.is_key) ?? false,
    checkTable: string(j.check_table),
    fixedValues: Array.isArray(j.fixed_values) ? j.fixed_values : null,
    sourceExpression: string(j.source_expression),
    annotations: Array.isArray(j.annotations) ? j.annotations : null,
    notes,
    exceptionAggregation: exceptionAggregation(notes),
    nonCumulative: notes?.non_cumulative === true,
  };
}

export function parseEntity(j: JsonObject): CatalogEntity {
  const bizCuratedBy = string(j.biz_curated_by);
  const bizCuratedAt = string(j.biz_curated_at);
  return {
    id: string(j.id) ?? '',
    domain: string(j.domain) ?? '',
    objectType: string(j.object_type) ?? '',
    objectSubtype: string(j.object_subtype),
    technicalName: string(j.technical_name) ?? '',
    displayName: string(j.display_name) ?? '',
    packageOrInfoarea: string(j.package_or_infoarea),
    bizDefinition: string(j.biz_definition),
    bizOwner: string(j.biz_owner),
    bizLob: string(j.biz_lob),
    bizConfidentiality: string(j.biz_confidentiality),
    bizCuratedBy,
    bizCuratedAt,
    extractedAt: string(j.extracted_at),
    changedAt: string(j.changed_at),
    sourceTable: string(j.source_table),
    fields: rows(j.fields).map(parseField),
    bw: parseBwDetails(j.bw),
    isCurated: bizCuratedBy !== null || bizCuratedAt !== null,
  };
}

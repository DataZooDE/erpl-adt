# Concept: lossless BW metadata export (erpl-adt)

Status: implemented (slices 1-8); agreed with the user 2026-12-23 (scope: all types incl. TRFN/DTP/RSDS; dedicated bw_* tables + corrected generic tables; raw XML opt-in; A4H round trip; routine source) · Branch: `feat/bw-rich-metadata` (from `origin/main` d62d840)

## 1. Goal

Today `bw export-*` and `catalog build --infoarea` say *which* BW objects exist and how
data flows between them. They do not say *how the objects behave*. A key figure is
labelled "characteristic", keys are lost, and exception aggregation, units,
non-cumulative flows, compounding, navigation attributes, ADSO behaviour and
CompositeProvider unions/joins are all dropped.

Target: export enough information to **re-create each BW object's behaviour** in two places:

- **in another BW system** (rebuild the ADSO/IOBJ/HCPR/query with the same settings), and
- **outside BW** (a SQL/semantic-layer model with the same keys, units, aggregation and
  non-cumulative semantics, master-data joins, text joins and query formulas).

Definition of done: every new attribute is covered by a red→green unit test on a
**fixture captured from A4H**, and by an **integration test against the live A4H**
(`test/integration_py`). Nothing customer-specific goes into the repo.

## 2. What A4H actually serves (probed 2026-12-23, SAP_BW on A4H trial)

| Type | Served media type | erpl-adt requests | Notes |
|---|---|---|---|
| IOBJ | `vnd.sap-bw-modeling.iobj-v2_3_0` | v2_1_0 (→ 406 → retry) | rich document, see below |
| ADSO | `vnd.sap.bw.modeling.adso-v1_2_0` | v1_2_0 | `adso:dataStore`, flags on root |
| HCPR | `vnd.sap.bw.modeling.hcpr-v1_13_0` | v1_2_0 (→ 406) | `Composite:compositeView` |
| INFOPROV | `iprov-v1_13_0` | same | flattened provider view (cube, HCPR, …) |
| TRFN / DTPA / RSDS | — | — | not served on this trial (404); stay spec/fixture based |

### 2.1 IOBJ (key figure), e.g. `0D_FC_PRICE`, `0D_FC_N_STK`, `0D_FC_STCV2`

```xml
<iobj:infoObject name="0D_FC_N_STK" xsi:type="iobj:Keyfigure" fieldName="D_FC_N_STK"
   objectSpecificDataType="INT4" keyfigureType="INT" keyFigureSemantic="_" inventoryType="2">
  <infoObjectType>KYF</infoObjectType><dataType>INT4</dataType>
  <texts language="E" shortText=".." longText=".."/>
  <aggregationType>SUM</aggregationType>
  <exceptionAggregation><aggregationType>LAS</aggregationType>
     <referencedCharacteristic name="0CALDAY" infoObjectType="TIM"/>   <!-- when set -->
  </exceptionAggregation>
  <fixedUnit>MON</fixedUnit> | <unitCurrencyInfoObjectRef name="0CURRENCY" infoObjectType="UNI"/>
  <displayProperties><decimalPlaces>2</decimalPlaces></displayProperties>
  <inventoryContext><inFlowRef name="0D_FC_K_IN"/><outFlowRef name="0D_FC_K_OUT"/></inventoryContext>
  <stockCoverageProperties calculationType="B" periods="10">
     <referencedStockKeyfigure/><referencedDemandKeyfigure/><timeGranularityOfStockCoverage/>
  </stockCoverageProperties>
```

`inventoryType`: 0 = cumulative, 1 = non-cumulative with value change (`AV1`-style),
2 = non-cumulative with inflow/outflow. This matches table RSDKYF
(`NCUMFL`, `AGGREXC`, `AGGRCHA`, `FIXUNIT`, `UNINM`, `STOCK_COVER_*`), cross-checked
over ADT data preview.

### 2.2 IOBJ (characteristic), e.g. `0D_FC_CUST`

Root: `conversionRoutine`, `outputLength`, `objectSpecificDataType`, `length`, plus `compounding`
(via `compoundInfoObject*`). Children include:

- `masterDataProperties withMasterData` (P/Q/X/Y/M tables);
- `textProperties withTexts longTextAvailable` (+ text table; language/time dependency);
- `hierarchyProperties withHierarchies versionDependent timeDependency …`;
- `attributeN name type="NAV|DIS" timeDependent displayInQuery navigationAttributeName …` (one per attribute);
- `masterDataAccess type`, `queryFilterValue`, `bexMap`, `hanaAttributeMapping`, `runtimeProperties`.

### 2.3 ADSO (e.g. `ZSDA01`) and HCPR (e.g. `ZSDC01`)

- **ADSO root flags:** `activateData`, `writeChangelog`, `uniqueDataRecords`, `directUpdate`,
  `planningMode`, `isNcum`, `ncumtim`, `snapShotScenario`, `cubeDeltaOnly`, … From these
  the model type is derived (standard / staging / data mart / direct update).
- **Elements** carry `aggregationBehavior`, `localProperties xsi:type`
  (characteristic vs key figure), `consumptionViewProperties objectType/nonCumulative`,
  `unitCurrencyElement`, `compoundInfoObject` and `keyElement`.
- **HCPR:** `viewNode xsi:type="View:Union|Join"`, `input name alias` (part provider),
  `mapping targetName sourceName` per input, `fixedCurrency`, `navigationAttribute`;
  root flags such as `temporalJoin` and `leftOuterOnCondition`.

### 2.4 Queries (already captured fixtures)

`exceptionAggregation type= referenceCharacteristic=` in CKF/RKF, restrictions, variables.
Today these survive only as text in a formula string, and the main component's own
definition is lost.

## 3. Design

### 3.0 Decisions (from review with the user)

| Topic | Decision |
|---|---|
| Scope | IOBJ, ADSO, INFOPROV/CUBE, HCPR, query family, **and** TRFN, DTP, RSDS (the last three are fixture-tested only, because A4H does not serve them) |
| Storage | **dedicated normalized `bw_*` tables** (schema v3, additive) **and** corrected generic `entities/fields/edges` |
| Raw XML | opt-in via `--include-raw-source` (`bw_raw` table + `entities.raw_json`) |
| Round trip | integration test exports a self-created ADSO, creates a Z-copy from the export, compares it, then deletes it |
| Test data | SAP-delivered content (0D_FC_*, 0D_NW_*, 0TCT_*) + objects the tests create and delete themselves; no erpl-sap-demo dependency |
| TRFN routines | ABAP source of start/end/expert/field routines is fetched and stored |

### 3.1 Readers (C++, `src/adt/`)

| New/changed | Struct | Source |
|---|---|---|
| `BwReadInfoObjectDetail` (new, `bw_iobj.{hpp,cpp}`) | `BwInfoObjectDetail` | IOBJ v2_3_0 (v2_1_0 fallback via 406 learning) |
| shared `ParseBwElement` (new, `bw_element.{hpp,cpp}`) | `BwElementDetail` | used by ADSO, INFOPROV, HCPR |
| `BwReadAdsoDetail` (extend) | `BwAdsoDetail.settings` + elements | ADSO v1_2_0 |
| `BwReadInfoProviderDetail` (extend) | elements incl. key, precision/scale | iprov v1_13_0 |
| `BwReadCompositeProviderDetail` (new, `bw_hcpr.{hpp,cpp}`) | `BwHcprDetail` (nodes, inputs, mappings, elements) | HCPR v1_13_0 |
| query component (extend) | structured `BwExceptionAggregation`, main-component definition, local members, calculation/conversion props | query v1_10/11 |
| `BwReadTransformation` (extend) | element extras, rule step semantics (lookup target, routine class/method), root flags | trfn v1_0_0 (fixtures) |
| `BwReadTrfnRoutineSources` (new) | routine ABAP source via ADT class/program source | ADT `/sap/bc/adt/oo/classes/<cls>/source/main` or program include |
| `BwReadDtpDetail` / `BwReadRsdsDetail` (extend) | delta/request selection attrs, RSDS type/source system/field positions | fixtures |
| media types | IOBJ default → v2_3_0, HCPR → v1_13_0 | `bw_media_types.cpp` |

`BwInfoObjectDetail`:
- common: name, iobj_type (CHA/KYF/TIM/UNI/DPA/XXL), xsi subtype, data_type, length, precision, scale, output_length, conversion_routine, field_name, data_element, texts[{lang, short, long}], info_area, header (created/changed by/at).
- KYF: keyfigure_type, aggregation, exception_aggregation{type, ref_characteristic}, unit_iobj, fixed_unit, fixed_currency, decimals, inventory_type (0/1/2), inflow, outflow, value_change, stock_coverage{calc_type, periods, stock_kf, demand_kf, time_granularity}.
- CHA: compounding[], reference_iobj (`baseInfoObjectName`), master_data{enabled, tables}, texts{enabled, language_dependent, time_dependent, long/medium/short}, hierarchies{enabled, version_dependent, time_dependency, intervals, reverse_sign}, attributes[{name, type NAV|DIS, time_dependent, nav_name, order}], master_data_access.

`BwElementDetail` (one parser for all providers): name, info_object, role (from `consumptionViewProperties@objectType`, else `localProperties@xsi:type`), is_key, aggregation, unit_element, fixed_unit, fixed_currency, compounding[], nav_attributes[{iobj, alias, display}], base_iobj, time_dependent, conversion_routine, data_type, length, precision, scale, decimals, dimension, non_cumulative.

### 3.2 Dedicated BW tables (schema v3, `CREATE TABLE IF NOT EXISTS`)

All keyed by `entity_id` (same sha256 id as `entities`), so they join with the generic catalog.

| table | grain | main columns |
|---|---|---|
| `bw_infoobjects` | IOBJ | iobj_type, data_type, length, precision, scale, output_length, conversion_routine, reference_iobj, keyfigure_type, aggregation, exception_aggregation, exception_ref_iobj, unit_iobj, fixed_unit, fixed_currency, decimals, inventory_type, inflow_iobj, outflow_iobj, value_change_iobj, stock_coverage (JSON), has_master_data, has_texts, texts_language_dependent, texts_time_dependent, text_lengths, has_hierarchies, hierarchy_props (JSON), master_data_access |
| `bw_iobj_attributes` | IOBJ × attribute | attribute_iobj, attr_type NAV/DIS, time_dependent, nav_name, ordinal |
| `bw_iobj_compounding` | IOBJ × compound | compound_iobj, ordinal |
| `bw_texts` | object × language | language, short_text, long_text |
| `bw_provider_fields` | ADSO/CUBE/HCPR/… × element | name, info_object, role, is_key, aggregation, unit_element, fixed_unit, fixed_currency, data_type, length, precision, scale, decimals, dimension, conversion_routine, base_iobj, time_dependent, nav_attribute_of, alias, ordinal |
| `bw_adso_settings` | ADSO | model_type (derived), activate_data, write_changelog, unique_records, direct_update, planning_mode, is_ncum, ncum_time, snapshot, cube_delta_only, + all other root flags (JSON) |
| `bw_hcpr_settings` | HCPR | default node as named and as resolved, view settings (JSON: root flags, temporal join, dimensions), media type |
| `bw_hcpr_nodes` / `bw_hcpr_inputs` / `bw_hcpr_mappings` | HCPR node / input / mapping | node type union/join + join props; element definitions of every node but the default one (its fields are in `bw_provider_fields`); input provider, alias, type; source→target per input |
| `bw_query_components` | query × component | component type, formula, exception_aggregation, exception_ref_iobj, restrictions (JSON), calculation (JSON), conversions (JSON), axis |
| `bw_trfn_rules` | TRFN × rule | group, rule_type, source_fields, target_fields, formula, constant, lookup_object, routine_class, routine_method |
| `bw_trfn_routines` | TRFN × routine | kind start/end/expert/field/global, class, method, abap_source, language (abap/sqlscript) |
| `bw_dtp_settings` / `bw_dtp_filters` | DTP / DTP × filter | request selection & delta mode, extraction/execution/error handling (JSON), semantic groups; field, low, high, op, excluding |
| `bw_chain_settings` / `bw_chain_steps` | process chain / chain × process | start type, event, date, time, period; position, process type, variant, predecessors, objects, DTP source and target, variant parameters |
| `bw_rsds_fields` + `bw_rsds_settings` | RSDS | segment, position, transfer, key, types; source system, type, delta process |
| `bw_raw` | object | media_type, xml (only with `--include-raw-source`) |

### 3.3 Generic catalog (corrected)

| column | BW value |
|---|---|
| `fields.role` | `characteristic` / `time_characteristic` / `unit` / `key_figure` / `navigation_attribute` / `technical` |
| `fields.is_key` | keyElement / ADSO key |
| `fields.aggregation` | aggregationBehavior or IOBJ aggregation |
| `fields.unit` | unit/currency IOBJ or `fixed:<unit>` |
| `fields.annotations` | `info_object`, `exception_aggregation`, `non_cumulative`, `compounded_with`, … |
| `entities` | IOBJ entities with subtype; created/changed by/at for BW; `raw_json` opt-in |

New edge kinds (with `detail_json`): `uses_iobj`, `compounding`, `attribute`, `unit_of`, `noncumulative_flow`, `exception_ref`, `stock_coverage`, `reference`, `hcpr_input` (+ field_mapping), `trfn_lookup`, `runs` (process chain → DTP or chain).

### 3.4 Discovery of referenced IOBJs

`catalog build --infoarea X` reads every IOBJ referenced by provider fields (plus compounding/attributes/units/flows, bounded by `--max-depth`) once per run, with a cache. `--no-iobj-details` switches it off.

### 3.5 Visible in the normal commands (user requirement)

Everything captured must also be shown by the existing everyday commands. New fields are only ever added; no existing keys are removed.

| Command / MCP tool | What becomes visible |
|---|---|
| `bw read IOBJ <n>` / `bw_read_object` | `infoobject` block in the JSON; key lines in the text output (type, aggregation, exception aggregation + reference characteristic, unit, non-cumulative flows, compounding, attributes, master data/text/hierarchy flags) |
| `bw read-adso` / `bw_read_adso` | per-field role, key, aggregation, unit, navigation attributes, compounding; ADSO settings + model_type |
| `bw read-hcpr` and `bw read HCPR` | nodes, inputs, mappings, fields |
| `bw read-query` / `bw_read_query_component` | structured exception aggregation, main-component definition, local members |
| `bw read-trfn`, `read-dtp`, `read-rsds` | rule semantics, routine source (flag), DTP delta/filter, RSDS settings |
| `bw export-area/-cube/-query` (catalog shape) | field role, key, aggregation, unit, exception aggregation; formulas kept |
| `catalog get/search`, MCP `catalog_get`, web UI | corrected generic fields; `get` adds a `bw` block from the bw_* tables; the web UI shows it on the entity page (§8.6) |

### 3.6 Newer document formats (user requirement)

BW backends serve different media-type versions (A4H: iobj-v2_3_0, hcpr-v1_13_0, adso-v1_2_0, query-v1_10_0, ckf/rkf/variable-v1_9_0, filter/structure-v1_8_0; BW/4HANA 2021/2023 serve higher ones).

- **Negotiation per type:** (a) the version announced in BW discovery, cached per session (both `vnd.sap-bw-modeling.` and `vnd.sap.bw.modeling.` spellings); (b) the compiled default; (c) 406/415 learning from T100KEY-V1. All readers use it; the hard-coded iprov Accept header goes away.
- **Version-tolerant parsing:** match elements by local name (prefixes differ), ignore unknown elements, and keep unknown attributes in an `extra` map so newer information is not lost (and lands in `bw_raw` with `--include-raw-source`).
- The served `media_type` appears in the read output and in the catalog (`bw_raw.media_type`, entity annotations).
- **Tests:** discovery announcing a higher version, the 406 path, and a fixture with a different namespace prefix plus unknown attributes/elements.

## 4. Test plan (red → green)

Fixtures captured live from A4H with a new `scripts/capture_bw_fixture.sh`
(read-only GETs, no credentials in files):

- `live_iobj_0D_FC_PRICE.xml` (exception aggregation AV0 + ref char, currency)
- `live_iobj_0D_FC_N_STK.xml` (non-cumulative inflow/outflow, LAS)
- `live_iobj_0D_FC_N_ACC.xml` (non-cumulative value change, AV1)
- `live_iobj_0D_FC_STCV2.xml` (stock coverage, fixed unit MON, MIN)
- `live_iobj_0D_FC_CUST.xml` (CHA: master data, texts, hierarchies, NAV/DIS attributes)
- `live_iobj_0CALMONTH.xml` (TIM), `live_iobj_0CURRENCY.xml` (UNI)
- ADSOs and CompositeProviders the integration test creates under generated names (`ZERM*`, `ZERC*`, in an
  InfoArea `ZERA*`), pointing only at SAP-delivered InfoObjects
- TRFN/DTP/RSDS: existing spec-based fixtures, extended per `RSO_BW_ENTITY_ST1xx` / `RSO_RES_RSDS_ST10`
  (read via ADT on A4H to confirm element names)

Unit tests (Catch2, `test/adt/test_bw_iobj.cpp`, `test_bw_hcpr.cpp`, extended
`test_bw_lineage.cpp`, `test_bw_query.cpp`, `test_catalog_build_bw.cpp`, store migration
test v2→v3). Each step lands red first, then green.

Integration (`test/integration_py/test_75_bw_rich_metadata.py`, live A4H):
- `bw read-iobj 0D_FC_PRICE` → exception aggregation AV0 / 0CALDAY, unit 0CURRENCY.
- `bw read-iobj 0D_FC_N_STK` → inflow 0D_FC_K_IN, outflow 0D_FC_K_OUT, LAS.
- `catalog build --infoarea 0D_NW_DEMO --db x.duckdb` → SQL assertions: key figures have
  role key_figure, keys set, `exception_aggregation` annotation present, edges
  `noncumulative_flow` / `compounding` / `attribute` exist.
- **Round trip (BW→BW):** create ADSO from SAP IOBJs, export it with `--include-raw-source`, create a
  Z-copy from the export, read it back, compare `bw_provider_fields`/`bw_adso_settings`, delete both.
- MCP: `bw_read_iobj` tool plus extended `catalog_get` output.

## 5. Delivery slices (each a reviewable commit, TDD)

1. Media types (IOBJ v2_3_0, HCPR v1_13_0), capture script, IOBJ fixtures.
2. `BwReadInfoObjectDetail` + CLI `bw read-iobj` + MCP `bw_read_iobj`.
3. Shared `ParseBwElement`; ADSO/INFOPROV enrichment.
4. `BwReadCompositeProviderDetail` + CLI `bw read-hcpr` + MCP.
5. Query: structured exception aggregation, main component, local members.
6. TRFN/DTP/RSDS enrichment + routine source.
7. Store schema v3 (`bw_*` tables, migration) + catalog mapping (generic + bw_*), IOBJ discovery, raw opt-in.
8. Export JSON shape + integration tests (incl. round trip) + docs/skills/CHANGELOG.

Implementation: Sonnet agents, one slice at a time, red→green; agent-crew review at the end (and after slice 7).

## 6. Out of scope

- Master-data/text *contents* (data, not metadata).
- Generating DDL or dbt models from the catalog (follow-up).

## 7. Deviations and what is verified how

**Fixture only** (A4H serves no TRFN, DTP or RSDS document, so no live test): the shapes and readers of
transformations, DTPs and DataSources, their `bw_trfn_*`, `bw_dtp_*`, `bw_rsds_*` rows, the `trfn_lookup` edge and
the fetching of routine source. What is read from the BW tables instead (transformations, DTPs, process chains, routines
in ABAP and SQLScript) was checked on A4H, except for the steps that read a DataStore object or translate units and
currencies: no transformation there has one. CompositeProvider **join** nodes and constant mappings are fixture-only too
(shape taken from the backend classes); unions are tested live.

Different from the plan above:

- Temporary ADSOs are named `ZERM<5>` (ADSO names have at most 9 characters), in an InfoArea `ZERA<5>` the test
  creates, so `catalog build` covers exactly them.
- Live catalog assertions use `0D_NW_DEMO` and `0RSFC_AE_DEMO`; only the latter has non-cumulative key figures,
  exception aggregation and stock coverage.
- `catalog sync` additionally removes referenced InfoObjects nothing refers to any more.

Different from §8, as built:

- §8.3, the known names: one generated table per document type (`src/adt/bw_known_names.cpp`, from
  `scripts/gen_bw_known_names.py`, sourced from the schema and fixture documents) of `element@attribute` and
  `element/child` names, checked by one walk in `bw_element.cpp`, instead of one hand-written array per reader
  element. A later slice that reads a name no document holds adds it to `EXTRA` in the script and regenerates.
- §8.3, `unknown_parts` is a `BwUnknownParts {paths, count}`; the JSON has `unknown_parts` and
  `unknown_parts_total`, the values are under `extra` (keys are the paths).
- §8.3, the catalog annotation is the table `bw_unknown_parts` (one row per path), which the `bw` block shows as
  `schema_complete: false` and `unknown_parts`; the entity row itself has no annotation column.
- §8.4, `definition` is on every `bw_*` table except `bw_raw` and `bw_unknown_parts`. The mapper builds it from the
  `…ToJson` of the object, child rows from that element's JSON. `bw_query_components` has one more row per component,
  role `component`, after the others, whose `definition` is the whole component (`main_component`).
- §8.4, `bw_trfn_settings` and `bw_trfn_fields` (with a `side` column, `source`/`target`) are part of schema v4 and
  filled already. The generated TRFN document names no structure elements (the EMF models leave out `name`), so
  those rows are tested with the fixture built from the specification.
- §8.5, the hash covers the entity, its fields and its `bw_*` rows, not the edges. An edge can be read from an object
  that is not the one it starts at, and a run can read only part of an owner's edges, so edges are compared with the
  stored ones (`GetStoredEdges`) and written per owner. An owner with a different edge counts as `changed`.
- §8.5, `content_hash` has two parts, entity with fields and `bw_*` rows: an object whose definition was not read
  keeps the second. `bw_raw` is left out (the XML is in `raw_json`), routine source a run did not fetch is taken from
  the store before hashing, and a timestamp counts the same with and without `T`/`Z`.
- §8.5, `changed` and `unchanged` compare the state before and after the run, so an object listed in two scopes is
  counted once. `unchanged` leaves out objects whose definition could not be read. A reference to an object that is
  already stored is not counted at all.
- §8.6, the smoke script has no seeded catalog to read from, so it makes one: `scripts/ci/fake_bw_sap.py` answers
  `catalog sync` from `test/testdata/bw`, and the script then asks `catalog_get` for an InfoObject.
- §8.6, BW blocks without a card (query, DTP, DataSource, provider fields) are named on the BW tab only.
- §8.6, the mapping table of a CompositeProvider draws at most 200 rows; the filter reaches the rest.

- §8.4 element rows (slices E1–E3): the JSON keys differ from the table where a name was taken or a part repeats:
  `<description>` is `description_text` (`description` is the field's text), `<link>` is the array `link`, navigation
  attributes stay `nav_attributes[]`, value filters are the array `restriction.value_filter`, and `fixedUnit@intValue`
  is `fixed_unit_int_value`. `sidKeyfigure` and `uuid` are strings. A value that is not the boolean or number its
  member expects stays in `extra`.
- Slices E1–E3 also read the elements under HCPR `requiredEntity` (`required_entity.elements` in the definition, not
  rows of `bw_provider_fields`; its other parts are still H work), the elements of a transformation's structures and
  of its steps' `input`/`output` (`input_elements`/`output_elements`), and `fieldProperties` of DataSource fields.
  `BwRsdsField.properties` stays as it was beside `field_properties`.
- A transformation's structure element without a `name` is kept (with an empty name), not dropped.
- The coverage test also reads `trfn` with its numbered placeholders (`"V0028"`) replaced by a number.
- §8.3, routine ABAP source and its fetch metadata (`source`, `source_uri`, `extracted`) are only in the
  `bw_trfn_routines` columns, in no `definition`, so that keeping what an earlier run fetched cannot leave two
  stored copies disagreeing.
- §8.3, `extra` keys number repeats (`a.b[2]`, `a.b[2]@name`); `unknown_parts` paths are not numbered. An unknown
  `xsi:type` is reported as `path@type`.
- §8.3, the older shapes the readers accept (`InfoObject` root, `compoundInfoObjects`, `compounding`, the
  `query:query` document) are known names: no supported release is proven to have stopped serving them.
- The coverage ratchet checks each `member` row by changing only its node, bounds the `lost` rows per file and
  compares each table with its document. Of several `<localProperties>` variants in a generated document only the
  one a row names is left in for that check, and `localProperties` is removed for the fallback row
  `navigationAttribute/display`.
- Slices H, R and T replaced the raw maps of the readers by typed members, so some JSON keys changed: an input's
  `runtime_properties`, the `temporal_*` parts and `dimensions` of a CompositeProvider, and a DataSource's
  `delta_properties`, `generic_delta_properties` (was `generic_delta`), `conversion_properties`, `adapter` and
  `segments[].technical_segment_info` (was `technical`) now have `snake_case` keys.
- §8.4 paths as built: HCPR `nodes[]` and `dimensions[]` (not `view_node`, `dimension`); TRFN `groups[]` beside the
  flat `rules[]`, `source`/`target` with their `segments[]`; DataSource `@sourceSystem` is
  `document_source_system` and `<description>` is `description_text`. The root `@name` stays `lost`: the name is
  the one asked for.
- The ST names no types. Which attributes are booleans or numbers follows the captured documents and the models;
  a value that does not fit stays in `extra`.

- Slices Q1–Q6 and D1–D3: query elements and DTPs have no struct per schema class. Their only schema is the EMF
  model, so one converter (`bw_tree.cpp`) turns each element into JSON (snake_case keys, typed booleans and numbers,
  `xsi:type` as `kind`, repeatable elements as arrays). A query component has it as `main_component` and
  `sub_components`; a DTP has its blocks under the §8.4 paths. DTP keys that shipped before (`request_selection`,
  `dtp_execution`, ...) keep their camelCase text values beside the typed ones, `program_flow` stays the list it was,
  and the document's `name` attribute is `document_name`.
- §8.4 InfoObject and ADSO rows (slices I1–I6, A1–A3): `hanaAttributeMapping` and `numberRangeObject` repeat in real
  documents and are arrays. The `masterDataAccess` element block is `master_data_access_properties`
  (`master_data_access` stays the attribute string), and `data_element_status`/`data_element_uri` sit beside the
  `data_element` string. Key figure documents emit `master_data`, `text_properties` and `hierarchies` only when
  the element is present. The ADSO `settings` map stays beside the typed members. The coverage test does not
  mutate `xsi:` attributes, so an `@type` row changes the data type and not the schema type.

## 8. Follow-up: full parser coverage, sync unchanged count, web UI

Three decisions extend this work:

1. The readers understand **every** element and attribute of the BW documents, for IOBJ (`iobj-v2_3_0`),
   ADSO (`adso-v1_2_0`), HCPR (`hcpr-v1_13_0`), query elements (`query-v1_10_0`, `ckf`/`rkf`/`variable-v1_9_0`,
   `filter`/`structure-v1_8_0`) and RSDS (`rsds-v1_0_0`). TRFN and DTP stay spec-based (A4H serves neither), but
   their gaps against `docs/bw-protocol-spec.md` are listed below.
2. **Replace + flag.** Something a newer release adds that is still unknown goes to the `extra` map. A re-read
   replaces the stored object completely, and the object is flagged as incomplete (§8.3).
3. `catalog sync` reports a real **unchanged** count (§8.5), and the **web UI** shows the BW details (§8.6).

### 8.1 Source of the schema, and how the gaps were measured

- **Schema.** Two sources, compared with each other:
  - The backend simple transformations (STs) that write the documents, read from A4H (SAP_BW 7.5x) with the
    includes they use:

    | Type | ST | Includes |
    |---|---|---|
    | IOBJ | `RSO_INFOOBJECT_ST23` | `RSO_BW_ENTITY_ST114` |
    | ADSO | `RSO_ADSO_VIEW_ST12` | `RSO_BW_ENTITY_ST114` |
    | HCPR | `RSO_COMPOSITE_VIEW_ST113` | `RSO_BW_ENTITY_ST114`, `RSO_RES_ST_IPROV113` |
    | RSDS | `RSO_RES_RSDS_ST10` | `RSO_BW_ENTITY_ST111` |

    All of them also include the ADT core STs `SADT_MAIN_OBJECT`, `SADT_OBJECT`, `SADT_OBJECT_REFERENCE` and
    `SADT_ATOM`. The query element documents (`query-v1_10_0` and the others) have **no** ST on A4H. No XSLT object
    in the query packages writes them: `RSO_RES_ST_COMPONENT` is the older BEx table format. Their only schema is
    the EMF model below.
  - The EMF models of SAP's BW modeling tools for Eclipse (BWMT 1.27.12, packages `iobj`, `adso`, `composite`,
    `rsds`, `trfn`, `dtpa`, `query`, `bwcore`, …). They are the client side of the same XML contract and the only
    schema for queries, TRFN and DTP.

  Nearly every name in the STs is also in the EMF models:

  | Type | ST leaf names | Also in the EMF models | Only in the ST |
  |---|---:|---:|---|
  | IOBJ | 214 | 213 | `mostRecentMasterData` |
  | ADSO | 156 | 153 | `deploymentSchemaName`, `nil`, `valueInt` |
  | HCPR | 181 | 177 | `deploymentSchemaName`, `mostRecentMasterData`, `nil`, `valueInt` |
  | RSDS | 205 | 203 | `nil`, `valueInt` |

  The models do miss some *places*. The ST puts names that the models know at places the models do not show:
  - the ADT core attributes on `tlogoProperties` (`createdAt`, `changedBy`, `responsible`, `masterLanguage`,
    `abapLanguageVersion`, …), with its `packageRef`, `containerRef`, `adtTemplate` and atom `link`;
  - IOBJ `navigationParent` and `compoundParent/referencedCharacteristic`, and `metaObject`, `fieldName`,
    `sidConversionType` and `technicalInfoObject` on the IOBJ root;
  - ADSO `index` (`order`, `unique`), `element@navigationalAttribute`, `consumptionViewProperties@highCardinality`,
    and the descriptions of `dataStore` and `dimension`.

  The tables in §8.4 therefore cover the union of both sources:
  - IOBJ and ADSO: the EMF-generated rows plus every ST path that those rows lack (83 IOBJ and 54 ADSO paths).
    These rows have no schema class in the table.
  - HCPR and RSDS: the ST only. It contains everything the EMF rows had.
- **Measurement.** For each type, a generator built one maximal document from the schema. That document has every
  class, every attribute and every child, and it covers each `xsi:type` subclass once. These documents are
  `test/testdata/bw/schema/*_full.xml`. The real readers ran on the document, then on one variant per leaf, where
  only that leaf's value changed. Comparing the JSON results classifies each leaf:
  - **member**: it lands in a typed field.
  - **raw**: it lands only as a camelCase key in an `extra`, `settings` or `properties` map.
  - **lost**: it changes nothing.

  Per-path results are in `test/testdata/bw/schema/*_coverage.tsv`.
- **Caveats.**
  - A leaf that is a fallback is reported as "lost" while its primary source is present. For example,
    `endUserTexts` is the fallback for `localProperties/descriptions`. Such rows are marked as covered when the
    fallback test exists.
  - `@name` on the root is always "lost", because the reader takes the name from the request. That is correct.
  - A "feature" below is one attribute or child of one class in one parent element. A class that is used in
    several places (for example `InfoObjectReference` or `DDICElement`) is counted once per parent.

### 8.2 Gaps per type

| Type | Features | Member today | Raw only (`extra`/settings) | Lost today | Gap (raw + lost) |
|---|---:|---:|---:|---:|---:|
| IOBJ (CHA, KYF, TIM, UNI, XXL) | 588 | 60 | 401 | 127 | 528 |
| ADSO | 242 | 24 | 92 | 126 | 218 |
| HCPR | 263 | 39 | 124 | 100 | 224 |
| Query elements (all 6 media types) | 564 | 14 | 107 | 443 | 550 |
| RSDS | 256 | 19 | 70 | 167 | 237 |
| TRFN (spec-based) | 136 | 26 | 17 | 93 | 110 |
| DTP (spec-based) | 270 | 9 | 29 | 232 | 261 |

Compared with the EMF-only count, the ST adds 73 IOBJ, 54 ADSO, 72 HCPR and 36 RSDS features. Most of them are the
ADT core attributes of `tlogoProperties` and the atom links, which no reader keeps today. The others are the places
listed in §8.1. The typed IOBJ count rises from 55 to 60, because the reader already keeps some of these typed, for
example `fieldName`, `navigationParent` and the `created`/`changed` attributes.

Most query losses are in the deep layout and formula model (cells, conditions, exceptions, number formats,
hierarchy settings, display properties). Most RSDS losses are the adapter-, extractor- and converter-specific
subclasses. Most DTP losses are the source/target variants and their settings.

**TRFN and DTP against `docs/bw-protocol-spec.md`.**
- **TRFN.** 67 of 121 model features are not named in §21.4:
  - Rule: `conversiontype`, `routinetype`, `readOnly`, `refRule`.
  - Group: `sourceSegment`, `targetSegment`.
  - Target: `executeTransferRoutine`, `performConversionExit`, `elementRef`.
  - Source: `elementRef`.
  - Step: `rank`.
  - StepRead: `timeDependencyValue`.
  - TransformationElement: `aggregationCanBeOverwritten`, `groupedExtraction`.
  - Parameters: `InParameter/output` and `OutParameter/input`.
  - The full element body for the source and target structures. It is the shared BW element (`BwElement`,
    `LocalCharacteristicProperties`, navigation attributes, `rsds:FieldProperties`) and is the same as in ADSO and
    RSDS.
- **DTP.** 200 of 238 model features are not named in §21.5:
  - All source variants: `SourceDataSource`, `SourceDataStoreObject`, `SourceCompositeProvider`,
    `SourceDeltaInit`.
  - All target variants: `TargetDataStoreObject`, `TargetInfoObjectMasterData`, `TargetInfoObjectHierarchies`,
    `TargetOpenHubDestination`, `TargetXXLInfoObject`, each with its own settings.
  - The settings of `ExtractionSettings`, `RequestSelection`, `Execution`, `ErrorHandling` and `BatchManager`.
  - `ProgramFlowNode`, `TemporaryStorageStep`, `FilterField` (with the `classNameM`/`methodNameM` routine
    reference) and `Filter/globalRoutineCode`.
  - The embedded `rsds` adapter and extractor blocks of a DataSource source.

  Slice T0 (§8.7) adds these to the spec before the reader is extended.

The tables in §8.4 list every feature. The columns are:
- **Element**: the path below the root, plus the schema class.
- **Member / Raw / Lost today**: what the readers make of the feature today.
- **Target C++**: the struct and member that will hold it. Members are `snake_case` of the XML name.
  Booleans and numbers are `std::optional<bool>` and `std::optional<int>`, and enumerations stay `std::string`
  (unknown literals must survive).
- **Target storage**: where the value is stored (§8.3).
- **Fixture**: `existing (k/n)` means that k of the n leaves already occur in a committed live or spec fixture.
  `schema-full` means that only the generated `schema/*_full.xml` has the element.

### 8.3 Model, storage and the incomplete flag

- **One struct per schema class**, nested like the XML, in the existing headers. For example,
  `BwInfoObjectDetail.master_data_properties.master_data_table` becomes a `BwDdicRef{name, status, uri}`, and it is
  shared wherever the class `DDICElement` occurs. Each subclass variant (`xsi:type`) becomes one struct
  with a `kind` string plus optional blocks per variant, not a `std::variant`. That keeps the JSON stable. The existing members keep their names. New members only add to them.
- **Known means typed.** After this work, `extra` holds only names that the schema does not know. Every reader gets
  one table of known names per element (`constexpr std::array<std::string_view, N>`). A name outside that table is
  put in `extra`, and its path is added to `unknown_parts` (a new `std::vector<std::string>` on every detail
  struct). Those are the first 20 paths, plus a count.
- **Replace + flag.** A re-read always replaces the stored object (as today, §3.6). If `unknown_parts` is not
  empty:
  - The entity gets the annotation `bw_unknown_parts` (list) in its catalog row.
  - `catalog get` and `catalog_get` show `"schema_complete": false` in the `bw` block.
  - The sync summary adds one warning per type and run: `"<n> <TYPE> objects have parts this erpl-adt does not
    know; update erpl-adt"`.

  `detail` stays `Full`. The object is read, but not every part is understood.
- **Storage.** The columns that are queried or shown stay promoted columns in their `bw_*` table (aggregation,
  units, settings that exist today). Every `bw_*` table that holds one row per object or element gets a JSON
  column named `definition` (type `J`), with the complete typed struct as JSON (`BwXxxToJson`). The §8.4 tables give
  the JSON path in it. This needs no new table per class, and DuckDB's `json_extract` reaches every option.
  - TRFN gets two new tables: `bw_trfn_settings`, with one row (root settings plus `definition`), and
    `bw_trfn_fields`, with the source and target structure elements, the same shape as `bw_provider_fields`.
  - The schema becomes version 4. The migration is `ALTER TABLE … ADD COLUMN IF NOT EXISTS definition JSON` plus
    the two `CREATE TABLE IF NOT EXISTS`. Old rows keep a NULL `definition` until the next sync.
- **JSON output.** `bw read-*`, `bw_read_*` and `catalog get` emit the same typed JSON. Empty optionals are
  omitted, so small objects stay small.

### 8.4 Every element and attribute, per type

Generated from `test/testdata/bw/schema/*_coverage.tsv`. Each table has one row per element and class; the TSV has one row per path. `@x` is an attribute, and `x` is a child element with a value. A row without a schema class comes from the backend ST (§8.1).

<details><summary>IOBJ (InfoObject, `iobj-v2_3_0`; Characteristic, Keyfigure, TimeCharacteristic, Unit, XXL)</summary>

| Element (path below the root) `class` | Member today | Only raw (`extra`/`settings`) | Lost today | Target C++ | Target storage | Fixture |
|---|---|---|---|---|---|---|
| `(root)` `StructuralCharacteristic` | @conversionRoutine @outputLength length | @applicationComponent @authorizationField @dataPrivacyPersonalData @enhancedMasterDataUpdate @exportDataSource @fixedUnitOfMeasure @includeInitialValueinSortingSequence @infoProvider @infoSourceWithDirectUpdate @inputable @masterDataMaintenanceWithAuthorityCheck @oDataGen @pushIObj @ralOutputLoggingEnabled @realTimeDataAquisitionProcessPermitted @systemAliasForOBN @transferRoutineClassNameM @transferRoutineCodeId @withLowerCaseLetters @withTransferRoutine authorizationRelevant constant documentProperty highCardinality | – | `BwInfoObjectDetail (root)` | `bw_infoobjects.definition` | existing (7/27) |
| `(root)` `InfoObject` | @baseInfoObjectName compoundInfoObject dataType infoObjectType longDescription shortDescription | @attributeOnly @readAccessLoggingEnabled @shortDescriptionSet @version | @name | `BwInfoObjectDetail (root)` | `bw_infoobjects.definition` | existing (7/11) |
| `(root)` `Unit` | @conversionRoutine | @transferRoutineClassNameM @transferRoutineCodeId @unitType @withTransferRoutine | – | `BwInfoObjectDetail (root)` | `bw_infoobjects.definition` | existing (2/5) |
| `(root)` | @fieldName | @metaObject @sidConversionType @technicalInfoObject | – | `BwInfoObjectDetail (root)` | `bw_infoobjects.definition` | existing (1/4) |
| `(root)` `Keyfigure` | @inventoryType @keyfigureType aggregationType fixedCurrency fixedUnit length precision scale | @keyFigureSemantic @objectSpecificDataType highPrecision semantics unitCurrencyInfoObject | – | `BwInfoObjectDetail (root)` | `bw_infoobjects.definition` | existing (10/13) |
| `(root)` `XXLInfoObject` | – | @mimeType @objectSpecificDataType | – | `BwInfoObjectDetail (root)` | `bw_infoobjects.definition` | existing (1/2) |
| `(root)` `Characteristic` | – | @objectSpecificDataType @uuid semantics | – | `BwInfoObjectDetail (root)` | `bw_infoobjects.definition` | existing (2/3) |
| `(root)` `TimeCharacteristic` | – | @objectSpecificDataType | – | `BwInfoObjectDetail (root)` | `bw_infoobjects.definition` | existing (1/1) |
| `anonymizationRule` `AnonymizationRuleType` | – | @name @nameType @ruleContentType @ruleDef @ruleSubType @ruleType | – | `BwInfoObjectDetail.anonymization_rule` | `bw_infoobjects.definition` `$.anonymization_rule` | schema-full |
| `attributeN` `Attribute` | @f4HelpOrder @navigationAttributeName @timeDependent @type | @authorizationRelevant @calculationScenarioNavigationAttribute @dataType @derivedPath @displayInQuery @hasAttributes @hasNavigationAttributes @length @navigationAttributeDescription @navigationAttributeShortDescription @partOfIndex @shortDescriptionSet @sidKeyFigure @useTextOfOriginalCharacteristic | – | `BwInfoObjectDetail.attribute_n` | `bw_infoobjects.definition` `$.attribute_n` | existing (12/18) |
| `attributeN` `InfoObjectReference` | @name | @description @infoObjectType @ref @shortDescription | – | `BwInfoObjectDetail.attribute_n` | `bw_infoobjects.definition` `$.attribute_n` | existing (5/5) |
| `baseUnitOfMeasure` `InfoObjectReference` | – | @description @infoObjectType @name @ref @shortDescription | – | `BwInfoObjectDetail.base_unit_of_measure` | `bw_infoobjects.definition` `$.base_unit_of_measure` | schema-full |
| `bexMap` `BExMapProperties` | – | @geographicalType | – | `BwInfoObjectDetail.bex_map` | `bw_infoobjects.definition` `$.bex_map` | existing (1/1) |
| `compoundParent` `CompoundParent` | – | @constant @dataType @length @type | – | `BwInfoObjectDetail.compound_parent` | `bw_infoobjects.definition` `$.compound_parent` | existing (3/4) |
| `compoundParent` `InfoObjectReference` | @name | @description @infoObjectType @ref @shortDescription | – | `BwInfoObjectDetail.compound_parent` | `bw_infoobjects.definition` `$.compound_parent` | existing (5/5) |
| `currencyAttribute` `InfoObjectReference` | – | @description @infoObjectType @name @ref @shortDescription | – | `BwInfoObjectDetail.currency_attribute` | `bw_infoobjects.definition` `$.currency_attribute` | existing (5/5) |
| `dataElement` `DDICElement` | @name | – | @status @uri | `BwInfoObjectDetail.data_element` | `bw_infoobjects.definition` `$.data_element` | existing (2/3) |
| `dataStoreObjectForAuthorityCheck` | – | @description @infoObjectType @shortDescription | – | `BwInfoObjectDetail.data_store_object_for_authority_check` | `bw_infoobjects.definition` `$.data_store_object_for_authority_check` | schema-full |
| `dataStoreObjectForAuthorityCheck` `DataStoreObjectForMasterDataValueCheck` | – | @name @ref | – | `BwInfoObjectDetail.data_store_object_for_authority_check` | `bw_infoobjects.definition` `$.data_store_object_for_authority_check` | schema-full |
| `elimination` `EliminationProperties` | – | @eliminationMode | – | `BwInfoObjectDetail.elimination` | `bw_infoobjects.definition` `$.elimination` | schema-full |
| `externalSAPHANAView` `ExternalSAPHANAView` | – | @package | – | `BwInfoObjectDetail.external_saphanaview` | `bw_infoobjects.definition` `$.external_saphanaview` | schema-full |
| `hanaAttributeMapping` `HANAAttributeMapping` | – | @type targetField | – | `BwInfoObjectDetail.hana_attribute_mapping` | `bw_infoobjects.definition` `$.hana_attribute_mapping` | existing (1/2) |
| `hierarchyProperties` `MasterDataHierarchyProperties` | @invervalsPermitted @reverseSignForNodes @timeDependency @versionDependent @withHierarchies | @biaStatus @hierarchyClass @temporalHierarchyJoin @type | – | `BwInfoObjectDetail.hierarchy_properties` | `bw_infoobjects.definition` `$.hierarchy_properties` | existing (7/9) |
| `infoProviderNavigationAttribute` `InfoProviderNavigationAttribute` | – | @navigationAttributeName | – | `BwInfoObjectDetail.info_provider_navigation_attribute` | `bw_infoobjects.definition` `$.info_provider_navigation_attribute` | schema-full |
| `masterDataAccess` `MasterDataReadAccess` | @readClass @type | @sapHanaPackage @sapHanaView | – | `BwInfoObjectDetail.master_data_access` | `bw_infoobjects.definition` `$.master_data_access` | existing (2/4) |
| `masterDataProperties` `MasterDataProperties` | @withMasterData | – | withXXLAttributes | `BwInfoObjectDetail.master_data_properties` | `bw_infoobjects.definition` `$.master_data_properties` | existing (1/2) |
| `masterDataRoutine` `MasterDataRoutine` | – | @href @id @programName | – | `BwInfoObjectDetail.master_data_routine` | `bw_infoobjects.definition` `$.master_data_routine` | existing (2/3) |
| `navigationParent` | – | @constant @dataType @description @infoObjectType @length @name @ref @shortDescription | – | `BwInfoObjectDetail.navigation_parent` | `bw_infoobjects.definition` `$.navigation_parent` | schema-full |
| `numberRangeObject` `NumberRangeObject` | – | – | @id @longDescription @shortDescription @type | `BwInfoObjectDetail.number_range_object` | `bw_infoobjects.definition` `$.number_range_object` | existing (4/4) |
| `queryFilterValue` `QueryFilterValueSettings` | – | @duringQueryExecution @forQueryDefinition @forQueryExecution | – | `BwInfoObjectDetail.query_filter_value` | `bw_infoobjects.definition` `$.query_filter_value` | existing (3/3) |
| `ralDomainBusinessArea` `RalDomainBusinessArea` | – | @businessArea @domain | – | `BwInfoObjectDetail.ral_domain_business_area` | `bw_infoobjects.definition` `$.ral_domain_business_area` | schema-full |
| `referencedInfoObject` `InfoObjectReference` | – | @description @infoObjectType @name @ref @shortDescription | – | `BwInfoObjectDetail.referenced_info_object` | `bw_infoobjects.definition` `$.referenced_info_object` | schema-full |
| `runtimeProperties` `InfoproviderRuntimeProperties` | – | @cacheDelay @cacheMode @cacheUsageMode @calculateWithHighPrecision @dataIntegrity @deltaCacheClassName @documentApplicationID @documentSupport @forceCacheUsage @forceDBPushDown @formulaCalcAfterAggregation @generationLog @hanaOptimizations @infoProviderGrouping @infoProviderSupport @materializeIntermediateQueryResult @materializeIntermediateQueryResultEnumField @nlsUsage @noParallelProcessing @olapEffort @optimizationMode @optimizationPeriods @profile @propertiesVersion @readChildMembers @readMode @statisticDetails @updateCacheByDeltaProcess @useSelectionOfStructureElements | – | `BwInfoObjectDetail.runtime_properties` | `bw_infoobjects.definition` `$.runtime_properties` | schema-full |
| `runtimeProperties` | – | @mostRecentMasterData | – | `BwInfoObjectDetail.runtime_properties` | `bw_infoobjects.definition` `$.runtime_properties` | schema-full |
| `sidTable` `DDICElement` | – | – | @name @status @uri | `BwInfoObjectDetail.sid_table` | `bw_infoobjects.definition` `$.sid_table` | existing (2/3) |
| `stockCoverageProperties` `StockCoverageProperties` | @calculationType @periods | – | – | `BwInfoObjectDetail.stock_coverage_properties` | `bw_infoobjects.definition` `$.stock_coverage_properties` | existing (2/2) |
| `textProperties` `TextProperties` | @languageDependentTextAvailable @longTextAvailable @mediumTextAvailable @shortTextAvailable @timeDependentTextAvailable @withTexts | @inputable @longTextXLAvailable | – | `BwInfoObjectDetail.text_properties` | `bw_infoobjects.definition` `$.text_properties` | existing (4/8) |
| `texts` `Texts` | @language @longText @shortText | – | – | `BwInfoObjectDetail.texts` | `bw_infoobjects.definition` `$.texts` | existing (3/3) |
| `tlogoProperties` | @changedAt @changedBy @createdAt @createdBy | – | @abapLanguageVersion @description @descriptionTextLimit @language @masterLanguage @masterSystem @name @responsible @version | `BwInfoObjectDetail.tlogo_properties` | `bw_infoobjects.definition` `$.tlogo_properties` | existing (8/13) |
| `unitCurrencyInfoObjectRef` `InfoObjectReference` | @name | – | @description @infoObjectType @ref @shortDescription | `BwInfoObjectDetail.unit_currency_info_object_ref` | `bw_infoobjects.definition` `$.unit_currency_info_object_ref` | existing (5/5) |
| `unitsOfMeasureForCharacteristic` `UnitsOfMeasure` | – | @description @generated @infoArea @name @status | – | `BwInfoObjectDetail.units_of_measure_for_characteristic` | `bw_infoobjects.definition` `$.units_of_measure_for_characteristic` | schema-full |
| `xxlAttribute` `XXLAttribute` | – | @dataType @mimeType | – | `BwInfoObjectDetail.xxl_attribute` | `bw_infoobjects.definition` `$.xxl_attribute` | schema-full |
| `xxlAttribute` `InfoObjectReference` | – | @description @infoObjectType @name @ref @shortDescription | – | `BwInfoObjectDetail.xxl_attribute` | `bw_infoobjects.definition` `$.xxl_attribute` | schema-full |
| `attributeN/compoundParent` | – | – | @constant @dataType @description @infoObjectType @length @name @ref @shortDescription | `BwInfoObjectDetail.attribute_n.compound_parent` | `bw_infoobjects.definition` `$.attribute_n.compound_parent` | existing (7/8) |
| `attributeN/navigationParent` | – | – | @constant @dataType @description @infoObjectType @length @name @ref @shortDescription | `BwInfoObjectDetail.attribute_n.navigation_parent` | `bw_infoobjects.definition` `$.attribute_n.navigation_parent` | schema-full |
| `bexMap/geoTable` `DDICElement` | – | @name @status @uri | – | `BwInfoObjectDetail.bex_map.geo_table` | `bw_infoobjects.definition` `$.bex_map.geo_table` | schema-full |
| `bexMap/geographicalAttribute` `Attribute` | – | @authorizationRelevant @calculationScenarioNavigationAttribute @dataType @derivedPath @displayInQuery @f4HelpOrder @hasAttributes @hasNavigationAttributes @length @navigationAttributeDescription @navigationAttributeName @navigationAttributeShortDescription @partOfIndex @shortDescriptionSet @sidKeyFigure @timeDependent @type @useTextOfOriginalCharacteristic | – | `BwInfoObjectDetail.bex_map.geographical_attribute` | `bw_infoobjects.definition` `$.bex_map.geographical_attribute` | schema-full |
| `bexMap/geographicalAttribute` `CompoundParent` | – | @constant @dataType @length @type | – | `BwInfoObjectDetail.bex_map.geographical_attribute` | `bw_infoobjects.definition` `$.bex_map.geographical_attribute` | schema-full |
| `bexMap/geographicalAttribute` `NavigationParent` | – | @constant @dataType @length @type | – | `BwInfoObjectDetail.bex_map.geographical_attribute` | `bw_infoobjects.definition` `$.bex_map.geographical_attribute` | schema-full |
| `bexMap/geographicalAttribute` `XXLAttribute` | – | @dataType @mimeType | – | `BwInfoObjectDetail.bex_map.geographical_attribute` | `bw_infoobjects.definition` `$.bex_map.geographical_attribute` | schema-full |
| `bexMap/geographicalAttribute` `InfoObjectReference` | – | @description @infoObjectType @name @ref @shortDescription | – | `BwInfoObjectDetail.bex_map.geographical_attribute` | `bw_infoobjects.definition` `$.bex_map.geographical_attribute` | schema-full |
| `bexMap/geographicalAttribute` `ReferencedStockKeyFigure` | – | @inventoryType | – | `BwInfoObjectDetail.bex_map.geographical_attribute` | `bw_infoobjects.definition` `$.bex_map.geographical_attribute` | schema-full |
| `compoundParent/referencedCharacteristic` | – | – | @description @infoObjectType @name @ref @shortDescription | `BwInfoObjectDetail.compound_parent.referenced_characteristic` | `bw_infoobjects.definition` `$.compound_parent.referenced_characteristic` | existing (5/5) |
| `displayProperties` `InfoObjectDisplayProperties` | – | bexDescription | – | `BwInfoObjectDetail.display_properties` | `bw_infoobjects.definition` `$.display_properties` | existing (1/1) |
| `displayProperties` `KeyFigureDisplayProperties` | decimalPlaces | digitsToDisplay | – | `BwInfoObjectDetail.display_properties` | `bw_infoobjects.definition` `$.display_properties` | existing (2/2) |
| `displayProperties` `CharacteristicDisplayProperties` | – | display displayType filterValueSelectionMode selection textType | – | `BwInfoObjectDetail.display_properties` | `bw_infoobjects.definition` `$.display_properties` | existing (2/5) |
| `displayProperties` `UnitDisplayProperties` | – | display | – | `BwInfoObjectDetail.display_properties` | `bw_infoobjects.definition` `$.display_properties` | existing (1/1) |
| `exceptionAggregation` `ExceptionAggregation` | aggregationType | – | – | `BwInfoObjectDetail.exception_aggregation` | `bw_infoobjects.definition` `$.exception_aggregation` | existing (1/1) |
| `exceptionAggregation/referencedCharacteristic` `InfoObjectReference` | @name | @description @infoObjectType @ref @shortDescription | – | `BwInfoObjectDetail.exception_aggregation.referenced_characteristic` | `bw_infoobjects.definition` `$.exception_aggregation.referenced_characteristic` | existing (5/5) |
| `externalSAPHANAView/infoProviderView` `HANAView` | – | @enabled @id @type | – | `BwInfoObjectDetail.external_saphanaview.info_provider_view` | `bw_infoobjects.definition` `$.external_saphanaview.info_provider_view` | schema-full |
| `externalSAPHANAView/masterDataView` `HANAView` | – | @enabled @id @type | – | `BwInfoObjectDetail.external_saphanaview.master_data_view` | `bw_infoobjects.definition` `$.external_saphanaview.master_data_view` | existing (2/3) |
| `hanaAttributeMapping/sourceField` `Attribute` | – | @authorizationRelevant @calculationScenarioNavigationAttribute @dataType @derivedPath @displayInQuery @f4HelpOrder @hasAttributes @hasNavigationAttributes @length @navigationAttributeDescription @navigationAttributeName @navigationAttributeShortDescription @partOfIndex @shortDescriptionSet @sidKeyFigure @timeDependent @type @useTextOfOriginalCharacteristic | – | `BwInfoObjectDetail.hana_attribute_mapping.source_field` | `bw_infoobjects.definition` `$.hana_attribute_mapping.source_field` | existing (12/18) |
| `hanaAttributeMapping/sourceField` `CompoundParent` | – | @constant @dataType @length @type | – | `BwInfoObjectDetail.hana_attribute_mapping.source_field` | `bw_infoobjects.definition` `$.hana_attribute_mapping.source_field` | existing (3/4) |
| `hanaAttributeMapping/sourceField` `NavigationParent` | – | @constant @dataType @length @type | – | `BwInfoObjectDetail.hana_attribute_mapping.source_field` | `bw_infoobjects.definition` `$.hana_attribute_mapping.source_field` | existing (3/4) |
| `hanaAttributeMapping/sourceField` `XXLAttribute` | – | @dataType @mimeType | – | `BwInfoObjectDetail.hana_attribute_mapping.source_field` | `bw_infoobjects.definition` `$.hana_attribute_mapping.source_field` | existing (1/2) |
| `hanaAttributeMapping/sourceField` `InfoObjectReference` | – | @description @infoObjectType @name @ref @shortDescription | – | `BwInfoObjectDetail.hana_attribute_mapping.source_field` | `bw_infoobjects.definition` `$.hana_attribute_mapping.source_field` | existing (5/5) |
| `hanaAttributeMapping/sourceField` `ReferencedStockKeyFigure` | – | @inventoryType | – | `BwInfoObjectDetail.hana_attribute_mapping.source_field` | `bw_infoobjects.definition` `$.hana_attribute_mapping.source_field` | existing (1/1) |
| `hierarchyProperties/hierarchyCharacteristic` `InfoObjectReference` | – | @description @infoObjectType @name @ref @shortDescription | – | `BwInfoObjectDetail.hierarchy_properties.hierarchy_characteristic` | `bw_infoobjects.definition` `$.hierarchy_properties.hierarchy_characteristic` | existing (5/5) |
| `hierarchyProperties/hierarchyClassParameter` `RemoteHierarchyClassParameter` | – | @name @value | – | `BwInfoObjectDetail.hierarchy_properties.hierarchy_class_parameter` | `bw_infoobjects.definition` `$.hierarchy_properties.hierarchy_class_parameter` | schema-full |
| `hierarchyProperties/hierarchyIntervalTable` `DDICElement` | – | – | @name @status @uri | `BwInfoObjectDetail.hierarchy_properties.hierarchy_interval_table` | `bw_infoobjects.definition` `$.hierarchy_properties.hierarchy_interval_table` | existing (2/3) |
| `hierarchyProperties/hierarchySidTable` `DDICElement` | – | – | @name @status @uri | `BwInfoObjectDetail.hierarchy_properties.hierarchy_sid_table` | `bw_infoobjects.definition` `$.hierarchy_properties.hierarchy_sid_table` | existing (2/3) |
| `hierarchyProperties/hierarchyTable` `DDICElement` | – | – | @name @status @uri | `BwInfoObjectDetail.hierarchy_properties.hierarchy_table` | `bw_infoobjects.definition` `$.hierarchy_properties.hierarchy_table` | existing (2/3) |
| `hierarchyProperties/sidHierarchyStructureTable` `DDICElement` | – | – | @name @status @uri | `BwInfoObjectDetail.hierarchy_properties.sid_hierarchy_structure_table` | `bw_infoobjects.definition` `$.hierarchy_properties.sid_hierarchy_structure_table` | existing (2/3) |
| `infoProviderNavigationAttribute/attribute` `Attribute` | – | @authorizationRelevant @calculationScenarioNavigationAttribute @dataType @derivedPath @displayInQuery @f4HelpOrder @hasAttributes @hasNavigationAttributes @length @navigationAttributeDescription @navigationAttributeName @navigationAttributeShortDescription @partOfIndex @shortDescriptionSet @sidKeyFigure @timeDependent @type @useTextOfOriginalCharacteristic | – | `BwInfoObjectDetail.info_provider_navigation_attribute.attribute` | `bw_infoobjects.definition` `$.info_provider_navigation_attribute.attribute` | existing (12/18) |
| `infoProviderNavigationAttribute/attribute` `CompoundParent` | – | @constant @dataType @length @type | – | `BwInfoObjectDetail.info_provider_navigation_attribute.attribute` | `bw_infoobjects.definition` `$.info_provider_navigation_attribute.attribute` | existing (3/4) |
| `infoProviderNavigationAttribute/attribute` `NavigationParent` | – | @constant @dataType @length @type | – | `BwInfoObjectDetail.info_provider_navigation_attribute.attribute` | `bw_infoobjects.definition` `$.info_provider_navigation_attribute.attribute` | existing (3/4) |
| `infoProviderNavigationAttribute/attribute` `XXLAttribute` | – | @dataType @mimeType | – | `BwInfoObjectDetail.info_provider_navigation_attribute.attribute` | `bw_infoobjects.definition` `$.info_provider_navigation_attribute.attribute` | existing (1/2) |
| `infoProviderNavigationAttribute/attribute` `InfoObjectReference` | – | @description @infoObjectType @name @ref @shortDescription | – | `BwInfoObjectDetail.info_provider_navigation_attribute.attribute` | `bw_infoobjects.definition` `$.info_provider_navigation_attribute.attribute` | existing (5/5) |
| `infoProviderNavigationAttribute/attribute` `ReferencedStockKeyFigure` | – | @inventoryType | – | `BwInfoObjectDetail.info_provider_navigation_attribute.attribute` | `bw_infoobjects.definition` `$.info_provider_navigation_attribute.attribute` | existing (1/1) |
| `infoProviderNavigationAttribute/characteristic` `Attribute` | – | @authorizationRelevant @calculationScenarioNavigationAttribute @dataType @derivedPath @displayInQuery @f4HelpOrder @hasAttributes @hasNavigationAttributes @length @navigationAttributeDescription @navigationAttributeName @navigationAttributeShortDescription @partOfIndex @shortDescriptionSet @sidKeyFigure @timeDependent @type @useTextOfOriginalCharacteristic | – | `BwInfoObjectDetail.info_provider_navigation_attribute.characteristic` | `bw_infoobjects.definition` `$.info_provider_navigation_attribute.characteristic` | schema-full |
| `infoProviderNavigationAttribute/characteristic` `CompoundParent` | – | @constant @dataType @length @type | – | `BwInfoObjectDetail.info_provider_navigation_attribute.characteristic` | `bw_infoobjects.definition` `$.info_provider_navigation_attribute.characteristic` | schema-full |
| `infoProviderNavigationAttribute/characteristic` `NavigationParent` | – | @constant @dataType @length @type | – | `BwInfoObjectDetail.info_provider_navigation_attribute.characteristic` | `bw_infoobjects.definition` `$.info_provider_navigation_attribute.characteristic` | schema-full |
| `infoProviderNavigationAttribute/characteristic` `XXLAttribute` | – | @dataType @mimeType | – | `BwInfoObjectDetail.info_provider_navigation_attribute.characteristic` | `bw_infoobjects.definition` `$.info_provider_navigation_attribute.characteristic` | schema-full |
| `infoProviderNavigationAttribute/characteristic` `InfoObjectReference` | – | @description @infoObjectType @name @ref @shortDescription | – | `BwInfoObjectDetail.info_provider_navigation_attribute.characteristic` | `bw_infoobjects.definition` `$.info_provider_navigation_attribute.characteristic` | schema-full |
| `infoProviderNavigationAttribute/characteristic` `ReferencedStockKeyFigure` | – | @inventoryType | – | `BwInfoObjectDetail.info_provider_navigation_attribute.characteristic` | `bw_infoobjects.definition` `$.info_provider_navigation_attribute.characteristic` | schema-full |
| `inventoryContext` `InventoryContext` | – | – | inFlow outFlow | `BwInfoObjectDetail.inventory_context` | `bw_infoobjects.definition` `$.inventory_context` | schema-full |
| `inventoryContext/inFlowRef` `InfoObjectReference` | @name | – | @description @infoObjectType @ref @shortDescription | `BwInfoObjectDetail.inventory_context.in_flow_ref` | `bw_infoobjects.definition` `$.inventory_context.in_flow_ref` | existing (5/5) |
| `inventoryContext/nonCumulativeValueChange` `InfoObjectReference` | @name | – | @description @infoObjectType @ref @shortDescription | `BwInfoObjectDetail.inventory_context.non_cumulative_value_change` | `bw_infoobjects.definition` `$.inventory_context.non_cumulative_value_change` | existing (5/5) |
| `inventoryContext/outFlowRef` `InfoObjectReference` | @name | – | @description @infoObjectType @ref @shortDescription | `BwInfoObjectDetail.inventory_context.out_flow_ref` | `bw_infoobjects.definition` `$.inventory_context.out_flow_ref` | existing (5/5) |
| `masterDataAccess/readClassParameter` `ReadClassParameter` | – | – | @name @value | `BwInfoObjectDetail.master_data_access.read_class_parameter` | `bw_infoobjects.definition` `$.master_data_access.read_class_parameter` | schema-full |
| `masterDataProperties/attributeSIDTable` `DDICElement` | – | @name | @status @uri | `BwInfoObjectDetail.master_data_properties.attribute_sidtable` | `bw_infoobjects.definition` `$.master_data_properties.attribute_sidtable` | existing (2/3) |
| `masterDataProperties/masterDataInboundTable` `DDICElement` | – | @name | @status @uri | `BwInfoObjectDetail.master_data_properties.master_data_inbound_table` | `bw_infoobjects.definition` `$.master_data_properties.master_data_inbound_table` | schema-full |
| `masterDataProperties/masterDataOutboundTable` `DDICElement` | – | @name | @status @uri | `BwInfoObjectDetail.master_data_properties.master_data_outbound_table` | `bw_infoobjects.definition` `$.master_data_properties.master_data_outbound_table` | schema-full |
| `masterDataProperties/masterDataTable` `DDICElement` | – | @name | @status @uri | `BwInfoObjectDetail.master_data_properties.master_data_table` | `bw_infoobjects.definition` `$.master_data_properties.master_data_table` | existing (2/3) |
| `masterDataProperties/masterDataView` `DDICElement` | – | @name | @status @uri | `BwInfoObjectDetail.master_data_properties.master_data_view` | `bw_infoobjects.definition` `$.master_data_properties.master_data_view` | existing (2/3) |
| `masterDataProperties/timeDependentAttributeSIDTable` `DDICElement` | – | @name | @status @uri | `BwInfoObjectDetail.master_data_properties.time_dependent_attribute_sidtable` | `bw_infoobjects.definition` `$.master_data_properties.time_dependent_attribute_sidtable` | existing (2/3) |
| `masterDataProperties/timeDependentMasterDataTable` `DDICElement` | – | @name | @status @uri | `BwInfoObjectDetail.master_data_properties.time_dependent_master_data_table` | `bw_infoobjects.definition` `$.master_data_properties.time_dependent_master_data_table` | existing (2/3) |
| `masterDataProperties/xxlAttributeTable` `DDICElement` | – | @name | @status @uri | `BwInfoObjectDetail.master_data_properties.xxl_attribute_table` | `bw_infoobjects.definition` `$.master_data_properties.xxl_attribute_table` | existing (2/3) |
| `navigationParent/referencedCharacteristic` | – | @description @infoObjectType @name @ref @shortDescription | – | `BwInfoObjectDetail.navigation_parent.referenced_characteristic` | `bw_infoobjects.definition` `$.navigation_parent.referenced_characteristic` | existing (5/5) |
| `stockCoverageProperties/referencedDemandKeyfigure` `InfoObjectReference` | @name | – | @description @infoObjectType @ref @shortDescription | `BwInfoObjectDetail.stock_coverage_properties.referenced_demand_keyfigure` | `bw_infoobjects.definition` `$.stock_coverage_properties.referenced_demand_keyfigure` | existing (5/5) |
| `stockCoverageProperties/referencedStockKeyfigure` `InfoObjectReference` | @name | – | @description @infoObjectType @ref @shortDescription | `BwInfoObjectDetail.stock_coverage_properties.referenced_stock_keyfigure` | `bw_infoobjects.definition` `$.stock_coverage_properties.referenced_stock_keyfigure` | existing (5/5) |
| `stockCoverageProperties/referencedStockKeyfigure` `ReferencedStockKeyFigure` | – | – | @inventoryType | `BwInfoObjectDetail.stock_coverage_properties.referenced_stock_keyfigure` | `bw_infoobjects.definition` `$.stock_coverage_properties.referenced_stock_keyfigure` | existing (1/1) |
| `stockCoverageProperties/timeGranularityOfStockCoverage` `InfoObjectReference` | @name | – | @description @infoObjectType @ref @shortDescription | `BwInfoObjectDetail.stock_coverage_properties.time_granularity_of_stock_coverage` | `bw_infoobjects.definition` `$.stock_coverage_properties.time_granularity_of_stock_coverage` | existing (5/5) |
| `textProperties/textInboundTable` `DDICElement` | – | @name @status @uri | – | `BwInfoObjectDetail.text_properties.text_inbound_table` | `bw_infoobjects.definition` `$.text_properties.text_inbound_table` | schema-full |
| `textProperties/textOutboundTable` `DDICElement` | – | @name @status @uri | – | `BwInfoObjectDetail.text_properties.text_outbound_table` | `bw_infoobjects.definition` `$.text_properties.text_outbound_table` | schema-full |
| `textProperties/textTable` `DDICElement` | – | – | @name @status @uri | `BwInfoObjectDetail.text_properties.text_table` | `bw_infoobjects.definition` `$.text_properties.text_table` | existing (2/3) |
| `tlogoProperties/adtTemplate` | – | – | @name adtProperty | `BwInfoObjectDetail.tlogo_properties.adt_template` | `bw_infoobjects.definition` `$.tlogo_properties.adt_template` | schema-full |
| `tlogoProperties` `BwEntityProperties` | infoArea | – | applicationComponent contentState objectStatus objectVersion | `BwInfoObjectDetail.tlogo_properties` | `bw_infoobjects.definition` `$.tlogo_properties` | existing (5/5) |
| `tlogoProperties/containerRef` | – | – | @description @name @packageName @parentUri @uri | `BwInfoObjectDetail.tlogo_properties.container_ref` | `bw_infoobjects.definition` `$.tlogo_properties.container_ref` | schema-full |
| `tlogoProperties/link` | – | – | @href @hreflang @length @rel @title | `BwInfoObjectDetail.tlogo_properties.link` | `bw_infoobjects.definition` `$.tlogo_properties.link` | existing (4/5) |
| `tlogoProperties/packageRef` | – | – | @description @name @packageName @parentUri @uri | `BwInfoObjectDetail.tlogo_properties.package_ref` | `bw_infoobjects.definition` `$.tlogo_properties.package_ref` | schema-full |
| `bexMap/geographicalAttribute/navigationParent` `NavigationParent` | – | @constant @dataType @length @type | – | `BwInfoObjectDetail.bex_map.geographical_attribute.navigation_parent` | `bw_infoobjects.definition` `$.bex_map.geographical_attribute.navigation_parent` | schema-full |
| `bexMap/geographicalAttribute/navigationParent` `InfoObjectReference` | – | @description @infoObjectType @name @ref @shortDescription | – | `BwInfoObjectDetail.bex_map.geographical_attribute.navigation_parent` | `bw_infoobjects.definition` `$.bex_map.geographical_attribute.navigation_parent` | schema-full |
| `bexMap/geographicalAttribute/referencedCharacteristic` `Attribute` | – | @authorizationRelevant @calculationScenarioNavigationAttribute @dataType @derivedPath @displayInQuery @f4HelpOrder @hasAttributes @hasNavigationAttributes @length @navigationAttributeDescription @navigationAttributeName @navigationAttributeShortDescription @partOfIndex @shortDescriptionSet @sidKeyFigure @timeDependent @type @useTextOfOriginalCharacteristic | – | `BwInfoObjectDetail.bex_map.geographical_attribute.referenced_characteristic` | `bw_infoobjects.definition` `$.bex_map.geographical_attribute.referenced_characteristic` | existing (12/18) |
| `elimination/eliminationEntry/eliminationCharacteristic` `InfoObjectReference` | – | @description @infoObjectType @name @ref @shortDescription | – | `BwInfoObjectDetail.elimination.elimination_entry.elimination_characteristic` | `bw_infoobjects.definition` `$.elimination.elimination_entry.elimination_characteristic` | schema-full |
| `elimination/eliminationEntry/sameReferenceCharacteristic` `InfoObjectReference` | – | @description @infoObjectType @name @ref @shortDescription | – | `BwInfoObjectDetail.elimination.elimination_entry.same_reference_characteristic` | `bw_infoobjects.definition` `$.elimination.elimination_entry.same_reference_characteristic` | schema-full |
| `tlogoProperties/adtTemplate/adtProperty` | – | – | @key | `BwInfoObjectDetail.tlogo_properties.adt_template.adt_property` | `bw_infoobjects.definition` `$.tlogo_properties.adt_template.adt_property` | schema-full |
| `bexMap/geographicalAttribute/compoundParent/referencedCharacteristic` `NavigationParent` | – | @constant @dataType @length @type | – | `BwInfoObjectDetail.bex_map.geographical_attribute.compound_parent.referenced_characteristic` | `bw_infoobjects.definition` `$.bex_map.geographical_attribute.compound_parent.referenced_characteristic` | existing (3/4) |
| `bexMap/geographicalAttribute/compoundParent/referencedCharacteristic` `XXLAttribute` | – | @dataType @mimeType | – | `BwInfoObjectDetail.bex_map.geographical_attribute.compound_parent.referenced_characteristic` | `bw_infoobjects.definition` `$.bex_map.geographical_attribute.compound_parent.referenced_characteristic` | existing (1/2) |
| `bexMap/geographicalAttribute/compoundParent/referencedCharacteristic` `ReferencedStockKeyFigure` | – | @inventoryType | – | `BwInfoObjectDetail.bex_map.geographical_attribute.compound_parent.referenced_characteristic` | `bw_infoobjects.definition` `$.bex_map.geographical_attribute.compound_parent.referenced_characteristic` | existing (1/1) |
| `bexMap/geographicalAttribute/navigationParent/referencedCharacteristic` `CompoundParent` | – | @constant @dataType @length @type | – | `BwInfoObjectDetail.bex_map.geographical_attribute.navigation_parent.referenced_characteristic` | `bw_infoobjects.definition` `$.bex_map.geographical_attribute.navigation_parent.referenced_characteristic` | existing (3/4) |

</details>

<details><summary>ADSO (`adso-v1_2_0`)</summary>

| Element (path below the root) `class` | Member today | Only raw (`extra`/`settings`) | Lost today | Target C++ | Target storage | Fixture |
|---|---|---|---|---|---|---|
| `(root)` `DataStore` | @directUpdate | @activateData @autorefresh @checkDeltaConsistency @coldConnectionName @compatibilityViews @conversionNecessary @cubeDeltaOnly @dapOrigin @dynamicPartitionGranularity @dynamicPartitions @dynamicTieringPerPartition @exceptionalUpdate @expectedRowCount @extendedAqTable @forceNoConcat @invertedIndividuals @isNcum @isReportingObject @logRalOutput @mergeMode @ncumtim @nextRemodelingVersion @noAqDeletion @oDataGen @planningMode @pushMode @snapShotScenario @temperatureSchema @type @uniqueDataRecords @uomObject @writeChangelog | hashElements validityElements | `BwAdsoDetail (root)` | `bw_adso_settings.definition` | existing (15/35) |
| `(root)` | keyElement | @dataCategory @deploymentSchemaName @nameQualifier @objectType @physicalSchemaName @readOnly @schemaVersion | @name | `BwAdsoDetail (root)` | `bw_adso_settings.definition` | existing (6/9) |
| `(root)` `BwEntity` | – | @fieldNamePrefix @planningEnabled @setableRuntimeProperties @version @virtualNavigationAttributes @withColumnView @withHanaModel | – | `BwAdsoDetail (root)` | `bw_adso_settings.definition` | existing (2/7) |
| `anonymizationRule` `AnonymizationRuleType` | – | – | @name @nameType @ruleContentType @ruleDef @ruleSubType @ruleType | `BwAdsoDetail.anonymization_rule` | `bw_adso_settings.definition` `$.anonymization_rule` | schema-full |
| `chaConst` `ChaConst` | – | – | @field @options @rangeHigh @rangeLow | `BwAdsoDetail.cha_const` | `bw_adso_settings.definition` `$.cha_const` | schema-full |
| `chaConst` | – | – | @intHighValue @intLowValue | `BwAdsoDetail.cha_const` | `bw_adso_settings.definition` `$.cha_const` | schema-full |
| `dataStoreIndex` `DataStoreIndex` | – | – | @tableType | `BwAdsoDetail.data_store_index` | `bw_adso_settings.definition` `$.data_store_index` | schema-full |
| `descriptions` | – | – | @label @quickInfo @textType | `BwAdsoDetail.descriptions` | `bw_adso_settings.definition` `$.descriptions` | existing (1/3) |
| `dimension` `Dimension` | – | – | @name child | `BwAdsoDetail.dimension` | `bw_adso_settings.definition` `$.dimension` | existing (1/2) |
| `element` | @aggregationBehavior @baseInfoObjectName @conversionRoutine @dimension @infoObjectName @name @timeDependent compoundInfoObject fixedUnit | @associationLastChanged @conversionType @hidden @lowerCase @navigationalAttribute @sidDeterminationMode @sidKeyfigure @uuid associationType associationValid | consumptionViewProperties | `BwElementDetail` | `bw_provider_fields.definition` | existing (10/20) |
| `elementInitialization` `ElementInitialization` | – | – | @elementIsInfoObject @elementName @intValue @json @mode @remodelingVersion @sourceElement @srcElementIsInfoObject @value | `BwAdsoDetail.element_initialization` | `bw_adso_settings.definition` `$.element_initialization` | schema-full |
| `endUserTexts` | @label | – | @quickInfo @textType | `BwAdsoDetail.end_user_texts` | `bw_adso_settings.definition` `$.end_user_texts` | existing (1/3) |
| `index` | – | – | @name @order @tableType @unique | `BwAdsoDetail.index` | `bw_adso_settings.definition` `$.index` | schema-full |
| `partitioningCriteria` `Partitioning` | – | – | @field @intHighValue @intLowValue @partitionNumber @rangeHigh @rangeLow @temperature | `BwAdsoDetail.partitioning_criteria` | `bw_adso_settings.definition` `$.partitioning_criteria` | schema-full |
| `pushURI` `PushURI` | – | – | @URI @description @method @relation | `BwAdsoDetail.push_uri` | `bw_adso_settings.definition` `$.push_uri` | schema-full |
| `referencedSemanticGroup` `ReferencedSemanticGroup` | – | – | @name | `BwAdsoDetail.referenced_semantic_group` | `bw_adso_settings.definition` `$.referenced_semantic_group` | schema-full |
| `semanticGroup` `SemanticGroup` | – | – | @groupField @groupName | `BwAdsoDetail.semantic_group` | `bw_adso_settings.definition` `$.semantic_group` | schema-full |
| `tables` `Tables` | – | – | @ddicStatus @tableName @tableType | `BwAdsoDetail.tables` | `bw_adso_settings.definition` `$.tables` | existing (3/3) |
| `template` `Template` | – | – | @objectName @tlogo | `BwAdsoDetail.template` | `bw_adso_settings.definition` `$.template` | schema-full |
| `tlogoProperties` | – | – | @abapLanguageVersion @changedAt @changedBy @createdAt @createdBy @description @descriptionTextLimit @language @masterLanguage @masterSystem @name @responsible @version | `BwAdsoDetail.tlogo_properties` | `bw_adso_settings.definition` `$.tlogo_properties` | existing (10/13) |
| `dimension/descriptions` | – | – | @label @quickInfo @textType | `BwAdsoDetail.dimension.descriptions` | `bw_adso_settings.definition` `$.dimension.descriptions` | existing (1/3) |
| `dimension/endUserTexts` | – | – | @label @quickInfo @textType | `BwAdsoDetail.dimension.end_user_texts` | `bw_adso_settings.definition` `$.dimension.end_user_texts` | existing (1/3) |
| `element/Parameter` | – | @mandatory @multipleSelections defaultValue | – | `BwElementDetail.parameter` | `bw_provider_fields.definition` `$.parameter` | schema-full |
| `element/consumptionViewProperties` | @nonCumulative @objectType | @fieldName @highCardinality @metaObject @odsOnly @sidConversionType | – | `BwElementDetail.consumption_view_properties` | `bw_provider_fields.definition` `$.consumption_view_properties` | existing (7/7) |
| `element/descriptions` | – | @label @quickInfo @textType | – | `BwElementDetail.descriptions` | `bw_provider_fields.definition` `$.descriptions` | existing (1/3) |
| `element/endUserTexts` | – | – | @label @quickInfo @textType | `BwElementDetail.end_user_texts` | `bw_provider_fields.definition` `$.end_user_texts` | existing (1/3) |
| `element/fixedUnit` | – | – | @intValue | `BwElementDetail.fixed_unit` | `bw_provider_fields.definition` `$.fixed_unit` | schema-full |
| `element/inlineType` | @length @name @precision @scale | – | @globalElementName @primitiveType @semanticType dataElementName | `BwElementDetail.inline_type` | `bw_provider_fields.definition` `$.inline_type` | existing (6/8) |
| `element/link` | – | – | @href @hreflang @length @rel @title | `BwElementDetail.link` | `bw_provider_fields.definition` `$.link` | existing (3/5) |
| `element/navigationAttribute` | @infoObjectName alias | – | @infoObjectType | `BwElementDetail.navigation_attribute` | `bw_provider_fields.definition` `$.navigation_attribute` | schema-full |
| `element/restriction` | – | @element | – | `BwElementDetail.restriction` | `bw_provider_fields.definition` `$.restriction` | schema-full |
| `tlogoProperties/adtTemplate` | – | – | @name adtProperty | `BwAdsoDetail.tlogo_properties.adt_template` | `bw_adso_settings.definition` `$.tlogo_properties.adt_template` | schema-full |
| `tlogoProperties` `BwEntityProperties` | – | – | applicationComponent contentState infoArea objectStatus objectVersion | `BwAdsoDetail.tlogo_properties` | `bw_adso_settings.definition` `$.tlogo_properties` | existing (4/5) |
| `tlogoProperties/containerRef` | – | – | @description @name @packageName @parentUri @uri | `BwAdsoDetail.tlogo_properties.container_ref` | `bw_adso_settings.definition` `$.tlogo_properties.container_ref` | schema-full |
| `tlogoProperties/link` | – | – | @href @hreflang @length @rel @title | `BwAdsoDetail.tlogo_properties.link` | `bw_adso_settings.definition` `$.tlogo_properties.link` | existing (3/5) |
| `tlogoProperties/packageRef` | – | – | @description @name @packageName @parentUri @uri | `BwAdsoDetail.tlogo_properties.package_ref` | `bw_adso_settings.definition` `$.tlogo_properties.package_ref` | existing (4/5) |
| `element/Parameter/defaultExpression` | – | @language @nil formula | – | `BwElementDetail.parameter.default_expression` | `bw_provider_fields.definition` `$.parameter.default_expression` | schema-full |
| `element/Parameter/defaultValue` | – | @valueInt | – | `BwElementDetail.parameter.default_value` | `bw_provider_fields.definition` `$.parameter.default_value` | schema-full |
| `element/localProperties` | decimalPlaces | authorizationRelevant digitsToDisplay display documentProperty filterValueSelectionMode referentialIntegrity selection | – | `BwElementDetail.local_properties` | `bw_provider_fields.definition` `$.local_properties` | schema-full |
| `element/localProperties/descriptions` | @label | – | @quickInfo @textType | `BwElementDetail.local_properties.descriptions` | `bw_provider_fields.definition` `$.local_properties.descriptions` | existing (1/3) |
| `element/localProperties/endUserTexts` | – | @label @quickInfo @textType | – | `BwElementDetail.local_properties.end_user_texts` | `bw_provider_fields.definition` `$.local_properties.end_user_texts` | existing (1/3) |
| `element/localProperties/inlineType` | – | @globalElementName @length @name @precision @primitiveType @scale @semanticType dataElementName | – | `BwElementDetail.local_properties.inline_type` | `bw_provider_fields.definition` `$.local_properties.inline_type` | existing (6/8) |
| `element/navigationAttribute/descriptions` | @label | – | @quickInfo @textType | `BwElementDetail.navigation_attribute.descriptions` | `bw_provider_fields.definition` `$.navigation_attribute.descriptions` | existing (1/3) |
| `element/navigationAttribute/endUserTexts` | – | – | @label @quickInfo @textType | `BwElementDetail.navigation_attribute.end_user_texts` | `bw_provider_fields.definition` `$.navigation_attribute.end_user_texts` | existing (1/3) |
| `element/restriction/valueFilter` | – | @value @valueInt | – | `BwElementDetail.restriction.value_filter` | `bw_provider_fields.definition` `$.restriction.value_filter` | schema-full |
| `tlogoProperties/adtTemplate/adtProperty` | – | – | @key | `BwAdsoDetail.tlogo_properties.adt_template.adt_property` | `bw_adso_settings.definition` `$.tlogo_properties.adt_template.adt_property` | schema-full |
| `element/navigationAttribute/localProperties/descriptions` | – | – | @label @quickInfo @textType | `BwElementDetail.navigation_attribute.local_properties.descriptions` | `bw_provider_fields.definition` `$.navigation_attribute.local_properties.descriptions` | existing (1/3) |
| `element/navigationAttribute/localProperties` | display | – | filterValueSelectionMode | `BwElementDetail.navigation_attribute.local_properties` | `bw_provider_fields.definition` `$.navigation_attribute.local_properties` | schema-full |
| `element/navigationAttribute/localProperties/endUserTexts` | – | – | @label @quickInfo @textType | `BwElementDetail.navigation_attribute.local_properties.end_user_texts` | `bw_provider_fields.definition` `$.navigation_attribute.local_properties.end_user_texts` | existing (1/3) |

</details>

<details><summary>HCPR (`hcpr-v1_13_0`)</summary>

| Element (path below the root) `class` | Member today | Only raw (`extra`/`settings`) | Lost today | Target C++ | Target storage | Fixture |
|---|---|---|---|---|---|---|
| `(root)` | @defaultNode | @additionalGroupingBeforeJoin @clientDependent @dataCategory @deploymentSchemaName @fieldNamePrefix @leftOuterOnCondition @mproCompatibilityMode @nameQualifier @objectType @physicalSchemaName @readOnly @schemaVersion @stackable @temporalJoin @visibleAuditCharacteristics @withHanaModel | @name | `BwHcprDetail (root)` | `bw_hcpr_settings.definition` | existing (14/18) |
| `descriptions` | – | @label @quickInfo @textType | – | `BwHcprDetail.descriptions` | `bw_hcpr_settings.definition` `$.descriptions` | existing (1/3) |
| `dimension` | @name child | – | – | `BwHcprDetail.dimension` | `bw_hcpr_settings.definition` `$.dimension` | existing (1/2) |
| `endUserTexts` | @label | – | @quickInfo @textType | `BwHcprDetail.end_user_texts` | `bw_hcpr_settings.definition` `$.end_user_texts` | existing (1/3) |
| `requiredEntity` | – | – | @fieldNamePrefix @name @physicalSchemaName @planningEnabled @readOnly @schemaVersion @setableRuntimeProperties @virtualNavigationAttributes @withColumnView @withHanaModel keyElement | `BwHcprDetail.required_entity` | `bw_hcpr_settings.definition` `$.required_entity` | schema-full |
| `runtimeProperties` | – | @cacheDelay @cacheMode @cacheUsageMode @calculateWithHighPrecision @dataIntegrity @deltaCacheClassName @forceCacheUsage @forceDBPushDown @hanaOptimizations @infoProviderGrouping @materializeIntermediateQueryResult @materializeIntermediateQueryResultEnumField @mostRecentMasterData @nlsUsage @noParallelProcessing @profile @readMode @updateCacheByDeltaProcess @useSelectionOfStructureElements | – | `BwHcprDetail.runtime_properties` | `bw_hcpr_settings.definition` `$.runtime_properties` | schema-full |
| `temporalFieldObject` | @field @input @name | @additionalField @referenceAlias @referenceObject | – | `BwHcprDetail.temporal_field_object` | `bw_hcpr_settings.definition` `$.temporal_field_object` | schema-full |
| `temporalJoinProvider` | @input | @baseName | – | `BwHcprDetail.temporal_join_provider` | `bw_hcpr_settings.definition` `$.temporal_join_provider` | schema-full |
| `temporalOperand` | @input | @compoundedTemporalArgument @keyDateDerivationType @temporalArgument | – | `BwHcprDetail.temporal_operand` | `bw_hcpr_settings.definition` `$.temporal_operand` | schema-full |
| `tlogoProperties` | infoArea | – | @abapLanguageVersion @changedAt @changedBy @createdAt @createdBy @description @descriptionTextLimit @language @masterLanguage @masterSystem @name @responsible @version applicationComponent contentState objectStatus objectVersion | `BwHcprDetail.tlogo_properties` | `bw_hcpr_settings.definition` `$.tlogo_properties` | existing (14/18) |
| `viewNode` | @name | – | – | `BwHcprDetail.view_node` | `bw_hcpr_settings.definition` `$.view_node` | existing (1/1) |
| `dimension/descriptions` | – | @label @quickInfo @textType | – | `BwHcprDetail.dimension.descriptions` | `bw_hcpr_settings.definition` `$.dimension.descriptions` | existing (1/3) |
| `dimension/endUserTexts` | – | @label @quickInfo @textType | – | `BwHcprDetail.dimension.end_user_texts` | `bw_hcpr_settings.definition` `$.dimension.end_user_texts` | existing (1/3) |
| `requiredEntity/dimension` | – | – | @name child | `BwHcprDetail.required_entity.dimension` | `bw_hcpr_settings.definition` `$.required_entity.dimension` | existing (1/2) |
| `requiredEntity/element` | – | – | @shortDescription @useShortDescription unitCurrencyElement | `BwElementDetail` | `bw_provider_fields.definition` | existing (1/3) |
| `requiredEntity/endUserTexts` | – | – | @label | `BwHcprDetail.required_entity.end_user_texts` | `bw_hcpr_settings.definition` `$.required_entity.end_user_texts` | existing (1/1) |
| `requiredEntity/tlogoProperties` | – | – | @abapLanguageVersion @changedAt @changedBy @createdAt @createdBy @description @descriptionTextLimit @language @masterLanguage @masterSystem @name @responsible @version infoArea objectStatus objectVersion | `BwHcprDetail.required_entity.tlogo_properties` | `bw_hcpr_settings.definition` `$.required_entity.tlogo_properties` | existing (13/16) |
| `temporalOperand/shift` | day | @toSpecial | – | `BwHcprDetail.temporal_operand.shift` | `bw_hcpr_settings.definition` `$.temporal_operand.shift` | schema-full |
| `tlogoProperties/adtTemplate` | – | – | @name adtProperty | `BwHcprDetail.tlogo_properties.adt_template` | `bw_hcpr_settings.definition` `$.tlogo_properties.adt_template` | schema-full |
| `tlogoProperties/containerRef` | – | – | @description @name @packageName @parentUri @uri | `BwHcprDetail.tlogo_properties.container_ref` | `bw_hcpr_settings.definition` `$.tlogo_properties.container_ref` | schema-full |
| `tlogoProperties/link` | – | – | @href @hreflang @length @rel @title | `BwHcprDetail.tlogo_properties.link` | `bw_hcpr_settings.definition` `$.tlogo_properties.link` | existing (3/5) |
| `tlogoProperties/packageRef` | – | – | @description @name @packageName @parentUri @uri | `BwHcprDetail.tlogo_properties.package_ref` | `bw_hcpr_settings.definition` `$.tlogo_properties.package_ref` | existing (3/5) |
| `viewNode/element` (also as `globalTemporalElement`, `technicalElement`, `temporalElement`) | @aggregationBehavior @baseInfoObjectName @conversionRoutine @dimension @infoObjectName @name @timeDependent compoundInfoObject fixedUnit | @associationLastChanged @conversionType @hidden @lowerCase @sidDeterminationMode @sidKeyfigure @uuid associationType associationValid | consumptionViewProperties | `BwElementDetail` | `bw_provider_fields.definition` | existing (12/19) |
| `viewNode/input` | @alias @name | @hiddenTemporalFields @lastModified @selectAll | – | `BwHcprDetail.view_node.input` | `bw_hcpr_settings.definition` `$.view_node.input` | existing (5/5) |
| `viewNode/join` | – | @cardinality @joinType @leftInput @rightInput | – | `BwHcprDetail.view_node.join` | `bw_hcpr_settings.definition` `$.view_node.join` | existing (4/4) |
| `tlogoProperties/adtTemplate/adtProperty` | – | – | @key | `BwHcprDetail.tlogo_properties.adt_template.adt_property` | `bw_hcpr_settings.definition` `$.tlogo_properties.adt_template.adt_property` | schema-full |
| `viewNode/element/Parameter` | – | @mandatory @multipleSelections defaultValue | – | `BwElementDetail.parameter` | `bw_provider_fields.definition` `$.parameter` | schema-full |
| `viewNode/element/consumptionViewProperties` | @nonCumulative @objectType | @fieldName @highCardinality @metaObject @odsOnly @sidConversionType | – | `BwElementDetail.consumption_view_properties` | `bw_provider_fields.definition` `$.consumption_view_properties` | existing (7/7) |
| `viewNode/element/descriptions` | – | @label @quickInfo @textType | – | `BwElementDetail.descriptions` | `bw_provider_fields.definition` `$.descriptions` | existing (1/3) |
| `viewNode/element/endUserTexts` | – | – | @label @quickInfo @textType | `BwElementDetail.end_user_texts` | `bw_provider_fields.definition` `$.end_user_texts` | existing (1/3) |
| `viewNode/element/fixedUnit` | – | – | @intValue | `BwElementDetail.fixed_unit` | `bw_provider_fields.definition` `$.fixed_unit` | schema-full |
| `viewNode/element/inlineType` | @length @name @precision @scale | – | @globalElementName @primitiveType @semanticType dataElementName | `BwElementDetail.inline_type` | `bw_provider_fields.definition` `$.inline_type` | existing (6/8) |
| `viewNode/element/link` | – | – | @href @hreflang @length @rel @title | `BwElementDetail.link` | `bw_provider_fields.definition` `$.link` | existing (3/5) |
| `viewNode/element/navigationAttribute` | @infoObjectName alias | – | @infoObjectType | `BwElementDetail.navigation_attribute` | `bw_provider_fields.definition` `$.navigation_attribute` | existing (3/3) |
| `viewNode/element/restriction` | – | @element | – | `BwElementDetail.restriction` | `bw_provider_fields.definition` `$.restriction` | schema-full |
| `viewNode/input/mapping` | @null @sourceName @targetName @value | @intValue | – | `BwHcprDetail.view_node.input.mapping` | `bw_hcpr_settings.definition` `$.view_node.input.mapping` | existing (5/5) |
| `viewNode/input/partProviderRuntimeProperties` | – | @cacheDelay @cacheMode @cacheUsageMode @calculateWithHighPrecision @dataIntegrity @deltaCacheClassName @forceCacheUsage @forceDBPushDown @hanaOptimizations @infoProviderGrouping @materializeIntermediateQueryResult @materializeIntermediateQueryResultEnumField @mostRecentMasterData @nlsUsage @noParallelProcessing @profile @readMode @updateCacheByDeltaProcess @useSelectionOfStructureElements | – | `BwHcprDetail.view_node.input.part_provider_runtime_properties` | `bw_hcpr_settings.definition` `$.view_node.input.part_provider_runtime_properties` | schema-full |
| `viewNode/element/Parameter/defaultExpression` | – | @language @nil formula | – | `BwElementDetail.parameter.default_expression` | `bw_provider_fields.definition` `$.parameter.default_expression` | schema-full |
| `viewNode/element/Parameter/defaultValue` | – | @valueInt | – | `BwElementDetail.parameter.default_value` | `bw_provider_fields.definition` `$.parameter.default_value` | schema-full |
| `viewNode/element/localProperties` | decimalPlaces | authorizationRelevant digitsToDisplay display documentProperty filterValueSelectionMode referentialIntegrity selection | – | `BwElementDetail.local_properties` | `bw_provider_fields.definition` `$.local_properties` | schema-full |
| `viewNode/element/localProperties/descriptions` | @label | – | @quickInfo @textType | `BwElementDetail.local_properties.descriptions` | `bw_provider_fields.definition` `$.local_properties.descriptions` | existing (1/3) |
| `viewNode/element/localProperties/endUserTexts` | – | @label @quickInfo @textType | – | `BwElementDetail.local_properties.end_user_texts` | `bw_provider_fields.definition` `$.local_properties.end_user_texts` | existing (1/3) |
| `viewNode/element/localProperties/inlineType` | – | @globalElementName @length @name @precision @primitiveType @scale @semanticType dataElementName | – | `BwElementDetail.local_properties.inline_type` | `bw_provider_fields.definition` `$.local_properties.inline_type` | existing (6/8) |
| `viewNode/element/navigationAttribute/descriptions` | @label | – | @quickInfo @textType | `BwElementDetail.navigation_attribute.descriptions` | `bw_provider_fields.definition` `$.navigation_attribute.descriptions` | existing (1/3) |
| `viewNode/element/navigationAttribute/endUserTexts` | – | – | @label @quickInfo @textType | `BwElementDetail.navigation_attribute.end_user_texts` | `bw_provider_fields.definition` `$.navigation_attribute.end_user_texts` | existing (1/3) |
| `viewNode/element/restriction/valueFilter` | – | @value @valueInt | – | `BwElementDetail.restriction.value_filter` | `bw_provider_fields.definition` `$.restriction.value_filter` | schema-full |
| `viewNode/element/navigationAttribute/localProperties/descriptions` | – | – | @label @quickInfo @textType | `BwElementDetail.navigation_attribute.local_properties.descriptions` | `bw_provider_fields.definition` `$.navigation_attribute.local_properties.descriptions` | existing (1/3) |
| `viewNode/element/navigationAttribute/localProperties` | display | – | filterValueSelectionMode | `BwElementDetail.navigation_attribute.local_properties` | `bw_provider_fields.definition` `$.navigation_attribute.local_properties` | schema-full |
| `viewNode/element/navigationAttribute/localProperties/endUserTexts` | – | – | @label @quickInfo @textType | `BwElementDetail.navigation_attribute.local_properties.end_user_texts` | `bw_provider_fields.definition` `$.navigation_attribute.local_properties.end_user_texts` | existing (1/3) |

</details>

<details><summary>Query elements (`query-v1_10_0`, `ckf`/`rkf`/`variable-v1_9_0`, `filter`/`structure-v1_8_0`)</summary>

| Element (path below the root) `class` | Member today | Only raw (`extra`/`settings`) | Lost today | Target C++ | Target storage | Fixture |
|---|---|---|---|---|---|---|
| `mainComponent` `Query` | – | – | @adjustFormatting @easyQuery @firstCustomDimension @hanaView @odataSupport @odataUri @rfcEnabled @sheetId @showScalingFactor @signPresentation @suppressRepeatedKeyValues @zeroSuppressionMode supportFormulaMode | `BwQueryComponentDetail.main_component` | `bw_query_components.definition` `$.main_component` | existing (11/13) |
| `mainComponent` `Variable` | – | – | @attribute @dimIndicator @dynamic @infoObject @inputLength @readyForInput dateTo hierarchyName inputType personalizationName procType represents type version | `BwQueryComponentDetail.main_component` | `bw_query_components.definition` `$.main_component` | existing (10/14) |
| `mainComponent` `Component` | @providerName @technicalName | – | @authoringTool @componentVersion @contentRelease @contentTimestamp @folder @genTimeStamp @genUniID @reusable @switchId @timestamp | `BwQueryComponentDetail.main_component` | `bw_query_components.definition` `$.main_component` | existing (10/12) |
| `mainComponent` `QueryElement` | – | – | @drillStateExec @flatPosition @id mapName | `BwQueryComponentDetail.main_component` | `bw_query_components.definition` `$.main_component` | existing (4/4) |
| `mainComponent` `AbstractDimension` | – | – | @infoObjectName | `BwQueryComponentDetail.main_component` | `bw_query_components.definition` `$.main_component` | existing (1/1) |
| `mainComponent` `CustomDimension` | – | – | @suppressZeros variable visibility | `BwQueryComponentDetail.main_component` | `bw_query_components.definition` `$.main_component` | existing (3/3) |
| `(root)` | – | – | schemaVersion | `BwQueryComponentDetail (root)` | `bw_query_components.definition` | existing (1/1) |
| `mainComponent/brfPlusFunction` `VariableBRFplus` | – | – | @description @id @id32 @name | `BwQueryComponentDetail.main_component.brf_plus_function` | `bw_query_components.definition` `$.main_component.brf_plus_function` | schema-full |
| `mainComponent/columns` `Component` | – | @authoringTool @componentVersion @contentRelease @contentTimestamp @folder @genTimeStamp @genUniID @providerName @reusable @switchId @technicalName @timestamp | – | `BwQueryComponentDetail.main_component.columns` | `bw_query_components.definition` `$.main_component.columns` | existing (10/12) |
| `mainComponent/columns` `Dimension` | – | @displayHierarchy @skip @top | – | `BwQueryComponentDetail.main_component.columns` | `bw_query_components.definition` `$.main_component.columns` | schema-full |
| `mainComponent/columns` `QueryElement` | – | @drillStateExec @flatPosition @id | mapName | `BwQueryComponentDetail.main_component.columns` | `bw_query_components.definition` `$.main_component.columns` | existing (4/4) |
| `mainComponent/columns` `AbstractDimension` | @infoObjectName | – | – | `BwQueryComponentDetail.main_component.columns` | `bw_query_components.definition` `$.main_component.columns` | existing (1/1) |
| `mainComponent/columns` `CustomDimension` | – | @suppressZeros | variable visibility | `BwQueryComponentDetail.main_component.columns` | `bw_query_components.definition` `$.main_component.columns` | existing (3/3) |
| `mainComponent/conditions` `Condition` | – | – | @active @assignment @ignoreNulls assignedCharacteristics | `BwQueryComponentDetail.main_component.conditions` | `bw_query_components.definition` `$.main_component.conditions` | schema-full |
| `mainComponent/conditions` `FilterSelection` | – | – | @dimension @infoObject @paramSelectionType @usageType | `BwQueryComponentDetail.main_component.conditions` | `bw_query_components.definition` `$.main_component.conditions` | schema-full |
| `mainComponent/conditions` `QueryElement` | – | – | @drillStateExec @flatPosition @id mapName | `BwQueryComponentDetail.main_component.conditions` | `bw_query_components.definition` `$.main_component.conditions` | schema-full |
| `mainComponent/currency` `CurrencyUnitDefinition` | – | – | @exponent @key | `BwQueryComponentDetail.main_component.currency` | `bw_query_components.definition` `$.main_component.currency` | existing (1/2) |
| `mainComponent/defaultHint` `ParameterizableValue` | value | – | @internalValue type variable | `BwQueryComponentDetail.main_component.default_hint` | `bw_query_components.definition` `$.main_component.default_hint` | existing (4/4) |
| `mainComponent/defaultSelection` `VariableDefaultSelection` | – | – | @exclude @fromValue @operator @toValue | `BwQueryComponentDetail.main_component.default_selection` | `bw_query_components.definition` `$.main_component.default_selection` | existing (4/4) |
| `mainComponent/description` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.description` | `bw_query_components.definition` `$.main_component.description` | existing (1/1) |
| `mainComponent/description` `DefaultableString` | @value | – | @shortValue variables | `BwQueryComponentDetail.main_component.description` | `bw_query_components.definition` `$.main_component.description` | existing (2/3) |
| `mainComponent/documentLinks` `DocumentLinks` | – | – | @infoProvider @masterData @metaData | `BwQueryComponentDetail.main_component.document_links` | `bw_query_components.definition` `$.main_component.document_links` | existing (3/3) |
| `mainComponent/exceptions` `Exceptional` | – | – | @active @affectsChaCells @affectsChasNotListed @affectsDataCells @evaluateBeforeListCalc chaCell | `BwQueryComponentDetail.main_component.exceptions` | `bw_query_components.definition` `$.main_component.exceptions` | schema-full |
| `mainComponent/exceptions` `FilterSelection` | – | – | @dimension @infoObject @paramSelectionType @usageType | `BwQueryComponentDetail.main_component.exceptions` | `bw_query_components.definition` `$.main_component.exceptions` | schema-full |
| `mainComponent/exceptions` `QueryElement` | – | – | @drillStateExec @flatPosition @id mapName | `BwQueryComponentDetail.main_component.exceptions` | `bw_query_components.definition` `$.main_component.exceptions` | schema-full |
| `mainComponent/filter` `Component` | – | – | @authoringTool @componentVersion @contentRelease @contentTimestamp @folder @genTimeStamp @genUniID @providerName @reusable @switchId @technicalName @timestamp | `BwQueryComponentDetail.main_component.filter` | `bw_query_components.definition` `$.main_component.filter` | existing (10/12) |
| `mainComponent/filter` `QueryElement` | – | – | @drillStateExec @flatPosition @id mapName | `BwQueryComponentDetail.main_component.filter` | `bw_query_components.definition` `$.main_component.filter` | existing (4/4) |
| `mainComponent/free` `Component` | – | @authoringTool @componentVersion @contentRelease @contentTimestamp @folder @genTimeStamp @genUniID @providerName @reusable @switchId @technicalName @timestamp | – | `BwQueryComponentDetail.main_component.free` | `bw_query_components.definition` `$.main_component.free` | existing (10/12) |
| `mainComponent/free` `Dimension` | – | @displayHierarchy @skip @top | – | `BwQueryComponentDetail.main_component.free` | `bw_query_components.definition` `$.main_component.free` | schema-full |
| `mainComponent/free` `QueryElement` | – | @drillStateExec @flatPosition @id | mapName | `BwQueryComponentDetail.main_component.free` | `bw_query_components.definition` `$.main_component.free` | existing (4/4) |
| `mainComponent/free` `AbstractDimension` | @infoObjectName | – | – | `BwQueryComponentDetail.main_component.free` | `bw_query_components.definition` `$.main_component.free` | existing (1/1) |
| `mainComponent/free` `CustomDimension` | – | @suppressZeros | variable visibility | `BwQueryComponentDetail.main_component.free` | `bw_query_components.definition` `$.main_component.free` | existing (3/3) |
| `mainComponent/gridCells` `MemberFormula` | – | – | @calcNote | `BwQueryComponentDetail.main_component.grid_cells` | `bw_query_components.definition` `$.main_component.grid_cells` | schema-full |
| `mainComponent/gridCells` `MemberSelection` | – | – | @constSelection | `BwQueryComponentDetail.main_component.grid_cells` | `bw_query_components.definition` `$.main_component.grid_cells` | schema-full |
| `mainComponent/gridCells` `QueryElement` | – | – | @drillStateExec @flatPosition @id mapName | `BwQueryComponentDetail.main_component.grid_cells` | `bw_query_components.definition` `$.main_component.grid_cells` | schema-full |
| `mainComponent/gridCells` `Formula` | – | – | @formulaCollision | `BwQueryComponentDetail.main_component.grid_cells` | `bw_query_components.definition` `$.main_component.grid_cells` | schema-full |
| `mainComponent/helpCells` `MemberFormula` | – | – | @calcNote | `BwQueryComponentDetail.main_component.help_cells` | `bw_query_components.definition` `$.main_component.help_cells` | schema-full |
| `mainComponent/helpCells` `MemberSelection` | – | – | @constSelection | `BwQueryComponentDetail.main_component.help_cells` | `bw_query_components.definition` `$.main_component.help_cells` | schema-full |
| `mainComponent/helpCells` `QueryElement` | – | – | @drillStateExec @flatPosition @id mapName | `BwQueryComponentDetail.main_component.help_cells` | `bw_query_components.definition` `$.main_component.help_cells` | schema-full |
| `mainComponent/helpCells` `Formula` | – | – | @formulaCollision | `BwQueryComponentDetail.main_component.help_cells` | `bw_query_components.definition` `$.main_component.help_cells` | schema-full |
| `mainComponent/keyDate` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.key_date` | `bw_query_components.definition` `$.main_component.key_date` | existing (1/1) |
| `mainComponent/member` `MemberFormula` | – | – | @calcNote | `BwQueryComponentDetail.main_component.member` | `bw_query_components.definition` `$.main_component.member` | schema-full |
| `mainComponent/member` `MemberSelection` | – | – | @constSelection | `BwQueryComponentDetail.main_component.member` | `bw_query_components.definition` `$.main_component.member` | existing (1/1) |
| `mainComponent/member` `QueryElement` | @id | – | @drillStateExec @flatPosition mapName | `BwQueryComponentDetail.main_component.member` | `bw_query_components.definition` `$.main_component.member` | existing (4/4) |
| `mainComponent/member` `Formula` | – | – | @formulaCollision | `BwQueryComponentDetail.main_component.member` | `bw_query_components.definition` `$.main_component.member` | existing (1/1) |
| `mainComponent/members` `MemberFormula` | – | @calcNote | – | `BwQueryComponentDetail.main_component.members` | `bw_query_components.definition` `$.main_component.members` | schema-full |
| `mainComponent/members` `MemberSelection` | – | – | @constSelection | `BwQueryComponentDetail.main_component.members` | `bw_query_components.definition` `$.main_component.members` | existing (1/1) |
| `mainComponent/members` `QueryElement` | @id | @drillStateExec @flatPosition | mapName | `BwQueryComponentDetail.main_component.members` | `bw_query_components.definition` `$.main_component.members` | existing (4/4) |
| `mainComponent/members` `Formula` | – | @formulaCollision | – | `BwQueryComponentDetail.main_component.members` | `bw_query_components.definition` `$.main_component.members` | existing (1/1) |
| `mainComponent/members` `MemberFormulaInverse` | – | – | @member | `BwQueryComponentDetail.main_component.members` | `bw_query_components.definition` `$.main_component.members` | existing (1/1) |
| `mainComponent/nearlineStorage` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.nearline_storage` | `bw_query_components.definition` `$.main_component.nearline_storage` | schema-full |
| `mainComponent/planning` `Planning` | – | – | @inputMode @newLines @readPosted @symmetrical | `BwQueryComponentDetail.main_component.planning` | `bw_query_components.definition` `$.main_component.planning` | existing (4/4) |
| `mainComponent/quickInfos` `QuickInfo` | – | – | @language @mimeType @value | `BwQueryComponentDetail.main_component.quick_infos` | `bw_query_components.definition` `$.main_component.quick_infos` | schema-full |
| `mainComponent/replacementPath` `VariableReplacement` | – | – | @asBoolean @calculateBeforeNonCum @currentMemberInfoObject @currentMemberType @description @id @infoProvider @interval @name @offsetLength @offsetStart @startView @type | `BwQueryComponentDetail.main_component.replacement_path` | `bw_query_components.definition` `$.main_component.replacement_path` | existing (5/13) |
| `mainComponent/requestStatus` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.request_status` | `bw_query_components.definition` `$.main_component.request_status` | schema-full |
| `mainComponent/resultPosition` `ResultPosition` | – | – | @onLeft @onTop | `BwQueryComponentDetail.main_component.result_position` | `bw_query_components.definition` `$.main_component.result_position` | existing (2/2) |
| `mainComponent/rows` `Component` | – | @authoringTool @componentVersion @contentRelease @contentTimestamp @folder @genTimeStamp @genUniID @providerName @reusable @switchId @technicalName @timestamp | – | `BwQueryComponentDetail.main_component.rows` | `bw_query_components.definition` `$.main_component.rows` | existing (10/12) |
| `mainComponent/rows` `Dimension` | – | @displayHierarchy @skip @top | – | `BwQueryComponentDetail.main_component.rows` | `bw_query_components.definition` `$.main_component.rows` | schema-full |
| `mainComponent/rows` `QueryElement` | – | @drillStateExec @flatPosition @id | mapName | `BwQueryComponentDetail.main_component.rows` | `bw_query_components.definition` `$.main_component.rows` | existing (4/4) |
| `mainComponent/rows` `AbstractDimension` | @infoObjectName | – | – | `BwQueryComponentDetail.main_component.rows` | `bw_query_components.definition` `$.main_component.rows` | existing (1/1) |
| `mainComponent/rows` `CustomDimension` | – | @suppressZeros | variable visibility | `BwQueryComponentDetail.main_component.rows` | `bw_query_components.definition` `$.main_component.rows` | existing (3/3) |
| `mainComponent/runtimeProperties` `InfoproviderRuntimeProperties` | – | – | @cacheDelay @cacheMode @cacheUsageMode @calculateWithHighPrecision @dataIntegrity @deltaCacheClassName @documentApplicationID @documentSupport @forceCacheUsage @forceDBPushDown @formulaCalcAfterAggregation @generationLog @hanaOptimizations @infoProviderGrouping @infoProviderSupport @materializeIntermediateQueryResult @materializeIntermediateQueryResultEnumField @nlsUsage @noParallelProcessing @olapEffort @optimizationMode @optimizationPeriods @profile @propertiesVersion @readChildMembers @readMode @statisticDetails @updateCacheByDeltaProcess @useSelectionOfStructureElements | `BwQueryComponentDetail.main_component.runtime_properties` | `bw_query_components.definition` `$.main_component.runtime_properties` | existing (5/29) |
| `mainComponent/selections` `Condition` | – | @active @assignment @ignoreNulls | assignedCharacteristics | `BwQueryComponentDetail.main_component.selections` | `bw_query_components.definition` `$.main_component.selections` | existing (1/4) |
| `mainComponent/selections` `Exceptional` | – | @active @affectsChaCells @affectsChasNotListed @affectsDataCells @evaluateBeforeListCalc | chaCell | `BwQueryComponentDetail.main_component.selections` | `bw_query_components.definition` `$.main_component.selections` | existing (1/6) |
| `mainComponent/selections` `FilterSelection` | @infoObject | @dimension @paramSelectionType @usageType | – | `BwQueryComponentDetail.main_component.selections` | `bw_query_components.definition` `$.main_component.selections` | existing (4/4) |
| `mainComponent/selections` `QueryElement` | – | @drillStateExec @flatPosition @id | mapName | `BwQueryComponentDetail.main_component.selections` | `bw_query_components.definition` `$.main_component.selections` | existing (4/4) |
| `mainComponent/sourceComponent` `ComponentReference` | – | – | @description @id @technicalName | `BwQueryComponentDetail.main_component.source_component` | `bw_query_components.definition` `$.main_component.source_component` | schema-full |
| `mainComponent/uniDispHierCols` `UniversalDispHier` | – | – | @active @level | `BwQueryComponentDetail.main_component.uni_disp_hier_cols` | `bw_query_components.definition` `$.main_component.uni_disp_hier_cols` | existing (2/2) |
| `mainComponent/uniDispHierRows` `UniversalDispHier` | – | – | @active @level | `BwQueryComponentDetail.main_component.uni_disp_hier_rows` | `bw_query_components.definition` `$.main_component.uni_disp_hier_rows` | existing (2/2) |
| `mainComponent/unit` `CurrencyUnitDefinition` | – | – | @exponent @key | `BwQueryComponentDetail.main_component.unit` | `bw_query_components.definition` `$.main_component.unit` | existing (1/2) |
| `mainComponent/zeroPresentation` `ZeroPresentation` | – | – | @customValue @kind | `BwQueryComponentDetail.main_component.zero_presentation` | `bw_query_components.definition` `$.main_component.zero_presentation` | existing (2/2) |
| `mainComponent/zeroSuppression` `ZeroSuppression` | – | – | @columns @mode @rows | `BwQueryComponentDetail.main_component.zero_suppression` | `bw_query_components.definition` `$.main_component.zero_suppression` | existing (2/3) |
| `mainComponent/additionalInfo/keyValuePairs` `KeyValuePair` | – | – | @key @value | `BwQueryComponentDetail.main_component.additional_info.key_value_pairs` | `bw_query_components.definition` `$.main_component.additional_info.key_value_pairs` | existing (2/2) |
| `mainComponent/conditions` `Selection` | – | – | constantSelection | `BwQueryComponentDetail.main_component.conditions` | `bw_query_components.definition` `$.main_component.conditions` | schema-full |
| `mainComponent/description/languageToText` `StringToStringMapEntry` | – | – | @key @value | `BwQueryComponentDetail.main_component.description.language_to_text` | `bw_query_components.definition` `$.main_component.description.language_to_text` | schema-full |
| `mainComponent/entityProperties` `BwEntityProperties` | – | – | applicationComponent contentState infoArea objectStatus objectVersion | `BwQueryComponentDetail.main_component.entity_properties` | `bw_query_components.definition` `$.main_component.entity_properties` | existing (2/5) |
| `mainComponent/exceptions` `Selection` | – | – | constantSelection | `BwQueryComponentDetail.main_component.exceptions` | `bw_query_components.definition` `$.main_component.exceptions` | schema-full |
| `mainComponent/gridCells` `Selection` | – | – | constantSelection | `BwQueryComponentDetail.main_component.grid_cells` | `bw_query_components.definition` `$.main_component.grid_cells` | schema-full |
| `mainComponent/gridCells` `Cell` | – | – | coordinateMember1 coordinateMember2 | `BwQueryComponentDetail.main_component.grid_cells` | `bw_query_components.definition` `$.main_component.grid_cells` | schema-full |
| `mainComponent/gridCells` `Member` | – | – | nodeExpanded | `BwQueryComponentDetail.main_component.grid_cells` | `bw_query_components.definition` `$.main_component.grid_cells` | schema-full |
| `mainComponent/helpCells` `Selection` | – | – | constantSelection | `BwQueryComponentDetail.main_component.help_cells` | `bw_query_components.definition` `$.main_component.help_cells` | schema-full |
| `mainComponent/helpCells` `Cell` | – | – | coordinateMember1 coordinateMember2 | `BwQueryComponentDetail.main_component.help_cells` | `bw_query_components.definition` `$.main_component.help_cells` | schema-full |
| `mainComponent/helpCells` `Member` | – | – | nodeExpanded | `BwQueryComponentDetail.main_component.help_cells` | `bw_query_components.definition` `$.main_component.help_cells` | schema-full |
| `mainComponent/keyDate` `DefaultableParameterizableValue` | – | – | type value variable | `BwQueryComponentDetail.main_component.key_date` | `bw_query_components.definition` `$.main_component.key_date` | existing (3/3) |
| `mainComponent/member/calculation` `Defaultable` | – | @default | – | `BwQueryComponentDetail.main_component.member.calculation` | `bw_query_components.definition` `$.main_component.member.calculation` | existing (1/1) |
| `mainComponent/member/calculation` `MemberCalculation` | – | @resultAs @singleValuesAs aggrDirection applyToResult cumulation | – | `BwQueryComponentDetail.main_component.member.calculation` | `bw_query_components.definition` `$.main_component.member.calculation` | existing (4/5) |
| `mainComponent/member/childFormulas` `QueryElement` | – | – | @drillStateExec @flatPosition @id mapName | `BwQueryComponentDetail.main_component.member.child_formulas` | `bw_query_components.definition` `$.main_component.member.child_formulas` | schema-full |
| `mainComponent/member/childFormulas` `Formula` | – | – | @formulaCollision | `BwQueryComponentDetail.main_component.member.child_formulas` | `bw_query_components.definition` `$.main_component.member.child_formulas` | schema-full |
| `mainComponent/member/childFormulas` `MemberFormulaInverse` | – | – | @member | `BwQueryComponentDetail.main_component.member.child_formulas` | `bw_query_components.definition` `$.main_component.member.child_formulas` | schema-full |
| `mainComponent/member/childMembers` `MemberFormula` | – | – | @calcNote | `BwQueryComponentDetail.main_component.member.child_members` | `bw_query_components.definition` `$.main_component.member.child_members` | schema-full |
| `mainComponent/member/childMembers` `MemberSelection` | – | – | @constSelection | `BwQueryComponentDetail.main_component.member.child_members` | `bw_query_components.definition` `$.main_component.member.child_members` | schema-full |
| `mainComponent/member/childMembers` `QueryElement` | – | – | @drillStateExec @flatPosition @id mapName | `BwQueryComponentDetail.main_component.member.child_members` | `bw_query_components.definition` `$.main_component.member.child_members` | schema-full |
| `mainComponent/member/childMembers` `Formula` | – | – | @formulaCollision | `BwQueryComponentDetail.main_component.member.child_members` | `bw_query_components.definition` `$.main_component.member.child_members` | schema-full |
| `mainComponent/member/childMembers` `MemberFormulaInverse` | – | – | @member | `BwQueryComponentDetail.main_component.member.child_members` | `bw_query_components.definition` `$.main_component.member.child_members` | schema-full |
| `mainComponent/member` `Selection` | – | – | constantSelection | `BwQueryComponentDetail.main_component.member` | `bw_query_components.definition` `$.main_component.member` | existing (1/1) |
| `mainComponent/member` `Cell` | – | – | coordinateMember1 coordinateMember2 | `BwQueryComponentDetail.main_component.member` | `bw_query_components.definition` `$.main_component.member` | schema-full |
| `mainComponent/member/currencyConversion` `ConversionInfo` | – | @dateVariable @exchangeRateVariable @sourceVariable @target @targetVariable @timeShiftVariable @type @variable | – | `BwQueryComponentDetail.main_component.member.currency_conversion` | `bw_query_components.definition` `$.main_component.member.currency_conversion` | existing (2/8) |
| `mainComponent/member/currencyConversion` `Defaultable` | – | @default | – | `BwQueryComponentDetail.main_component.member.currency_conversion` | `bw_query_components.definition` `$.main_component.member.currency_conversion` | existing (1/1) |
| `mainComponent/member/decimals` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.member.decimals` | `bw_query_components.definition` `$.main_component.member.decimals` | existing (1/1) |
| `mainComponent/member/decimals` `Decimals` | – | – | @number | `BwQueryComponentDetail.main_component.member.decimals` | `bw_query_components.definition` `$.main_component.member.decimals` | schema-full |
| `mainComponent/member/emphasize` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.member.emphasize` | `bw_query_components.definition` `$.main_component.member.emphasize` | existing (1/1) |
| `mainComponent/member/emphasize` `Emphasize` | – | – | @emphasize | `BwQueryComponentDetail.main_component.member.emphasize` | `bw_query_components.definition` `$.main_component.member.emphasize` | existing (1/1) |
| `mainComponent/member/exceptionAggregation` `ExceptionAggregationInfo` | @exclude @type referenceCharacteristic | – | – | `BwQueryComponentDetail.main_component.member.exception_aggregation` | `bw_query_components.definition` `$.main_component.member.exception_aggregation` | existing (3/3) |
| `mainComponent/member/groups` `SelectionGroup` | – | – | @constantSelection @description @infoObject @shortDescription @usageType | `BwQueryComponentDetail.main_component.member.groups` | `bw_query_components.definition` `$.main_component.member.groups` | existing (5/5) |
| `mainComponent/member/hidden` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.member.hidden` | `bw_query_components.definition` `$.main_component.member.hidden` | existing (1/1) |
| `mainComponent/member/hidden` `HideMember` | – | – | @type | `BwQueryComponentDetail.main_component.member.hidden` | `bw_query_components.definition` `$.main_component.member.hidden` | existing (1/1) |
| `mainComponent/member` `Member` | – | – | nodeExpanded | `BwQueryComponentDetail.main_component.member` | `bw_query_components.definition` `$.main_component.member` | existing (1/1) |
| `mainComponent/member/scaling` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.member.scaling` | `bw_query_components.definition` `$.main_component.member.scaling` | existing (1/1) |
| `mainComponent/member/scaling` `Scaling` | – | – | @number | `BwQueryComponentDetail.main_component.member.scaling` | `bw_query_components.definition` `$.main_component.member.scaling` | schema-full |
| `mainComponent/member/signInversion` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.member.sign_inversion` | `bw_query_components.definition` `$.main_component.member.sign_inversion` | existing (1/1) |
| `mainComponent/member/signInversion` `SignInversion` | – | – | @invert | `BwQueryComponentDetail.main_component.member.sign_inversion` | `bw_query_components.definition` `$.main_component.member.sign_inversion` | existing (1/1) |
| `mainComponent/member/unitConversion` `ConversionInfo` | – | @dateVariable @exchangeRateVariable @sourceVariable @target @targetVariable @timeShiftVariable @type @variable | – | `BwQueryComponentDetail.main_component.member.unit_conversion` | `bw_query_components.definition` `$.main_component.member.unit_conversion` | existing (2/8) |
| `mainComponent/member/unitConversion` `Defaultable` | – | @default | – | `BwQueryComponentDetail.main_component.member.unit_conversion` | `bw_query_components.definition` `$.main_component.member.unit_conversion` | existing (1/1) |
| `mainComponent/members` `Selection` | – | – | constantSelection | `BwQueryComponentDetail.main_component.members` | `bw_query_components.definition` `$.main_component.members` | existing (1/1) |
| `mainComponent/members` `Cell` | – | – | coordinateMember1 coordinateMember2 | `BwQueryComponentDetail.main_component.members` | `bw_query_components.definition` `$.main_component.members` | schema-full |
| `mainComponent/members` `Member` | – | – | nodeExpanded | `BwQueryComponentDetail.main_component.members` | `bw_query_components.definition` `$.main_component.members` | existing (1/1) |
| `mainComponent/nearlineStorage` `DefaultableParameterizableValue` | – | – | type value variable | `BwQueryComponentDetail.main_component.nearline_storage` | `bw_query_components.definition` `$.main_component.nearline_storage` | schema-full |
| `mainComponent/requestStatus` `DefaultableParameterizableValue` | – | – | type value variable | `BwQueryComponentDetail.main_component.request_status` | `bw_query_components.definition` `$.main_component.request_status` | schema-full |
| `mainComponent/selections/cellRestrictions` `CellRestriction` | – | – | @dimension @operator | `BwQueryComponentDetail.main_component.selections.cell_restrictions` | `bw_query_components.definition` `$.main_component.selections.cell_restrictions` | schema-full |
| `mainComponent/selections` `Selection` | – | – | constantSelection | `BwQueryComponentDetail.main_component.selections` | `bw_query_components.definition` `$.main_component.selections` | existing (1/1) |
| `mainComponent/selections/localDimension` `Dimension` | – | – | @displayHierarchy @skip @top | `BwQueryComponentDetail.main_component.selections.local_dimension` | `bw_query_components.definition` `$.main_component.selections.local_dimension` | schema-full |
| `mainComponent/selections/localDimension` `QueryElement` | – | – | @drillStateExec @flatPosition @id mapName | `BwQueryComponentDetail.main_component.selections.local_dimension` | `bw_query_components.definition` `$.main_component.selections.local_dimension` | existing (4/4) |
| `mainComponent/selections/localDimension` `AbstractDimension` | – | – | @infoObjectName | `BwQueryComponentDetail.main_component.selections.local_dimension` | `bw_query_components.definition` `$.main_component.selections.local_dimension` | existing (1/1) |
| `mainComponent/selections/tokens` `SelectionTokenForException` | – | @operator | @alertLevel | `BwQueryComponentDetail.main_component.selections.tokens` | `bw_query_components.definition` `$.main_component.selections.tokens` | existing (1/2) |
| `mainComponent/selections/tokens` `AttributeSelectionToken` | – | – | @attribute @hidden | `BwQueryComponentDetail.main_component.selections.tokens` | `bw_query_components.definition` `$.main_component.selections.tokens` | existing (1/2) |
| `mainComponent/selections/tokens` `SelectionOperation` | – | – | @code | `BwQueryComponentDetail.main_component.selections.tokens` | `bw_query_components.definition` `$.main_component.selections.tokens` | existing (1/1) |
| `mainComponent/selections/tokens` `SelectionTokenForComponent` | – | – | @component | `BwQueryComponentDetail.main_component.selections.tokens` | `bw_query_components.definition` `$.main_component.selections.tokens` | existing (1/1) |
| `mainComponent/selections/tokens` `QueryElement` | – | – | @drillStateExec @flatPosition @id mapName | `BwQueryComponentDetail.main_component.selections.tokens` | `bw_query_components.definition` `$.main_component.selections.tokens` | existing (4/4) |
| `mainComponent/selections/tokens` `SelectionSet` | – | @exclude | @selectionType | `BwQueryComponentDetail.main_component.selections.tokens` | `bw_query_components.definition` `$.main_component.selections.tokens` | existing (2/2) |
| `mainComponent/selections/tokens` `AbstractSelectionRange` | – | @fromShift @fromValueDesc | @fromShiftVariable @toShift @toShiftVariable @toValueDesc | `BwQueryComponentDetail.main_component.selections.tokens` | `bw_query_components.definition` `$.main_component.selections.tokens` | existing (4/6) |
| `mainComponent/selections/tokens` `SelectionRange` | – | @operator | @hierarchyDateTo @hierarchyDateToFlag @hierarchyName @hierarchyNameFlag @hierarchyVersion @hierarchyVersionFlag @temporalJoinType | `BwQueryComponentDetail.main_component.selections.tokens` | `bw_query_components.definition` `$.main_component.selections.tokens` | existing (4/8) |
| `mainComponent/selections/tokens` `SelectionVariable` | – | @operator @variable | @hierarchyName @shift @shiftVariable | `BwQueryComponentDetail.main_component.selections.tokens` | `bw_query_components.definition` `$.main_component.selections.tokens` | existing (3/5) |
| `mainComponent/selections/tokens` `SelectionTokenForCondition` | – | @operator | – | `BwQueryComponentDetail.main_component.selections.tokens` | `bw_query_components.definition` `$.main_component.selections.tokens` | existing (1/1) |
| `mainComponent/selections/tokens` `SelectionToken` | – | – | @usageType | `BwQueryComponentDetail.main_component.selections.tokens` | `bw_query_components.definition` `$.main_component.selections.tokens` | existing (1/1) |
| `mainComponent/member/childFormulas` `Member` | – | – | nodeExpanded | `BwQueryComponentDetail.main_component.member.child_formulas` | `bw_query_components.definition` `$.main_component.member.child_formulas` | schema-full |
| `mainComponent/member/childMembers` `Selection` | – | – | constantSelection | `BwQueryComponentDetail.main_component.member.child_members` | `bw_query_components.definition` `$.main_component.member.child_members` | schema-full |
| `mainComponent/member/childMembers` `Cell` | – | – | coordinateMember1 coordinateMember2 | `BwQueryComponentDetail.main_component.member.child_members` | `bw_query_components.definition` `$.main_component.member.child_members` | schema-full |
| `mainComponent/member/childMembers` `Member` | – | – | nodeExpanded | `BwQueryComponentDetail.main_component.member.child_members` | `bw_query_components.definition` `$.main_component.member.child_members` | schema-full |
| `mainComponent/member/formulaDefinition/formulaToken` `FormulaOperator` | – | – | @code | `BwQueryComponentDetail.main_component.member.formula_definition.formula_token` | `bw_query_components.definition` `$.main_component.member.formula_definition.formula_token` | existing (1/1) |
| `mainComponent/member/formulaDefinition/formulaToken` `FormulaIObjectOperand` | – | – | @infoObject | `BwQueryComponentDetail.main_component.member.formula_definition.formula_token` | `bw_query_components.definition` `$.main_component.member.formula_definition.formula_token` | existing (1/1) |
| `mainComponent/member/formulaDefinition/formulaToken` `FormulaMeasureOperand` | – | – | @measure | `BwQueryComponentDetail.main_component.member.formula_definition.formula_token` | `bw_query_components.definition` `$.main_component.member.formula_definition.formula_token` | schema-full |
| `mainComponent/member/formulaDefinition/formulaToken` `FormulaMemberOperand` | – | – | @member @operandType | `BwQueryComponentDetail.main_component.member.formula_definition.formula_token` | `bw_query_components.definition` `$.main_component.member.formula_definition.formula_token` | existing (2/2) |
| `mainComponent/member/formulaDefinition/formulaToken` `FormulaConstant` | @value | – | – | `BwQueryComponentDetail.main_component.member.formula_definition.formula_token` | `bw_query_components.definition` `$.main_component.member.formula_definition.formula_token` | existing (1/1) |
| `mainComponent/priorities/scaling/tokens` `PriorityToken` | – | – | @id @priority | `BwQueryComponentDetail.main_component.priorities.scaling.tokens` | `bw_query_components.definition` `$.main_component.priorities.scaling.tokens` | existing (1/2) |
| `mainComponent/selections/cellRestrictions/restrictionValue` `ParameterizableValue` | – | – | @internalValue type value variable | `BwQueryComponentDetail.main_component.selections.cell_restrictions.restriction_value` | `bw_query_components.definition` `$.main_component.selections.cell_restrictions.restriction_value` | schema-full |
| `mainComponent/selections/dataCellFirstStruc` `DataCellModeDefinition` | – | – | dataCellMode member | `BwQueryComponentDetail.main_component.selections.data_cell_first_struc` | `bw_query_components.definition` `$.main_component.selections.data_cell_first_struc` | schema-full |
| `mainComponent/selections/dataCellSecondStruc` `DataCellModeDefinition` | – | – | dataCellMode member | `BwQueryComponentDetail.main_component.selections.data_cell_second_struc` | `bw_query_components.definition` `$.main_component.selections.data_cell_second_struc` | schema-full |
| `mainComponent/selections/definedCellFirstStruc` `DataCellModeDefinition` | – | – | dataCellMode member | `BwQueryComponentDetail.main_component.selections.defined_cell_first_struc` | `bw_query_components.definition` `$.main_component.selections.defined_cell_first_struc` | schema-full |
| `mainComponent/selections/definedCellSecondStruc` `DataCellModeDefinition` | – | – | dataCellMode member | `BwQueryComponentDetail.main_component.selections.defined_cell_second_struc` | `bw_query_components.definition` `$.main_component.selections.defined_cell_second_struc` | schema-full |
| `mainComponent/selections/localDimension/attributeSelection` `QueryElement` | – | – | @drillStateExec @flatPosition @id mapName | `BwQueryComponentDetail.main_component.selections.local_dimension.attribute_selection` | `bw_query_components.definition` `$.main_component.selections.local_dimension.attribute_selection` | existing (4/4) |
| `mainComponent/selections/localDimension/cumulation` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.selections.local_dimension.cumulation` | `bw_query_components.definition` `$.main_component.selections.local_dimension.cumulation` | existing (1/1) |
| `mainComponent/selections/localDimension/cumulation` `Cumulation` | – | – | @showCumulated | `BwQueryComponentDetail.main_component.selections.local_dimension.cumulation` | `bw_query_components.definition` `$.main_component.selections.local_dimension.cumulation` | schema-full |
| `mainComponent/selections/localDimension/displayLevel` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.selections.local_dimension.display_level` | `bw_query_components.definition` `$.main_component.selections.local_dimension.display_level` | existing (1/1) |
| `mainComponent/selections/localDimension/displayLevel` `DisplayLevel` | – | – | @type | `BwQueryComponentDetail.main_component.selections.local_dimension.display_level` | `bw_query_components.definition` `$.main_component.selections.local_dimension.display_level` | existing (1/1) |
| `mainComponent/selections/localDimension/f4accessNavigation` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.selections.local_dimension.f4access_navigation` | `bw_query_components.definition` `$.main_component.selections.local_dimension.f4access_navigation` | existing (1/1) |
| `mainComponent/selections/localDimension/f4accessNavigation` `F4AccessNavigation` | – | – | @type | `BwQueryComponentDetail.main_component.selections.local_dimension.f4access_navigation` | `bw_query_components.definition` `$.main_component.selections.local_dimension.f4access_navigation` | existing (1/1) |
| `mainComponent/selections/localDimension/f4accessVariables` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.selections.local_dimension.f4access_variables` | `bw_query_components.definition` `$.main_component.selections.local_dimension.f4access_variables` | existing (1/1) |
| `mainComponent/selections/localDimension/f4accessVariables` `F4AccessVariables` | – | – | @type | `BwQueryComponentDetail.main_component.selections.local_dimension.f4access_variables` | `bw_query_components.definition` `$.main_component.selections.local_dimension.f4access_variables` | existing (1/1) |
| `mainComponent/selections/localDimension/hierarchy` `Hierarchy` | – | – | @active @temporalJoinType | `BwQueryComponentDetail.main_component.selections.local_dimension.hierarchy` | `bw_query_components.definition` `$.main_component.selections.local_dimension.hierarchy` | existing (2/2) |
| `mainComponent/selections/localDimension/planning` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.selections.local_dimension.planning` | `bw_query_components.definition` `$.main_component.selections.local_dimension.planning` | existing (1/1) |
| `mainComponent/selections/localDimension/planning` `PlanningOnHierarchyNodes` | – | – | @type | `BwQueryComponentDetail.main_component.selections.local_dimension.planning` | `bw_query_components.definition` `$.main_component.selections.local_dimension.planning` | existing (1/1) |
| `mainComponent/selections/localDimension/readMode` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.selections.local_dimension.read_mode` | `bw_query_components.definition` `$.main_component.selections.local_dimension.read_mode` | existing (1/1) |
| `mainComponent/selections/localDimension/readMode` `ReadMode` | – | – | @type | `BwQueryComponentDetail.main_component.selections.local_dimension.read_mode` | `bw_query_components.definition` `$.main_component.selections.local_dimension.read_mode` | existing (1/1) |
| `mainComponent/selections/localDimension/refreshVariables` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.selections.local_dimension.refresh_variables` | `bw_query_components.definition` `$.main_component.selections.local_dimension.refresh_variables` | existing (1/1) |
| `mainComponent/selections/localDimension/refreshVariables` `VariableRefreshInViews` | – | – | @type | `BwQueryComponentDetail.main_component.selections.local_dimension.refresh_variables` | `bw_query_components.definition` `$.main_component.selections.local_dimension.refresh_variables` | existing (1/1) |
| `mainComponent/selections/localDimension/resultPresentation` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.selections.local_dimension.result_presentation` | `bw_query_components.definition` `$.main_component.selections.local_dimension.result_presentation` | existing (1/1) |
| `mainComponent/selections/localDimension/sorting` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.selections.local_dimension.sorting` | `bw_query_components.definition` `$.main_component.selections.local_dimension.sorting` | existing (1/1) |
| `mainComponent/selections/localDimension/sorting` `DimensionSorting` | – | – | @dimensionName | `BwQueryComponentDetail.main_component.selections.local_dimension.sorting` | `bw_query_components.definition` `$.main_component.selections.local_dimension.sorting` | schema-full |
| `mainComponent/selections/localDimension/sorting` `GeneralSorting` | – | – | @sortBy @sortDirection | `BwQueryComponentDetail.main_component.selections.local_dimension.sorting` | `bw_query_components.definition` `$.main_component.selections.local_dimension.sorting` | schema-full |
| `mainComponent/selections/tokens/children` `SelectionTokenForException` | – | – | @alertLevel @operator | `BwQueryComponentDetail.main_component.selections.tokens.children` | `bw_query_components.definition` `$.main_component.selections.tokens.children` | schema-full |
| `mainComponent/selections/tokens/children` `AttributeSelectionToken` | – | – | @attribute @hidden | `BwQueryComponentDetail.main_component.selections.tokens.children` | `bw_query_components.definition` `$.main_component.selections.tokens.children` | schema-full |
| `mainComponent/selections/tokens/children` `SelectionTokenForComponent` | – | – | @component | `BwQueryComponentDetail.main_component.selections.tokens.children` | `bw_query_components.definition` `$.main_component.selections.tokens.children` | schema-full |
| `mainComponent/selections/tokens/children` `QueryElement` | – | – | @drillStateExec @flatPosition @id mapName | `BwQueryComponentDetail.main_component.selections.tokens.children` | `bw_query_components.definition` `$.main_component.selections.tokens.children` | schema-full |
| `mainComponent/selections/tokens/children` `SelectionSet` | – | – | @exclude @selectionType | `BwQueryComponentDetail.main_component.selections.tokens.children` | `bw_query_components.definition` `$.main_component.selections.tokens.children` | schema-full |
| `mainComponent/selections/tokens/children` `AbstractSelectionRange` | – | – | @fromShift @fromShiftVariable @fromValueDesc @toShift @toShiftVariable @toValueDesc | `BwQueryComponentDetail.main_component.selections.tokens.children` | `bw_query_components.definition` `$.main_component.selections.tokens.children` | schema-full |
| `mainComponent/selections/tokens/children` `SelectionRange` | – | – | @hierarchyDateTo @hierarchyDateToFlag @hierarchyName @hierarchyNameFlag @hierarchyVersion @hierarchyVersionFlag @operator @temporalJoinType | `BwQueryComponentDetail.main_component.selections.tokens.children` | `bw_query_components.definition` `$.main_component.selections.tokens.children` | schema-full |
| `mainComponent/selections/tokens/children` `SelectionVariable` | – | – | @hierarchyName @operator @shift @shiftVariable @variable | `BwQueryComponentDetail.main_component.selections.tokens.children` | `bw_query_components.definition` `$.main_component.selections.tokens.children` | schema-full |
| `mainComponent/selections/tokens/children` `SelectionTokenForCondition` | – | – | @operator | `BwQueryComponentDetail.main_component.selections.tokens.children` | `bw_query_components.definition` `$.main_component.selections.tokens.children` | schema-full |
| `mainComponent/selections/tokens/children` `SelectionToken` | – | – | @usageType | `BwQueryComponentDetail.main_component.selections.tokens.children` | `bw_query_components.definition` `$.main_component.selections.tokens.children` | schema-full |
| `mainComponent/selections/tokens/valuePresentation` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.selections.tokens.value_presentation` | `bw_query_components.definition` `$.main_component.selections.tokens.value_presentation` | existing (1/1) |
| `mainComponent/selections/tokens/valuePresentation` `ValuePresentation` | – | – | @presentAs @textPresentation | `BwQueryComponentDetail.main_component.selections.tokens.value_presentation` | `bw_query_components.definition` `$.main_component.selections.tokens.value_presentation` | existing (2/2) |
| `mainComponent/member/formulaDefinition/formulaToken/childToken` `FormulaOperator` | – | – | @code | `BwQueryComponentDetail.main_component.member.formula_definition.formula_token.child_token` | `bw_query_components.definition` `$.main_component.member.formula_definition.formula_token.child_token` | existing (1/1) |
| `mainComponent/member/formulaDefinition/formulaToken/childToken` `FormulaIObjectOperand` | – | – | @infoObject | `BwQueryComponentDetail.main_component.member.formula_definition.formula_token.child_token` | `bw_query_components.definition` `$.main_component.member.formula_definition.formula_token.child_token` | existing (1/1) |
| `mainComponent/member/formulaDefinition/formulaToken/childToken` `FormulaMeasureOperand` | – | – | @measure | `BwQueryComponentDetail.main_component.member.formula_definition.formula_token.child_token` | `bw_query_components.definition` `$.main_component.member.formula_definition.formula_token.child_token` | schema-full |
| `mainComponent/member/formulaDefinition/formulaToken/childToken` `FormulaMemberOperand` | – | – | @member @operandType | `BwQueryComponentDetail.main_component.member.formula_definition.formula_token.child_token` | `bw_query_components.definition` `$.main_component.member.formula_definition.formula_token.child_token` | existing (2/2) |
| `mainComponent/member/formulaDefinition/formulaToken/childToken` `FormulaConstant` | – | – | @value | `BwQueryComponentDetail.main_component.member.formula_definition.formula_token.child_token` | `bw_query_components.definition` `$.main_component.member.formula_definition.formula_token.child_token` | existing (1/1) |
| `mainComponent/selections/localDimension/attributeSelection` `Selection` | – | – | constantSelection | `BwQueryComponentDetail.main_component.selections.local_dimension.attribute_selection` | `bw_query_components.definition` `$.main_component.selections.local_dimension.attribute_selection` | existing (1/1) |
| `mainComponent/selections/localDimension/resultPresentation` `ResultPresentation` | – | – | condition | `BwQueryComponentDetail.main_component.selections.local_dimension.result_presentation` | `bw_query_components.definition` `$.main_component.selections.local_dimension.result_presentation` | schema-full |
| `mainComponent/selections/tokens/children/firstMember` `MemberReference` | – | – | @customDimension @member | `BwQueryComponentDetail.main_component.selections.tokens.children.first_member` | `bw_query_components.definition` `$.main_component.selections.tokens.children.first_member` | schema-full |
| `mainComponent/selections/tokens/children/fromValue` `ParameterizableValue` | – | – | @internalValue type value variable | `BwQueryComponentDetail.main_component.selections.tokens.children.from_value` | `bw_query_components.definition` `$.main_component.selections.tokens.children.from_value` | existing (4/4) |
| `mainComponent/selections/tokens/children/hierarchyReference` `Hierarchy` | – | – | @active @temporalJoinType | `BwQueryComponentDetail.main_component.selections.tokens.children.hierarchy_reference` | `bw_query_components.definition` `$.main_component.selections.tokens.children.hierarchy_reference` | schema-full |
| `mainComponent/selections/tokens/children/secondMember` `MemberReference` | – | – | @customDimension @member | `BwQueryComponentDetail.main_component.selections.tokens.children.second_member` | `bw_query_components.definition` `$.main_component.selections.tokens.children.second_member` | schema-full |
| `mainComponent/selections/tokens/children/toValue` `ParameterizableValue` | – | – | @internalValue type value variable | `BwQueryComponentDetail.main_component.selections.tokens.children.to_value` | `bw_query_components.definition` `$.main_component.selections.tokens.children.to_value` | existing (4/4) |
| `mainComponent/selections/tokens/children/hierarchyReference/dateTo` `ParameterizableValue` | – | – | @internalValue type value variable | `BwQueryComponentDetail.main_component.selections.tokens.children.hierarchy_reference.date_to` | `bw_query_components.definition` `$.main_component.selections.tokens.children.hierarchy_reference.date_to` | existing (4/4) |
| `mainComponent/selections/tokens/children/hierarchyReference/expandToLevel` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.selections.tokens.children.hierarchy_reference.expand_to_level` | `bw_query_components.definition` `$.main_component.selections.tokens.children.hierarchy_reference.expand_to_level` | existing (1/1) |
| `mainComponent/selections/tokens/children/hierarchyReference/expandToLevel` `ExpandToLevel` | – | – | @level | `BwQueryComponentDetail.main_component.selections.tokens.children.hierarchy_reference.expand_to_level` | `bw_query_components.definition` `$.main_component.selections.tokens.children.hierarchy_reference.expand_to_level` | existing (1/1) |
| `mainComponent/selections/tokens/children/hierarchyReference/name` `ParameterizableValue` | – | – | @internalValue type value variable | `BwQueryComponentDetail.main_component.selections.tokens.children.hierarchy_reference.name` | `bw_query_components.definition` `$.main_component.selections.tokens.children.hierarchy_reference.name` | existing (4/4) |
| `mainComponent/selections/tokens/children/hierarchyReference/positionOfChildNodes` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.selections.tokens.children.hierarchy_reference.position_of_child_nodes` | `bw_query_components.definition` `$.main_component.selections.tokens.children.hierarchy_reference.position_of_child_nodes` | existing (1/1) |
| `mainComponent/selections/tokens/children/hierarchyReference/positionOfChildNodes` `PositionOfChildNodes` | – | – | @up | `BwQueryComponentDetail.main_component.selections.tokens.children.hierarchy_reference.position_of_child_nodes` | `bw_query_components.definition` `$.main_component.selections.tokens.children.hierarchy_reference.position_of_child_nodes` | existing (1/1) |
| `mainComponent/selections/tokens/children/hierarchyReference/suppressNodes` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.selections.tokens.children.hierarchy_reference.suppress_nodes` | `bw_query_components.definition` `$.main_component.selections.tokens.children.hierarchy_reference.suppress_nodes` | existing (1/1) |
| `mainComponent/selections/tokens/children/hierarchyReference/suppressNodes` `SuppressNodesWithOnlyOneChild` | – | – | @suppress | `BwQueryComponentDetail.main_component.selections.tokens.children.hierarchy_reference.suppress_nodes` | `bw_query_components.definition` `$.main_component.selections.tokens.children.hierarchy_reference.suppress_nodes` | existing (1/1) |
| `mainComponent/selections/tokens/children/hierarchyReference/valuesOfPostableNodes` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.selections.tokens.children.hierarchy_reference.values_of_postable_nodes` | `bw_query_components.definition` `$.main_component.selections.tokens.children.hierarchy_reference.values_of_postable_nodes` | existing (1/1) |
| `mainComponent/selections/tokens/children/hierarchyReference/valuesOfPostableNodes` `ValuesOfPostableNodes` | – | – | @show | `BwQueryComponentDetail.main_component.selections.tokens.children.hierarchy_reference.values_of_postable_nodes` | `bw_query_components.definition` `$.main_component.selections.tokens.children.hierarchy_reference.values_of_postable_nodes` | existing (1/1) |
| `mainComponent/selections/tokens/children/hierarchyReference/version` `ParameterizableValue` | – | – | @internalValue type value variable | `BwQueryComponentDetail.main_component.selections.tokens.children.hierarchy_reference.version` | `bw_query_components.definition` `$.main_component.selections.tokens.children.hierarchy_reference.version` | existing (4/4) |
| `mainComponent/columns/members/childMembers/childMembers/childMembers/childMembers/planning/disaggregation` `Disaggregation` | – | – | @dataReference @reference @type | `BwQueryComponentDetail.main_component.columns.members.child_members.child_members.child_members.child_members.planning.disaggregation` | `bw_query_components.definition` `$.main_component.columns.members.child_members.child_members.child_members.child_members.planning.disaggregation` | schema-full |
| `mainComponent/columns/members/childMembers/childMembers/childMembers/childMembers/planning/disaggregation` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.columns.members.child_members.child_members.child_members.child_members.planning.disaggregation` | `bw_query_components.definition` `$.main_component.columns.members.child_members.child_members.child_members.child_members.planning.disaggregation` | schema-full |
| `mainComponent/columns/members/childMembers/childMembers/childMembers/childMembers/planning/inputMode` `Defaultable` | – | – | @default | `BwQueryComponentDetail.main_component.columns.members.child_members.child_members.child_members.child_members.planning.input_mode` | `bw_query_components.definition` `$.main_component.columns.members.child_members.child_members.child_members.child_members.planning.input_mode` | schema-full |
| `mainComponent/columns/members/childMembers/childMembers/childMembers/childMembers/planning/inputMode` `PlanningInputable` | – | – | @type | `BwQueryComponentDetail.main_component.columns.members.child_members.child_members.child_members.child_members.planning.input_mode` | `bw_query_components.definition` `$.main_component.columns.members.child_members.child_members.child_members.child_members.planning.input_mode` | schema-full |

</details>

<details><summary>RSDS (`rsds-v1_0_0`)</summary>

| Element (path below the root) `class` | Member today | Only raw (`extra`/`settings`) | Lost today | Target C++ | Target storage | Fixture |
|---|---|---|---|---|---|---|
| `(root)` | @applicationComponent @sourceSystemName | @dataReconciliation @directAccess @duplicateRecords @extendedTable @hybridAccess @openingBalance @psaInCharFormat @sourceSystem | @name | `BwRsdsDetail (root)` | `bw_rsds_settings.definition` | existing (3/11) |
| `adapter` | – | @applicationComponent @category @codepage @contentVersion @contextDescription @currentlyUsed @database @delta @displayName @entityType @externalObject @filterCondition @filterPossible @fixddic @fixobjnm @hanaType @insertPossible @insertSet @name @pathSuffix @profile @realtime @remoteSource @schema @sdiAdapter @semantics @upsertPossible @upsertSet | – | `BwRsdsDetail.adapter` | `bw_rsds_settings.definition` `$.adapter` | existing (6/28) |
| `contentInfo` | – | – | @contentType @contentVersion | `BwRsdsDetail.content_info` | `bw_rsds_settings.definition` `$.content_info` | schema-full |
| `conversionProperties` | – | @conversionLanguage @decimalCharacter @thousandSeparator | – | `BwRsdsDetail.conversion_properties` | `bw_rsds_settings.definition` `$.conversion_properties` | existing (1/3) |
| `deltaProperties` | @delta | @initWithoutData @realTime @zeroDowntime | – | `BwRsdsDetail.delta_properties` | `bw_rsds_settings.definition` `$.delta_properties` | existing (2/4) |
| `description` | @label | – | @quickInfo @textType | `BwRsdsDetail.description` | `bw_rsds_settings.definition` `$.description` | existing (2/3) |
| `genericDeltaProperties` | – | @genDeltaField @genDeltaType @lowerBound @timeZone @upperBound | – | `BwRsdsDetail.generic_delta_properties` | `bw_rsds_settings.definition` `$.generic_delta_properties` | existing (2/5) |
| `genericProperty` | – | – | @attribute @value | `BwRsdsDetail.generic_property` | `bw_rsds_settings.definition` `$.generic_property` | existing (2/2) |
| `segment` | @ID @dateFromField @dateToField @languageField | – | – | `BwRsdsDetail.segment` | `bw_rsds_settings.definition` `$.segment` | existing (4/4) |
| `technicalHeaderInfo` | – | – | @applicationStructure @characterStructure @dataClassPsa @generatedProgram @primarySegmentID @sizeCategoryPsa | `BwRsdsDetail.technical_header_info` | `bw_rsds_settings.definition` `$.technical_header_info` | schema-full |
| `tlogoProperties` | – | – | @abapLanguageVersion @changedAt @changedBy @createdAt @createdBy @description @descriptionTextLimit @language @masterLanguage @masterSystem @name @responsible @version applicationComponent contentState infoArea objectStatus objectVersion | `BwRsdsDetail.tlogo_properties` | `bw_rsds_settings.definition` `$.tlogo_properties` | existing (5/18) |
| `adapter/genericProperty` | – | @attribute @value | – | `BwRsdsDetail.adapter.generic_property` | `bw_rsds_settings.definition` `$.adapter.generic_property` | existing (2/2) |
| `adapter/segmentMapping` | – | – | @ID @externalID | `BwRsdsDetail.adapter.segment_mapping` | `bw_rsds_settings.definition` `$.adapter.segment_mapping` | schema-full |
| `segment/description` | @label | – | @quickInfo @textType | `BwRsdsDetail.segment.description` | `bw_rsds_settings.definition` `$.segment.description` | existing (2/3) |
| `segment/field` | @conversionRoutine @name | @aggregationBehavior @associationLastChanged @baseInfoObjectName @conversionType @dimension @hidden @infoObjectName @lowerCase @sidDeterminationMode @sidKeyfigure @timeDependent @uuid | associationType associationValid compoundInfoObject consumptionViewProperties fixedUnit | `BwElementDetail` | `bw_rsds_fields.definition` | existing (2/19) |
| `segment/technicalSegmentInfo` | – | @applicationStructure @characterStructure @psaName @psaTechnicalName @psaVersion | – | `BwRsdsDetail.segment.technical_segment_info` | `bw_rsds_settings.definition` `$.segment.technical_segment_info` | existing (1/5) |
| `technicalHeaderInfo/adtLink` | – | – | @href @rel @title | `BwRsdsDetail.technical_header_info.adt_link` | `bw_rsds_settings.definition` `$.technical_header_info.adt_link` | schema-full |
| `tlogoProperties/adtTemplate` | – | – | @name adtProperty | `BwRsdsDetail.tlogo_properties.adt_template` | `bw_rsds_settings.definition` `$.tlogo_properties.adt_template` | schema-full |
| `tlogoProperties/containerRef` | – | – | @description @name @packageName @parentUri @uri | `BwRsdsDetail.tlogo_properties.container_ref` | `bw_rsds_settings.definition` `$.tlogo_properties.container_ref` | schema-full |
| `tlogoProperties/link` | – | – | @href @hreflang @length @rel @title | `BwRsdsDetail.tlogo_properties.link` | `bw_rsds_settings.definition` `$.tlogo_properties.link` | schema-full |
| `tlogoProperties/packageRef` | – | – | @description @name @packageName @parentUri @uri | `BwRsdsDetail.tlogo_properties.package_ref` | `bw_rsds_settings.definition` `$.tlogo_properties.package_ref` | existing (2/5) |
| `adapter/segmentMapping/artefactHANA` | – | – | @category @name @semantics @status | `BwRsdsDetail.adapter.segment_mapping.artefact_hana` | `bw_rsds_settings.definition` `$.adapter.segment_mapping.artefact_hana` | schema-full |
| `adapter/segmentMapping/fieldMapping` | – | – | @datasourceField @decimals @deltaField @description @externalField @keyfield @keyfigure @keyfigurePossible @length @nullable @partitioning @partitioningPossible @reference @scale @selectionBetween @selectionEqual @selectionMandatory @selectionNonDefault @selectionOnly @selectionPattern @transfer @transferNonDefault | `BwRsdsDetail.adapter.segment_mapping.field_mapping` | `bw_rsds_settings.definition` `$.adapter.segment_mapping.field_mapping` | schema-full |
| `adapter/segmentMapping/genericProperty` | – | – | @attribute @value | `BwRsdsDetail.adapter.segment_mapping.generic_property` | `bw_rsds_settings.definition` `$.adapter.segment_mapping.generic_property` | existing (2/2) |
| `segment/field/Parameter` | – | – | @mandatory @multipleSelections defaultValue | `BwElementDetail.parameter` | `bw_rsds_fields.definition` `$.parameter` | schema-full |
| `segment/field/consumptionViewProperties` | – | – | @fieldName @metaObject @nonCumulative @objectType @odsOnly @sidConversionType | `BwElementDetail.consumption_view_properties` | `bw_rsds_fields.definition` `$.consumption_view_properties` | schema-full |
| `segment/field/description` | – | – | @label @quickInfo @textType | `BwElementDetail.description` | `bw_rsds_fields.definition` `$.description` | existing (2/3) |
| `segment/field/descriptions` | – | – | @label @quickInfo @textType | `BwElementDetail.descriptions` | `bw_rsds_fields.definition` `$.descriptions` | schema-full |
| `segment/field/endUserTexts` | – | – | @label @quickInfo @textType | `BwElementDetail.end_user_texts` | `bw_rsds_fields.definition` `$.end_user_texts` | schema-full |
| `segment/field/fieldProperties` | @outputLength @position @transfer | @conversionExitSource @selectionOptions @selectionType @transferNotAllowed | – | `BwElementDetail.field_properties` | `bw_rsds_fields.definition` `$.field_properties` | existing (7/7) |
| `segment/field/fixedUnit` | – | – | @intValue | `BwElementDetail.fixed_unit` | `bw_rsds_fields.definition` `$.fixed_unit` | schema-full |
| `segment/field/inlineType` | @length @name @precision @scale | – | @globalElementName @primitiveType @semanticType dataElementName | `BwElementDetail.inline_type` | `bw_rsds_fields.definition` `$.inline_type` | existing (4/8) |
| `segment/field/link` | – | – | @href @hreflang @length @rel @title | `BwElementDetail.link` | `bw_rsds_fields.definition` `$.link` | schema-full |
| `segment/field/navigationAttribute` | – | – | @infoObjectName @infoObjectType alias | `BwElementDetail.navigation_attribute` | `bw_rsds_fields.definition` `$.navigation_attribute` | schema-full |
| `segment/field/restriction` | – | – | @element | `BwElementDetail.restriction` | `bw_rsds_fields.definition` `$.restriction` | schema-full |
| `segment/technicalSegmentInfo/adtLink` | – | – | @href @rel @title | `BwRsdsDetail.segment.technical_segment_info.adt_link` | `bw_rsds_settings.definition` `$.segment.technical_segment_info.adt_link` | schema-full |
| `tlogoProperties/adtTemplate/adtProperty` | – | – | @key | `BwRsdsDetail.tlogo_properties.adt_template.adt_property` | `bw_rsds_settings.definition` `$.tlogo_properties.adt_template.adt_property` | schema-full |
| `adapter/segmentMapping/fieldMapping/genericProperty` | – | – | @attribute @value | `BwRsdsDetail.adapter.segment_mapping.field_mapping.generic_property` | `bw_rsds_settings.definition` `$.adapter.segment_mapping.field_mapping.generic_property` | existing (2/2) |
| `segment/field/Parameter/defaultExpression` | – | – | @language @nil formula | `BwElementDetail.parameter.default_expression` | `bw_rsds_fields.definition` `$.parameter.default_expression` | schema-full |
| `segment/field/Parameter/defaultValue` | – | – | @valueInt | `BwElementDetail.parameter.default_value` | `bw_rsds_fields.definition` `$.parameter.default_value` | schema-full |
| `segment/field/localProperties` | – | – | authorizationRelevant decimalPlaces digitsToDisplay display documentProperty filterValueSelectionMode referentialIntegrity selection | `BwElementDetail.local_properties` | `bw_rsds_fields.definition` `$.local_properties` | schema-full |
| `segment/field/localProperties/descriptions` | @label | – | @quickInfo @textType | `BwElementDetail.local_properties.descriptions` | `bw_rsds_fields.definition` `$.local_properties.descriptions` | schema-full |
| `segment/field/localProperties/endUserTexts` | – | – | @label @quickInfo @textType | `BwElementDetail.local_properties.end_user_texts` | `bw_rsds_fields.definition` `$.local_properties.end_user_texts` | schema-full |
| `segment/field/localProperties/inlineType` | – | – | @globalElementName @length @name @precision @primitiveType @scale @semanticType dataElementName | `BwElementDetail.local_properties.inline_type` | `bw_rsds_fields.definition` `$.local_properties.inline_type` | existing (4/8) |
| `segment/field/navigationAttribute/descriptions` | – | – | @label @quickInfo @textType | `BwElementDetail.navigation_attribute.descriptions` | `bw_rsds_fields.definition` `$.navigation_attribute.descriptions` | schema-full |
| `segment/field/navigationAttribute/endUserTexts` | – | – | @label @quickInfo @textType | `BwElementDetail.navigation_attribute.end_user_texts` | `bw_rsds_fields.definition` `$.navigation_attribute.end_user_texts` | schema-full |
| `segment/field/restriction/valueFilter` | – | – | @value @valueInt | `BwElementDetail.restriction.value_filter` | `bw_rsds_fields.definition` `$.restriction.value_filter` | schema-full |
| `segment/field/navigationAttribute/localProperties/descriptions` | – | – | @label @quickInfo @textType | `BwElementDetail.navigation_attribute.local_properties.descriptions` | `bw_rsds_fields.definition` `$.navigation_attribute.local_properties.descriptions` | schema-full |
| `segment/field/navigationAttribute/localProperties` | – | – | display filterValueSelectionMode | `BwElementDetail.navigation_attribute.local_properties` | `bw_rsds_fields.definition` `$.navigation_attribute.local_properties` | schema-full |
| `segment/field/navigationAttribute/localProperties/endUserTexts` | – | – | @label @quickInfo @textType | `BwElementDetail.navigation_attribute.local_properties.end_user_texts` | `bw_rsds_fields.definition` `$.navigation_attribute.local_properties.end_user_texts` | schema-full |

</details>

<details><summary>TRFN (spec-based)</summary>

| Element (path below the root) `class` | Member today | Only raw (`extra`/`settings`) | Lost today | Target C++ | Target storage | Fixture |
|---|---|---|---|---|---|---|
| `(root)` `Transformation` | @HANARuntime @abapProgram @classNameA @description @endRoutine @expertRoutine @startRoutine | @ABAPEndroutineDisabled @allowCurrencyAndUnitConversion @checkUnitsForConsistency @enableCurrencyAndUnitConversion @enableErrorHandlingInRoutines @enableInverseRoutines @hapProgram @initializeNullValues @sapHANAExecutionPossible @unsupportedTransformation | @name | `BwTransformationDetail (root)` | `bw_trfn_settings.definition` | existing (12/18) |
| `group` `Group` | @description @type | – | @sourceSegment @targetSegment | `BwTransformationDetail.group` | `bw_trfn_settings.definition` `$.group` | existing (2/4) |
| `group` `IdContainer` | @id | – | – | `BwTransformationDetail.group` | `bw_trfn_settings.definition` `$.group` | existing (1/1) |
| `source` `Structure` | @name @type | – | @description @id @objectStatus @subType | `BwTransformationDetail.source` | `bw_trfn_settings.definition` `$.source` | existing (4/6) |
| `target` `Structure` | @name @type | – | @description @id @objectStatus @subType | `BwTransformationDetail.target` | `bw_trfn_settings.definition` `$.target` | existing (4/6) |
| `group/rule` `Rule` | – | @conversiontype @description @readOnly @routinetype | refRule | `BwTransformationDetail.group.rule` | `bw_trfn_settings.definition` `$.group.rule` | existing (1/5) |
| `group/rule` `IdContainer` | @id | – | – | `BwTransformationDetail.group.rule` | `bw_trfn_settings.definition` `$.group.rule` | existing (1/1) |
| `source/segment` `IdContainer` | – | – | @id | `BwTransformationDetail.source.segment` | `bw_trfn_settings.definition` `$.source.segment` | existing (1/1) |
| `source/segment` `Segment` | – | – | @name | `BwTransformationDetail.source.segment` | `bw_trfn_settings.definition` `$.source.segment` | existing (1/1) |
| `tlogoProperties` `BwEntityProperties` | – | – | applicationComponent contentState infoArea objectStatus objectVersion | `BwTransformationDetail.tlogo_properties` | `bw_trfn_settings.definition` `$.tlogo_properties` | schema-full |
| `group/rule/source` `IdContainer` | – | – | @id | `BwTransformationDetail.group.rule.source` | `bw_trfn_settings.definition` `$.group.rule.source` | existing (1/1) |
| `group/rule/step` `StepRoutine` | @classNameM @methodNameM | – | @hanaRuntime | `BwTransformationDetail.group.rule.step` | `bw_trfn_settings.definition` `$.group.rule.step` | existing (3/3) |
| `group/rule/step` `StepConstant` | @constant | – | – | `BwTransformationDetail.group.rule.step` | `bw_trfn_settings.definition` `$.group.rule.step` | existing (1/1) |
| `group/rule/step` `StepRead` | @constant @errorHandling @objectName @objectType @timeDependencyType | – | @timeDependencyValue | `BwTransformationDetail.group.rule.step` | `bw_trfn_settings.definition` `$.group.rule.step` | existing (5/6) |
| `group/rule/step` `StepConversion` | @conversionTlogo @conversionType | – | – | `BwTransformationDetail.group.rule.step` | `bw_trfn_settings.definition` `$.group.rule.step` | existing (2/2) |
| `group/rule/step` `StepFormula` | @formula | – | – | `BwTransformationDetail.group.rule.step` | `bw_trfn_settings.definition` `$.group.rule.step` | existing (1/1) |
| `group/rule/step` `IdContainer` | – | @id | – | `BwTransformationDetail.group.rule.step` | `bw_trfn_settings.definition` `$.group.rule.step` | existing (1/1) |
| `group/rule/step` `Step` | – | @rank @type | – | `BwTransformationDetail.group.rule.step` | `bw_trfn_settings.definition` `$.group.rule.step` | existing (1/2) |
| `group/rule/target` `Target` | – | – | @executeTransferRoutine @performConversionExit elementRef | `BwTransformationDetail.group.rule.target` | `bw_trfn_settings.definition` `$.group.rule.target` | schema-full |
| `group/rule/target` `IdContainer` | – | – | @id | `BwTransformationDetail.group.rule.target` | `bw_trfn_settings.definition` `$.group.rule.target` | existing (1/1) |
| `source/segment/dimension` `Dimension` | – | – | @name child | `BwTransformationDetail.source.segment.dimension` | `bw_trfn_settings.definition` `$.source.segment.dimension` | schema-full |
| `source/segment/element` `TransformationElement` | – | – | @aggregationCanBeOverwritten @aggregationType @defaultAggregationType @groupedExtraction @intType @key @masterDataCheckObjectName @masterDataCheckObjectType @performMasterDataCheck @posit @transferRoutine | `BwElementDetail` | `bw_trfn_fields.definition` | existing (9/11) |
| `source/segment/element` `BwElement` | – | – | @associationLastChanged @baseInfoObjectName @conversionRoutine @conversionType @dimension @forcedGroupBy @lowerCase @outputLength @semanticDescriptionType @shortDescription @sidKeyfigure @stagingOnlyField @timeDependent @useShortDescription @uuid associationType associationValid compoundInfoObject semantics temporalJoinField | `BwElementDetail` | `bw_trfn_fields.definition` | existing (1/20) |
| `group/rule/source` `Source` | – | – | elementRef | `BwTransformationDetail.group.rule.source` | `bw_trfn_settings.definition` `$.group.rule.source` | schema-full |
| `group/rule/source` `OutParameter` | – | – | input | `BwTransformationDetail.group.rule.source` | `bw_trfn_settings.definition` `$.group.rule.source` | schema-full |
| `group/rule/step/input` `IdContainer` | – | – | @id | `BwTransformationDetail.group.rule.step.input` | `bw_trfn_settings.definition` `$.group.rule.step.input` | schema-full |
| `group/rule/step/output` `IdContainer` | – | – | @id | `BwTransformationDetail.group.rule.step.output` | `bw_trfn_settings.definition` `$.group.rule.step.output` | schema-full |
| `group/rule/target` `InParameter` | – | – | output | `BwTransformationDetail.group.rule.target` | `bw_trfn_settings.definition` `$.group.rule.target` | schema-full |
| `source/segment/element/navigationAttribute` `InfoProviderNavigationAttribute` | – | – | @infoObjectName @infoObjectType alias compoundingParent display filterValueSelection | `BwElementDetail.navigation_attribute` | `bw_trfn_fields.definition` `$.navigation_attribute` | schema-full |
| `group/rule/step/input/element` `AdsoElement` | – | – | @navigationalAttribute @sidDeterminationMode | `BwElementDetail` | `bw_trfn_fields.definition` | schema-full |
| `group/rule/step/input` `InParameter` | – | – | output | `BwTransformationDetail.group.rule.step.input` | `bw_trfn_settings.definition` `$.group.rule.step.input` | schema-full |
| `group/rule/step/output` `OutParameter` | – | – | input | `BwTransformationDetail.group.rule.step.output` | `bw_trfn_settings.definition` `$.group.rule.step.output` | schema-full |
| `source/segment/element/localProperties` `LocalCharacteristicProperties` | – | – | authorizationRelevant display documentProperty filterValueSelectionMode referentialIntegrity selection | `BwElementDetail.local_properties` | `bw_trfn_fields.definition` `$.local_properties` | schema-full |
| `source/segment/element/localProperties` `LocalKeyfigureProperties` | – | – | decimalPlaces digitsToDisplay | `BwElementDetail.local_properties` | `bw_trfn_fields.definition` `$.local_properties` | schema-full |
| `source/segment/element/localProperties` `LocalNavigationAttributeProperties` | – | – | display filterValueSelectionMode | `BwElementDetail.local_properties` | `bw_trfn_fields.definition` `$.local_properties` | schema-full |
| `group/rule/step/input/element/description` `LocalizedBwText` | – | – | @textType | `BwElementDetail.description` | `bw_trfn_fields.definition` `$.description` | schema-full |
| `group/rule/step/input/element/fieldProperties` `FieldProperties` | – | – | @conversionExitSource @outputLength @position @selectionDirect @selectionOptions @selectionType @transfer @transferNotAllowed | `BwElementDetail.field_properties` | `bw_trfn_fields.definition` `$.field_properties` | schema-full |

</details>

<details><summary>DTP (spec-based)</summary>

| Element (path below the root) `class` | Member today | Only raw (`extra`/`settings`) | Lost today | Target C++ | Target storage | Fixture |
|---|---|---|---|---|---|---|
| `(root)` `DataTransferProcess` | @description @type | – | @name | `BwDtpDetail (root)` | `bw_dtp_settings.definition` | existing (3/3) |
| `admissibleAttributes` `AdmissibleAttribute` | – | – | @attribute value | `BwDtpDetail.admissible_attributes` | `bw_dtp_settings.definition` `$.admissible_attributes` | schema-full |
| `dtpExecution` `DtpExecution` | – | @background @simulation @synchronous | – | `BwDtpDetail.dtp_execution` | `bw_dtp_settings.definition` `$.dtp_execution` | existing (3/3) |
| `errorHandling` `ErrorHandling` | – | @dtisRecords @numberOfErrorsPerPackage @requestHandling @trackRecords | – | `BwDtpDetail.error_handling` | `bw_dtp_settings.definition` `$.error_handling` | existing (1/4) |
| `execution` `Execution` | – | @automaticallyRepeatRedRequestsInProcessChain @overallStatusOfRequest @processingMode @technicalRequestStatus | – | `BwDtpDetail.execution` | `bw_dtp_settings.definition` `$.execution` | existing (1/4) |
| `extractionSettings` `ExtractionSettings` | – | @allowedExtractionModes @deltaSettingStatus @extractionMode @packageSize @parallelExtraction | – | `BwDtpDetail.extraction_settings` | `bw_dtp_settings.definition` `$.extraction_settings` | existing (2/5) |
| `generalInformation` `GeneralInformation` | – | – | @errorProgram @filterProgram @hapProgram | `BwDtpDetail.general_information` | `bw_dtp_settings.definition` `$.general_information` | schema-full |
| `requestSelection` `RequestSelection` | – | @deltaInitWithoutData @extractAllGreenRequests @getAllNewDataRequestByRequest @onlyGetDeltaOnce @onlyRetrieveLastRequest @retrieveUntilNoMoreNewData | – | `BwDtpDetail.request_selection` | `bw_dtp_settings.definition` `$.request_selection` | existing (1/6) |
| `runtimeProperties` `RuntimeProperties` | – | @levelOfDetail | – | `BwDtpDetail.runtime_properties` | `bw_dtp_settings.definition` `$.runtime_properties` | schema-full |
| `source` `TlogoObject` | – | – | @description @name @reference @tlogo | `BwDtpDetail.source` | `bw_dtp_settings.definition` `$.source` | existing (2/4) |
| `source` `DTPObject` | – | – | @type | `BwDtpDetail.source` | `bw_dtp_settings.definition` `$.source` | existing (1/1) |
| `target` `TlogoObject` | – | – | @description @name @reference @tlogo | `BwDtpDetail.target` | `bw_dtp_settings.definition` `$.target` | existing (2/4) |
| `target` `DTPObject` | – | – | @type | `BwDtpDetail.target` | `bw_dtp_settings.definition` `$.target` | existing (1/1) |
| `errorHandling/errorDtp` `TlogoObject` | – | – | @description @name @reference @tlogo | `BwDtpDetail.error_handling.error_dtp` | `bw_dtp_settings.definition` `$.error_handling.error_dtp` | schema-full |
| `errorHandling/errorDtp` `DTPObject` | – | – | @type | `BwDtpDetail.error_handling.error_dtp` | `bw_dtp_settings.definition` `$.error_handling.error_dtp` | schema-full |
| `execution/sapHANAExecution` `SAPHANAExecution` | – | – | @allowed @selected | `BwDtpDetail.execution.sap_hanaexecution` | `bw_dtp_settings.definition` `$.execution.sap_hanaexecution` | schema-full |
| `filter/fields` `FilterField` | @field @filterSelection @name @selected @selectionType | @classNameM @description @dtaName @f4Mode @infoObjectType @methodNameM | – | `BwDtpDetail.filter.fields` | `bw_dtp_settings.definition` `$.filter.fields` | existing (6/11) |
| `filter` `Filter` | – | – | globalRoutineCode | `BwDtpDetail.filter` | `bw_dtp_settings.definition` `$.filter` | schema-full |
| `generalInformation/texts` `Texts` | – | – | @language @longText @shortText | `BwDtpDetail.general_information.texts` | `bw_dtp_settings.definition` `$.general_information.texts` | schema-full |
| `overview/object` `TlogoObject` | – | – | @description @name @reference @tlogo | `BwDtpDetail.overview.object` | `bw_dtp_settings.definition` `$.overview.object` | schema-full |
| `overview/object` `DTPObject` | – | – | @type | `BwDtpDetail.overview.object` | `bw_dtp_settings.definition` `$.overview.object` | schema-full |
| `programFlow/node` `ProgramFlowNode` | – | – | @icon @node @parent @text | `BwDtpDetail.program_flow.node` | `bw_dtp_settings.definition` `$.program_flow.node` | existing (1/4) |
| `runtimeProperties/batchManager` `BatchManager` | – | – | @batchClass @parallelProcesses @serverName @serverType | `BwDtpDetail.runtime_properties.batch_manager` | `bw_dtp_settings.definition` `$.runtime_properties.batch_manager` | schema-full |
| `runtimeProperties/requestStatus` `RequestStatus` | – | – | @deleted @green | `BwDtpDetail.runtime_properties.request_status` | `bw_dtp_settings.definition` `$.runtime_properties.request_status` | schema-full |
| `runtimeProperties/timeInterval` `TimeInterval` | – | – | @interval @unit | `BwDtpDetail.runtime_properties.time_interval` | `bw_dtp_settings.definition` `$.runtime_properties.time_interval` | schema-full |
| `semanticGroup/groupField` `SemanticGroupField` | – | – | @description @field @infoObjectType @keyField @name @reference | `BwDtpDetail.semantic_group.group_field` | `bw_dtp_settings.definition` `$.semantic_group.group_field` | schema-full |
| `usageInProcessChains/processChain` `TlogoObject` | – | – | @description @name @reference @tlogo | `BwDtpDetail.usage_in_process_chains.process_chain` | `bw_dtp_settings.definition` `$.usage_in_process_chains.process_chain` | schema-full |
| `usageInProcessChains/processChain` `DTPObject` | – | – | @type | `BwDtpDetail.usage_in_process_chains.process_chain` | `bw_dtp_settings.definition` `$.usage_in_process_chains.process_chain` | schema-full |
| `filter/fields/infoObject` `TlogoObject` | – | – | @description @name @reference @tlogo | `BwDtpDetail.filter.fields.info_object` | `bw_dtp_settings.definition` `$.filter.fields.info_object` | schema-full |
| `filter/fields/infoObject` `DTPObject` | – | – | @type | `BwDtpDetail.filter.fields.info_object` | `bw_dtp_settings.definition` `$.filter.fields.info_object` | schema-full |
| `filter/fields/operators` `ComparisonOperator` | – | – | @excluding @including @operator | `BwDtpDetail.filter.fields.operators` | `bw_dtp_settings.definition` `$.filter.fields.operators` | schema-full |
| `filter/fields/selection` `Selection` | @excluding @operator | – | – | `BwDtpDetail.filter.fields.selection` | `bw_dtp_settings.definition` `$.filter.fields.selection` | existing (2/2) |
| `filter/fields/variable` `Variable` | – | – | @description @name @periv | `BwDtpDetail.filter.fields.variable` | `bw_dtp_settings.definition` `$.filter.fields.variable` | schema-full |
| `generalInformation/tlogoProperties` `BwEntityProperties` | – | – | applicationComponent contentState infoArea objectStatus objectVersion | `BwDtpDetail.general_information.tlogo_properties` | `bw_dtp_settings.definition` `$.general_information.tlogo_properties` | schema-full |
| `overview/object/compositeProvider` `SourceCompositeProvider` | – | – | @currencyConversion @keyDateForMasterData @suppressDatabaseAggregation @useAggregates @virtualProvidersAvailable | `BwDtpDetail.overview.object.composite_provider` | `bw_dtp_settings.definition` `$.overview.object.composite_provider` | schema-full |
| `overview/object/dataSource` `SourceDataSource` | – | – | @dataSource @packagingInformationAvailable @reqCloseHours @reqMaxNumberDPs @setDontResetSubscr @type | `BwDtpDetail.overview.object.data_source` | `bw_dtp_settings.definition` `$.overview.object.data_source` | existing (2/6) |
| `overview/object/dataStoreObject` `SourceDataStoreObject` | – | – | @cubeLike @keyDateForMasterData @suppressDatabaseAggregation | `BwDtpDetail.overview.object.data_store_object` | `bw_dtp_settings.definition` `$.overview.object.data_store_object` | schema-full |
| `runtimeProperties/temporaryStorage/storage` `TemporaryStorageStep` | – | – | @description @selectable @selected @substep @type | `BwDtpDetail.runtime_properties.temporary_storage.storage` | `bw_dtp_settings.definition` `$.runtime_properties.temporary_storage.storage` | schema-full |
| `filter/fields/routine` `Routine` | – | – | code | `BwDtpDetail.filter.fields.routine` | `bw_dtp_settings.definition` `$.filter.fields.routine` | schema-full |
| `filter/fields/selection/high` `SelectionValue` | – | – | @description @value | `BwDtpDetail.filter.fields.selection.high` | `bw_dtp_settings.definition` `$.filter.fields.selection.high` | schema-full |
| `filter/fields/selection/low` `SelectionValue` | – | – | @description @value | `BwDtpDetail.filter.fields.selection.low` | `bw_dtp_settings.definition` `$.filter.fields.selection.low` | schema-full |
| `overview/object/dataSource/adapter` `ExtractorODP` | – | – | @applicationComponent @contentVersion @contextDescription @delta @displayName @realtime @semantics | `BwDtpDetail.overview.object.data_source.adapter` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter` | schema-full |
| `overview/object/dataSource/adapter` `Adapter` | – | – | @category @currentlyUsed @name | `BwDtpDetail.overview.object.data_source.adapter` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter` | schema-full |
| `overview/object/dataSource/adapter` `ConverterASCII` | – | – | @codepage @offsetsForProposal | `BwDtpDetail.overview.object.data_source.adapter` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter` | schema-full |
| `overview/object/dataSource/adapter` `ConverterASCIIHIER` | – | – | @codepage @file @flexibleHierarchy @hierarchyID @infoObjectName @intervalsPermitted @nodenameLength @reverseSign @sortedHierarchy @timeDependent @versionDependent | `BwDtpDetail.overview.object.data_source.adapter` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter` | schema-full |
| `overview/object/dataSource/adapter` `ExtractorFile` | – | – | @codepage @codepageDescription @defaultSetting @endian @replacementCharacter @systemCodepage @systemCodepageDescription | `BwDtpDetail.overview.object.data_source.adapter` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter` | schema-full |
| `overview/object/dataSource/adapter` `ConverterCSVHIER` | – | – | @dataSeparator @escapeCharacter | `BwDtpDetail.overview.object.data_source.adapter` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter` | schema-full |
| `overview/object/dataSource/adapter` `ConverterCSVFL` | – | – | @dataSeparator @escapeCharacter | `BwDtpDetail.overview.object.data_source.adapter` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter` | schema-full |
| `overview/object/dataSource/adapter` `ExtractorHANA` | – | – | @database @entityType @filterCondition @filterPossible @hanaType @insertPossible @insertSet @pathPrefix @pathSuffix @remoteSource @schema @sdiAdapter @upsertPossible @upsertSet | `BwDtpDetail.overview.object.data_source.adapter` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter` | schema-full |
| `overview/object/dataSource/adapter` `ExtractorFileExcel` | – | – | @excelSheet | `BwDtpDetail.overview.object.data_source.adapter` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter` | schema-full |
| `overview/object/dataSource/adapter` `Extractor` | – | – | @externalObject | `BwDtpDetail.overview.object.data_source.adapter` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter` | schema-full |
| `overview/object/dataSource/adapter` `ExtractorFileBase` | – | – | @fileContent @ignoreLines @recordsForProposal | `BwDtpDetail.overview.object.data_source.adapter` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter` | schema-full |
| `overview/object/dataSource/adapter` `ExtractorWEBS` | – | – | @fixddic @fixobjnm @profile | `BwDtpDetail.overview.object.data_source.adapter` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter` | schema-full |
| `overview/object/dataSource/adapter` `ExtractorDBC` | – | – | @objSchema @objType | `BwDtpDetail.overview.object.data_source.adapter` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter` | schema-full |
| `overview/object/dataSource/hierarchyHeader` `DataSourceHierarchyHeader` | – | – | @description @id | `BwDtpDetail.overview.object.data_source.hierarchy_header` | `bw_dtp_settings.definition` `$.overview.object.data_source.hierarchy_header` | schema-full |
| `overview/object/dataSource/sourceSystem` `TlogoObject` | – | – | @description @name @reference @tlogo | `BwDtpDetail.overview.object.data_source.source_system` | `bw_dtp_settings.definition` `$.overview.object.data_source.source_system` | schema-full |
| `overview/object/dataSource/sourceSystem` `DTPObject` | – | – | @type | `BwDtpDetail.overview.object.data_source.source_system` | `bw_dtp_settings.definition` `$.overview.object.data_source.source_system` | schema-full |
| `overview/object/dataStoreObject/deltaInit` `SourceDeltaInit` | – | – | @archive | `BwDtpDetail.overview.object.data_store_object.delta_init` | `bw_dtp_settings.definition` `$.overview.object.data_store_object.delta_init` | schema-full |
| `overview/object/dataSource/adapter/fileRoutine` `FileRoutine` | – | – | @routineName globalCodeLine routineCodeLine | `BwDtpDetail.overview.object.data_source.adapter.file_routine` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter.file_routine` | schema-full |
| `overview/object/dataSource/adapter/genericProperty` `GenericProperty` | – | – | @attribute @value | `BwDtpDetail.overview.object.data_source.adapter.generic_property` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter.generic_property` | schema-full |
| `overview/object/dataSource/adapter/segmentMapping` `AdapterSegMapBOBJ` | – | – | @ID @externalID | `BwDtpDetail.overview.object.data_source.adapter.segment_mapping` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter.segment_mapping` | schema-full |
| `overview/object/dataSource/adapter/segmentMapping` `AdapterSegMap` | – | – | @ID @externalID | `BwDtpDetail.overview.object.data_source.adapter.segment_mapping` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter.segment_mapping` | schema-full |
| `overview/object/dataSource/adapter/segmentMapping` `AdapterSegMapHANA` | – | – | @ID @externalID | `BwDtpDetail.overview.object.data_source.adapter.segment_mapping` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter.segment_mapping` | schema-full |
| `overview/object/dataSource/adapter/segmentMapping` `AdapterSegMapODP` | – | – | @ID @externalID | `BwDtpDetail.overview.object.data_source.adapter.segment_mapping` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter.segment_mapping` | schema-full |
| `overview/object/dataSource/sourceSystem/dataStoreObject` `TargetDataStoreObject` | – | – | @historicalTransactions @referentialIntegrity @triggerDatabaseMerge | `BwDtpDetail.overview.object.data_source.source_system.data_store_object` | `bw_dtp_settings.definition` `$.overview.object.data_source.source_system.data_store_object` | schema-full |
| `overview/object/dataSource/sourceSystem/infoObjectHierarchy` `TargetInfoObjectHierarchies` | – | – | @activateHierarchy @hierarchyName @updateMode | `BwDtpDetail.overview.object.data_source.source_system.info_object_hierarchy` | `bw_dtp_settings.definition` `$.overview.object.data_source.source_system.info_object_hierarchy` | schema-full |
| `overview/object/dataSource/sourceSystem/infoObjectMasterData` `TargetInfoObjectMasterData` | – | – | @handleDuplicateRecords @newRecordsOnly @referentialIntegrity | `BwDtpDetail.overview.object.data_source.source_system.info_object_master_data` | `bw_dtp_settings.definition` `$.overview.object.data_source.source_system.info_object_master_data` | schema-full |
| `overview/object/dataSource/sourceSystem/infoObjectXXL` `TargetXXLInfoObject` | – | – | @handleDuplicateRecords | `BwDtpDetail.overview.object.data_source.source_system.info_object_xxl` | `bw_dtp_settings.definition` `$.overview.object.data_source.source_system.info_object_xxl` | schema-full |
| `overview/object/dataSource/sourceSystem/openHubDestination` `TargetOpenHubDestination` | – | – | @dummy @requestStateSetExternally | `BwDtpDetail.overview.object.data_source.source_system.open_hub_destination` | `bw_dtp_settings.definition` `$.overview.object.data_source.source_system.open_hub_destination` | schema-full |
| `overview/object/dataSource/adapter/admissibleAttributes` `AdmissibleAttributes` | – | – | delta directAccess duplicateRecords genericDelta initWithoutData openingBalance realtime zeroDowntime | `BwDtpDetail.overview.object.data_source.adapter.admissible_attributes` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter.admissible_attributes` | schema-full |
| `overview/object/dataSource/adapter/segmentMapping/artefactHANA` `ArtefactHANA` | – | – | @category @name @semantics @status @type | `BwDtpDetail.overview.object.data_source.adapter.segment_mapping.artefact_hana` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter.segment_mapping.artefact_hana` | schema-full |
| `overview/object/dataSource/adapter/segmentMapping/fieldMapping` `AdapterFieldMap` | – | – | @datasourceField @externalField | `BwDtpDetail.overview.object.data_source.adapter.segment_mapping.field_mapping` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter.segment_mapping.field_mapping` | schema-full |
| `overview/object/dataSource/adapter/segmentMapping/fieldMapping` `AdapterFieldMapBOBJ` | – | – | @decimals @externalType @length @posit @sapType @transfer | `BwDtpDetail.overview.object.data_source.adapter.segment_mapping.field_mapping` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter.segment_mapping.field_mapping` | schema-full |
| `overview/object/dataSource/adapter/segmentMapping/fieldMapping` `AdapterFieldMapODP` | – | – | @decimals @deltaField @description @length @selectionBetween @selectionEqual @selectionMandatory @selectionNonDefault @selectionOnly @selectionPattern @transfer @transferNonDefault @type | `BwDtpDetail.overview.object.data_source.adapter.segment_mapping.field_mapping` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter.segment_mapping.field_mapping` | schema-full |
| `overview/object/dataSource/adapter/segmentMapping/fieldMapping` `AdapterFieldMapHANA` | – | – | @description @inversion @keyfield @keyfigure @keyfigurePossible @length @nullable @partitioning @partitioningPossible @reference @scale @type | `BwDtpDetail.overview.object.data_source.adapter.segment_mapping.field_mapping` | `bw_dtp_settings.definition` `$.overview.object.data_source.adapter.segment_mapping.field_mapping` | schema-full |

</details>

### 8.5 `catalog sync`: a real unchanged count

Today `process_item` in `src/adt/catalog_sync.cpp` counts every entity that is already stored as `changed`.
`UpsertEntitiesAndFields` then deletes and inserts it again with its fields, `bw_*` rows and edges.

- **Content hash.** A new `CatalogContentHash(const CatalogEntity&, fields, bw rows, owned edges)` goes in
  `src/adt/catalog_hash.cpp`. It reuses `Sha256Hex` from `catalog_ids.cpp`, which moves to a small shared
  header.
  - **Input.** The input is canonical JSON: keys sorted (`nlohmann::json` sorts them), fields sorted by id,
    `bw_*` rows by table and ordinal, and edges by (type, target). Its first element is a hash format version
    (`"h1"`).
  - **Excluded.** `extracted_at`, `built_at`, the sync run id, and all `biz_*` and annotation-overlay values.
    Those are curated in the catalog, not read from SAP, and they survive an upsert anyway.
  - **Order.** The hash is computed after `KeepStoredDetails`, so it describes what would be stored, including
    the details kept from the last full read.
  - **New readers.** A reader that learns a new member changes the `definition` JSON, so the hash differs and the
    object is written once more. This needs no special case.
- **Storage.**
  - `entities` gets `content_hash VARCHAR` and `sync_runs` gets `unchanged INTEGER DEFAULT 0`, both in the
    schema v4 migration of §8.3. Rows from v3 have no hash, so the first v4 sync writes them all once.
  - `ICatalogStore` gets `GetContentHashes(const std::vector<EntityId>&) -> Result<std::map<std::string,
    std::string>, Error>`, and `UpsertEntitiesAndFields` writes the hash with the entity. `catalog build` sets it
    too, so a sync right after a build reports everything as unchanged.
- **Flow.** For each read entity:
  - not stored: `added`.
  - stored with a different (or missing) hash: write it, `changed`.
  - stored with an equal hash: do not rewrite it, `unchanged`. Only its `extracted_at` is refreshed, in one
    batched `UPDATE entities SET extracted_at = ? WHERE id IN (…)`, so "last read" stays true without deleting
    and inserting rows.

  `removed` is unchanged.
- **Summary and output.**
  - `CatalogSyncRunSummary` gets `int unchanged = 0`.
  - `changed` from now on counts real changes only. CHANGELOG notes this change of meaning.
  - CLI JSON adds `"unchanged"`. The text form is `Sync ok: +3 ~1 =250 -0 (scope: …)`, with a legend in
    `--help`.
  - MCP `catalog_sync_status` adds `unchanged` to every run, and `RecentSyncRuns` reads the column.
  - The web UI's `CatalogSyncRun` gets `unchanged`, with a default of 0 for older servers, and the sync status
    screen shows it.
- **Tests (red first)**, in `test/adt/test_catalog_sync.cpp` and `test/storage/test_duckdb_catalog_store.cpp`:
  - The same mock feed twice: the second run reports `added 0, changed 0, unchanged N`.
  - A changed description: `changed 1`.
  - A biz annotation set between the runs: still unchanged.
  - A different `extracted_at` only: unchanged, and the stored `extracted_at` is the new one.
  - A row of an unchanged entity keeps its DuckDB `rowid`, which proves it was not rewritten.
  - The migration from v3 adds both columns, keeps the data, and the first sync after it reports `changed`.
  - Hash stability: field order and JSON key order do not change the hash.

### 8.6 Web UI

The web UI is the Lit component kit `packages/erpl-adt-ui`. `make ui` builds it, its web build is embedded with
CMakeRC, and `erpl-adt catalog webui` serves it (`McpHttpServer` with `serve_webui`). It reads everything through MCP
JSON-RPC over HTTP. `catalog_get` already returns the `bw` block (`CatalogBwToJson`). **No server change is
needed**, only the client.

- **Model.**
  - The TypeScript catalog entity keeps `bw` from the payload.
  - Read-only views parse it tolerantly: unknown keys are ignored, and missing keys give `null`.
    - InfoObject, from `bw.infoobject`: `aggregation`, `exception_aggregation`, `exception_ref_iobj`,
      `unit_iobj`, `fixed_unit`, `fixed_currency`, `decimals`, `inventory_type`, `inflow_iobj`, `outflow_iobj`,
      `value_change_iobj`, `stock_coverage`, master data, text and hierarchy flags, `compounding`, `attributes`.
    - ADSO settings, from `bw.adso_settings`: `model_type` and the flags.
    - CompositeProvider, from `bw.hcpr_settings`, `hcpr_nodes`, `hcpr_inputs` and `hcpr_mappings`.
    - Transformation, from `bw.trfn_rules` and `trfn_routines`.
    - `schema_complete`, from `bw.schema_complete`, and `unknown_parts`.
- **View.** The entity page gets a **BW** part, only when the entity has a `bw` block. It has one section per
  block that is present:
  - **InfoObject**:
    - key figure: aggregation, exception aggregation with its reference characteristic, unit or fixed
      unit/currency, decimals;
    - non-cumulative: inflow, outflow or value change, plus stock coverage;
    - characteristic: compounding, attributes (time-dependent, navigation), master data, texts and hierarchies.
  - **ADSO**: model type plus the settings as label/value rows.
  - **CompositeProvider**: nodes (union/join, with their joins), then inputs per node (provider, type, alias),
    then a mapping table (target ← source or constant) with a filter field.
  - **Transformation**: a rule table (target ← source, rule type, formula, constant or lookup) and the routines
    (kind, class/method, with the ABAP source in a collapsible monospace block when it was read).
  - If `schemaComplete == false`, the page shows a warning: "This object has parts this erpl-adt version does not
    know", listing the unknown parts.
- **Fields.** The field annotations already carry `exception_aggregation` and `non_cumulative`. The field table
  shows them as pills next to the aggregation (`EXC: LAST by 0CALDAY`, `non-cumulative`).
- **Tests.** In `packages/erpl-adt-ui/test`, red first:
  - Parsing with and without `bw`, including unknown keys.
  - Component tests: a KYF entity shows aggregation, exception aggregation and units; an HCPR shows inputs and
    mappings; a TRFN shows rules; an entity without `bw` has no BW part; `schema_complete: false` shows the warning.
  - Sync status shows `unchanged`, and a run without the key shows 0.

  `scripts/ci/webui_smoke.py` gets one assertion: `catalog_get` for an InfoObject in the
  smoke catalog contains `bw.infoobject`.
- **§7 deviation.** The first bullet ("The web UI does not show the `bw` block yet") is removed when this ships.

### 8.7 Slice plan (TDD, one Sonnet agent per slice)

Every slice starts with a test that fails for the right reason, then the smallest change that makes it pass, and
then `make test` stays green (`-j 20` at most). Each slice is one commit. A slice is at most about one schema class
group, so a reviewer can check it against its table in §8.4.

| # | Slice | Failing test first | Done when |
|---|---|---|---|
| 0 | Coverage ratchet | `test/adt/test_bw_schema_coverage.cpp`: for each `schema/*_full.xml`, run the reader, and for each path in its `*_coverage.tsv` check that the expected JSON path exists. Status `member` must hold; `raw`/`lost` are the allowlist. | Test green on today's code. From now on, each slice flips rows to `member` and the TSV is the record. A row may never go back. |
| 0b | ST check | – | Done while writing this section (§8.1). The ST-derived documents are `schema/{hcpr,rsds,adso_st,iobj_st_cha,iobj_st_kyf,iobj_st_uni,iobj_st_tim}_full.xml`, each with its `*_coverage.tsv`. Slice 0 runs them like the others. |
| 1 | Unknown parts + flag | Fixture with an invented element and attribute, `unknown_parts` set, `schema_complete:false` in JSON, catalog annotation, sync warning. | §8.3 policy works for all 7 readers (shared helper in `bw_element.cpp`). |
| 2 | `definition` column, schema v4 | Store test: v3 DB migrates, `definition` round-trips JSON for each `bw_*` table. | Every `bw_*` writer fills `definition` with its `…ToJson`. |
| E1–E3 | Shared element (`BwElementDetail`) | Coverage rows of `element/*` in ADSO/HCPR/RSDS/TRFN. | E1 `inlineType`, texts. E2 `localProperties`, navigation attributes. E3 `Parameter`, `restriction`, `consumptionViewProperties`. |
| I1–I6 | IOBJ | Coverage rows per group. | I1 root attributes of all 5 classes. I2 `textProperties`, `masterDataProperties`, DDIC tables. I3 `hierarchyProperties`, `masterDataAccess`, routines. I4 `attributeN` options. I5 `runtimeProperties`, `queryFilterValue`, `bexMap`, `hanaAttributeMapping`, `elimination`. I6 KYF/UNI/XXL options (`highPrecision`, `semantics`, `unitType`, `mimeType`, `numberRangeObject`). |
| A1–A3 | ADSO | Coverage rows. | A1 root flags as members. A2 `tables`, `dimension`, `dataStoreIndex`, `partitioningCriteria`. A3 `semanticGroup`, `template`, `elementInitialization`, `chaConst`, `pushURI`, `anonymizationRule`. |
| H1–H3 | HCPR | Coverage rows. | H1 root and runtime properties. H2 inputs (runtime props, temporal). H3 join cardinality, join type, constant mapping options. |
| Q1–Q6 | Query | Coverage rows per media type. | Q1 component header (`Component`, `Query`). Q2 dimensions and axes. Q3 members, calculations, conversions. Q4 cells, conditions, exceptions. Q5 variables (BRF+, processing types). Q6 filter and structure specifics. |
| R1–R3 | RSDS | Coverage rows. | R1 root, delta, conversion, generic delta. R2 field properties. R3 adapter/extractor/converter variants. |
| T0–T2 | TRFN | T0 spec text only. | T0 §21.4 gains the gaps of §8.2. T1 rule/group/step options. T2 `bw_trfn_settings` and `bw_trfn_fields`. |
| D0–D3 | DTP | D0 spec text only. | D0 §21.5 gains source/target variants. D1 settings blocks. D2 source/target variants. D3 program flow, temporary storage, filter routine reference. |
| S1–S3 | Sync unchanged | §8.5 tests. | S1 `CatalogContentHash` and its stability tests. S2 store column plus `GetContentHashes`, with the skip and the `extracted_at` refresh. S3 summary, CLI, MCP, CHANGELOG. |
| W1–W4 | Web UI | §8.6 tests. | W1 models and `fromJson`. W2 BW tab with the InfoObject card and the Fields chips. W3 ADSO, HCPR and TRFN cards. W4 sync `unchanged`, the smoke assertion and the §7 update. |

Order: 0, 1, 2, then E before I/A/H/R/T (they use the element). Q, D, S and W are independent of each other and can
run in parallel worktrees. An agent-crew review runs after 2, after the last reader slice, and at the end.

### 8.8 What can only be tested on fixtures

- **TRFN, DTP and RSDS**: A4H on SAP_BW 7.5x serves no such document (§7). All of slices T, D and R are
  fixture-only, against the hand-written `bw_object_*` files and the generated `schema/{trfn,dtpa,rsds}_full.xml`.
- **HCPR join nodes and constant mappings**, as in §7. Unions stay live-tested.
- **All rows marked `schema-full`** in §8.4. These are options that none of the live captures uses. Examples are
  IOBJ `runtimeProperties`, `anonymizationRule` and `elimination`; ADSO partitioning, semantic groups and
  templates; query cells, conditions, exceptions and BRF+ variables. Their tests run on the generated document,
  whose values are placeholders. A live test would need objects with these options on A4H, and this work only
  reads.
- **The incomplete flag**: it can only be tested with an invented element, because no real release adds one.
- **Query, TRFN and DTP options**: A4H has no ST for these documents. Their schema is the EMF model only, so
  a name that the backend writes but the model lacks can only show up in a live capture. Slice 1 makes such a name
  visible as an unknown part.

Live tests (`test/integration_py/test_75_bw_rich_metadata.py`) grow only by assertions on objects that A4H has:
`0D_NW_DEMO`, `0RSFC_AE_DEMO`, the SAP InfoObjects in §7, and the sync twice → `unchanged` check.

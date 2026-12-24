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
| `bw_trfn_routines` | TRFN × routine | kind start/end/expert/field, class, method, abap_source |
| `bw_dtp_settings` / `bw_dtp_filters` | DTP / DTP × filter | request selection & delta mode, extraction/execution/error handling (JSON), semantic groups; field, low, high, op, excluding |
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

New edge kinds (with `detail_json`): `uses_iobj`, `compounding`, `attribute`, `unit_of`, `noncumulative_flow`, `exception_ref`, `stock_coverage`, `reference`, `hcpr_input` (+ field_mapping), `trfn_lookup`.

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
| `catalog get/search`, MCP `catalog_get`, web UI | corrected generic fields; `get` adds a `bw` block from the bw_* tables (not in the web UI, see §7) |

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
the fetching of routine ABAP source. CompositeProvider **join** nodes and constant mappings are fixture-only too
(shape taken from the backend classes); unions are tested live.

Different from the plan above:

- The web UI does not show the `bw` block yet (§3.5): it shows the corrected generic fields only. `catalog get`
  and the MCP `catalog_get` tool return the block.
- Temporary ADSOs are named `ZERM<5>` (ADSO names have at most 9 characters), in an InfoArea `ZERA<5>` the test
  creates, so `catalog build` covers exactly them.
- Live catalog assertions use `0D_NW_DEMO` and `0RSFC_AE_DEMO`; only the latter has non-cumulative key figures,
  exception aggregation and stock coverage.
- `catalog sync` additionally removes referenced InfoObjects nothing refers to any more.
- `changed` in a sync summary still counts every stored entity that was written again, as before; there is no
  comparison of contents.

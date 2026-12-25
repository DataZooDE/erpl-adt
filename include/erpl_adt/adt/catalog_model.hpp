#pragma once

#include <erpl_adt/core/catalog_types.hpp>

#include <nlohmann/json.hpp>

#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace erpl_adt {

// How much of an object a feed knows. Not stored: whoever writes the feed into a
// store decides with it which stored details stay (see CatalogSync). Best first.
enum class CatalogDetail {
    Full,           // everything was read: it replaces what is stored
    FieldsMissing,  // some fields were not looked up: the stored ones stay
    None,           // the definition could not be read: all stored details stay
    Reference,      // only mentioned by another object: never replaces a stored entity
};

// ---------------------------------------------------------------------------
// BW behaviour that the generic entity/field/edge shape cannot hold: rows of the
// store's bw_* tables. `values` maps column name to value; the store adds
// entity_id and rejects an unknown table or column and a value of the wrong type.
// ---------------------------------------------------------------------------
struct CatalogBwRow {
    std::string table;  // e.g. "bw_adso_settings"
    nlohmann::json values;
};

struct CatalogBwDetail {
    std::vector<CatalogBwRow> rows;
};

// ---------------------------------------------------------------------------
// CatalogEntity — one row of the unified cross-domain catalog (Catalog Feed
// v1 §4.1). `id` is derived via DeriveEntityId (adt/catalog_ids.hpp) and is
// stable across builds for an unchanged object.
// ---------------------------------------------------------------------------
struct CatalogEntity {
    explicit CatalogEntity(EntityId entity_id) : id(std::move(entity_id)) {}

    EntityId id;
    std::string system_sid;
    CatalogDomain domain = CatalogDomain::Abap;
    std::string object_type;       // e.g. "TABL", "DDLS", "CLAS", "ADSO", "Query"
    std::optional<std::string> object_subtype;  // BW only today: REP/VAR/CKF/RKF/FILT/STR
    std::string technical_name;
    std::string display_name;      // curated label if present, else technical_name
    // The scope the object was listed in: its ABAP package, or the infoarea that
    // was synced. Empty for a reference, which no scope listed. An object is
    // removed only by a sync that lists this scope completely.
    std::optional<std::string> package_or_infoarea;
    std::optional<std::string> abap_package;  // BW objects, when known
    std::optional<std::string> created_by;
    std::optional<std::string> changed_by;
    std::optional<std::string> changed_at;
    std::optional<std::string> source_table;  // CDS: the view's FROM/projection-on target

    // Business overlay (nullable = uncurated) — populated by catalog_overlay.
    std::optional<std::string> biz_definition;
    std::optional<std::string> biz_owner;
    std::optional<std::string> biz_lob;
    std::optional<std::string> biz_confidentiality;
    std::optional<std::string> biz_curated_by;
    std::optional<std::string> biz_curated_at;

    std::string extracted_at;      // provenance
    std::string raw_json;          // full source payload, for drill-down (may be empty)

    CatalogDetail detail = CatalogDetail::Full;

    // Set when a BW definition was read: it replaces the stored rows.
    std::optional<CatalogBwDetail> bw{};

    // Only in a scoped export: member (listed in the scope), connector (loads
    // into it) or referenced (used by one of those).
    std::optional<std::string> scope_reason{};
};

// ---------------------------------------------------------------------------
// CatalogField — a component of an entity (DDIC field, key figure,
// characteristic, CDS exposed field/association).
// ---------------------------------------------------------------------------
struct CatalogField {
    explicit CatalogField(EntityId owning_entity_id) : entity_id(std::move(owning_entity_id)) {}

    std::string id;
    EntityId entity_id;
    std::string name;
    std::optional<std::string> role;         // key_figure | characteristic | field
    std::optional<std::string> description;  // human-readable label, when resolvable
    std::optional<std::string> data_type;
    std::optional<int> length;
    std::optional<int> decimals;
    std::optional<std::string> aggregation;  // key-figure attributes
    std::optional<std::string> unit;
    std::optional<std::string> formula;      // calculated key figure expression
    bool is_key = false;                     // DDIC: part of the table's primary key
    std::optional<int> ordinal{};            // BW provider column, set by catalog export
    std::optional<std::string> check_table;  // DDIC: foreign-key target table (also emitted as a "fk" edge)
    std::optional<std::string> fixed_values_json;   // DDIC: domain's allowed values, [{low,high,text}]
    std::optional<std::string> source_expression;   // CDS: raw pre-`as` field expression
    std::optional<std::string> annotations_json;    // CDS: raw `@...` annotation lines, ["@Foo: ..."]

    // Not stored: these attributes were not looked up, empty does not mean none.
    bool type_details_unknown = false;  // length, decimals, description
    bool fixed_values_unknown = false;
    // What a BW field takes from its InfoObject is unknown, the InfoObject was
    // not read; role_guessed: so is its role.
    bool inherited_unknown = false;
    bool role_guessed = false;
};

// An edge read from the definition of an object is owned by this, not by the
// object's id, which owns the edges of its dataflow: the two are read, and so
// replaced, independently.
inline constexpr const char* kDefinitionOwnerSuffix = "#def";

[[nodiscard]] inline std::string DefinitionOwnerId(const EntityId& id) {
    return id.Value() + kDefinitionOwnerSuffix;
}

// ---------------------------------------------------------------------------
// CatalogEdge — a relationship between two entities.
// ---------------------------------------------------------------------------
struct CatalogEdge {
    CatalogEdge(EntityId from, EntityId to) : from_id(std::move(from)), to_id(std::move(to)) {}

    std::string id;
    EntityId from_id;
    EntityId to_id;
    std::string kind;                 // lineage | where_used | contains | uses | fk | association
    // JSON array text: [{from_field,to_field}] for lineage edges — BW TRFN
    // lineage edges additionally carry per-mapping rule_type/formula/
    // constant/start_routine/end_routine/expert_routine keys when known.
    // Empty if n/a.
    std::string field_mapping_json;
    std::string resolution = "resolved";  // resolved | ambiguous | unresolved
    std::string extracted_at;
    // Edge-level (not per-field-mapping) structured detail, shape depends
    // on `kind` — e.g. association: {"cardinality":"to-many","on_condition":"..."}.
    std::optional<std::string> detail_json;
    // The entity whose definition this edge was read from; empty: from_id. A BW
    // edge can belong to its target (a DTP) or to neither end (a transformation).
    std::string owner_id;
};

// ---------------------------------------------------------------------------
// CatalogFeed — Catalog Feed v1: the full build output.
// ---------------------------------------------------------------------------
struct CatalogFeed {
    std::string schema_version = "1.0";
    std::string contract = "catalog.feed.v1";
    std::string system_sid;
    std::string built_at;
    std::vector<CatalogEntity> entities;
    std::vector<CatalogField> fields;
    std::vector<CatalogEdge> edges;
    std::vector<std::string> warnings;
    // The entities of each object type whose definition has parts this version
    // does not know (ids, as in entities).
    std::map<std::string, std::set<std::string>> unknown_parts_by_type{};
    // Only in an export: edges with an end that is not in `entities`, and, for a
    // scoped one, how many entities of the whole scope have each scope_reason.
    std::optional<std::vector<CatalogEdge>> external_edges{};
    std::map<std::string, std::size_t> scope_counts{};
    // SAP system -> entities, of a whole export of which `entities` may be one
    // page. Empty: what `entities` holds is all there is.
    std::map<std::string, std::size_t> systems{};
};

// ---------------------------------------------------------------------------
// CatalogSyncRunSummary — one row of operational sync history (sync_runs
// table), surfaced via catalog_sync_status. Populated by `catalog sync`
// (incremental sync) — a full `catalog build --db` does not record a run here.
// ---------------------------------------------------------------------------
struct CatalogSyncRunSummary {
    std::string id;
    std::string started_at;
    std::string finished_at;
    std::string mode;   // full | incremental
    std::string scope;
    int added = 0;
    int changed = 0;
    int removed = 0;
    int unchanged = 0;  // read again, and stored as read
    // ok | partial (something in scope could not be read; nothing was removed
    // there) | failed (nothing was read) | interrupted
    std::string status;
    std::vector<std::string> missing_scopes;  // SAP has no such package/infoarea
    std::vector<std::string> incomplete_scopes;  // e.g. "package:ZFOO"
    std::vector<std::string> warnings;           // what exactly was not read
};

} // namespace erpl_adt

#include <erpl_adt/storage/duckdb_catalog_store.hpp>

#include <erpl_adt/adt/catalog_hash.hpp>
#include <erpl_adt/adt/catalog_ids.hpp>
#include <erpl_adt/adt/catalog_lineage.hpp>

#include <duckdb.hpp>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdlib>
#include <map>
#include <sstream>
#include <stdexcept>
#include <unordered_set>

namespace erpl_adt {

namespace {

// 4: a `definition` column (the typed JSON) on the bw_* tables, bw_trfn_settings,
// bw_trfn_fields, bw_unknown_parts, entities.content_hash and sync_runs.unchanged,
// all additive. Rows
// stored before have no definition and no hash until the object is read again.
// 3: the bw_* tables (kBwTables), all additive.
// 2: entities.abap_package, edges.owner_id, sync_checkpoint.read_options. The
// scope of a BW object, the origin of an edge and the options of a checkpoint
// decide what a sync may delete or skip; they cannot be derived from the rest.
constexpr int kSchemaVersion = 4;

// For older files. New files have the columns from the start.
const char* kMigrationDdl = R"sql(
ALTER TABLE entities ADD COLUMN IF NOT EXISTS abap_package VARCHAR;
ALTER TABLE edges ADD COLUMN IF NOT EXISTS owner_id VARCHAR;
ALTER TABLE sync_checkpoint ADD COLUMN IF NOT EXISTS read_options VARCHAR;
ALTER TABLE entities ADD COLUMN IF NOT EXISTS content_hash VARCHAR;
ALTER TABLE sync_runs ADD COLUMN IF NOT EXISTS unchanged INTEGER DEFAULT 0;
)sql";

const char* kSchemaDdl = R"sql(
CREATE TABLE IF NOT EXISTS schema_version (
    version    INTEGER NOT NULL,
    applied_at TIMESTAMP NOT NULL
);

CREATE TABLE IF NOT EXISTS entities (
    id                  VARCHAR PRIMARY KEY,
    system_sid          VARCHAR NOT NULL,
    domain              VARCHAR NOT NULL,
    object_type         VARCHAR NOT NULL,
    object_subtype      VARCHAR,
    technical_name      VARCHAR NOT NULL,
    display_name        VARCHAR,
    package_or_infoarea VARCHAR,
    created_by          VARCHAR,
    changed_by          VARCHAR,
    changed_at          TIMESTAMP,
    biz_definition      VARCHAR,
    biz_owner           VARCHAR,
    biz_lob             VARCHAR,
    biz_confidentiality VARCHAR,
    biz_curated_by      VARCHAR,
    biz_curated_at      TIMESTAMP,
    extracted_at        TIMESTAMP NOT NULL,
    raw_json            VARCHAR,
    source_table        VARCHAR,
    abap_package        VARCHAR,
    content_hash        VARCHAR
);

CREATE TABLE IF NOT EXISTS fields (
    id            VARCHAR PRIMARY KEY,
    entity_id     VARCHAR NOT NULL,
    name          VARCHAR NOT NULL,
    role          VARCHAR,
    description   VARCHAR,
    data_type     VARCHAR,
    length        INTEGER,
    decimals      INTEGER,
    aggregation   VARCHAR,
    unit          VARCHAR,
    formula       VARCHAR,
    is_key        BOOLEAN NOT NULL DEFAULT FALSE,
    check_table   VARCHAR,
    fixed_values  VARCHAR,
    source_expr   VARCHAR,
    annotations   VARCHAR
);

CREATE TABLE IF NOT EXISTS edges (
    id            VARCHAR PRIMARY KEY,
    from_id       VARCHAR NOT NULL,
    to_id         VARCHAR NOT NULL,
    kind          VARCHAR NOT NULL,
    field_mapping VARCHAR,
    resolution    VARCHAR NOT NULL DEFAULT 'resolved',
    extracted_at  TIMESTAMP NOT NULL,
    detail        VARCHAR,
    owner_id      VARCHAR
);

CREATE TABLE IF NOT EXISTS sync_runs (
    id            VARCHAR PRIMARY KEY,
    started_at    TIMESTAMP,
    finished_at   TIMESTAMP,
    mode          VARCHAR,
    scope         VARCHAR,
    added         INTEGER,
    changed       INTEGER,
    removed       INTEGER,
    status        VARCHAR,
    manifest_json VARCHAR,
    unchanged     INTEGER DEFAULT 0
);

-- At most one row: the currently in-progress/interrupted/completed
-- CatalogSync checkpoint. A fresh (non-resumed) sync deletes and
-- re-inserts this row; packages/infoareas are JSON array text.
CREATE TABLE IF NOT EXISTS sync_checkpoint (
    sid        VARCHAR NOT NULL,
    packages   VARCHAR NOT NULL,
    infoareas  VARCHAR NOT NULL,
    status     VARCHAR NOT NULL,
    reason     VARCHAR,
    started_at TIMESTAMP NOT NULL,
    updated_at TIMESTAMP NOT NULL,
    read_options VARCHAR
);

CREATE TABLE IF NOT EXISTS sync_checkpoint_items (
    kind         VARCHAR NOT NULL,
    name         VARCHAR NOT NULL,
    entities     INTEGER,
    fields       INTEGER,
    completed_at TIMESTAMP NOT NULL,
    PRIMARY KEY (kind, name)
);
)sql";

// Fixed to match GeminiEmbeddingProvider::Dimensions() (text-embedding-004).
constexpr int kEmbeddingDimensions = 768;

Error MakeStoreError(const std::string& operation, const std::string& message) {
    return Error{operation, "", std::nullopt, message, std::nullopt, ErrorCategory::Internal};
}

void AppendOptString(duckdb::Appender& app, const std::optional<std::string>& value) {
    if (value.has_value()) {
        app.Append<const char*>(value->c_str());
    } else {
        app.Append<std::nullptr_t>(nullptr);
    }
}

void AppendOptInt(duckdb::Appender& app, const std::optional<int>& value) {
    if (value.has_value()) {
        app.Append<int32_t>(*value);
    } else {
        app.Append<std::nullptr_t>(nullptr);
    }
}

std::string ValueToStringOrEmpty(const duckdb::Value& v) {
    return v.IsNull() ? std::string() : v.ToString();
}

std::optional<std::string> ValueToOptString(const duckdb::Value& v) {
    if (v.IsNull()) return std::nullopt;
    return v.ToString();
}

std::optional<int> ValueToOptInt(const duckdb::Value& v) {
    if (v.IsNull()) return std::nullopt;
    return v.GetValue<int32_t>();
}

// ---------------------------------------------------------------------------
// The bw_* tables: how BW objects behave. All are keyed by entity_id; this list
// is the only place that names their columns.
// ---------------------------------------------------------------------------
enum class ColumnType { Text, Int, Bool, Json };

struct BwColumn {
    const char* name;
    ColumnType type;
};

struct BwTable {
    const char* name;
    std::vector<BwColumn> columns;  // without entity_id
};

// Every table with one row per object or element holds it as typed JSON, too.
std::vector<BwTable> WithDefinition(std::vector<BwTable> tables) {
    for (auto& table : tables) {
        const std::string_view name = table.name;
        if (name == "bw_raw" || name == "bw_unknown_parts") continue;
        table.columns.push_back({"definition", ColumnType::Json});
    }
    return tables;
}

const std::vector<BwTable>& BwTables() {
    constexpr auto T = ColumnType::Text;
    constexpr auto I = ColumnType::Int;
    constexpr auto B = ColumnType::Bool;
    constexpr auto J = ColumnType::Json;
    // What a field of an InfoProvider, and of a transformation's structures, holds.
    const std::vector<BwColumn> element_columns = {
        {"ordinal", I}, {"name", T}, {"info_object", T}, {"description", T}, {"role", T},
        {"is_key", B}, {"aggregation", T}, {"unit_element", T}, {"fixed_unit", T},
        {"fixed_currency", T}, {"data_type", T}, {"length", I}, {"precision", I},
        {"scale", I}, {"decimals", I}, {"dimension", T}, {"conversion_routine", T},
        {"base_iobj", T}, {"time_dependent", B}, {"non_cumulative", B},
        {"nav_attribute_of", T}, {"alias", T}, {"compounding", J}, {"extra", J}};
    auto trfn_columns = element_columns;
    trfn_columns.insert(trfn_columns.begin(), {"side", T});
    static const std::vector<BwTable> tables = WithDefinition({
        {"bw_infoobjects",
         {{"iobj_type", T}, {"subtype", T}, {"data_type", T}, {"length", I}, {"precision", I},
          {"scale", I}, {"output_length", I}, {"conversion_routine", T}, {"field_name", T},
          {"data_element", T}, {"reference_iobj", T}, {"keyfigure_type", T}, {"aggregation", T},
          {"exception_aggregation", T}, {"exception_ref_iobj", T}, {"unit_iobj", T},
          {"fixed_unit", T}, {"fixed_currency", T}, {"decimals", I}, {"inventory_type", T},
          {"inventory", T}, {"inflow_iobj", T}, {"outflow_iobj", T}, {"stock_coverage", J},
          {"has_master_data", B}, {"master_data_tables", J}, {"has_texts", B},
          {"texts_language_dependent", B}, {"texts_time_dependent", B}, {"text_lengths", J},
          {"has_hierarchies", B}, {"hierarchy_props", J}, {"master_data_access", T},
          {"master_data_read_class", T},
          {"info_area", T}, {"media_type", T}, {"extra", J}, {"value_change_iobj", T}}},
        {"bw_iobj_attributes",
         {{"ordinal", I}, {"attribute_iobj", T}, {"attr_type", T}, {"time_dependent", B},
          {"nav_name", T}, {"f4_order", I}, {"extra", J}}},
        {"bw_iobj_compounding", {{"ordinal", I}, {"compound_iobj", T}}},
        {"bw_texts", {{"language", T}, {"short_text", T}, {"long_text", T}}},
        {"bw_provider_fields", element_columns},
        {"bw_adso_settings",
         {{"model_type", T}, {"activate_data", B}, {"write_changelog", B}, {"unique_records", B},
          {"direct_update", B}, {"planning_mode", B}, {"is_ncum", B}, {"ncum_time", T},
          {"snapshot", B}, {"cube_delta_only", B}, {"media_type", T}, {"settings", J}}},
        {"bw_hcpr_settings",
         {{"default_node", T}, {"fields_node", T}, {"media_type", T}, {"settings", J}}},
        {"bw_hcpr_nodes",
         {{"ordinal", I}, {"node", T}, {"node_type", T}, {"is_default", B}, {"joins", J},
          {"properties", J}, {"elements", J}}},
        {"bw_hcpr_inputs",
         {{"node", T}, {"ordinal", I}, {"input", T}, {"alias", T}, {"provider", T},
          {"provider_type", T}, {"runtime_properties", J}, {"temporal_elements", J},
          {"extra", J}}},
        {"bw_hcpr_mappings",
         {{"node", T}, {"input", T}, {"ordinal", I}, {"target_field", T}, {"source_field", T},
          {"constant", T}, {"is_null", B}, {"mapping_type", T}, {"extra", J}}},
        {"bw_query_components",
         {{"ordinal", I}, {"name", T}, {"component_type", T}, {"role", T}, {"axis", T},
          {"key_figure", T}, {"formula", T}, {"exception_aggregation", T},
          {"exception_ref_iobj", T}, {"restrictions", J}, {"calculation", J},
          {"conversions", J}, {"attributes", J}}},
        {"bw_trfn_rules",
         {{"ordinal", I}, {"group_id", T}, {"rule_id", T}, {"rule_type", T}, {"kind", T},
          {"source_fields", J}, {"target_fields", J}, {"formula", T}, {"constant", T},
          {"lookup_object", T}, {"lookup_type", T}, {"routine_class", T},
          {"routine_method", T}, {"steps", J}, {"attributes", J}}},
        {"bw_trfn_routines",
         {{"ordinal", I}, {"kind", T}, {"class_name", T}, {"method", T}, {"field", T},
          {"rule_id", T}, {"abap_source", T}, {"source_uri", T}, {"extracted", B}}},
        {"bw_trfn_settings",
         {{"source_name", T}, {"source_type", T}, {"target_name", T}, {"target_type", T},
          {"settings", J}, {"media_type", T}}},
        {"bw_trfn_fields", trfn_columns},
        {"bw_dtp_settings",
         {{"dtp_type", T}, {"source_name", T}, {"source_type", T}, {"target_name", T},
          {"target_type", T}, {"source_system", T}, {"request_selection_mode", T},
          {"request_selection", J}, {"extraction", J}, {"execution", J}, {"runtime", J},
          {"error_handling", J}, {"dtp_execution", J}, {"semantic_groups", J},
          {"filter_routine", T}, {"settings", J}, {"media_type", T}}},
        {"bw_dtp_filters",
         {{"ordinal", I}, {"field", T}, {"name", T}, {"selected", B}, {"selection_type", T},
          {"low", T}, {"high", T}, {"op", T}, {"excluding", B}, {"routine", T}, {"extra", J}}},
        {"bw_rsds_fields",
         {{"ordinal", I}, {"segment", T}, {"name", T}, {"description", T}, {"position", I},
          {"transfer", B}, {"is_key", B}, {"data_type", T}, {"length", I}, {"decimals", I},
          {"output_length", I}, {"conversion_routine", T}, {"properties", J}}},
        {"bw_rsds_settings",
         {{"source_system", T}, {"rsds_type", T}, {"delta_process", T},
          {"application_component", T}, {"segments", J}, {"delta", J}, {"adapter", J},
          {"settings", J}, {"media_type", T}}},
        {"bw_raw", {{"media_type", T}, {"xml", T}}},
        {"bw_unknown_parts", {{"ordinal", I}, {"path", T}, {"total", I}}},
    });
    return tables;
}

const char* SqlType(ColumnType type) {
    switch (type) {
        case ColumnType::Int: return "BIGINT";
        case ColumnType::Bool: return "BOOLEAN";
        case ColumnType::Text:
        case ColumnType::Json: break;
    }
    return "VARCHAR";
}

// Column names are quoted: "length", "position" and "precision" are words of SQL.
std::string BwTableDdl() {
    std::ostringstream ddl;
    for (const auto& table : BwTables()) {
        ddl << "CREATE TABLE IF NOT EXISTS " << table.name << " (entity_id VARCHAR NOT NULL";
        for (const auto& column : table.columns) {
            ddl << ", \"" << column.name << "\" " << SqlType(column.type);
        }
        ddl << ");\n";
        // A file of an earlier build may lack a column added since.
        for (const auto& column : table.columns) {
            ddl << "ALTER TABLE " << table.name << " ADD COLUMN IF NOT EXISTS \"" << column.name
                << "\" " << SqlType(column.type) << ";\n";
        }
    }
    return ddl.str();
}

void AppendBwValue(duckdb::Appender& app, const nlohmann::json& values, const BwColumn& column) {
    const auto it = values.find(column.name);
    if (it == values.end() || it->is_null()) {
        app.Append<std::nullptr_t>(nullptr);
    } else if (column.type == ColumnType::Int) {
        app.Append<int64_t>(it->get<int64_t>());
    } else if (column.type == ColumnType::Bool) {
        app.Append<bool>(it->get<bool>());
    } else {
        const auto text = column.type == ColumnType::Text
                              ? it->get<std::string>()
                              : it->dump(-1, ' ', false,
                                         nlohmann::json::error_handler_t::replace);
        app.Append(duckdb::Value(text));
    }
}

void DeleteBwRows(duckdb::Connection& con, const std::string& table, const std::string& id) {
    auto stmt = con.Prepare("DELETE FROM " + table + " WHERE entity_id = $1");
    if (stmt->HasError()) throw std::runtime_error(stmt->GetError());
    duckdb::vector<duckdb::Value> params{duckdb::Value(id)};
    auto result = stmt->Execute(params, false);
    if (result->HasError()) throw std::runtime_error(result->GetError());
}

using BwRowsByTable = std::map<std::string, std::vector<std::pair<std::string, nlohmann::json>>>;

// Appends the rows collected per table as (entity_id, values).
void AppendBwRows(duckdb::Connection& con, const BwRowsByTable& rows) {
    for (const auto& table : BwTables()) {
        const auto it = rows.find(table.name);
        if (it == rows.end()) continue;
        duckdb::Appender app(con, table.name);
        // By name: a column added to an existing file is at its end.
        app.AddColumn("entity_id");
        for (const auto& column : table.columns) app.AddColumn(column.name);
        for (const auto& [id, values] : it->second) {
            app.BeginRow();
            app.Append(duckdb::Value(id));
            for (const auto& column : table.columns) AppendBwValue(app, values, column);
            app.EndRow();
        }
        app.Close();
    }
}

// A row the tables cannot hold is a mistake of its writer. Storing what fits of
// it would lose the rest without a word.
void CheckBwRow(const CatalogBwRow& row) {
    const auto fail = [&](const std::string& what) {
        throw std::runtime_error(row.table + ": " + what);
    };
    const auto& tables = BwTables();
    const auto table = std::find_if(tables.begin(), tables.end(),
                                    [&](const BwTable& t) { return row.table == t.name; });
    if (table == tables.end()) fail("there is no such bw table");
    if (!row.values.is_object()) fail("the values are not an object");
    for (const auto& item : row.values.items()) {
        const auto column =
            std::find_if(table->columns.begin(), table->columns.end(),
                         [&](const BwColumn& c) { return item.key() == c.name; });
        if (column == table->columns.end()) fail("there is no column " + item.key());
        const auto& value = item.value();
        const bool fits = value.is_null() || column->type == ColumnType::Json ||
                          (column->type == ColumnType::Text && value.is_string()) ||
                          (column->type == ColumnType::Int && value.is_number_integer()) ||
                          (column->type == ColumnType::Bool && value.is_boolean());
        if (!fits) {
            fail("column " + item.key() + " cannot hold a " + std::string(value.type_name()));
        }
    }
}

void CollectBwRows(const CatalogEntity& entity, BwRowsByTable& rows) {
    if (!entity.bw.has_value()) return;
    for (const auto& row : entity.bw->rows) {
        CheckBwRow(row);
        rows[row.table].emplace_back(entity.id.Value(), row.values);
    }
}

using FieldsByEntity = std::map<std::string, std::vector<CatalogField>>;

FieldsByEntity GroupByEntity(const std::vector<CatalogField>& fields) {
    FieldsByEntity grouped;
    for (const auto& field : fields) grouped[field.entity_id.Value()].push_back(field);
    return grouped;
}

// "$first, $first+1, ..." for `count` values, which are added to `params`.
std::string Placeholders(const std::vector<std::string>& values,
                         duckdb::vector<duckdb::Value>& params) {
    std::string sql;
    for (const auto& value : values) {
        params.push_back(duckdb::Value(value));
        sql += (sql.empty() ? "$" : ", $") + std::to_string(params.size());
    }
    return sql;
}

// PreparedStatement::Execute(args...) returns the base QueryResult type
// (which may stream). Forcing allow_stream_result=false guarantees a
// MaterializedQueryResult, which is what exposes RowCount()/GetValue() —
// this project only ever wants fully-materialized results.
template <typename... Args>
std::unique_ptr<duckdb::MaterializedQueryResult> ExecuteMaterialized(
    duckdb::PreparedStatement& stmt, Args&&... args) {
    duckdb::vector<duckdb::Value> values{duckdb::Value(std::forward<Args>(args))...};
    auto result = stmt.Execute(values, /*allow_stream_result=*/false);
    return std::unique_ptr<duckdb::MaterializedQueryResult>(
        static_cast<duckdb::MaterializedQueryResult*>(result.release()));
}

// Same as ExecuteMaterialized, but for callers that already built a
// duckdb::vector<Value> themselves (e.g. an ARRAY-typed parameter, which
// duckdb::Value's implicit constructors can't produce).
std::unique_ptr<duckdb::MaterializedQueryResult> ExecuteMaterializedParams(
    duckdb::PreparedStatement& stmt, duckdb::vector<duckdb::Value> params) {
    auto result = stmt.Execute(params, /*allow_stream_result=*/false);
    return std::unique_ptr<duckdb::MaterializedQueryResult>(
        static_cast<duckdb::MaterializedQueryResult*>(result.release()));
}

duckdb::Value MakeArrayValue(const std::vector<float>& embedding) {
    duckdb::vector<duckdb::Value> values;
    values.reserve(embedding.size());
    for (float f : embedding) values.push_back(duckdb::Value::FLOAT(f));
    return duckdb::Value::ARRAY(duckdb::LogicalType::FLOAT, std::move(values));
}

CatalogEntity RowToEntity(duckdb::MaterializedQueryResult& result, idx_t row,
                           std::optional<CatalogDomain>& domain_out) {
    auto domain_result = CatalogDomainFromString(ValueToStringOrEmpty(result.GetValue(2, row)));
    domain_out = domain_result.IsOk() ? std::optional<CatalogDomain>(domain_result.Value())
                                       : std::nullopt;
    CatalogEntity entity(EntityId::Create(ValueToStringOrEmpty(result.GetValue(0, row))).Value());
    entity.system_sid = ValueToStringOrEmpty(result.GetValue(1, row));
    entity.domain = domain_out.value_or(CatalogDomain::Abap);
    entity.object_type = ValueToStringOrEmpty(result.GetValue(3, row));
    entity.object_subtype = ValueToOptString(result.GetValue(4, row));
    entity.technical_name = ValueToStringOrEmpty(result.GetValue(5, row));
    entity.display_name = ValueToStringOrEmpty(result.GetValue(6, row));
    entity.package_or_infoarea = ValueToOptString(result.GetValue(7, row));
    entity.extracted_at = ValueToStringOrEmpty(result.GetValue(8, row));
    entity.changed_at = ValueToOptString(result.GetValue(9, row));
    return entity;
}

// Best-effort rebuild of the FTS search index. This MUST run OUTSIDE the
// caller's data-write transaction (i.e. after Commit(), in autocommit mode).
//
// `INSTALL fts; LOAD fts;` fails on any host where the fts extension binary is
// unavailable — notably the Windows x64-windows-static build, and any offline
// machine. A statement that errors inside an explicit DuckDB transaction puts
// the transaction into an aborted state, and a subsequent Connection::Commit()
// then silently performs a ROLLBACK *without raising an error* — discarding
// every row written in that transaction while the caller still sees success.
// That was the root cause of the Windows-only silent data loss in issue #27.
//
// Running the rebuild in autocommit mode contains any fts failure to the search
// index alone: FTS search degrades to "no results", but the catalog data that
// was already committed stays durable.
void RebuildFtsIndex(duckdb::Connection& con) {
    con.Query(
        "CREATE OR REPLACE TABLE search_docs AS "
        "SELECT id AS entity_id, "
        "concat_ws(' ', display_name, technical_name, object_type, "
        "biz_definition, biz_owner, biz_lob) AS text FROM entities");
    auto install = con.Query("INSTALL fts; LOAD fts;");
    if (!install->HasError()) {
        con.Query(
            "PRAGMA create_fts_index('search_docs', 'entity_id', 'text', "
            "stemmer='english', stopwords='english', overwrite=1)");
    }
}

} // anonymous namespace

struct DuckDbCatalogStore::Impl {
    std::unique_ptr<duckdb::DuckDB> db;
    std::unique_ptr<duckdb::Connection> con;
};

DuckDbCatalogStore::DuckDbCatalogStore() : impl_(std::make_unique<Impl>()) {}
DuckDbCatalogStore::~DuckDbCatalogStore() = default;

Result<std::unique_ptr<DuckDbCatalogStore>, Error> DuckDbCatalogStore::Open(
    const std::string& path, bool read_only) {
    // unique_ptr can't be constructed via std::make_unique on a class with a
    // private constructor from outside the class — but Open() is a static
    // member, so it has access.
    std::unique_ptr<DuckDbCatalogStore> store(new DuckDbCatalogStore());

    try {
        duckdb::DBConfig config;
        if (read_only) {
            config.options.access_mode = duckdb::AccessMode::READ_ONLY;
        }
        const bool in_memory = path.empty() || path == ":memory:";
        store->impl_->db = std::make_unique<duckdb::DuckDB>(
            in_memory ? nullptr : path.c_str(), read_only ? &config : nullptr);
        store->impl_->con = std::make_unique<duckdb::Connection>(*store->impl_->db);

        // Optional override of DuckDB's extension directory. Useful for
        // air-gapped/offline installs where the default `~/.duckdb` location
        // isn't writable, and as a deterministic test seam (pointing at an
        // un-creatable directory makes INSTALL/LOAD fail predictably without
        // network). Applied before any INSTALL/LOAD below.
        if (const char* ext_dir = std::getenv("ERPL_ADT_DUCKDB_EXTENSION_DIR")) {
            if (ext_dir[0] != '\0') {
                std::ostringstream set_dir;
                set_dir << "SET extension_directory='" << ext_dir << "'";
                store->impl_->con->Query(set_dir.str());
            }
        }

        if (read_only) {
            // Extension loading is per-process, not per-database-file — a
            // read-only search session started fresh (e.g. `catalog search`)
            // still needs fts/vss LOADed itself to see match_bm25/
            // array_cosine_distance, even though the index was built by an
            // earlier write session. Best-effort: no network on first run
            // just means SearchFts/SearchVss degrade to empty results below.
            // Read-write opens don't need this here — WriteFeed and friends
            // each (re-)install fts with their own error-guarding, and vss is
            // (re-)installed just below — running an extra, unguarded
            // install attempt this early (before the schema DDL even runs)
            // gains nothing for the write path and risks whatever a failed/
            // slow extension fetch does to a brand-new connection's state
            // before any tables exist.
            store->impl_->con->Query("INSTALL fts; LOAD fts;");
            store->impl_->con->Query("INSTALL vss; LOAD vss;");
        } else {
            auto result = store->impl_->con->Query(kSchemaDdl);
            if (result->HasError()) {
                return Result<std::unique_ptr<DuckDbCatalogStore>, Error>::Err(
                    MakeStoreError("DuckDbCatalogStore::Open", result->GetError()));
            }

            auto bw_tables = store->impl_->con->Query(BwTableDdl());
            if (bw_tables->HasError()) {
                return Result<std::unique_ptr<DuckDbCatalogStore>, Error>::Err(
                    MakeStoreError("DuckDbCatalogStore::Open", bw_tables->GetError()));
            }

            auto migrated = store->impl_->con->Query(kMigrationDdl);
            if (migrated->HasError()) {
                return Result<std::unique_ptr<DuckDbCatalogStore>, Error>::Err(
                    MakeStoreError("DuckDbCatalogStore::Open", migrated->GetError()));
            }

            auto version_check = store->impl_->con->Query(
                "SELECT COUNT(*) FROM schema_version WHERE version = " +
                std::to_string(kSchemaVersion));
            if (!version_check->HasError() && version_check->RowCount() > 0 &&
                version_check->GetValue<int64_t>(0, 0) == 0) {
                std::ostringstream insert;
                insert << "INSERT INTO schema_version VALUES (" << kSchemaVersion
                       << ", now())";
                store->impl_->con->Query(insert.str());
            }

            // VSS is best-effort: on a first run without network access, the
            // extension can't be installed, and entity_embeddings simply
            // doesn't exist — WriteEmbedding/SearchVss degrade accordingly
            // rather than failing the whole Open() call.
            auto vss_install = store->impl_->con->Query("INSTALL vss; LOAD vss;");
            if (!vss_install->HasError()) {
                store->impl_->con->Query("SET hnsw_enable_experimental_persistence = true;");
                std::ostringstream create_embeddings;
                // No PRIMARY KEY here deliberately — a PK forces an ART
                // index alongside the HNSW vector index, which duckdb's vss
                // extension does not reliably support on the same column
                // set; uniqueness is instead enforced by WriteEmbedding's
                // explicit delete-then-insert.
                create_embeddings << "CREATE TABLE IF NOT EXISTS entity_embeddings ("
                                  << "entity_id VARCHAR NOT NULL, model VARCHAR NOT NULL, "
                                  << "embedding FLOAT[" << kEmbeddingDimensions << "] NOT NULL)";
                store->impl_->con->Query(create_embeddings.str());
                // Deliberately not creating a `USING HNSW` index here: on this
                // duckdb build + network-installed vss extension combination,
                // creating the HNSW index reproducibly crashes the process on
                // a later, unrelated query (not a catchable C++ exception —
                // a hard abort). SearchVss falls back to an unindexed
                // array_cosine_distance scan, which is correct (just not
                // sub-linear) — acceptable for the catalog scale this
                // targets (tens of thousands of entities, not millions).
                // Revisit once the vss extension / duckdb version pairing
                // stabilizes.
            }
        }
    } catch (const std::exception& ex) {
        return Result<std::unique_ptr<DuckDbCatalogStore>, Error>::Err(
            MakeStoreError("DuckDbCatalogStore::Open", ex.what()));
    }

    return Result<std::unique_ptr<DuckDbCatalogStore>, Error>::Ok(std::move(store));
}

Result<void, Error> DuckDbCatalogStore::WriteFeed(const CatalogFeed& feed) {
    auto& con = *impl_->con;
    try {
        con.BeginTransaction();
        con.Query("DELETE FROM edges");
        con.Query("DELETE FROM fields");
        con.Query("DELETE FROM entities");
        for (const auto& table : BwTables()) {
            con.Query("DELETE FROM " + std::string(table.name));
        }

        BwRowsByTable bw_rows;
        auto fields_by_entity = GroupByEntity(feed.fields);
        {
            duckdb::Appender app(con, "entities");
            // The `id` column is the PRIMARY KEY; a feed that carries the same
            // entity twice (e.g. an object surfaced under two scoped packages)
            // would otherwise abort the whole append with a constraint
            // violation. Skip duplicates by id — first occurrence wins.
            std::unordered_set<std::string> seen_entity_ids;
            for (const auto& e : feed.entities) {
                if (!seen_entity_ids.insert(e.id.Value()).second) continue;
                CollectBwRows(e, bw_rows);
                app.BeginRow();
                app.Append<const char*>(e.id.Value().c_str());
                app.Append<const char*>(e.system_sid.c_str());
                app.Append<const char*>(ToString(e.domain).c_str());
                app.Append<const char*>(e.object_type.c_str());
                AppendOptString(app, e.object_subtype);
                app.Append<const char*>(e.technical_name.c_str());
                app.Append<const char*>(e.display_name.c_str());
                AppendOptString(app, e.package_or_infoarea);
                AppendOptString(app, e.created_by);
                AppendOptString(app, e.changed_by);
                AppendOptString(app, e.changed_at);
                AppendOptString(app, e.biz_definition);
                AppendOptString(app, e.biz_owner);
                AppendOptString(app, e.biz_lob);
                AppendOptString(app, e.biz_confidentiality);
                AppendOptString(app, e.biz_curated_by);
                AppendOptString(app, e.biz_curated_at);
                app.Append<const char*>(e.extracted_at.c_str());
                if (e.raw_json.empty()) {
                    app.Append<std::nullptr_t>(nullptr);
                } else {
                    app.Append<const char*>(e.raw_json.c_str());
                }
                AppendOptString(app, e.source_table);
                AppendOptString(app, e.abap_package);
                const auto hash = CatalogContentHash(e, fields_by_entity[e.id.Value()]);
                app.Append<const char*>(hash.c_str());
                app.EndRow();
            }
            app.Close();
        }

        {
            duckdb::Appender app(con, "fields");
            // The field `id` (entity_id + "#" + field_name) is the PRIMARY KEY.
            // Some SAP objects expose two fields that normalize to the same id
            // (e.g. duplicate or empty field names); appending both would abort
            // the whole write with a UNIQUE constraint violation. Skip
            // duplicates by id — first occurrence wins.
            std::unordered_set<std::string> seen_field_ids;
            for (const auto& f : feed.fields) {
                if (!seen_field_ids.insert(f.id).second) continue;
                app.BeginRow();
                app.Append<const char*>(f.id.c_str());
                app.Append<const char*>(f.entity_id.Value().c_str());
                app.Append<const char*>(f.name.c_str());
                AppendOptString(app, f.role);
                AppendOptString(app, f.description);
                AppendOptString(app, f.data_type);
                AppendOptInt(app, f.length);
                AppendOptInt(app, f.decimals);
                AppendOptString(app, f.aggregation);
                AppendOptString(app, f.unit);
                AppendOptString(app, f.formula);
                app.Append<bool>(f.is_key);
                AppendOptString(app, f.check_table);
                AppendOptString(app, f.fixed_values_json);
                AppendOptString(app, f.source_expression);
                AppendOptString(app, f.annotations_json);
                app.EndRow();
            }
            app.Close();
        }

        {
            duckdb::Appender app(con, "edges");
            for (const auto& e : UniqueEdges(feed.edges)) {
                app.BeginRow();
                app.Append<const char*>(e.id.c_str());
                app.Append<const char*>(e.from_id.Value().c_str());
                app.Append<const char*>(e.to_id.Value().c_str());
                app.Append<const char*>(e.kind.c_str());
                if (e.field_mapping_json.empty()) {
                    app.Append<std::nullptr_t>(nullptr);
                } else {
                    app.Append<const char*>(e.field_mapping_json.c_str());
                }
                app.Append<const char*>(e.resolution.c_str());
                app.Append<const char*>(e.extracted_at.c_str());
                AppendOptString(app, e.detail_json);
                app.Append<const char*>(
                    (e.owner_id.empty() ? e.from_id.Value() : e.owner_id).c_str());
                app.EndRow();
            }
            app.Close();
        }

        AppendBwRows(con, bw_rows);
        con.Commit();

        // Rebuild the search text + FTS index AFTER the data commit — never
        // inside the transaction. See RebuildFtsIndex: an in-transaction fts
        // failure would silently roll back the whole write (issue #27).
        RebuildFtsIndex(con);
    } catch (const std::exception& ex) {
        con.Rollback();
        return Result<void, Error>::Err(MakeStoreError("WriteFeed", ex.what()));
    }

    return Result<void, Error>::Ok();
}

Result<std::optional<CatalogEntity>, Error> DuckDbCatalogStore::GetEntity(const EntityId& id) {
    try {
        auto stmt = impl_->con->Prepare(
            "SELECT id, system_sid, domain, object_type, object_subtype, technical_name, "
            "display_name, package_or_infoarea, created_by, changed_by, changed_at, "
            "biz_definition, biz_owner, biz_lob, biz_confidentiality, biz_curated_by, "
            "biz_curated_at, extracted_at, raw_json, source_table, abap_package "
            "FROM entities WHERE id = $1");
        if (stmt->HasError()) {
            return Result<std::optional<CatalogEntity>, Error>::Err(
                MakeStoreError("GetEntity", stmt->GetError()));
        }
        auto result = ExecuteMaterialized(*stmt, id.Value());
        if (result->HasError()) {
            return Result<std::optional<CatalogEntity>, Error>::Err(
                MakeStoreError("GetEntity", result->GetError()));
        }
        if (result->RowCount() == 0) {
            return Result<std::optional<CatalogEntity>, Error>::Ok(std::nullopt);
        }

        auto domain_result =
            CatalogDomainFromString(ValueToStringOrEmpty(result->GetValue(2, 0)));
        if (domain_result.IsErr()) {
            return Result<std::optional<CatalogEntity>, Error>::Err(
                MakeStoreError("GetEntity", domain_result.Error()));
        }

        CatalogEntity entity(EntityId::Create(ValueToStringOrEmpty(result->GetValue(0, 0))).Value());
        entity.system_sid = ValueToStringOrEmpty(result->GetValue(1, 0));
        entity.domain = domain_result.Value();
        entity.object_type = ValueToStringOrEmpty(result->GetValue(3, 0));
        entity.object_subtype = ValueToOptString(result->GetValue(4, 0));
        entity.technical_name = ValueToStringOrEmpty(result->GetValue(5, 0));
        entity.display_name = ValueToStringOrEmpty(result->GetValue(6, 0));
        entity.package_or_infoarea = ValueToOptString(result->GetValue(7, 0));
        entity.created_by = ValueToOptString(result->GetValue(8, 0));
        entity.changed_by = ValueToOptString(result->GetValue(9, 0));
        entity.changed_at = ValueToOptString(result->GetValue(10, 0));
        entity.biz_definition = ValueToOptString(result->GetValue(11, 0));
        entity.biz_owner = ValueToOptString(result->GetValue(12, 0));
        entity.biz_lob = ValueToOptString(result->GetValue(13, 0));
        entity.biz_confidentiality = ValueToOptString(result->GetValue(14, 0));
        entity.biz_curated_by = ValueToOptString(result->GetValue(15, 0));
        entity.biz_curated_at = ValueToOptString(result->GetValue(16, 0));
        entity.extracted_at = ValueToStringOrEmpty(result->GetValue(17, 0));
        entity.raw_json = ValueToStringOrEmpty(result->GetValue(18, 0));
        entity.source_table = ValueToOptString(result->GetValue(19, 0));
        entity.abap_package = ValueToOptString(result->GetValue(20, 0));

        return Result<std::optional<CatalogEntity>, Error>::Ok(std::move(entity));
    } catch (const std::exception& ex) {
        return Result<std::optional<CatalogEntity>, Error>::Err(MakeStoreError("GetEntity", ex.what()));
    }
}

Result<std::vector<CatalogField>, Error> DuckDbCatalogStore::GetFields(const EntityId& entity_id) {
    try {
        auto stmt = impl_->con->Prepare(
            "SELECT id, entity_id, name, role, description, data_type, length, decimals, "
            "aggregation, unit, formula, is_key, check_table, fixed_values, source_expr, "
            "annotations FROM fields WHERE entity_id = $1 ORDER BY name");
        if (stmt->HasError()) {
            return Result<std::vector<CatalogField>, Error>::Err(
                MakeStoreError("GetFields", stmt->GetError()));
        }
        auto result = ExecuteMaterialized(*stmt, entity_id.Value());
        if (result->HasError()) {
            return Result<std::vector<CatalogField>, Error>::Err(
                MakeStoreError("GetFields", result->GetError()));
        }

        std::vector<CatalogField> fields;
        for (idx_t row = 0; row < result->RowCount(); ++row) {
            CatalogField field(EntityId::Create(ValueToStringOrEmpty(result->GetValue(1, row))).Value());
            field.id = ValueToStringOrEmpty(result->GetValue(0, row));
            field.name = ValueToStringOrEmpty(result->GetValue(2, row));
            field.role = ValueToOptString(result->GetValue(3, row));
            field.description = ValueToOptString(result->GetValue(4, row));
            field.data_type = ValueToOptString(result->GetValue(5, row));
            field.length = ValueToOptInt(result->GetValue(6, row));
            field.decimals = ValueToOptInt(result->GetValue(7, row));
            field.aggregation = ValueToOptString(result->GetValue(8, row));
            field.unit = ValueToOptString(result->GetValue(9, row));
            field.formula = ValueToOptString(result->GetValue(10, row));
            field.is_key = !result->GetValue(11, row).IsNull() &&
                          result->GetValue<bool>(11, row);
            field.check_table = ValueToOptString(result->GetValue(12, row));
            field.fixed_values_json = ValueToOptString(result->GetValue(13, row));
            field.source_expression = ValueToOptString(result->GetValue(14, row));
            field.annotations_json = ValueToOptString(result->GetValue(15, row));
            fields.push_back(std::move(field));
        }
        return Result<std::vector<CatalogField>, Error>::Ok(std::move(fields));
    } catch (const std::exception& ex) {
        return Result<std::vector<CatalogField>, Error>::Err(MakeStoreError("GetFields", ex.what()));
    }
}

Result<std::vector<CatalogBwRow>, Error> DuckDbCatalogStore::GetBwRows(
    const EntityId& entity_id) {
    using R = Result<std::vector<CatalogBwRow>, Error>;
    try {
        // A file of an older version opened read-only has not all tables and columns.
        std::map<std::string, std::unordered_set<std::string>> present;
        auto listed = impl_->con->Query("SELECT table_name, column_name FROM duckdb_columns()");
        if (listed->HasError()) return R::Err(MakeStoreError("GetBwRows", listed->GetError()));
        for (idx_t row = 0; row < listed->RowCount(); ++row) {
            present[ValueToStringOrEmpty(listed->GetValue(0, row))].insert(
                ValueToStringOrEmpty(listed->GetValue(1, row)));
        }

        std::vector<CatalogBwRow> rows;
        for (const auto& table : BwTables()) {
            const auto columns = present.find(table.name);
            if (columns == present.end()) continue;
            std::ostringstream sql;
            sql << "SELECT ";
            for (std::size_t i = 0; i < table.columns.size(); ++i) {
                sql << (i > 0 ? ", " : "");
                if (columns->second.count(table.columns[i].name) == 0) sql << "NULL AS ";
                sql << '"' << table.columns[i].name << '"';
            }
            sql << " FROM " << table.name << " WHERE entity_id = $1";
            const std::string name = table.name;
            if (name == "bw_hcpr_inputs") {
                sql << " ORDER BY node, ordinal";
            } else if (name == "bw_trfn_fields") {
                sql << " ORDER BY side, ordinal";
            } else if (name == "bw_hcpr_mappings") {
                sql << " ORDER BY node, input, ordinal";
            } else if (std::string(table.columns.front().name) == "ordinal") {
                sql << " ORDER BY ordinal";
            }
            auto stmt = impl_->con->Prepare(sql.str());
            if (stmt->HasError()) return R::Err(MakeStoreError("GetBwRows", stmt->GetError()));
            auto result = ExecuteMaterialized(*stmt, entity_id.Value());
            if (result->HasError()) {
                return R::Err(MakeStoreError("GetBwRows", result->GetError()));
            }
            for (idx_t r = 0; r < result->RowCount(); ++r) {
                CatalogBwRow row;
                row.table = table.name;
                row.values = nlohmann::json::object();
                for (std::size_t i = 0; i < table.columns.size(); ++i) {
                    const auto value = result->GetValue(i, r);
                    if (value.IsNull()) continue;
                    const auto& column = table.columns[i];
                    if (column.type == ColumnType::Int) {
                        row.values[column.name] = value.GetValue<int64_t>();
                    } else if (column.type == ColumnType::Bool) {
                        row.values[column.name] = value.GetValue<bool>();
                    } else if (column.type == ColumnType::Json) {
                        auto parsed =
                            nlohmann::json::parse(value.ToString(), nullptr, false);
                        row.values[column.name] =
                            parsed.is_discarded() ? nlohmann::json(value.ToString()) : parsed;
                    } else {
                        row.values[column.name] = value.ToString();
                    }
                }
                rows.push_back(std::move(row));
            }
        }
        return R::Ok(std::move(rows));
    } catch (const std::exception& ex) {
        return R::Err(MakeStoreError("GetBwRows", ex.what()));
    }
}

Result<std::vector<CatalogSearchHit>, Error> DuckDbCatalogStore::SearchFts(
    const std::string& query, int max_results) {
    auto page = SearchFtsPage(query, SearchOptions{max_results, 0, std::nullopt, std::nullopt,
                                                    std::nullopt, false});
    if (page.IsErr()) return Result<std::vector<CatalogSearchHit>, Error>::Err(page.Error());
    return Result<std::vector<CatalogSearchHit>, Error>::Ok(std::move(page.Value().hits));
}

Result<ICatalogStore::SearchPage, Error> DuckDbCatalogStore::SearchFtsPage(
    const std::string& query, const SearchOptions& options) {
    try {
        // Empty (or literal "*") query means "browse, don't search" — the
        // caller wants a stable listing to populate a discovery/browse view
        // with no text typed yet, not a relevance-ranked match. Routing this
        // through match_bm25 doesn't work: the FTS tokenizer/stemmer has no
        // wildcard concept, so an empty or "*" query string simply matches
        // nothing. Use a plain listing instead of fighting the tokenizer.
        const bool is_browse_all = query.empty() || query == "*";

        // Request one extra row so has_more can be computed without a
        // second COUNT query.
        const int fetch_limit = options.max_results + 1;

        std::ostringstream sql;
        duckdb::vector<duckdb::Value> params;
        if (is_browse_all) {
            sql << "SELECT e.id, e.system_sid, e.domain, e.object_type, e.object_subtype, "
                   "e.technical_name, e.display_name, e.package_or_infoarea, e.extracted_at, "
                   "e.changed_at, 1.0 AS score FROM entities e WHERE 1=1";
        } else {
            sql << "SELECT e.id, e.system_sid, e.domain, e.object_type, e.object_subtype, "
                   "e.technical_name, e.display_name, e.package_or_infoarea, e.extracted_at, "
                   "e.changed_at, fts_main_search_docs.match_bm25(e.id, $"
                << (params.size() + 1) << ") AS score FROM entities e";
            params.push_back(duckdb::Value(query));
            sql << " WHERE score IS NOT NULL";
        }
        if (options.domain.has_value()) {
            sql << " AND e.domain = $" << (params.size() + 1);
            params.push_back(duckdb::Value(*options.domain));
        }
        if (options.object_type.has_value()) {
            sql << " AND e.object_type = $" << (params.size() + 1);
            params.push_back(duckdb::Value(*options.object_type));
        }
        if (options.object_subtype.has_value()) {
            sql << " AND e.object_subtype = $" << (params.size() + 1);
            params.push_back(duckdb::Value(*options.object_subtype));
        }
        if (options.curated_only) {
            sql << " AND e.biz_definition IS NOT NULL";
        }
        sql << (is_browse_all ? " ORDER BY e.technical_name" : " ORDER BY score DESC");
        sql << " LIMIT $" << (params.size() + 1) << " OFFSET $" << (params.size() + 2);
        params.push_back(duckdb::Value::INTEGER(fetch_limit));
        params.push_back(duckdb::Value::INTEGER(options.offset));

        auto stmt = impl_->con->Prepare(sql.str());
        if (stmt->HasError()) {
            // FTS index not built (e.g. extension unavailable offline) —
            // degrade to no results rather than a hard error.
            return Result<SearchPage, Error>::Ok(SearchPage{});
        }
        auto result = ExecuteMaterializedParams(*stmt, std::move(params));
        if (result->HasError()) {
            return Result<SearchPage, Error>::Ok(SearchPage{});
        }

        std::vector<CatalogSearchHit> hits;
        for (idx_t row = 0; row < result->RowCount(); ++row) {
            auto domain_result =
                CatalogDomainFromString(ValueToStringOrEmpty(result->GetValue(2, row)));
            if (domain_result.IsErr()) continue;

            CatalogEntity entity(EntityId::Create(ValueToStringOrEmpty(result->GetValue(0, row))).Value());
            entity.system_sid = ValueToStringOrEmpty(result->GetValue(1, row));
            entity.domain = domain_result.Value();
            entity.object_type = ValueToStringOrEmpty(result->GetValue(3, row));
            entity.object_subtype = ValueToOptString(result->GetValue(4, row));
            entity.technical_name = ValueToStringOrEmpty(result->GetValue(5, row));
            entity.display_name = ValueToStringOrEmpty(result->GetValue(6, row));
            entity.package_or_infoarea = ValueToOptString(result->GetValue(7, row));
            entity.extracted_at = ValueToStringOrEmpty(result->GetValue(8, row));
            entity.changed_at = ValueToOptString(result->GetValue(9, row));

            double score = result->GetValue(10, row).IsNull()
                               ? 0.0
                               : result->GetValue(10, row).GetValue<double>();
            hits.push_back(CatalogSearchHit{std::move(entity), score});
        }

        SearchPage page;
        page.has_more = static_cast<int>(hits.size()) > options.max_results;
        if (page.has_more) {
            hits.erase(hits.begin() + options.max_results, hits.end());
        }
        page.hits = std::move(hits);
        return Result<SearchPage, Error>::Ok(std::move(page));
    } catch (const std::exception&) {
        return Result<SearchPage, Error>::Ok(SearchPage{});
    }
}

Result<void, Error> DuckDbCatalogStore::WriteEmbedding(const EntityId& entity_id,
                                                        const std::vector<float>& embedding,
                                                        const std::string& model) {
    if (embedding.size() != static_cast<size_t>(kEmbeddingDimensions)) {
        return Result<void, Error>::Err(MakeStoreError(
            "WriteEmbedding", "embedding must have " + std::to_string(kEmbeddingDimensions) +
                                   " dimensions, got " + std::to_string(embedding.size())));
    }
    try {
        // Explicit delete-then-insert rather than INSERT OR REPLACE — the
        // HNSW index does not reliably support upsert-style writes on the
        // same statement; a plain DELETE + INSERT is the supported update
        // path for an HNSW-indexed column.
        auto delete_stmt = impl_->con->Prepare("DELETE FROM entity_embeddings WHERE entity_id = $1");
        if (delete_stmt->HasError()) {
            return Result<void, Error>::Err(MakeStoreError(
                "WriteEmbedding",
                "entity_embeddings table unavailable (vss extension not loaded): " +
                    delete_stmt->GetError()));
        }
        auto delete_result = ExecuteMaterialized(*delete_stmt, entity_id.Value());
        if (delete_result->HasError()) {
            return Result<void, Error>::Err(MakeStoreError("WriteEmbedding", delete_result->GetError()));
        }

        auto insert_stmt = impl_->con->Prepare("INSERT INTO entity_embeddings VALUES ($1, $2, $3)");
        if (insert_stmt->HasError()) {
            return Result<void, Error>::Err(MakeStoreError("WriteEmbedding", insert_stmt->GetError()));
        }
        duckdb::vector<duckdb::Value> params;
        params.push_back(duckdb::Value(entity_id.Value()));
        params.push_back(duckdb::Value(model));
        params.push_back(MakeArrayValue(embedding));

        auto result = ExecuteMaterializedParams(*insert_stmt, std::move(params));
        if (result->HasError()) {
            return Result<void, Error>::Err(MakeStoreError("WriteEmbedding", result->GetError()));
        }
    } catch (const std::exception& ex) {
        return Result<void, Error>::Err(MakeStoreError("WriteEmbedding", ex.what()));
    }
    return Result<void, Error>::Ok();
}

Result<std::vector<CatalogSearchHit>, Error> DuckDbCatalogStore::SearchVss(
    const std::vector<float>& query_embedding, int max_results) {
    try {
        // A catalog built without --embed has no vectors, and a semantic
        // search over none returns an empty list — indistinguishable from
        // "nothing matched". Say which it is.
        auto count = impl_->con->Query("SELECT count(*) FROM entity_embeddings");
        if (!count->HasError() && count->RowCount() > 0 &&
            count->GetValue(0, 0).GetValue<int64_t>() == 0) {
            Error error{"SearchVss", "entity_embeddings", std::nullopt,
                        "This catalog holds no embeddings", std::nullopt,
                        ErrorCategory::NotFound};
            error.hint = "Rebuild it with 'catalog build --embed' (needs "
                         "GEMINI_API_KEY), or search with --mode fts.";
            return Result<std::vector<CatalogSearchHit>, Error>::Err(std::move(error));
        }

        auto stmt = impl_->con->Prepare(
            "SELECT e.id, e.system_sid, e.domain, e.object_type, e.object_subtype, "
            "e.technical_name, e.display_name, e.package_or_infoarea, e.extracted_at, "
            "e.changed_at, "
            "1.0 - array_cosine_distance(v.embedding, $1) AS similarity "
            "FROM entity_embeddings v JOIN entities e ON e.id = v.entity_id "
            "ORDER BY similarity DESC LIMIT $2");
        if (stmt->HasError()) {
            // entity_embeddings unavailable (vss extension not loaded, or
            // nothing embedded yet) — degrade to no results.
            return Result<std::vector<CatalogSearchHit>, Error>::Ok({});
        }

        duckdb::vector<duckdb::Value> params;
        params.push_back(MakeArrayValue(query_embedding));
        params.push_back(duckdb::Value::INTEGER(max_results));
        auto result = ExecuteMaterializedParams(*stmt, std::move(params));
        if (result->HasError()) {
            return Result<std::vector<CatalogSearchHit>, Error>::Ok({});
        }

        std::vector<CatalogSearchHit> hits;
        for (idx_t row = 0; row < result->RowCount(); ++row) {
            std::optional<CatalogDomain> domain;
            auto entity = RowToEntity(*result, row, domain);
            if (!domain.has_value()) continue;

            double score = result->GetValue(10, row).IsNull()
                               ? 0.0
                               : result->GetValue(10, row).GetValue<double>();
            hits.push_back(CatalogSearchHit{std::move(entity), score});
        }
        return Result<std::vector<CatalogSearchHit>, Error>::Ok(std::move(hits));
    } catch (const std::exception&) {
        return Result<std::vector<CatalogSearchHit>, Error>::Ok({});
    }
}

Result<std::vector<CatalogSearchHit>, Error> DuckDbCatalogStore::SearchHybrid(
    const std::string& query_text, const std::vector<float>& query_embedding, int max_results) {
    auto fts_result = SearchFts(query_text, max_results * 3);
    if (fts_result.IsErr()) return fts_result;
    auto vss_result = SearchVss(query_embedding, max_results * 3);
    if (vss_result.IsErr()) return vss_result;

    // Reciprocal-rank fusion, k=60 (standard RRF constant) — same
    // tie-breaking rule every call (NFR-4: deterministic ranking).
    constexpr double kRrfK = 60.0;
    std::map<std::string, double> combined_score;
    std::map<std::string, CatalogEntity> entities_by_id;

    auto accumulate = [&](const std::vector<CatalogSearchHit>& hits) {
        int rank = 0;
        for (const auto& hit : hits) {
            ++rank;
            combined_score[hit.entity.id.Value()] += 1.0 / (kRrfK + rank);
            entities_by_id.emplace(hit.entity.id.Value(), hit.entity);
        }
    };
    accumulate(fts_result.Value());
    accumulate(vss_result.Value());

    std::vector<CatalogSearchHit> hits;
    hits.reserve(combined_score.size());
    for (auto& [id, score] : combined_score) {
        hits.push_back(CatalogSearchHit{entities_by_id.at(id), score});
    }
    std::sort(hits.begin(), hits.end(), [](const CatalogSearchHit& a, const CatalogSearchHit& b) {
        if (a.score != b.score) return a.score > b.score;
        return a.entity.id.Value() < b.entity.id.Value();
    });
    if (static_cast<int>(hits.size()) > max_results) {
        hits.erase(hits.begin() + max_results, hits.end());
    }

    return Result<std::vector<CatalogSearchHit>, Error>::Ok(std::move(hits));
}

namespace {

Result<std::vector<CatalogEdge>, Error> QueryEdges(duckdb::Connection& con, const char* sql,
                                                     const std::string& id, int max_results,
                                                     int offset = 0) {
    try {
        auto stmt = con.Prepare(sql);
        if (stmt->HasError()) {
            return Result<std::vector<CatalogEdge>, Error>::Err(
                MakeStoreError("GetEdges", stmt->GetError()));
        }
        auto result = ExecuteMaterialized(*stmt, id, max_results, offset);
        if (result->HasError()) {
            return Result<std::vector<CatalogEdge>, Error>::Err(
                MakeStoreError("GetEdges", result->GetError()));
        }

        std::vector<CatalogEdge> edges;
        for (idx_t row = 0; row < result->RowCount(); ++row) {
            CatalogEdge edge(
                EntityId::Create(ValueToStringOrEmpty(result->GetValue(1, row))).Value(),
                EntityId::Create(ValueToStringOrEmpty(result->GetValue(2, row))).Value());
            edge.id = ValueToStringOrEmpty(result->GetValue(0, row));
            edge.kind = ValueToStringOrEmpty(result->GetValue(3, row));
            edge.field_mapping_json = ValueToStringOrEmpty(result->GetValue(4, row));
            edge.resolution = ValueToStringOrEmpty(result->GetValue(5, row));
            edge.extracted_at = ValueToStringOrEmpty(result->GetValue(6, row));
            edge.detail_json = ValueToOptString(result->GetValue(7, row));
            edges.push_back(std::move(edge));
        }
        return Result<std::vector<CatalogEdge>, Error>::Ok(std::move(edges));
    } catch (const std::exception& ex) {
        return Result<std::vector<CatalogEdge>, Error>::Err(MakeStoreError("GetEdges", ex.what()));
    }
}

} // anonymous namespace

Result<std::vector<CatalogEdge>, Error> DuckDbCatalogStore::GetEdgesTo(const EntityId& id,
                                                                        int max_results,
                                                                        int offset) {
    return QueryEdges(*impl_->con,
                       "SELECT id, from_id, to_id, kind, field_mapping, resolution, extracted_at, "
                       "detail "
                       "FROM edges WHERE to_id = $1 ORDER BY id LIMIT $2 OFFSET $3",
                       id.Value(), max_results, offset);
}

Result<std::vector<CatalogEdge>, Error> DuckDbCatalogStore::GetEdgesFrom(const EntityId& id,
                                                                          int max_results) {
    return QueryEdges(*impl_->con,
                       "SELECT id, from_id, to_id, kind, field_mapping, resolution, extracted_at, "
                       "detail "
                       "FROM edges WHERE from_id = $1 ORDER BY id LIMIT $2 OFFSET $3",
                       id.Value(), max_results);
}

Result<std::vector<CatalogSyncRunSummary>, Error> DuckDbCatalogStore::RecentSyncRuns(
    int max_results, const std::string& status) {
    try {
        // A file of an older version opened read-only has no `unchanged`.
        auto listed = impl_->con->Query(
            "SELECT count(*) FROM duckdb_columns() WHERE table_name = 'sync_runs' "
            "AND column_name = 'unchanged'");
        if (listed->HasError()) {
            return Result<std::vector<CatalogSyncRunSummary>, Error>::Err(
                MakeStoreError("RecentSyncRuns", listed->GetError()));
        }
        const std::string unchanged =
            listed->GetValue(0, 0).GetValue<int64_t>() > 0 ? "unchanged" : "0";
        auto stmt = impl_->con->Prepare(
            "SELECT id, started_at, finished_at, mode, scope, added, changed, removed, status, "
            "manifest_json, " + unchanged + " "
            "FROM sync_runs WHERE $2 = '' OR status = $2 ORDER BY started_at DESC, id DESC LIMIT $1");
        if (stmt->HasError()) {
            return Result<std::vector<CatalogSyncRunSummary>, Error>::Err(
                MakeStoreError("RecentSyncRuns", stmt->GetError()));
        }
        auto result = ExecuteMaterialized(*stmt, max_results, status);
        if (result->HasError()) {
            return Result<std::vector<CatalogSyncRunSummary>, Error>::Err(
                MakeStoreError("RecentSyncRuns", result->GetError()));
        }

        std::vector<CatalogSyncRunSummary> runs;
        for (idx_t row = 0; row < result->RowCount(); ++row) {
            CatalogSyncRunSummary run;
            run.id = ValueToStringOrEmpty(result->GetValue(0, row));
            run.started_at = ValueToStringOrEmpty(result->GetValue(1, row));
            run.finished_at = ValueToStringOrEmpty(result->GetValue(2, row));
            run.mode = ValueToStringOrEmpty(result->GetValue(3, row));
            run.scope = ValueToStringOrEmpty(result->GetValue(4, row));
            run.added = ValueToOptInt(result->GetValue(5, row)).value_or(0);
            run.changed = ValueToOptInt(result->GetValue(6, row)).value_or(0);
            run.removed = ValueToOptInt(result->GetValue(7, row)).value_or(0);
            run.status = ValueToStringOrEmpty(result->GetValue(8, row));
            run.unchanged = ValueToOptInt(result->GetValue(10, row)).value_or(0);
            const auto manifest = nlohmann::json::parse(
                ValueToStringOrEmpty(result->GetValue(9, row)), nullptr, false);
            if (manifest.is_object()) {
                run.incomplete_scopes =
                    manifest.value("incomplete_scopes", std::vector<std::string>{});
                run.warnings = manifest.value("warnings", std::vector<std::string>{});
            }
            runs.push_back(std::move(run));
        }
        return Result<std::vector<CatalogSyncRunSummary>, Error>::Ok(std::move(runs));
    } catch (const std::exception& ex) {
        return Result<std::vector<CatalogSyncRunSummary>, Error>::Err(
            MakeStoreError("RecentSyncRuns", ex.what()));
    }
}

Result<DuckDbCatalogStore::CatalogStats, Error> DuckDbCatalogStore::Stats() {
    try {
        CatalogStats stats;
        std::string failure;  // a count that could not be read is not 0
        const auto count = [this, &failure](const char* sql) -> int64_t {
            auto result = impl_->con->Query(sql);
            if (result->HasError() || result->RowCount() == 0) {
                if (failure.empty()) failure = result->HasError() ? result->GetError() : sql;
                return 0;
            }
            return result->GetValue<int64_t>(0, 0);
        };
        stats.entity_count = count("SELECT COUNT(*) FROM entities");
        stats.field_count = count("SELECT COUNT(*) FROM fields");
        stats.edge_count = count("SELECT COUNT(*) FROM edges");
        stats.unresolved_edge_count =
            count("SELECT COUNT(*) FROM edges WHERE resolution != 'resolved'");
        stats.curated_entity_count =
            count("SELECT COUNT(*) FROM entities WHERE biz_definition IS NOT NULL");
        if (!failure.empty()) {
            return Result<CatalogStats, Error>::Err(MakeStoreError("Stats", failure));
        }
        return Result<CatalogStats, Error>::Ok(stats);
    } catch (const std::exception& ex) {
        return Result<CatalogStats, Error>::Err(MakeStoreError("Stats", ex.what()));
    }
}

Result<std::vector<DuckDbCatalogStore::ObjectTypeCount>, Error>
DuckDbCatalogStore::ListObjectTypeCounts(const std::string& query) {
    try {
        // Empty/"*" means "browse all", matching SearchFtsPage's own
        // convention — narrowing counts to the same FTS match a
        // SearchFtsPage call with this query would return, so the
        // Discover UI's chip counts track whatever the user has typed
        // instead of always reflecting the whole catalog.
        const bool is_browse_all = query.empty() || query == "*";
        std::ostringstream sql;
        if (is_browse_all) {
            sql << "SELECT domain, object_type, COUNT(*) AS cnt FROM entities e";
        } else {
            sql << "SELECT domain, object_type, COUNT(*) AS cnt FROM entities e "
                   "WHERE fts_main_search_docs.match_bm25(e.id, $1) IS NOT NULL";
        }
        sql << " GROUP BY domain, object_type ORDER BY domain, object_type";

        auto stmt = impl_->con->Prepare(sql.str());
        if (stmt->HasError()) {
            // FTS index not built (e.g. extension unavailable offline) —
            // degrade to no counts rather than a hard error, matching
            // SearchFtsPage's own tolerance.
            return Result<std::vector<ObjectTypeCount>, Error>::Ok({});
        }
        auto result = is_browse_all ? ExecuteMaterialized(*stmt)
                                     : ExecuteMaterialized(*stmt, query);
        if (result->HasError()) {
            return Result<std::vector<ObjectTypeCount>, Error>::Err(
                MakeStoreError("ListObjectTypeCounts", result->GetError()));
        }

        std::vector<ObjectTypeCount> counts;
        for (idx_t row = 0; row < result->RowCount(); ++row) {
            ObjectTypeCount c;
            c.domain = ValueToStringOrEmpty(result->GetValue(0, row));
            c.object_type = ValueToStringOrEmpty(result->GetValue(1, row));
            c.count = result->GetValue(2, row).IsNull() ? 0 : result->GetValue<int64_t>(2, row);
            counts.push_back(std::move(c));
        }
        return Result<std::vector<ObjectTypeCount>, Error>::Ok(std::move(counts));
    } catch (const std::exception& ex) {
        return Result<std::vector<ObjectTypeCount>, Error>::Err(
            MakeStoreError("ListObjectTypeCounts", ex.what()));
    }
}

Result<std::vector<DuckDbCatalogStore::ObjectSubtypeCount>, Error>
DuckDbCatalogStore::ListObjectSubtypeCounts(const std::string& query) {
    try {
        const bool is_browse_all = query.empty() || query == "*";
        std::ostringstream sql;
        if (is_browse_all) {
            sql << "SELECT domain, object_type, object_subtype, COUNT(*) AS cnt FROM entities e "
                   "WHERE object_subtype IS NOT NULL";
        } else {
            sql << "SELECT domain, object_type, object_subtype, COUNT(*) AS cnt FROM entities e "
                   "WHERE object_subtype IS NOT NULL "
                   "AND fts_main_search_docs.match_bm25(e.id, $1) IS NOT NULL";
        }
        sql << " GROUP BY domain, object_type, object_subtype "
               "ORDER BY domain, object_type, object_subtype";

        auto stmt = impl_->con->Prepare(sql.str());
        if (stmt->HasError()) {
            return Result<std::vector<ObjectSubtypeCount>, Error>::Ok({});
        }
        auto result = is_browse_all ? ExecuteMaterialized(*stmt)
                                     : ExecuteMaterialized(*stmt, query);
        if (result->HasError()) {
            return Result<std::vector<ObjectSubtypeCount>, Error>::Err(
                MakeStoreError("ListObjectSubtypeCounts", result->GetError()));
        }

        std::vector<ObjectSubtypeCount> counts;
        for (idx_t row = 0; row < result->RowCount(); ++row) {
            ObjectSubtypeCount c;
            c.domain = ValueToStringOrEmpty(result->GetValue(0, row));
            c.object_type = ValueToStringOrEmpty(result->GetValue(1, row));
            c.object_subtype = ValueToStringOrEmpty(result->GetValue(2, row));
            c.count = result->GetValue(3, row).IsNull() ? 0 : result->GetValue<int64_t>(3, row);
            counts.push_back(std::move(c));
        }
        return Result<std::vector<ObjectSubtypeCount>, Error>::Ok(std::move(counts));
    } catch (const std::exception& ex) {
        return Result<std::vector<ObjectSubtypeCount>, Error>::Err(
            MakeStoreError("ListObjectSubtypeCounts", ex.what()));
    }
}

Result<void, Error> DuckDbCatalogStore::ApplyOverlay(const EntityId& id,
                                                       const OverlayFields& fields,
                                                       const std::string& curated_by) {
    try {
        std::vector<std::string> set_clauses;
        duckdb::vector<duckdb::Value> params;
        int param_index = 1;

        auto add_field = [&](const char* column, const std::optional<std::string>& value) {
            if (!value.has_value()) return;
            set_clauses.push_back(std::string(column) + " = $" + std::to_string(param_index++));
            params.push_back(duckdb::Value(*value));
        };
        add_field("biz_definition", fields.definition);
        add_field("biz_owner", fields.owner);
        add_field("biz_lob", fields.lob);
        add_field("biz_confidentiality", fields.confidentiality);

        if (set_clauses.empty()) {
            return Result<void, Error>::Ok();  // nothing to change
        }
        set_clauses.push_back("biz_curated_by = $" + std::to_string(param_index++));
        params.push_back(duckdb::Value(curated_by));
        set_clauses.push_back("biz_curated_at = now()");

        std::ostringstream sql;
        sql << "UPDATE entities SET ";
        for (size_t i = 0; i < set_clauses.size(); ++i) {
            if (i > 0) sql << ", ";
            sql << set_clauses[i];
        }
        sql << " WHERE id = $" << param_index;
        params.push_back(duckdb::Value(id.Value()));

        auto stmt = impl_->con->Prepare(sql.str());
        if (stmt->HasError()) {
            return Result<void, Error>::Err(MakeStoreError("ApplyOverlay", stmt->GetError()));
        }
        auto result = ExecuteMaterializedParams(*stmt, std::move(params));
        if (result->HasError()) {
            return Result<void, Error>::Err(MakeStoreError("ApplyOverlay", result->GetError()));
        }
    } catch (const std::exception& ex) {
        return Result<void, Error>::Err(MakeStoreError("ApplyOverlay", ex.what()));
    }
    return Result<void, Error>::Ok();
}

Result<std::vector<std::string>, Error> DuckDbCatalogStore::ListEntityIds(
    const std::vector<std::string>& package_or_infoarea_filter, CatalogScopeKind kind) {
    try {
        std::unique_ptr<duckdb::MaterializedQueryResult> result;
        if (package_or_infoarea_filter.empty()) {
            result = impl_->con->Query("SELECT id FROM entities");
        } else {
            std::ostringstream sql;
            sql << "SELECT id FROM entities WHERE package_or_infoarea IN (";
            duckdb::vector<duckdb::Value> params;
            for (size_t i = 0; i < package_or_infoarea_filter.size(); ++i) {
                if (i > 0) sql << ", ";
                sql << "$" << (i + 1);
                params.push_back(duckdb::Value(package_or_infoarea_filter[i]));
            }
            sql << ")";
            if (kind == CatalogScopeKind::Package) sql << " AND domain <> 'BW'";
            if (kind == CatalogScopeKind::Infoarea) sql << " AND domain = 'BW'";
            auto stmt = impl_->con->Prepare(sql.str());
            if (stmt->HasError()) {
                return Result<std::vector<std::string>, Error>::Err(
                    MakeStoreError("ListEntityIds", stmt->GetError()));
            }
            result = ExecuteMaterializedParams(*stmt, std::move(params));
        }
        if (result->HasError()) {
            return Result<std::vector<std::string>, Error>::Err(
                MakeStoreError("ListEntityIds", result->GetError()));
        }
        std::vector<std::string> ids;
        ids.reserve(result->RowCount());
        for (idx_t row = 0; row < result->RowCount(); ++row) {
            ids.push_back(ValueToStringOrEmpty(result->GetValue(0, row)));
        }
        return Result<std::vector<std::string>, Error>::Ok(std::move(ids));
    } catch (const std::exception& ex) {
        return Result<std::vector<std::string>, Error>::Err(MakeStoreError("ListEntityIds", ex.what()));
    }
}

Result<std::vector<std::string>, Error> DuckDbCatalogStore::ListUnreferencedInfoObjects() {
    using R = Result<std::vector<std::string>, Error>;
    try {
        // Kept: what an edge of any other object touches, and what a kept one
        // leads to. Reachability rather than a count, as InfoObjects can refer
        // to each other in circles.
        const std::string suffix = kDefinitionOwnerSuffix;
        auto result = impl_->con->Query(R"sql(
WITH RECURSIVE
candidates AS (
    SELECT id FROM entities
    WHERE domain = 'BW' AND object_type = 'IOBJ' AND package_or_infoarea IS NULL),
links AS (
    SELECT from_id, to_id,
           regexp_replace(coalesce(owner_id, from_id), ')sql" + suffix + R"sql($', '') AS owner
    FROM edges),
kept(id) AS (
    SELECT c.id FROM candidates c
    JOIN links l ON (l.from_id = c.id OR l.to_id = c.id)
    WHERE l.owner NOT IN (SELECT id FROM candidates)
    UNION
    SELECT l.to_id FROM kept k
    JOIN links l ON l.from_id = k.id
    WHERE l.to_id IN (SELECT id FROM candidates))
SELECT id FROM candidates WHERE id NOT IN (SELECT id FROM kept) ORDER BY id
)sql");
        if (result->HasError()) {
            return R::Err(MakeStoreError("ListUnreferencedInfoObjects", result->GetError()));
        }
        std::vector<std::string> ids;
        for (idx_t row = 0; row < result->RowCount(); ++row) {
            ids.push_back(ValueToStringOrEmpty(result->GetValue(0, row)));
        }
        return R::Ok(std::move(ids));
    } catch (const std::exception& ex) {
        return R::Err(MakeStoreError("ListUnreferencedInfoObjects", ex.what()));
    }
}

Result<void, Error> DuckDbCatalogStore::UpsertEntitiesAndFields(
    const std::vector<CatalogEntity>& entities, const std::vector<CatalogField>& fields) {
    auto& con = *impl_->con;
    try {
        // A freshly extracted CatalogEntity from CatalogBuild never carries
        // biz_* — those come only from catalog annotate. Re-deriving an
        // entity via `catalog sync` must not silently wipe curation that's
        // already in the store, so carry forward any existing biz_* fields
        // the incoming entity doesn't set itself.
        std::vector<CatalogEntity> merged_entities;
        merged_entities.reserve(entities.size());
        for (const auto& e : entities) {
            CatalogEntity merged = e;
            auto existing = GetEntity(e.id);
            if (existing.IsErr()) return Result<void, Error>::Err(std::move(existing).Error());
            if (existing.Value().has_value()) {
                const auto& prior = *existing.Value();
                if (!merged.biz_definition.has_value()) merged.biz_definition = prior.biz_definition;
                if (!merged.biz_owner.has_value()) merged.biz_owner = prior.biz_owner;
                if (!merged.biz_lob.has_value()) merged.biz_lob = prior.biz_lob;
                if (!merged.biz_confidentiality.has_value()) {
                    merged.biz_confidentiality = prior.biz_confidentiality;
                }
                if (!merged.biz_curated_by.has_value()) merged.biz_curated_by = prior.biz_curated_by;
                if (!merged.biz_curated_at.has_value()) merged.biz_curated_at = prior.biz_curated_at;
            }
            merged_entities.push_back(std::move(merged));
        }

        std::vector<EntityId> ids;
        for (const auto& e : entities) ids.push_back(e.id);
        auto stored_hashes = GetContentHashes(ids);
        if (stored_hashes.IsErr()) {
            return Result<void, Error>::Err(std::move(stored_hashes).Error());
        }

        con.BeginTransaction();

        auto delete_entity_stmt = con.Prepare("DELETE FROM entities WHERE id = $1");
        auto delete_fields_stmt = con.Prepare("DELETE FROM fields WHERE entity_id = $1");
        for (auto& e : merged_entities) {
            ExecuteMaterialized(*delete_entity_stmt, e.id.Value());
            ExecuteMaterialized(*delete_fields_stmt, e.id.Value());
            // Detail that was not read says nothing about the stored rows.
            if (!e.bw.has_value()) continue;
            if (LacksRoutineSource(*e.bw)) {
                auto stored = GetBwRows(e.id);
                if (stored.IsErr()) throw std::runtime_error(stored.Error().message);
                KeepStoredRoutineSource(*e.bw, stored.Value());
            }
            const bool has_raw =
                std::any_of(e.bw->rows.begin(), e.bw->rows.end(),
                            [](const CatalogBwRow& row) { return row.table == "bw_raw"; });
            for (const auto& table : BwTables()) {
                if (!has_raw && std::string(table.name) == "bw_raw") continue;
                DeleteBwRows(con, table.name, e.id.Value());
            }
        }

        BwRowsByTable bw_rows;
        auto fields_by_entity = GroupByEntity(fields);
        {
            duckdb::Appender app(con, "entities");
            // Skip duplicate entity ids (PRIMARY KEY) — see WriteFeed.
            std::unordered_set<std::string> seen_entity_ids;
            for (const auto& e : merged_entities) {
                if (!seen_entity_ids.insert(e.id.Value()).second) continue;
                CollectBwRows(e, bw_rows);
                app.BeginRow();
                app.Append<const char*>(e.id.Value().c_str());
                app.Append<const char*>(e.system_sid.c_str());
                app.Append<const char*>(ToString(e.domain).c_str());
                app.Append<const char*>(e.object_type.c_str());
                AppendOptString(app, e.object_subtype);
                app.Append<const char*>(e.technical_name.c_str());
                app.Append<const char*>(e.display_name.c_str());
                AppendOptString(app, e.package_or_infoarea);
                AppendOptString(app, e.created_by);
                AppendOptString(app, e.changed_by);
                AppendOptString(app, e.changed_at);
                AppendOptString(app, e.biz_definition);
                AppendOptString(app, e.biz_owner);
                AppendOptString(app, e.biz_lob);
                AppendOptString(app, e.biz_confidentiality);
                AppendOptString(app, e.biz_curated_by);
                AppendOptString(app, e.biz_curated_at);
                app.Append<const char*>(e.extracted_at.c_str());
                if (e.raw_json.empty()) {
                    app.Append<std::nullptr_t>(nullptr);
                } else {
                    app.Append<const char*>(e.raw_json.c_str());
                }
                AppendOptString(app, e.source_table);
                AppendOptString(app, e.abap_package);
                const auto& known = stored_hashes.Value();
                const auto stored = known.find(e.id.Value());
                const auto hash = CatalogContentHash(
                    e, fields_by_entity[e.id.Value()],
                    stored == known.end() ? std::string() : stored->second);
                app.Append<const char*>(hash.c_str());
                app.EndRow();
            }
            app.Close();
        }
        {
            duckdb::Appender app(con, "fields");
            // Skip duplicate field ids (PRIMARY KEY) — see WriteFeed.
            std::unordered_set<std::string> seen_field_ids;
            for (const auto& f : fields) {
                if (!seen_field_ids.insert(f.id).second) continue;
                app.BeginRow();
                app.Append<const char*>(f.id.c_str());
                app.Append<const char*>(f.entity_id.Value().c_str());
                app.Append<const char*>(f.name.c_str());
                AppendOptString(app, f.role);
                AppendOptString(app, f.description);
                AppendOptString(app, f.data_type);
                AppendOptInt(app, f.length);
                AppendOptInt(app, f.decimals);
                AppendOptString(app, f.aggregation);
                AppendOptString(app, f.unit);
                AppendOptString(app, f.formula);
                app.Append<bool>(f.is_key);
                AppendOptString(app, f.check_table);
                AppendOptString(app, f.fixed_values_json);
                AppendOptString(app, f.source_expression);
                AppendOptString(app, f.annotations_json);
                app.EndRow();
            }
            app.Close();
        }

        AppendBwRows(con, bw_rows);
        con.Commit();

        // FTS rebuild must run after the commit — see RebuildFtsIndex (#27).
        RebuildFtsIndex(con);
    } catch (const std::exception& ex) {
        con.Rollback();
        return Result<void, Error>::Err(MakeStoreError("UpsertEntitiesAndFields", ex.what()));
    }
    return Result<void, Error>::Ok();
}

Result<std::map<std::string, std::string>, Error> DuckDbCatalogStore::GetContentHashes(
    const std::vector<EntityId>& ids) {
    using R = Result<std::map<std::string, std::string>, Error>;
    std::map<std::string, std::string> hashes;
    if (ids.empty()) return R::Ok(std::move(hashes));
    try {
        std::vector<std::string> values;
        for (const auto& id : ids) values.push_back(id.Value());
        duckdb::vector<duckdb::Value> params;
        const auto sql = "SELECT id, content_hash FROM entities WHERE content_hash IS NOT NULL "
                         "AND id IN (" + Placeholders(values, params) + ")";
        auto stmt = impl_->con->Prepare(sql);
        if (stmt->HasError()) return R::Err(MakeStoreError("GetContentHashes", stmt->GetError()));
        auto result = ExecuteMaterializedParams(*stmt, std::move(params));
        if (result->HasError()) {
            return R::Err(MakeStoreError("GetContentHashes", result->GetError()));
        }
        for (idx_t row = 0; row < result->RowCount(); ++row) {
            hashes.emplace(ValueToStringOrEmpty(result->GetValue(0, row)),
                           ValueToStringOrEmpty(result->GetValue(1, row)));
        }
        return R::Ok(std::move(hashes));
    } catch (const std::exception& ex) {
        return R::Err(MakeStoreError("GetContentHashes", ex.what()));
    }
}

Result<void, Error> DuckDbCatalogStore::RefreshExtractedAt(const std::vector<EntityId>& ids,
                                                           const std::string& extracted_at) {
    if (ids.empty()) return Result<void, Error>::Ok();
    try {
        std::vector<std::string> values;
        for (const auto& id : ids) values.push_back(id.Value());
        duckdb::vector<duckdb::Value> params{duckdb::Value(extracted_at)};
        const auto sql = "UPDATE entities SET extracted_at = $1 WHERE id IN (" +
                         Placeholders(values, params) + ")";
        auto stmt = impl_->con->Prepare(sql);
        if (stmt->HasError()) {
            return Result<void, Error>::Err(
                MakeStoreError("RefreshExtractedAt", stmt->GetError()));
        }
        auto result = ExecuteMaterializedParams(*stmt, std::move(params));
        if (result->HasError()) {
            return Result<void, Error>::Err(
                MakeStoreError("RefreshExtractedAt", result->GetError()));
        }
    } catch (const std::exception& ex) {
        return Result<void, Error>::Err(MakeStoreError("RefreshExtractedAt", ex.what()));
    }
    return Result<void, Error>::Ok();
}

Result<std::vector<CatalogEdge>, Error> DuckDbCatalogStore::GetStoredEdges(
    const std::vector<std::string>& ids, const std::vector<std::string>& owners) {
    using R = Result<std::vector<CatalogEdge>, Error>;
    std::vector<CatalogEdge> edges;
    if (ids.empty() && owners.empty()) return R::Ok(std::move(edges));
    try {
        duckdb::vector<duckdb::Value> params;
        std::string where;
        if (!ids.empty()) where = "id IN (" + Placeholders(ids, params) + ")";
        if (!owners.empty()) {
            // As UpsertEdges deletes: an edge of version 1 has no owner.
            const auto list = Placeholders(owners, params);
            where += (where.empty() ? "" : " OR ") + ("owner_id IN (" + list + ")") +
                     " OR (owner_id IS NULL AND from_id IN (" + list +
                     ") AND kind IN ('uses', 'fk', 'association'))";
        }
        auto stmt = impl_->con->Prepare(
            "SELECT id, from_id, to_id, kind, field_mapping, resolution, extracted_at, detail, "
            "owner_id FROM edges WHERE " + where);
        if (stmt->HasError()) return R::Err(MakeStoreError("GetStoredEdges", stmt->GetError()));
        auto result = ExecuteMaterializedParams(*stmt, std::move(params));
        if (result->HasError()) {
            return R::Err(MakeStoreError("GetStoredEdges", result->GetError()));
        }
        for (idx_t row = 0; row < result->RowCount(); ++row) {
            CatalogEdge edge(
                EntityId::Create(ValueToStringOrEmpty(result->GetValue(1, row))).Value(),
                EntityId::Create(ValueToStringOrEmpty(result->GetValue(2, row))).Value());
            edge.id = ValueToStringOrEmpty(result->GetValue(0, row));
            edge.kind = ValueToStringOrEmpty(result->GetValue(3, row));
            edge.field_mapping_json = ValueToStringOrEmpty(result->GetValue(4, row));
            edge.resolution = ValueToStringOrEmpty(result->GetValue(5, row));
            edge.extracted_at = ValueToStringOrEmpty(result->GetValue(6, row));
            edge.detail_json = ValueToOptString(result->GetValue(7, row));
            edge.owner_id = ValueToStringOrEmpty(result->GetValue(8, row));
            edges.push_back(std::move(edge));
        }
        return R::Ok(std::move(edges));
    } catch (const std::exception& ex) {
        return R::Err(MakeStoreError("GetStoredEdges", ex.what()));
    }
}

Result<void, Error> DuckDbCatalogStore::DeleteEntities(const std::vector<EntityId>& ids) {
    auto& con = *impl_->con;
    try {
        con.BeginTransaction();
        auto delete_entity_stmt = con.Prepare("DELETE FROM entities WHERE id = $1");
        auto delete_fields_stmt = con.Prepare("DELETE FROM fields WHERE entity_id = $1");
        // Also the edges read from the definition of the object.
        auto delete_edges_stmt = con.Prepare(
            std::string("DELETE FROM edges WHERE owner_id = $1 OR owner_id = $1 || '") +
            kDefinitionOwnerSuffix + "' OR from_id = $1");
        for (const auto& id : ids) {
            for (const auto& table : BwTables()) DeleteBwRows(con, table.name, id.Value());
            ExecuteMaterialized(*delete_entity_stmt, id.Value());
            ExecuteMaterialized(*delete_fields_stmt, id.Value());
            ExecuteMaterialized(*delete_edges_stmt, id.Value());
        }
        con.Commit();

        // FTS rebuild must run after the commit — see RebuildFtsIndex (#27).
        RebuildFtsIndex(con);
    } catch (const std::exception& ex) {
        con.Rollback();
        return Result<void, Error>::Err(MakeStoreError("DeleteEntities", ex.what()));
    }
    return Result<void, Error>::Ok();
}

Result<void, Error> DuckDbCatalogStore::UpsertEdges(
    const std::vector<CatalogEdge>& all_edges, const std::vector<std::string>& complete_owners) {
    auto& con = *impl_->con;
    const auto edges = UniqueEdges(all_edges);
    try {
        con.BeginTransaction();

        // An edge of version 1 has no owner. Outside BW that is always its start.
        auto delete_owned_stmt = con.Prepare(
            "DELETE FROM edges WHERE owner_id = $1 OR (owner_id IS NULL AND from_id = $1 "
            "AND kind IN ('uses', 'fk', 'association'))");
        for (const auto& owner : complete_owners) {
            ExecuteMaterialized(*delete_owned_stmt, owner);
        }
        auto delete_edge_stmt = con.Prepare("DELETE FROM edges WHERE id = $1");
        for (const auto& e : edges) {
            ExecuteMaterialized(*delete_edge_stmt, e.id);
        }

        {
            duckdb::Appender app(con, "edges");
            for (const auto& e : edges) {
                app.BeginRow();
                app.Append<const char*>(e.id.c_str());
                app.Append<const char*>(e.from_id.Value().c_str());
                app.Append<const char*>(e.to_id.Value().c_str());
                app.Append<const char*>(e.kind.c_str());
                if (e.field_mapping_json.empty()) {
                    app.Append<std::nullptr_t>(nullptr);
                } else {
                    app.Append<const char*>(e.field_mapping_json.c_str());
                }
                app.Append<const char*>(e.resolution.c_str());
                app.Append<const char*>(e.extracted_at.c_str());
                AppendOptString(app, e.detail_json);
                app.Append<const char*>(
                    (e.owner_id.empty() ? e.from_id.Value() : e.owner_id).c_str());
                app.EndRow();
            }
            app.Close();
        }

        con.Commit();
    } catch (const std::exception& ex) {
        con.Rollback();
        return Result<void, Error>::Err(MakeStoreError("UpsertEdges", ex.what()));
    }
    return Result<void, Error>::Ok();
}

Result<void, Error> DuckDbCatalogStore::RecordSyncRun(const CatalogSyncRunSummary& run) {
    try {
        auto stmt = impl_->con->Prepare(
            "INSERT INTO sync_runs (id, started_at, finished_at, mode, scope, added, changed, "
            "removed, status, manifest_json, unchanged) "
            "VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9, $10, $11)");
        if (stmt->HasError()) {
            return Result<void, Error>::Err(MakeStoreError("RecordSyncRun", stmt->GetError()));
        }
        duckdb::vector<duckdb::Value> params;
        params.push_back(duckdb::Value(run.id));
        params.push_back(duckdb::Value::TIMESTAMP(duckdb::Timestamp::FromString(run.started_at, false)));
        params.push_back(duckdb::Value::TIMESTAMP(duckdb::Timestamp::FromString(run.finished_at, false)));
        params.push_back(duckdb::Value(run.mode));
        params.push_back(duckdb::Value(run.scope));
        params.push_back(duckdb::Value::INTEGER(run.added));
        params.push_back(duckdb::Value::INTEGER(run.changed));
        params.push_back(duckdb::Value::INTEGER(run.removed));
        params.push_back(duckdb::Value(run.status));
        const nlohmann::json manifest = {{"incomplete_scopes", run.incomplete_scopes},
                                         {"warnings", run.warnings}};
        params.push_back(duckdb::Value(
            manifest.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace)));
        params.push_back(duckdb::Value::INTEGER(run.unchanged));

        auto result = ExecuteMaterializedParams(*stmt, std::move(params));
        if (result->HasError()) {
            return Result<void, Error>::Err(MakeStoreError("RecordSyncRun", result->GetError()));
        }
    } catch (const std::exception& ex) {
        return Result<void, Error>::Err(MakeStoreError("RecordSyncRun", ex.what()));
    }
    return Result<void, Error>::Ok();
}

Result<void, Error> DuckDbCatalogStore::ResetSyncCheckpoint(
    const std::string& sid, const std::vector<std::string>& packages,
    const std::vector<std::string>& infoareas, const std::string& read_options) {
    auto& con = *impl_->con;
    try {
        con.BeginTransaction();
        con.Query("DELETE FROM sync_checkpoint");
        con.Query("DELETE FROM sync_checkpoint_items");

        auto stmt = con.Prepare(
            "INSERT INTO sync_checkpoint (sid, packages, infoareas, status, reason, started_at, "
            "updated_at, read_options) VALUES ($1, $2, $3, 'in_progress', NULL, current_timestamp, "
            "current_timestamp, $4)");
        if (stmt->HasError()) {
            con.Rollback();
            return Result<void, Error>::Err(MakeStoreError("ResetSyncCheckpoint", stmt->GetError()));
        }
        ExecuteMaterialized(*stmt, sid, nlohmann::json(packages).dump(),
                            nlohmann::json(infoareas).dump(), read_options);

        con.Commit();
    } catch (const std::exception& ex) {
        con.Rollback();
        return Result<void, Error>::Err(MakeStoreError("ResetSyncCheckpoint", ex.what()));
    }
    return Result<void, Error>::Ok();
}

Result<void, Error> DuckDbCatalogStore::RecordSyncCheckpointItem(
    const std::string& kind, const std::string& name, int entities, int fields) {
    auto& con = *impl_->con;
    try {
        con.BeginTransaction();
        auto delete_stmt =
            con.Prepare("DELETE FROM sync_checkpoint_items WHERE kind = $1 AND name = $2");
        ExecuteMaterialized(*delete_stmt, kind, name);

        auto insert_stmt =
            con.Prepare("INSERT INTO sync_checkpoint_items VALUES ($1, $2, $3, $4, current_timestamp)");
        ExecuteMaterialized(*insert_stmt, kind, name, entities, fields);

        con.Query("UPDATE sync_checkpoint SET updated_at = current_timestamp");
        con.Commit();
    } catch (const std::exception& ex) {
        con.Rollback();
        return Result<void, Error>::Err(MakeStoreError("RecordSyncCheckpointItem", ex.what()));
    }
    return Result<void, Error>::Ok();
}

Result<void, Error> DuckDbCatalogStore::MarkSyncCheckpointInterrupted(const std::string& reason) {
    try {
        auto stmt = impl_->con->Prepare(
            "UPDATE sync_checkpoint SET status = 'interrupted', reason = $1, "
            "updated_at = current_timestamp");
        if (stmt->HasError()) {
            return Result<void, Error>::Err(
                MakeStoreError("MarkSyncCheckpointInterrupted", stmt->GetError()));
        }
        auto result = ExecuteMaterialized(*stmt, reason);
        if (result->HasError()) {
            return Result<void, Error>::Err(
                MakeStoreError("MarkSyncCheckpointInterrupted", result->GetError()));
        }
    } catch (const std::exception& ex) {
        return Result<void, Error>::Err(MakeStoreError("MarkSyncCheckpointInterrupted", ex.what()));
    }
    return Result<void, Error>::Ok();
}

Result<void, Error> DuckDbCatalogStore::MarkSyncCheckpointCompleted() {
    try {
        auto result = impl_->con->Query(
            "UPDATE sync_checkpoint SET status = 'completed', reason = NULL, "
            "updated_at = current_timestamp");
        if (result->HasError()) {
            return Result<void, Error>::Err(
                MakeStoreError("MarkSyncCheckpointCompleted", result->GetError()));
        }
    } catch (const std::exception& ex) {
        return Result<void, Error>::Err(MakeStoreError("MarkSyncCheckpointCompleted", ex.what()));
    }
    return Result<void, Error>::Ok();
}

Result<SyncCheckpointState, Error> DuckDbCatalogStore::LoadSyncCheckpoint() {
    try {
        SyncCheckpointState state;
        auto row =
            impl_->con->Query(
            "SELECT sid, packages, infoareas, status, read_options FROM sync_checkpoint LIMIT 1");
        if (row->HasError()) {
            return Result<SyncCheckpointState, Error>::Err(
                MakeStoreError("LoadSyncCheckpoint", row->GetError()));
        }
        if (row->RowCount() == 0) {
            return Result<SyncCheckpointState, Error>::Ok(state);  // exists=false
        }

        state.exists = true;
        state.sid = ValueToStringOrEmpty(row->GetValue(0, 0));
        try {
            state.requested_packages =
                nlohmann::json::parse(ValueToStringOrEmpty(row->GetValue(1, 0)))
                    .get<std::vector<std::string>>();
            state.requested_infoareas =
                nlohmann::json::parse(ValueToStringOrEmpty(row->GetValue(2, 0)))
                    .get<std::vector<std::string>>();
        } catch (const nlohmann::json::exception&) {
            // We write this JSON ourselves — a parse failure here would mean
            // file corruption, not a real input to validate against.
        }
        state.read_options = ValueToStringOrEmpty(row->GetValue(4, 0));
        state.interrupted = (ValueToStringOrEmpty(row->GetValue(3, 0)) == "interrupted");

        auto items = impl_->con->Query("SELECT kind, name FROM sync_checkpoint_items");
        if (items->HasError()) {
            return Result<SyncCheckpointState, Error>::Err(
                MakeStoreError("LoadSyncCheckpoint", items->GetError()));
        }
        for (idx_t r = 0; r < items->RowCount(); ++r) {
            auto kind = ValueToStringOrEmpty(items->GetValue(0, r));
            auto name = ValueToStringOrEmpty(items->GetValue(1, r));
            if (kind == "infoarea") {
                state.completed_infoareas.insert(name);
            } else {
                state.completed_packages.insert(name);
            }
        }
        return Result<SyncCheckpointState, Error>::Ok(std::move(state));
    } catch (const std::exception& ex) {
        return Result<SyncCheckpointState, Error>::Err(MakeStoreError("LoadSyncCheckpoint", ex.what()));
    }
}

Result<int, Error> DuckDbCatalogStore::SchemaVersion() {
    try {
        auto result = impl_->con->Query(
            "SELECT version FROM schema_version ORDER BY applied_at DESC LIMIT 1");
        if (result->HasError() || result->RowCount() == 0) {
            return Result<int, Error>::Ok(kSchemaVersion);
        }
        return Result<int, Error>::Ok(result->GetValue<int32_t>(0, 0));
    } catch (const std::exception& ex) {
        return Result<int, Error>::Err(MakeStoreError("SchemaVersion", ex.what()));
    }
}

Result<int64_t, Error> DuckDbCatalogStore::EntityCount() {
    try {
        auto result = impl_->con->Query("SELECT COUNT(*) FROM entities");
        if (result->HasError()) {
            return Result<int64_t, Error>::Err(MakeStoreError("EntityCount", result->GetError()));
        }
        return Result<int64_t, Error>::Ok(result->GetValue<int64_t>(0, 0));
    } catch (const std::exception& ex) {
        return Result<int64_t, Error>::Err(MakeStoreError("EntityCount", ex.what()));
    }
}

} // namespace erpl_adt

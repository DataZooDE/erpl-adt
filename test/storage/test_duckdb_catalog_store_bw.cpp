#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/catalog_ids.hpp>
#include <erpl_adt/storage/duckdb_catalog_store.hpp>

#ifndef DUCKDB_STATIC_BUILD
#define DUCKDB_STATIC_BUILD  // as the library is linked; needed by MSVC
#endif
#include <duckdb.hpp>

#include <filesystem>
#include <string>
#include <vector>

using namespace erpl_adt;

namespace {

CatalogEntity BwEntity(const std::string& type, const std::string& name) {
    CatalogEntity entity(DeriveEntityId("A4H", CatalogDomain::Bw, type, name));
    entity.system_sid = "A4H";
    entity.domain = CatalogDomain::Bw;
    entity.object_type = type;
    entity.technical_name = name;
    entity.display_name = name;
    entity.package_or_infoarea = "0AREA";
    entity.extracted_at = "2026-12-23T10:00:00Z";
    return entity;
}

CatalogBwRow Row(const std::string& table, nlohmann::json values) {
    CatalogBwRow row;
    row.table = table;
    row.values = std::move(values);
    return row;
}

CatalogEntity Adso(const std::string& model, const std::string& field) {
    auto entity = BwEntity("ADSO", "ZADSO");
    CatalogBwDetail bw;
    bw.rows.push_back(Row("bw_adso_settings", {{"model_type", model},
                                               {"activate_data", true},
                                               {"settings", {{"newFlag", "x"}}}}));
    bw.rows.push_back(Row("bw_provider_fields", {{"ordinal", 0},
                                                 {"name", field},
                                                 {"role", "key_figure"},
                                                 {"is_key", false},
                                                 {"precision", 13}}));
    entity.bw = bw;
    return entity;
}

std::vector<CatalogBwRow> Rows(DuckDbCatalogStore& store, const EntityId& id,
                               const std::string& table) {
    auto all = store.GetBwRows(id);
    REQUIRE(all.IsOk());
    std::vector<CatalogBwRow> out;
    for (const auto& row : all.Value()) {
        if (row.table == table) out.push_back(row);
    }
    return out;
}

std::shared_ptr<DuckDbCatalogStore> MemoryStore() {
    auto opened = DuckDbCatalogStore::Open(":memory:");
    REQUIRE(opened.IsOk());
    return std::shared_ptr<DuckDbCatalogStore>(std::move(opened).Value());
}

const std::vector<std::string> kBwTables = {
    "bw_infoobjects",  "bw_iobj_attributes", "bw_iobj_compounding", "bw_texts",
    "bw_provider_fields", "bw_adso_settings", "bw_hcpr_settings",   "bw_hcpr_nodes",      "bw_hcpr_inputs",
    "bw_hcpr_mappings", "bw_query_components", "bw_trfn_rules",     "bw_trfn_routines",
    "bw_dtp_settings", "bw_dtp_filters",     "bw_rsds_fields",      "bw_rsds_settings",
    "bw_trfn_settings", "bw_trfn_fields",    "bw_raw",              "bw_unknown_parts",
    "bw_availability",  "bw_chain_settings", "bw_chain_steps"};

// Every table with one row per object or element.
std::vector<std::string> DefinitionTables() {
    std::vector<std::string> tables;
    for (const auto& table : kBwTables) {
        if (table != "bw_raw" && table != "bw_unknown_parts") tables.push_back(table);
    }
    return tables;
}

}  // namespace

TEST_CASE("DuckDbCatalogStore: bw rows are written and read back", "[storage][duckdb][bw]") {
    auto store = MemoryStore();
    CatalogFeed feed;
    feed.entities = {Adso("standard", "AMOUNT")};
    REQUIRE(store->WriteFeed(feed).IsOk());

    const auto settings = Rows(*store, feed.entities[0].id, "bw_adso_settings");
    REQUIRE(settings.size() == 1);
    CHECK(settings[0].values.at("model_type") == "standard");
    CHECK(settings[0].values.at("activate_data") == true);
    CHECK(settings[0].values.at("settings").at("newFlag") == "x");
    const auto fields = Rows(*store, feed.entities[0].id, "bw_provider_fields");
    REQUIRE(fields.size() == 1);
    CHECK(fields[0].values.at("name") == "AMOUNT");
    CHECK(fields[0].values.at("precision") == 13);
    CHECK_FALSE(fields[0].values.contains("unit_element"));

    SECTION("an upsert replaces them") {
        REQUIRE(store->UpsertEntitiesAndFields({Adso("data_mart", "QTY")}, {}).IsOk());
        const auto now = Rows(*store, feed.entities[0].id, "bw_provider_fields");
        REQUIRE(now.size() == 1);
        CHECK(now[0].values.at("name") == "QTY");
        CHECK(Rows(*store, feed.entities[0].id, "bw_adso_settings").size() == 1);
    }
    SECTION("an entity without detail keeps them") {
        REQUIRE(store->UpsertEntitiesAndFields({BwEntity("ADSO", "ZADSO")}, {}).IsOk());
        CHECK(Rows(*store, feed.entities[0].id, "bw_provider_fields").size() == 1);
    }
    SECTION("deleting the entity deletes them") {
        REQUIRE(store->DeleteEntities({feed.entities[0].id}).IsOk());
        CHECK(store->GetBwRows(feed.entities[0].id).Value().empty());
    }
    SECTION("a full rebuild clears them") {
        REQUIRE(store->WriteFeed(CatalogFeed{}).IsOk());
        CHECK(store->GetBwRows(feed.entities[0].id).Value().empty());
    }
}

TEST_CASE("DuckDbCatalogStore: stored source survives a sync that did not fetch it",
          "[storage][duckdb][bw]") {
    auto store = MemoryStore();
    auto entity = BwEntity("TRFN", "ZTRFN");
    CatalogBwDetail bw;
    bw.rows.push_back(Row("bw_trfn_routines", {{"ordinal", 0},
                                               {"kind", "start"},
                                               {"method", "M"},
                                               {"abap_source", "METHOD m."}}));
    bw.rows.push_back(Row("bw_raw", {{"media_type", "a/b"}, {"xml", "<x/>"}}));
    entity.bw = bw;
    REQUIRE(store->UpsertEntitiesAndFields({entity}, {}).IsOk());

    CatalogBwDetail later;
    later.rows.push_back(
        Row("bw_trfn_routines", {{"ordinal", 0}, {"kind", "start"}, {"method", "M"}}));
    entity.bw = later;
    REQUIRE(store->UpsertEntitiesAndFields({entity}, {}).IsOk());

    const auto routines = Rows(*store, entity.id, "bw_trfn_routines");
    REQUIRE(routines.size() == 1);
    CHECK(routines[0].values.at("abap_source") == "METHOD m.");
    const auto raw = Rows(*store, entity.id, "bw_raw");
    REQUIRE(raw.size() == 1);
    CHECK(raw[0].values.at("xml") == "<x/>");
}

TEST_CASE("DuckDbCatalogStore: a version 2 file is migrated to version 3",
          "[storage][duckdb][bw][migration]") {
    const auto path = std::filesystem::temp_directory_path() / "erpl_adt_v2_to_v3.duckdb";
    std::filesystem::remove(path);
    {
        duckdb::DuckDB db(path.string().c_str());
        duckdb::Connection con(db);
        auto made = con.Query(
            "CREATE TABLE schema_version (version INTEGER NOT NULL, applied_at TIMESTAMP NOT NULL);"
            "INSERT INTO schema_version VALUES (2, TIMESTAMP '2026-01-01 00:00:00');"
            "CREATE TABLE entities (id VARCHAR PRIMARY KEY, system_sid VARCHAR NOT NULL,"
            " domain VARCHAR NOT NULL, object_type VARCHAR NOT NULL, object_subtype VARCHAR,"
            " technical_name VARCHAR NOT NULL, display_name VARCHAR, package_or_infoarea VARCHAR,"
            " created_by VARCHAR, changed_by VARCHAR, changed_at TIMESTAMP, biz_definition VARCHAR,"
            " biz_owner VARCHAR, biz_lob VARCHAR, biz_confidentiality VARCHAR,"
            " biz_curated_by VARCHAR, biz_curated_at TIMESTAMP, extracted_at TIMESTAMP NOT NULL,"
            " raw_json VARCHAR, source_table VARCHAR, abap_package VARCHAR)");
        REQUIRE_FALSE(made->HasError());
        const auto id = DeriveEntityId("A4H", CatalogDomain::Bw, "ADSO", "ZOLD").Value();
        auto put = con.Query("INSERT INTO entities (id, system_sid, domain, object_type, "
                             "technical_name, display_name, extracted_at) VALUES ('" + id +
                             "', 'A4H', 'BW', 'ADSO', 'ZOLD', 'ZOLD', "
                             "TIMESTAMP '2026-01-01 00:00:00')");
        REQUIRE_FALSE(put->HasError());
    }
    {
        auto opened = DuckDbCatalogStore::Open(path.string());
        REQUIRE(opened.IsOk());
        auto& store = *opened.Value();
        CHECK(store.SchemaVersion().Value() == 5);
        const auto old = DeriveEntityId("A4H", CatalogDomain::Bw, "ADSO", "ZOLD");
        CHECK(store.GetEntity(old).Value().has_value());
        CHECK(store.GetBwRows(old).Value().empty());
    }
    {
        duckdb::DuckDB db(path.string().c_str());
        duckdb::Connection con(db);
        for (const auto& table : kBwTables) {
            INFO(table);
            CHECK_FALSE(con.Query("SELECT entity_id FROM " + table)->HasError());
        }
    }
    std::filesystem::remove(path);
}

// A version 3 file of an earlier build has bw_infoobjects without the newest column.
TEST_CASE("DuckDbCatalogStore: a missing bw column is added when the file is opened",
          "[storage][duckdb][bw][migration]") {
    const auto path = std::filesystem::temp_directory_path() / "erpl_adt_v3_column.duckdb";
    std::filesystem::remove(path);
    { REQUIRE(DuckDbCatalogStore::Open(path.string()).IsOk()); }
    {
        duckdb::DuckDB db(path.string().c_str());
        duckdb::Connection con(db);
        auto dropped =
            con.Query("ALTER TABLE bw_infoobjects DROP COLUMN IF EXISTS value_change_iobj");
        REQUIRE_FALSE(dropped->HasError());
    }
    {
        auto opened = DuckDbCatalogStore::Open(path.string());
        REQUIRE(opened.IsOk());
        auto& store = *opened.Value();
        auto entity = BwEntity("IOBJ", "ZKF");
        CatalogBwDetail bw;
        bw.rows.push_back(Row("bw_infoobjects", {{"iobj_type", "KYF"},
                                                 {"media_type", "a/b"},
                                                 {"value_change_iobj", "ZDELTA"}}));
        entity.bw = bw;
        REQUIRE(store.UpsertEntitiesAndFields({entity}, {}).IsOk());
        const auto rows = Rows(store, entity.id, "bw_infoobjects");
        REQUIRE(rows.size() == 1);
        CHECK(rows[0].values.value("value_change_iobj", "") == "ZDELTA");
        CHECK(rows[0].values.value("media_type", "") == "a/b");
    }
    std::filesystem::remove(path);
}

TEST_CASE("DuckDbCatalogStore: stored routine source stays with its class only",
          "[storage][duckdb][bw][routine]") {
    auto store = MemoryStore();
    auto entity = BwEntity("TRFN", "ZTRFN");
    const auto routine = [](const std::string& class_name) {
        return Row("bw_trfn_routines", {{"ordinal", 0},
                                        {"kind", "start"},
                                        {"class_name", class_name},
                                        {"method", "M"}});
    };
    auto first = routine("ZCL_OLD");
    first.values["abap_source"] = "METHOD m. \" old";
    first.values["source_uri"] = "/sap/bc/adt/oo/classes/zcl_old/source/main";
    entity.bw = CatalogBwDetail{{first}};
    REQUIRE(store->UpsertEntitiesAndFields({entity}, {}).IsOk());

    SECTION("the same class") {
        entity.bw = CatalogBwDetail{{routine("ZCL_OLD")}};
        REQUIRE(store->UpsertEntitiesAndFields({entity}, {}).IsOk());
        const auto rows = Rows(*store, entity.id, "bw_trfn_routines");
        REQUIRE(rows.size() == 1);
        CHECK(rows[0].values.value("abap_source", "") == "METHOD m. \" old");
    }
    SECTION("moved to another class") {
        entity.bw = CatalogBwDetail{{routine("ZCL_NEW")}};
        REQUIRE(store->UpsertEntitiesAndFields({entity}, {}).IsOk());
        const auto rows = Rows(*store, entity.id, "bw_trfn_routines");
        REQUIRE(rows.size() == 1);
        CHECK_FALSE(rows[0].values.contains("abap_source"));
        CHECK_FALSE(rows[0].values.contains("source_uri"));
    }
}

TEST_CASE("DuckDbCatalogStore: a bw row the tables cannot hold is an error",
          "[storage][duckdb][bw][strict]") {
    auto store = MemoryStore();
    auto entity = Adso("standard", "AMOUNT");
    REQUIRE(store->UpsertEntitiesAndFields({entity}, {}).IsOk());

    const std::vector<std::pair<std::string, CatalogBwRow>> bad = {
        {"bw_nothing", Row("bw_nothing", {{"name", "X"}})},
        {"no_such_column", Row("bw_provider_fields", {{"no_such_column", "X"}})},
        {"precision", Row("bw_provider_fields", {{"precision", "thirteen"}})},
        {"is_key", Row("bw_provider_fields", {{"is_key", "yes"}})},
        {"name", Row("bw_provider_fields", {{"name", 7}})},
    };
    for (const auto& [what, row] : bad) {
        INFO(what);
        auto broken = entity;
        broken.bw = CatalogBwDetail{{row}};
        for (const auto& result : {store->UpsertEntitiesAndFields({broken}, {}),
                                   store->WriteFeed(CatalogFeed{"1.0", "catalog.feed.v1", "A4H",
                                                                "", {broken}, {}, {}, {}})}) {
            REQUIRE(result.IsErr());
            CHECK(result.Error().message.find(what) != std::string::npos);
        }
        // Nothing of the failed write is stored.
        CHECK(Rows(*store, entity.id, "bw_provider_fields").size() == 1);
    }
}

TEST_CASE("DuckDbCatalogStore: every bw table round-trips its definition",
          "[storage][duckdb][bw][definition]") {
    auto store = MemoryStore();
    auto entity = BwEntity("ADSO", "ZADSO");
    const nlohmann::json definition = {{"name", "X"}, {"nested", {{"list", {1, 2}}}}};
    CatalogBwDetail bw;
    for (const auto& table : DefinitionTables()) {
        bw.rows.push_back(Row(table, {{"definition", definition}}));
    }
    entity.bw = bw;
    REQUIRE(store->UpsertEntitiesAndFields({entity}, {}).IsOk());
    for (const auto& table : DefinitionTables()) {
        INFO(table);
        const auto rows = Rows(*store, entity.id, table);
        REQUIRE(rows.size() == 1);
        CHECK(rows[0].values.at("definition") == definition);
    }
}

TEST_CASE("DuckDbCatalogStore: a version 3 file is migrated to version 4",
          "[storage][duckdb][bw][migration]") {
    const auto path = std::filesystem::temp_directory_path() / "erpl_adt_v3_to_v4.duckdb";
    std::filesystem::remove(path);
    const auto entity = Adso("standard", "AMOUNT");
    {
        auto opened = DuckDbCatalogStore::Open(path.string());
        REQUIRE(opened.IsOk());
        REQUIRE(opened.Value()->UpsertEntitiesAndFields({entity}, {}).IsOk());
    }
    {
        duckdb::DuckDB db(path.string().c_str());
        duckdb::Connection con(db);
        std::vector<std::string> statements = {"DROP TABLE bw_trfn_settings",
                                               "DROP TABLE bw_trfn_fields",
                                               "DROP TABLE bw_unknown_parts",
                                               "UPDATE schema_version SET version = 3"};
        for (const auto& table : DefinitionTables()) {
            if (table.rfind("bw_trfn_settings", 0) == 0 || table == "bw_trfn_fields") continue;
            statements.push_back("ALTER TABLE " + table + " DROP COLUMN definition");
        }
        for (const auto& sql : statements) {
            const auto result = con.Query(sql);
            INFO(result->GetError());
            REQUIRE_FALSE(result->HasError());
        }
    }
    // What was stored is still there; its definition comes with the next read.
    const auto check_old_rows = [&entity](DuckDbCatalogStore& store) {
        const auto rows = Rows(store, entity.id, "bw_adso_settings");
        REQUIRE(rows.size() == 1);
        CHECK(rows[0].values.at("model_type") == "standard");
        CHECK_FALSE(rows[0].values.contains("definition"));
    };
    {
        INFO("read-only, before any migration");
        auto opened = DuckDbCatalogStore::Open(path.string(), /*read_only=*/true);
        REQUIRE(opened.IsOk());
        CHECK(opened.Value()->SchemaVersion().Value() == 3);
        check_old_rows(*opened.Value());
    }
    {
        INFO("the opening that migrates");
        auto opened = DuckDbCatalogStore::Open(path.string());
        REQUIRE(opened.IsOk());
        CHECK(opened.Value()->SchemaVersion().Value() == 5);
    }
    {
        auto opened = DuckDbCatalogStore::Open(path.string());
        REQUIRE(opened.IsOk());
        auto& store = *opened.Value();
        CHECK(store.SchemaVersion().Value() == 5);
        check_old_rows(store);
        auto again = entity;
        again.bw->rows.front().values["definition"] = {{"name", "ZADSO"}};
        again.bw->rows.push_back(Row("bw_trfn_fields", {{"side", "source"},
                                                        {"ordinal", 0},
                                                        {"definition", {{"name", "F"}}}}));
        const auto written = store.UpsertEntitiesAndFields({again}, {});
        INFO((written.IsErr() ? written.Error().ToString() : std::string()));
        REQUIRE(written.IsOk());
        CHECK(Rows(store, entity.id, "bw_trfn_fields").size() == 1);
        bool filled = false;
        for (const auto& row : store.GetBwRows(entity.id).Value()) {
            if (row.table == again.bw->rows.front().table) {
                filled = filled || row.values.contains("definition");
            }
        }
        CHECK(filled);
    }
    std::filesystem::remove(path);
}

TEST_CASE("DuckDbCatalogStore: a batch keeps all of its writes or none",
          "[storage][duckdb][batch]") {
    auto store = DuckDbCatalogStore::Open(":memory:").Value();
    CatalogEntity entity(DeriveEntityId("A4H", CatalogDomain::Bw, "ADSO", "ZONE"));
    entity.system_sid = "A4H";
    entity.domain = CatalogDomain::Bw;
    entity.object_type = "ADSO";
    entity.technical_name = "ZONE";
    entity.extracted_at = "2026-07-19T10:00:00Z";

    const auto failed = store->InBatch([&]() -> Result<void, Error> {
        REQUIRE(store->UpsertEntitiesAndFields({entity}, {}).IsOk());
        return Result<void, Error>::Err(Error{"test", "", std::nullopt, "no", std::nullopt});
    });
    CHECK(failed.IsErr());
    CHECK(store->EntityCount().Value() == 0);
    CHECK(store->ListSystemIds().Value().empty());

    REQUIRE(store->InBatch([&] { return store->UpsertEntitiesAndFields({entity}, {}); }).IsOk());
    CHECK(store->EntityCount().Value() == 1);
    CHECK(store->ListSystemIds().Value() == std::set<std::string>{"A4H"});
}

TEST_CASE("DuckDbCatalogStore: the bw rows of many entities are read at once",
          "[storage][duckdb][bw]") {
    auto store = DuckDbCatalogStore::Open(":memory:").Value();
    std::vector<CatalogEntity> entities;
    std::vector<EntityId> ids;
    for (const char* name : {"ZA", "ZB", "ZC"}) {
        CatalogEntity entity(DeriveEntityId("A4H", CatalogDomain::Bw, "ADSO", name));
        entity.system_sid = "A4H";
        entity.domain = CatalogDomain::Bw;
        entity.object_type = "ADSO";
        entity.technical_name = name;
        entity.extracted_at = "2026-07-19T10:00:00Z";
        if (std::string(name) != "ZC") {
            entity.bw = CatalogBwDetail{{{"bw_iobj_compounding",
                                          {{"ordinal", 2}, {"compound_iobj", std::string(name) + "2"}}},
                                         {"bw_iobj_compounding",
                                          {{"ordinal", 1}, {"compound_iobj", std::string(name) + "1"}}}}};
        }
        ids.push_back(entity.id);
        entities.push_back(std::move(entity));
    }
    REQUIRE(store->UpsertEntitiesAndFields(entities, {}).IsOk());

    const auto rows = store->GetBwRowsOf(ids).Value();
    REQUIRE(rows.size() == 2);
    for (std::size_t i = 0; i < 2; ++i) {
        const auto& found = rows.at(ids[i].Value());
        const auto one = store->GetBwRows(ids[i]).Value();
        REQUIRE(found.size() == 2);
        REQUIRE(one.size() == 2);
        CHECK(found[0].values == one[0].values);
        CHECK(found[0].values.at("ordinal") == 1);
    }
    REQUIRE(store->DeleteEntities(ids).IsOk());
    CHECK(store->GetBwRowsOf(ids).Value().empty());
}

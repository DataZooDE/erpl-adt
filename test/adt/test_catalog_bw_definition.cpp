#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_json.hpp>
#include <erpl_adt/adt/catalog_bw.hpp>
#include <erpl_adt/adt/catalog_ids.hpp>
#include <erpl_adt/storage/duckdb_catalog_store.hpp>
#include "../../src/adt/catalog_bw_map.hpp"
#include "../../test/mocks/mock_adt_session.hpp"

#include <fstream>
#include <functional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

// Every bw_* row carries the typed JSON of what it stands for
// (docs/bw-rich-metadata-concept.md §8.3). The documents are the ones that hold
// every element of the schema.

using namespace erpl_adt;
using namespace erpl_adt::testing;
using nlohmann::json;

namespace {

std::string File(const std::string& name) {
    const std::string this_file = __FILE__;
    std::ifstream in(this_file.substr(0, this_file.find_last_of("/\\")) + "/../testdata/bw/" +
                         name,
                     std::ios::binary);
    REQUIRE(in.good());
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::string Schema(const std::string& stem) { return File("schema/" + stem + "_full.xml"); }

template <typename Read>
auto FromMock(const std::string& xml, Read read) {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto result = read(mock);
    REQUIRE(result.IsOk());
    return std::move(result).Value();
}

// The catalog entity of one exported object.
CatalogEntity MappedEntity(const BwExportedObject& object) {
    const BwInfoareaExport exported;
    const std::map<std::string, std::string> names;
    const std::string sid = "A4H";
    const catalog_bw::Context context{sid, exported, names, false, "2026-12-24T00:00:00Z"};
    CatalogEntity entity(DeriveEntityId(sid, CatalogDomain::Bw, object.type, "Z"));
    entity.system_sid = sid;
    entity.domain = CatalogDomain::Bw;
    entity.object_type = object.type;
    entity.technical_name = "Z";
    entity.display_name = "Z";
    entity.extracted_at = context.extracted_at;
    CatalogFeed feed;
    catalog_bw::MapObject(context, object, entity, feed);
    REQUIRE(entity.bw.has_value());
    return entity;
}

// Writes `entity` and reads its rows back.
std::vector<CatalogBwRow> Stored(ICatalogStore& store, const CatalogEntity& entity) {
    auto written = store.UpsertEntitiesAndFields({entity}, {});
    INFO((written.IsErr() ? written.Error().message : std::string()));
    REQUIRE(written.IsOk());
    return store.GetBwRows(entity.id).Value();
}

// The rows of one exported object, written to a store and read back.
std::vector<CatalogBwRow> Mapped(const BwExportedObject& object) {
    auto opened = DuckDbCatalogStore::Open(":memory:");
    REQUIRE(opened.IsOk());
    return Stored(*opened.Value(), MappedEntity(object));
}

// Every row but the raw document and the unknown parts has a definition.
std::set<std::string> CheckDefinitions(const std::vector<CatalogBwRow>& rows) {
    std::set<std::string> tables;
    for (const auto& row : rows) {
        INFO(row.table << " " << row.values.dump());
        tables.insert(row.table);
        if (row.table == "bw_raw" || row.table == "bw_unknown_parts") continue;
        REQUIRE(row.values.contains("definition"));
        CHECK(row.values.at("definition").is_object());
    }
    return tables;
}

json Definition(const std::vector<CatalogBwRow>& rows, const std::string& table) {
    for (const auto& row : rows) {
        if (row.table == table) return row.values.at("definition");
    }
    FAIL("no row of " << table);
    return {};
}

BwExportedObject Object(const std::string& type) {
    BwExportedObject object;
    object.name = "Z";
    object.type = type;
    object.definition = BwDefinition::Read;
    return object;
}

}  // namespace

TEST_CASE("Catalog BW rows: InfoObject definitions", "[adt][catalog][bw][definition]") {
    for (const char* stem : {"iobj_st_cha", "iobj_characteristic", "iobj_st_kyf"}) {
        INFO(stem);
        auto object = Object("IOBJ");
        object.detail.iobj = ParseBwInfoObject(Schema(stem), "Z").Value();
        const auto rows = Mapped(object);
        CheckDefinitions(rows);
        CHECK(Definition(rows, "bw_infoobjects") == BwInfoObjectToJson(*object.detail.iobj));
    }
}

TEST_CASE("Catalog BW rows: ADSO definitions", "[adt][catalog][bw][definition]") {
    auto object = Object("ADSO");
    object.detail.adso = FromMock(
        Schema("adso_st"), [](MockAdtSession& s) { return BwReadAdsoDetail(s, "Z"); });
    for (const auto& f : object.detail.adso->fields) {
        BwExportedField field;
        field.name = f.name;
        field.info_object = f.info_object;
        field.element = f.element;
        object.fields.push_back(std::move(field));
    }
    const auto rows = Mapped(object);
    const auto tables = CheckDefinitions(rows);
    CHECK(tables.count("bw_provider_fields") == 1);
    CHECK(Definition(rows, "bw_adso_settings") == BwAdsoDetailToJson(*object.detail.adso));
    CHECK(Definition(rows, "bw_provider_fields").at("name") == object.fields[0].name);
}

TEST_CASE("Catalog BW rows: CompositeProvider definitions", "[adt][catalog][bw][definition]") {
    auto object = Object("HCPR");
    object.detail.hcpr = ParseBwCompositeProvider(Schema("hcpr"), "Z").Value();
    const auto rows = Mapped(object);
    const auto tables = CheckDefinitions(rows);
    for (const char* table : {"bw_hcpr_settings", "bw_hcpr_nodes", "bw_hcpr_inputs",
                              "bw_hcpr_mappings"}) {
        INFO(table);
        CHECK(tables.count(table) == 1);
    }
    CHECK(Definition(rows, "bw_hcpr_settings") == BwHcprToJson(*object.detail.hcpr));
}

TEST_CASE("Catalog BW rows: query element definitions", "[adt][catalog][bw][definition]") {
    for (const std::string type : {"QUERY", "CKF", "VARIABLE"}) {
        INFO(type);
        auto object = Object("ELEM");
        std::string stem = "query_";
        for (const char c : type) stem += static_cast<char>(c - 'A' + 'a');
        object.detail.query = FromMock(Schema(stem), [&type](MockAdtSession& s) {
            return BwReadQueryComponent(s, type, "Z");
        });
        const auto rows = Mapped(object);
        CheckDefinitions(rows);
        // One row stands for the component itself.
        json component;
        for (const auto& row : rows) {
            if (row.values.value("role", "") == "component") {
                component = row.values.at("definition");
            }
        }
        CHECK(component == BwQueryComponentToJson(*object.detail.query));
    }
}

TEST_CASE("Catalog BW rows: transformation definitions", "[adt][catalog][bw][definition]") {
    auto object = Object("TRFN");
    // The generated document names no structure elements; the specification's does.
    object.detail.trfn = ParseBwTransformation(File("bw_object_trfn_complex.xml"), "Z").Value();
    const auto rows = Mapped(object);
    const auto tables = CheckDefinitions(rows);
    for (const char* table : {"bw_trfn_settings", "bw_trfn_fields", "bw_trfn_rules",
                              "bw_trfn_routines"}) {
        INFO(table);
        CHECK(tables.count(table) == 1);
    }
    CHECK(Definition(rows, "bw_trfn_settings") == BwTransformationToJson(*object.detail.trfn));
}

TEST_CASE("Catalog BW rows: routine source lives in its columns only",
          "[adt][catalog][bw][definition][routine]") {
    auto object = Object("TRFN");
    object.detail.trfn = ParseBwTransformation(File("bw_object_trfn_complex.xml"), "Z").Value();
    REQUIRE_FALSE(object.detail.trfn->routines.empty());
    auto with_source = object;
    auto& routine = with_source.detail.trfn->routines.front();
    routine.source = "METHOD m. ENDMETHOD.";
    routine.source_uri = "/sap/bc/adt/oo/classes/zcl_r/source/main";
    routine.extracted = true;

    auto opened = DuckDbCatalogStore::Open(":memory:");
    REQUIRE(opened.IsOk());
    auto& store = *opened.Value();
    const auto check = [](const std::vector<CatalogBwRow>& rows) {
        bool found = false;
        for (const auto& row : rows) {
            if (row.table != "bw_trfn_routines" || row.values.value("ordinal", -1) != 0) continue;
            found = true;
            CHECK(row.values.value("abap_source", "") == "METHOD m. ENDMETHOD.");
            CHECK(row.values.value("source_uri", "") ==
                  "/sap/bc/adt/oo/classes/zcl_r/source/main");
            CHECK(row.values.value("extracted", false));
        }
        CHECK(found);
        std::vector<json> definitions = {Definition(rows, "bw_trfn_routines")};
        for (const auto& r : Definition(rows, "bw_trfn_settings").at("routines")) {
            definitions.push_back(r);
        }
        for (const auto& definition : definitions) {
            INFO(definition.dump());
            CHECK_FALSE(definition.contains("source"));
            CHECK_FALSE(definition.contains("source_uri"));
            CHECK_FALSE(definition.contains("extracted"));
        }
    };
    check(Stored(store, MappedEntity(with_source)));
    INFO("read again without the routine source");
    check(Stored(store, MappedEntity(object)));
}

TEST_CASE("Catalog BW rows: DTP definitions", "[adt][catalog][bw][definition]") {
    auto object = Object("DTPA");
    object.detail.dtp = ParseBwDtp(Schema("dtpa"), "Z").Value();
    const auto rows = Mapped(object);
    const auto tables = CheckDefinitions(rows);
    CHECK(tables.count("bw_dtp_filters") == 1);
    CHECK(Definition(rows, "bw_dtp_settings") == BwDtpToJson(*object.detail.dtp));
}

TEST_CASE("Catalog BW rows: DataSource definitions", "[adt][catalog][bw][definition]") {
    auto object = Object("RSDS");
    object.detail.rsds = ParseBwRsds(Schema("rsds"), "Z", "S").Value();
    const auto rows = Mapped(object);
    const auto tables = CheckDefinitions(rows);
    CHECK(tables.count("bw_rsds_fields") == 1);
    CHECK(Definition(rows, "bw_rsds_settings") == BwRsdsToJson(*object.detail.rsds));
}

TEST_CASE("Catalog BW rows: a navigation attribute row keeps all its options",
          "[adt][catalog][bw][definition]") {
    auto object = Object("ADSO");
    BwElementDetail element;
    element.name = "F1";
    BwNavigationAttribute attribute;
    attribute.info_object = "0COUNTRY";
    attribute.alias = "F1__0COUNTRY";
    attribute.info_object_type = "CHA";
    element.nav_attributes = {attribute};
    BwExportedField field;
    field.name = "F1";
    field.element = element;
    object.fields = {field};
    object.detail.adso = FromMock(
        Schema("adso_st"), [](MockAdtSession& s) { return BwReadAdsoDetail(s, "Z"); });
    json definition;
    for (const auto& row : Mapped(object)) {
        if (row.table == "bw_provider_fields" &&
            row.values.value("name", "") == "F1__0COUNTRY") {
            definition = row.values.at("definition");
        }
    }
    CHECK(definition.value("info_object_type", "") == "CHA");
    CHECK(definition.value("nav_attribute_of", "") == "F1");
}

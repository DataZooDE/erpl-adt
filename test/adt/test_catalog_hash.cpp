#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/catalog_hash.hpp>
#include <erpl_adt/adt/catalog_ids.hpp>

#include <string>
#include <vector>

using namespace erpl_adt;

namespace {

CatalogEntity Entity() {
    CatalogEntity e(DeriveEntityId("A4H", CatalogDomain::Bw, "ADSO", "ZADSO"));
    e.system_sid = "A4H";
    e.domain = CatalogDomain::Bw;
    e.object_type = "ADSO";
    e.technical_name = "ZADSO";
    e.display_name = "Sales";
    e.package_or_infoarea = "0AREA";
    e.changed_at = "2026-01-02T10:00:00Z";
    e.extracted_at = "2026-07-19T12:00:00Z";
    e.bw = CatalogBwDetail{};
    e.bw->rows.push_back({"bw_adso_settings", nlohmann::json::parse(
        R"({"model_type":"standard","settings":{"a":1,"b":2}})")});
    e.bw->rows.push_back({"bw_provider_fields", {{"ordinal", 0}, {"name", "CALMONTH"}}});
    e.bw->rows.push_back({"bw_provider_fields", {{"ordinal", 1}, {"name", "0PLANT"}}});
    return e;
}

CatalogField Field(const std::string& name) {
    CatalogField f(Entity().id);
    f.id = f.entity_id.Value() + "#" + name;
    f.name = name;
    f.data_type = "CHAR";
    f.length = 4;
    return f;
}

std::vector<CatalogField> Fields() { return {Field("CALMONTH"), Field("0PLANT")}; }

std::string Hash() { return CatalogContentHash(Entity(), Fields()); }

} // namespace

TEST_CASE("CatalogContentHash: the same content gives the same versioned hash",
          "[adt][catalog][hash]") {
    CHECK(Hash() == Hash());
    CHECK(Hash().rfind("h1:", 0) == 0);
}

TEST_CASE("CatalogContentHash: order does not matter", "[adt][catalog][hash]") {
    CHECK(CatalogContentHash(Entity(), {Field("0PLANT"), Field("CALMONTH")}) == Hash());

    auto entity = Entity();
    std::swap(entity.bw->rows[0], entity.bw->rows[2]);
    entity.bw->rows[2].values =
        nlohmann::json::parse(R"({"settings":{"b":2,"a":1},"model_type":"standard"})");
    CHECK(CatalogContentHash(entity, Fields()) == Hash());
}

TEST_CASE("CatalogContentHash: a column that is null is a column that is missing",
          "[adt][catalog][hash]") {
    auto entity = Entity();
    entity.bw->rows[0].values["media_type"] = nullptr;
    CHECK(CatalogContentHash(entity, Fields()) == Hash());
}

TEST_CASE("CatalogContentHash: what is not read from SAP does not count",
          "[adt][catalog][hash]") {
    auto entity = Entity();
    entity.extracted_at = "2027-01-01T00:00:00Z";
    entity.biz_definition = "curated";
    entity.biz_owner = "me";
    entity.biz_lob = "lob";
    entity.biz_confidentiality = "internal";
    entity.biz_curated_by = "me";
    entity.biz_curated_at = "2027-01-01T00:00:00Z";
    entity.detail = CatalogDetail::FieldsMissing;
    entity.bw->rows.push_back({"bw_raw", {{"xml", "<x/>"}}});
    auto fields = Fields();
    fields[0].type_details_unknown = true;
    fields[0].role_guessed = true;
    CHECK(CatalogContentHash(entity, fields) == Hash());
}

TEST_CASE("CatalogContentHash: a stored timestamp and the one SAP sent are the same",
          "[adt][catalog][hash]") {
    auto entity = Entity();
    entity.changed_at = "2026-01-02 10:00:00";  // as the store gives it back
    CHECK(CatalogContentHash(entity, Fields()) == Hash());
}

TEST_CASE("CatalogContentHash: every change of the content changes the hash",
          "[adt][catalog][hash]") {
    auto entity = Entity();
    auto fields = Fields();
    SECTION("description") { entity.display_name = "Sales 2"; }
    SECTION("scope") { entity.package_or_infoarea = "0OTHER"; }
    SECTION("changed by") { entity.changed_by = "SOMEONE"; }
    SECTION("changed at") { entity.changed_at = "2026-01-02T10:00:01Z"; }
    SECTION("raw source") { entity.raw_json = "{}"; }
    SECTION("a field's type") { fields[1].data_type = "NUMC"; }
    SECTION("a field's key flag") { fields[1].is_key = true; }
    SECTION("a field's annotation") { fields[1].annotations_json = R"({"a":1})"; }
    SECTION("a field is gone") { fields.pop_back(); }
    SECTION("a BW setting") { entity.bw->rows[0].values["settings"]["b"] = 3; }
    SECTION("a BW row is gone") { entity.bw->rows.pop_back(); }
    CHECK(CatalogContentHash(entity, fields) != Hash());
}

TEST_CASE("CatalogContentHash: without BW detail the stored rows count as they were",
          "[adt][catalog][hash]") {
    auto entity = Entity();
    entity.bw.reset();
    CHECK(CatalogContentHash(entity, Fields(), Hash()) == Hash());
    CHECK(CatalogContentHash(entity, Fields()) != Hash());
    entity.display_name = "Sales 2";
    CHECK(CatalogContentHash(entity, Fields(), Hash()) != Hash());
}

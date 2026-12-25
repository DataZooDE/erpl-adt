#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/catalog_ids.hpp>
#include <erpl_adt/adt/catalog_store_export.hpp>
#include <erpl_adt/mcp/catalog_tool_handlers.hpp>
#include <erpl_adt/storage/duckdb_catalog_store.hpp>

#include <nlohmann/json.hpp>

#include <map>
#include <set>

using namespace erpl_adt;

namespace {

EntityId BwId(const std::string& type, const std::string& name) {
    return DeriveEntityId("A4H", CatalogDomain::Bw, type, name);
}

CatalogEntity Object(const std::string& type, const std::string& name,
                     std::optional<std::string> area = std::nullopt,
                     const std::string& sid = "A4H",
                     CatalogDomain domain = CatalogDomain::Bw) {
    CatalogEntity e(DeriveEntityId(sid, domain, type, name));
    e.system_sid = sid;
    e.domain = domain;
    e.object_type = type;
    e.technical_name = name;
    e.display_name = name + " text";
    e.package_or_infoarea = std::move(area);
    e.extracted_at = "2026-07-19T10:00:00Z";
    return e;
}

CatalogEdge Link(const CatalogEntity& from, const CatalogEntity& to, const std::string& kind) {
    CatalogEdge edge(from.id, to.id);
    edge.id = from.id.Value() + "->" + to.id.Value() + "#" + kind;
    edge.kind = kind;
    edge.extracted_at = "2026-07-19T10:00:00Z";
    return edge;
}

// DataSource -> TRFN/DTP -> ADSO -> HCPR -> query in area ZA; TRFN, DTP and
// InfoObjects have no InfoArea, as SAP has it.
std::shared_ptr<DuckDbCatalogStore> AreaStore() {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    const auto ds = Object("RSDS", "ZDS", "ZA");
    const auto trfn = Object("TRFN", "ZTRFN");
    const auto dtp = Object("DTPA", "ZDTP");
    const auto adso = Object("ADSO", "ZSAL", "ZA");
    const auto hcpr = Object("HCPR", "ZHCPR", "ZA");
    const auto query = Object("ELEM", "ZQ", "ZA");
    const auto other = Object("ELEM", "ZOTHERQ", "ZB");
    const auto prod = Object("IOBJ", "ZPROD");
    const auto country = Object("IOBJ", "ZCNTRY");
    const auto unused = Object("IOBJ", "ZUNUSED");
    CatalogFeed feed;
    feed.system_sid = "A4H";
    feed.built_at = "2026-07-19T10:00:00Z";
    feed.entities = {ds, trfn, dtp, adso, hcpr, query, other, prod, country, unused};
    feed.edges = {Link(ds, trfn, "lineage"),      Link(trfn, adso, "lineage"),
                  Link(ds, dtp, "lineage"),       Link(dtp, adso, "lineage"),
                  Link(adso, hcpr, "hcpr_input"), Link(hcpr, query, "xref"),
                  Link(adso, other, "xref"),      Link(adso, prod, "uses_iobj"),
                  Link(prod, country, "attribute")};
    REQUIRE(store->WriteFeed(feed).IsOk());
    return store;
}

}  // namespace

TEST_CASE("An InfoArea export is self-contained", "[adt][catalog][export][scope]") {
    auto store = AreaStore();
    CatalogStoreExportOptions options;
    options.infoarea = "ZA";
    auto exported = ExportCatalogStore(*store, options);
    REQUIRE(exported.IsOk());
    const auto json = nlohmann::json::parse(exported.Value().text);

    std::map<std::string, std::string> reasons;
    std::set<std::string> ids;
    for (const auto& e : json.at("entities")) {
        reasons[e.at("technical_name")] = e.value("scope_reason", "");
        ids.insert(e.at("id").get<std::string>());
    }
    CHECK(reasons == std::map<std::string, std::string>{{"ZDS", "member"},
                                                        {"ZSAL", "member"},
                                                        {"ZHCPR", "member"},
                                                        {"ZQ", "member"},
                                                        {"ZTRFN", "connector"},
                                                        {"ZDTP", "connector"},
                                                        {"ZPROD", "referenced"},
                                                        {"ZCNTRY", "referenced"}});
    CHECK(exported.Value().total_entities == 8);
    CHECK(exported.Value().entity_count == 8);
    for (const auto& edge : json.at("edges")) {
        CHECK(ids.count(edge.at("from_id").get<std::string>()) == 1);
        CHECK(ids.count(edge.at("to_id").get<std::string>()) == 1);
    }
    CHECK(json.at("edges").size() == 8);
    REQUIRE(json.at("external_edges").size() == 1);
    CHECK(json.at("external_edges")[0].at("to_id") == BwId("ELEM", "ZOTHERQ").Value());
    CHECK(json.at("scope_counts") ==
          nlohmann::json({{"member", 4}, {"connector", 2}, {"referenced", 2}}));

    options.format = "mermaid";
    auto mermaid = ExportCatalogStore(*store, options);
    REQUIRE(mermaid.IsOk());
    CHECK(mermaid.Value().text.find("-->|lineage|") != std::string::npos);
    CHECK(mermaid.Value().text.find("ZTRFN") != std::string::npos);

    options.format = "csv";
    auto csv = ExportCatalogStore(*store, options);
    REQUIRE(csv.IsOk());
    CHECK(csv.Value().text.find(",scope_reason\r\n") != std::string::npos);
    CHECK(csv.Value().text.find(",connector\r\n") != std::string::npos);
}

TEST_CASE("A source outside the InfoArea comes with the scope that loads from it",
          "[adt][catalog][export][scope]") {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    const auto source = Object("ADSO", "ZSRC", "ZB");
    const auto before = Object("RSDS", "ZBEFORE", "ZB");
    const auto dtp = Object("DTPA", "ZDTP");
    const auto target = Object("ADSO", "ZTGT", "ZA");
    CatalogFeed feed;
    feed.entities = {source, before, dtp, target};
    feed.edges = {Link(before, source, "lineage"), Link(source, dtp, "lineage"),
                  Link(dtp, target, "lineage")};
    REQUIRE(store->WriteFeed(feed).IsOk());

    CatalogStoreExportOptions options;
    options.infoarea = "ZA";
    auto exported = ExportCatalogStore(*store, options);
    REQUIRE(exported.IsOk());
    // The source is there; how it is loaded itself is another area's business.
    CHECK(exported.Value().total_entities == 3);
}

TEST_CASE("OpenMetadata export carries the curation and each entity's own system",
          "[adt][catalog][export][openmetadata]") {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    const auto dev = Object("TABL", "ZCUSTOMER", "$ZGOV", "A4H", CatalogDomain::Ddic);
    const auto prd = Object("TABL", "ZCUSTOMER", "$ZGOV", "PRD", CatalogDomain::Ddic);
    CatalogFeed feed;
    feed.entities = {dev, prd};
    REQUIRE(store->WriteFeed(feed).IsOk());
    REQUIRE(store->ApplyOverlay(dev.id, {"Customer master", "j.doe", "Sales", "Confidential"},
                                "steward")
                .IsOk());

    CatalogStoreExportOptions options;
    options.format = "openmetadata";
    auto exported = ExportCatalogStore(*store, options);
    REQUIRE(exported.IsOk());
    const auto json = nlohmann::json::parse(exported.Value().text);
    std::map<std::string, nlohmann::json> tables;
    for (const auto& t : json.at("tables")) tables[t.at("fullyQualifiedName")] = t;
    REQUIRE(tables.count("erpl_adt.A4H.$ZGOV.ZCUSTOMER") == 1);
    REQUIRE(tables.count("erpl_adt.PRD.$ZGOV.ZCUSTOMER") == 1);
    const auto& table = tables.at("erpl_adt.A4H.$ZGOV.ZCUSTOMER");
    CHECK(table.value("description", "") == "Customer master");
    CHECK(table.value("displayName", "") == "ZCUSTOMER text");
    CHECK(table.value("owners", nlohmann::json()) ==
          nlohmann::json::parse(R"([{"type":"user","name":"j.doe"}])"));
    CHECK(table.value("tags", nlohmann::json()) ==
          nlohmann::json::parse(R"([{"tagFQN":"Confidentiality.Confidential"},
                                    {"tagFQN":"LineOfBusiness.Sales"}])"));

    options.include_curation = false;
    auto plain = ExportCatalogStore(*store, options);
    REQUIRE(plain.IsOk());
    CHECK(plain.Value().text.find("Customer master") == std::string::npos);
    CHECK(plain.Value().text.find("Confidential") == std::string::npos);
}

TEST_CASE("Curation survives a rebuild of the catalog, and an object that was away",
          "[storage][catalog][curation]") {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    const auto table = Object("TABL", "ZT", "ZP", "A4H", CatalogDomain::Ddic);
    const auto other = Object("TABL", "ZU", "ZP", "A4H", CatalogDomain::Ddic);
    CatalogFeed both;
    both.entities = {table, other};
    CatalogFeed without;
    without.entities = {other};
    const auto owner = [&]() -> std::string {
        auto found = store->GetEntity(table.id);
        REQUIRE(found.IsOk());
        if (!found.Value().has_value()) return "(gone)";
        return found.Value()->biz_owner.value_or("");
    };

    REQUIRE(store->WriteFeed(both).IsOk());
    REQUIRE(store->ApplyOverlay(table.id, {std::nullopt, "j.doe", std::nullopt, std::nullopt},
                                "steward")
                .IsOk());
    // Owner only: that is curated, too.
    CHECK(store->Stats().Value().curated_entity_count == 1);

    REQUIRE(store->WriteFeed(both).IsOk());
    CHECK(owner() == "j.doe");

    REQUIRE(store->WriteFeed(without).IsOk());
    CHECK(owner() == "(gone)");
    REQUIRE(store->WriteFeed(without).IsOk());
    REQUIRE(store->WriteFeed(both).IsOk());
    CHECK(owner() == "j.doe");
    CHECK(store->GetEntity(table.id).Value()->biz_curated_by.value_or("") == "steward");

    REQUIRE(store->DeleteEntities({table.id}).IsOk());
    REQUIRE(store->UpsertEntitiesAndFields({table}, {}).IsOk());
    CHECK(owner() == "j.doe");
}

TEST_CASE("Pages of an OpenMetadata export agree on the systems", "[adt][catalog][export][openmetadata]") {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    CatalogFeed feed;
    feed.entities = {Object("TABL", "ZA", "$Z", "A4H", CatalogDomain::Ddic),
                     Object("TABL", "ZA", "$Z", "PRD", CatalogDomain::Ddic)};
    REQUIRE(store->WriteFeed(feed).IsOk());

    CatalogStoreExportOptions options;
    options.format = "openmetadata";
    options.limit = 1;
    for (std::size_t offset = 0; offset < 2; ++offset) {
        options.offset = offset;
        auto page = ExportCatalogStore(*store, options);
        REQUIRE(page.IsOk());
        const auto json = nlohmann::json::parse(page.Value().text);
        CHECK(json.at("systemId") == "");
        // An object, not a list: the web page appends the lists of its pages.
        CHECK(json.value("systems", nlohmann::json()) ==
              nlohmann::json({{"A4H", 1}, {"PRD", 1}}));
    }
}

TEST_CASE("catalog_stats counts a scope as its export does", "[adt][catalog][export][scope]") {
    auto store = AreaStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);
    const auto result = registry.Execute("catalog_stats", {{"scopes", true}});
    REQUIRE_FALSE(result.is_error);
    const auto json = nlohmann::json::parse(result.content[0].at("text").get<std::string>());

    std::map<std::string, nlohmann::json> totals;
    for (const auto& t : json.value("scope_totals", nlohmann::json::array())) {
        totals[t.at("package_or_infoarea")] = t;
    }
    for (const std::string area : {"ZA", "ZB"}) {
        CatalogStoreExportOptions options;
        options.infoarea = area;
        const auto exported = ExportCatalogStore(*store, options);
        REQUIRE(exported.IsOk());
        REQUIRE(totals.count(area) == 1);
        CHECK(totals[area].at("kind") == "infoarea");
        CHECK(totals[area].at("system_sid") == "A4H");
        CHECK(totals[area].at("total") == exported.Value().total_entities);
    }
    CHECK(totals["ZA"].at("members") == 4);
    CHECK(totals["ZA"].at("total") == 8);
}

TEST_CASE("A scope closure ends where providers are built on each other",
          "[adt][catalog][export][scope]") {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    const auto a = Object("HCPR", "ZA1", "ZA");
    const auto b = Object("HCPR", "ZB1", "ZB");
    const auto c = Object("HCPR", "ZC1", "ZC");
    CatalogFeed feed;
    feed.entities = {a, b, c};
    feed.edges = {Link(b, a, "hcpr_input"), Link(c, b, "hcpr_input"), Link(a, c, "hcpr_input")};
    REQUIRE(store->WriteFeed(feed).IsOk());
    CatalogStoreExportOptions options;
    options.infoarea = "ZA";
    const auto exported = ExportCatalogStore(*store, options);
    REQUIRE(exported.IsOk());
    CHECK(exported.Value().scope_counts.at("member") == 1);
    CHECK(exported.Value().scope_counts.at("referenced") == 2);
}

#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/catalog_ids.hpp>
#include <erpl_adt/mcp/catalog_tool_handlers.hpp>
#include <erpl_adt/mcp/tool_metadata.hpp>
#include <erpl_adt/storage/duckdb_catalog_store.hpp>

#include <nlohmann/json.hpp>

#include <array>

using namespace erpl_adt;

namespace {

std::shared_ptr<ICatalogStore> MakeSeededStore() {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());

    CatalogFeed feed;
    feed.system_sid = "A4H";
    feed.built_at = "2026-07-19T10:00:00Z";

    auto tabl_id = DeriveEntityId("A4H", CatalogDomain::Ddic, "TABL", "SFLIGHT");
    CatalogEntity tabl(tabl_id);
    tabl.system_sid = "A4H";
    tabl.domain = CatalogDomain::Ddic;
    tabl.object_type = "TABL";
    tabl.technical_name = "SFLIGHT";
    tabl.display_name = "Flight schedule";
    tabl.extracted_at = "2026-07-19T10:00:00Z";
    feed.entities.push_back(tabl);

    auto clas_id = DeriveEntityId("A4H", CatalogDomain::Abap, "CLAS", "ZCL_PROCUREMENT");
    CatalogEntity clas(clas_id);
    clas.system_sid = "A4H";
    clas.domain = CatalogDomain::Abap;
    clas.object_type = "CLAS";
    clas.technical_name = "ZCL_PROCUREMENT";
    clas.display_name = "Procurement value calculator";
    clas.extracted_at = "2026-07-19T10:00:00Z";
    clas.changed_at = "2026-07-18T09:00:00Z";
    feed.entities.push_back(clas);

    CatalogField f1(tabl_id);
    f1.id = tabl_id.Value() + "#PRICE";
    f1.name = "PRICE";
    f1.description = "Ticket price";
    f1.data_type = "S_PRICE";
    f1.length = 15;
    f1.decimals = 2;
    f1.unit = "CURR";
    feed.fields.push_back(std::move(f1));

    CatalogEdge edge(clas_id, tabl_id);
    edge.id = clas_id.Value() + "->" + tabl_id.Value();
    edge.kind = "uses";
    edge.extracted_at = "2026-07-19T10:00:00Z";
    feed.edges.push_back(std::move(edge));

    REQUIRE(store->WriteFeed(feed).IsOk());
    return store;
}

ToolResult CallTool(ToolRegistry& registry, const std::string& name, nlohmann::json params) {
    return registry.Execute(name, params);
}

// Separate from MakeSeededStore() so the subtype-specific tests don't shift
// the entity/object-type counts the existing catalog_object_types and
// catalog_search tests already assert on.
std::shared_ptr<ICatalogStore> MakeBwSeededStore() {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());

    CatalogFeed feed;
    feed.system_sid = "A4H";
    feed.built_at = "2026-07-19T10:00:00Z";

    auto query_id = DeriveEntityId("A4H", CatalogDomain::Bw, "ELEM", "0BPC_BPF_ACTIVITY_REP");
    CatalogEntity query(query_id);
    query.system_sid = "A4H";
    query.domain = CatalogDomain::Bw;
    query.object_type = "ELEM";
    query.object_subtype = "REP";
    query.technical_name = "0BPC_BPF_ACTIVITY_REP";
    query.display_name = "BPC BPF Activity Report";
    query.extracted_at = "2026-07-19T10:00:00Z";
    feed.entities.push_back(query);

    auto var_id = DeriveEntityId("A4H", CatalogDomain::Bw, "ELEM", "0CMONTH");
    CatalogEntity var(var_id);
    var.system_sid = "A4H";
    var.domain = CatalogDomain::Bw;
    var.object_type = "ELEM";
    var.object_subtype = "VAR";
    var.technical_name = "0CMONTH";
    var.display_name = "Current Calendar Month";
    var.extracted_at = "2026-07-19T10:00:00Z";
    feed.entities.push_back(var);

    REQUIRE(store->WriteFeed(feed).IsOk());
    return store;
}

nlohmann::json ParseContent(const ToolResult& result) {
    REQUIRE_FALSE(result.content.empty());
    return nlohmann::json::parse(result.content[0]["text"].get<std::string>());
}

// Whether DuckDB's fts extension actually loaded here. On x64-windows-static
// (and any offline build without the fts binary) INSTALL/LOAD fts fails and
// match_bm25 full-text search degrades to empty results — the catalog tools
// that rank/narrow by full text then legitimately return nothing. Tests that
// assert full-text hits SKIP when this is false; on Linux it returns true and
// they run in full. The gate is "did the extension load?", not "is this
// Windows?" — a networkless Linux build would skip the same way. Probes via a
// throwaway store so it shares the exact INSTALL/LOAD path the real store uses.
bool FtsAvailable() {
    std::shared_ptr<DuckDbCatalogStore> probe(DuckDbCatalogStore::Open(":memory:").Value());
    CatalogFeed feed;
    feed.system_sid = "A4H";
    auto clas_id = DeriveEntityId("A4H", CatalogDomain::Abap, "CLAS", "ZCL_PROCUREMENT");
    CatalogEntity clas(clas_id);
    clas.system_sid = "A4H";
    clas.domain = CatalogDomain::Abap;
    clas.object_type = "CLAS";
    clas.technical_name = "ZCL_PROCUREMENT";
    clas.display_name = "Procurement value calculator";
    clas.extracted_at = "2026-07-19T10:00:00Z";
    feed.entities.push_back(std::move(clas));
    if (probe->WriteFeed(feed).IsErr()) return false;
    auto hits = probe->SearchFts("procurement", 1);
    return hits.IsOk() && !hits.Value().empty();
}

} // anonymous namespace

TEST_CASE("RegisterCatalogStoreTools: registers all 14 catalog tools",
          "[mcp][catalog][handlers]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    for (const auto* name : {"catalog_search", "catalog_get", "catalog_where_used",
                              "catalog_lineage", "catalog_driver_tree", "catalog_sync_status",
                              "catalog_stats", "catalog_object_types", "catalog_object_subtypes",
                              "catalog_annotate", "catalog_edges", "catalog_lineage_diagram",
                              "catalog_field_lineage", "catalog_field_lineage_diagram",
                              "catalog_lineage_edge"}) {
        CHECK(registry.HasTool(name));
    }
    CHECK(registry.Tools().size() == 16);
}

TEST_CASE("catalog_annotate: curates business fields onto a known entity",
          "[mcp][catalog][handlers]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto tabl_id = DeriveEntityId("A4H", CatalogDomain::Ddic, "TABL", "SFLIGHT");
    auto result = CallTool(registry, "catalog_annotate",
                           {{"id", tabl_id.Value()}, {"definition", "Flight schedule master data"}});
    auto j = ParseContent(result);
    CHECK(j["applied"] == 1);

    auto get_result = CallTool(registry, "catalog_get", {{"id", tabl_id.Value()}});
    auto get_j = ParseContent(get_result);
    CHECK(get_j["biz_definition"] == "Flight schedule master data");
    CHECK(get_j["biz_curated_by"] == "mcp");
    CHECK(get_j.contains("biz_curated_at"));
    CHECK(get_j["extracted_at"] == "2026-07-19 10:00:00");
}

TEST_CASE("catalog_annotate: an unknown id is a tool error, not a silent no-op",
          "[mcp][catalog][handlers]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto result = CallTool(registry, "catalog_annotate",
                           {{"id", "nonexistent"}, {"definition", "x"}});
    CHECK(result.is_error);
}

TEST_CASE("catalog_annotate: nothing is dropped in silence", "[mcp][catalog][handlers][curation]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);
    const auto id = DeriveEntityId("A4H", CatalogDomain::Ddic, "TABL", "SFLIGHT");
    const auto annotate = [&](nlohmann::json args) {
        args["id"] = id.Value();
        return CallTool(registry, "catalog_annotate", args);
    };

    CHECK(annotate({{"defintion", "typo"}}).is_error);
    CHECK(annotate({{"definition", "x"}, {"tags", "y"}}).is_error);
    CHECK(annotate(nlohmann::json::object()).is_error);
    CHECK(annotate({{"owner", nullptr}}).is_error);
    CHECK(annotate({{"owner", 7}}).is_error);
    CHECK(annotate({{"confidentiality", "Secret!!"}}).is_error);
    CHECK_FALSE(store->GetEntity(id).Value()->biz_curated_by.has_value());

    CHECK_FALSE(annotate({{"confidentiality", "public"}, {"owner", "me"}}).is_error);
    CHECK(store->GetEntity(id).Value()->biz_confidentiality == std::optional<std::string>("Public"));
    CHECK_FALSE(annotate({{"owner", ""}}).is_error);
    CHECK_FALSE(store->GetEntity(id).Value()->biz_owner.has_value());
}

TEST_CASE("catalog_search: finds a curated entity by full-text match", "[mcp][catalog][handlers]") {
    if (!FtsAvailable()) SKIP("fts extension unavailable — full-text search returns no hits");
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto result = CallTool(registry, "catalog_search", {{"query", "procurement"}});
    auto j = ParseContent(result);
    REQUIRE_FALSE(j["hits"].empty());
    CHECK(j["hits"][0]["technical_name"] == "ZCL_PROCUREMENT");
    CHECK(j["hits"][0]["extracted_at"] == "2026-07-19 10:00:00");
    CHECK(j["hits"][0]["changed_at"] == "2026-07-18 09:00:00");
    CHECK(j.contains("cache_synced_at"));
}

TEST_CASE("catalog_search: an empty query browses all entities instead of erroring",
          "[mcp][catalog][handlers]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto result = CallTool(registry, "catalog_search", {{"query", ""}});
    REQUIRE_FALSE(result.is_error);
    auto j = ParseContent(result);
    CHECK(j["hits"].size() == 2);
}

TEST_CASE("catalog_search: query param can be omitted entirely (implies browse)",
          "[mcp][catalog][handlers]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto result = CallTool(registry, "catalog_search", nlohmann::json::object());
    REQUIRE_FALSE(result.is_error);
    auto j = ParseContent(result);
    CHECK(j["hits"].size() == 2);
}

TEST_CASE("catalog_search: paginates via cursor/next_cursor/has_more",
          "[mcp][catalog][handlers]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto page1 = CallTool(registry, "catalog_search", {{"query", ""}, {"max_results", 1}});
    auto j1 = ParseContent(page1);
    REQUIRE(j1["hits"].size() == 1);
    CHECK(j1["has_more"] == true);
    CHECK(j1["next_cursor"] == 1);

    auto page2 = CallTool(registry, "catalog_search",
                          {{"query", ""}, {"max_results", 1}, {"cursor", 1}});
    auto j2 = ParseContent(page2);
    REQUIRE(j2["hits"].size() == 1);
    CHECK(j2["has_more"] == false);
    CHECK(j2["next_cursor"].is_null());
    CHECK(j2["hits"][0]["id"] != j1["hits"][0]["id"]);
}

TEST_CASE("catalog_search: domain and curated_only filters narrow results",
          "[mcp][catalog][handlers]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto result = CallTool(registry, "catalog_search", {{"query", ""}, {"domain", "ABAP"}});
    auto j = ParseContent(result);
    REQUIRE(j["hits"].size() == 1);
    CHECK(j["hits"][0]["technical_name"] == "ZCL_PROCUREMENT");

    auto tabl_id = DeriveEntityId("A4H", CatalogDomain::Ddic, "TABL", "SFLIGHT");
    REQUIRE_FALSE(CallTool(registry, "catalog_annotate",
                           {{"id", tabl_id.Value()}, {"definition", "x"}})
                      .is_error);

    auto curated_result =
        CallTool(registry, "catalog_search", {{"query", ""}, {"curated_only", true}});
    auto curated_j = ParseContent(curated_result);
    REQUIRE(curated_j["hits"].size() == 1);
    CHECK(curated_j["hits"][0]["technical_name"] == "SFLIGHT");
}

TEST_CASE("catalog_search: object_type filter narrows results", "[mcp][catalog][handlers]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto result = CallTool(registry, "catalog_search", {{"query", ""}, {"object_type", "CLAS"}});
    auto j = ParseContent(result);
    REQUIRE(j["hits"].size() == 1);
    CHECK(j["hits"][0]["technical_name"] == "ZCL_PROCUREMENT");

    auto none = CallTool(registry, "catalog_search", {{"query", ""}, {"object_type", "FUGR/FF"}});
    CHECK(none.is_error);  // none in this catalog: the error lists what is
}

TEST_CASE("catalog_object_types: returns distinct (domain, object_type) counts",
          "[mcp][catalog][handlers]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto result = CallTool(registry, "catalog_object_types", nlohmann::json::object());
    REQUIRE_FALSE(result.is_error);
    auto j = ParseContent(result);
    REQUIRE(j["types"].size() == 2);

    bool found_tabl = false, found_clas = false;
    for (const auto& t : j["types"]) {
        if (t["object_type"] == "TABL") {
            found_tabl = true;
            CHECK(t["domain"] == "DDIC");
            CHECK(t["count"] == 1);
        }
        if (t["object_type"] == "CLAS") {
            found_clas = true;
            CHECK(t["domain"] == "ABAP");
            CHECK(t["count"] == 1);
        }
    }
    CHECK(found_tabl);
    CHECK(found_clas);
}

TEST_CASE("catalog_object_types: query param narrows counts to the current search "
          "scope",
          "[mcp][catalog][handlers]") {
    if (!FtsAvailable()) SKIP("fts extension unavailable — query narrowing depends on match_bm25");
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto result =
        CallTool(registry, "catalog_object_types", {{"query", "procurement"}});
    REQUIRE_FALSE(result.is_error);
    auto j = ParseContent(result);
    REQUIRE(j["types"].size() == 1);
    CHECK(j["types"][0]["object_type"] == "CLAS");
}

TEST_CASE("catalog_get: serializes object_subtype when present",
          "[mcp][catalog][handlers]") {
    auto store = MakeBwSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto query_id = DeriveEntityId("A4H", CatalogDomain::Bw, "ELEM", "0BPC_BPF_ACTIVITY_REP");
    auto result = CallTool(registry, "catalog_get", {{"id", query_id.Value()}});
    auto j = ParseContent(result);
    CHECK(j["object_subtype"] == "REP");
}

TEST_CASE("catalog_search: subtype filter narrows results to real queries",
          "[mcp][catalog][handlers]") {
    auto store = MakeBwSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto result = CallTool(registry, "catalog_search", {{"query", ""}, {"subtype", "REP"}});
    auto j = ParseContent(result);
    REQUIRE(j["hits"].size() == 1);
    CHECK(j["hits"][0]["technical_name"] == "0BPC_BPF_ACTIVITY_REP");

    auto var_only = CallTool(registry, "catalog_search", {{"query", ""}, {"subtype", "VAR"}});
    auto var_j = ParseContent(var_only);
    REQUIRE(var_j["hits"].size() == 1);
    CHECK(var_j["hits"][0]["technical_name"] == "0CMONTH");
}

TEST_CASE("catalog_object_subtypes: returns distinct "
          "(domain, object_type, object_subtype) counts",
          "[mcp][catalog][handlers]") {
    auto store = MakeBwSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto result = CallTool(registry, "catalog_object_subtypes", nlohmann::json::object());
    REQUIRE_FALSE(result.is_error);
    auto j = ParseContent(result);
    REQUIRE(j["subtypes"].size() == 2);

    bool found_rep = false, found_var = false;
    for (const auto& t : j["subtypes"]) {
        CHECK(t["domain"] == "BW");
        CHECK(t["object_type"] == "ELEM");
        if (t["object_subtype"] == "REP") { found_rep = true; CHECK(t["count"] == 1); }
        if (t["object_subtype"] == "VAR") { found_var = true; CHECK(t["count"] == 1); }
    }
    CHECK(found_rep);
    CHECK(found_var);
}

TEST_CASE("catalog_object_subtypes: query param narrows counts to the current "
          "search scope",
          "[mcp][catalog][handlers]") {
    if (!FtsAvailable()) SKIP("fts extension unavailable — query narrowing depends on match_bm25");
    auto store = MakeBwSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto result =
        CallTool(registry, "catalog_object_subtypes", {{"query", "activity"}});
    REQUIRE_FALSE(result.is_error);
    auto j = ParseContent(result);
    REQUIRE(j["subtypes"].size() == 1);
    CHECK(j["subtypes"][0]["object_subtype"] == "REP");
}

TEST_CASE("catalog_get: returns an entity with its fields", "[mcp][catalog][handlers]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto tabl_id = DeriveEntityId("A4H", CatalogDomain::Ddic, "TABL", "SFLIGHT");
    auto result = CallTool(registry, "catalog_get", {{"id", tabl_id.Value()}});
    auto j = ParseContent(result);
    CHECK(j["technical_name"] == "SFLIGHT");
    REQUIRE(j["fields"].size() == 1);
    CHECK(j["fields"][0]["name"] == "PRICE");
    CHECK(j["fields"][0]["description"] == "Ticket price");
    CHECK(j["fields"][0]["length"] == 15);
    CHECK(j["fields"][0]["decimals"] == 2);
    CHECK(j["fields"][0]["unit"] == "CURR");
}

TEST_CASE("catalog_get: unknown id is a param error", "[mcp][catalog][handlers]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto result = CallTool(registry, "catalog_get", {{"id", "nonexistent"}});
    CHECK(result.is_error);
}

TEST_CASE("catalog_where_used: finds the entity referencing the target", "[mcp][catalog][handlers]") {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    auto tabl_id = DeriveEntityId("A4H", CatalogDomain::Ddic, "TABL", "SFLIGHT");
    auto clas_id = DeriveEntityId("A4H", CatalogDomain::Abap, "CLAS", "ZCL_PROCUREMENT");
    CatalogEdge edge(clas_id, tabl_id);
    edge.id = "fk";
    edge.kind = "fk";
    edge.extracted_at = "2026-07-19T10:00:00Z";
    REQUIRE(store->UpsertEdges({edge}).IsOk());
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto result = CallTool(registry, "catalog_where_used", {{"id", tabl_id.Value()}});
    auto j = ParseContent(result);
    REQUIRE(j["edges"].size() == 1);
    CHECK(j["edges"][0]["from_id"] == clas_id.Value());
}

TEST_CASE("catalog_lineage: walks outgoing edges from the entity", "[mcp][catalog][handlers]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto clas_id = DeriveEntityId("A4H", CatalogDomain::Abap, "CLAS", "ZCL_PROCUREMENT");
    auto tabl_id = DeriveEntityId("A4H", CatalogDomain::Ddic, "TABL", "SFLIGHT");
    auto result = CallTool(registry, "catalog_lineage", {{"id", clas_id.Value()}});
    auto j = ParseContent(result);
    REQUIRE(j["chain"].size() == 1);
    CHECK(j["chain"][0]["to_id"] == tabl_id.Value());
}

TEST_CASE("catalog_stats: reports row counts", "[mcp][catalog][handlers]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto result = CallTool(registry, "catalog_stats", nlohmann::json::object());
    auto j = ParseContent(result);
    CHECK(j["entity_count"] == 2);
    CHECK(j["field_count"] == 1);
    CHECK(j["edge_count"] == 1);
}

TEST_CASE("catalog_sync_status: empty before any sync has run", "[mcp][catalog][handlers]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto result = CallTool(registry, "catalog_sync_status", nlohmann::json::object());
    auto j = ParseContent(result);
    CHECK(j["runs"].empty());
}

// ===========================================================================
// Catalog tool metadata and structured results
// ===========================================================================

TEST_CASE("Every catalog tool is classified and titled",
          "[mcp][catalog][metadata]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    std::set<std::string> classified;
    for (const auto& entry : ToolMetadataTable()) {
        classified.insert(entry.name);
    }
    for (const auto& tool : registry.Tools()) {
        INFO("tool: " << tool.name);
        CHECK(classified.count(tool.name) == 1);
        CHECK(!tool.title.empty());
    }
}

TEST_CASE("catalog_annotate is the only catalog tool that writes",
          "[mcp][catalog][metadata]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    for (const auto& tool : registry.Tools()) {
        INFO("tool: " << tool.name);
        if (tool.name == "catalog_annotate") {
            CHECK(!tool.annotations.read_only);
        } else {
            CHECK(tool.annotations.read_only);
        }
        // None of them can destroy anything in SAP — the catalog is a local
        // cache and curation replaces its own overlay columns.
        CHECK(!tool.annotations.destructive);
    }
}

TEST_CASE("catalog_search declares an outputSchema and returns structured content",
          "[mcp][catalog][metadata]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    for (const auto& tool : registry.Tools()) {
        if (tool.name == "catalog_search" || tool.name == "catalog_lineage") {
            INFO("tool: " << tool.name);
            REQUIRE(!tool.output_schema.is_null());
            CHECK(tool.output_schema.value("type", "") == "object");
        }
    }

    auto result = registry.Execute("catalog_search", {{"query", "sales"}});
    REQUIRE(!result.is_error);
    // The payload arrives as data, not only as a JSON string in a text block:
    // this is what the web client used to reconstruct by hand.
    REQUIRE(!result.structured.is_null());
    CHECK(result.structured.contains("hits"));
    CHECK(result.structured.contains("has_more"));
    // And the text block is still there for clients that predate it.
    REQUIRE(result.content.is_array());
    REQUIRE(!result.content.empty());
    CHECK(result.content[0]["type"] == "text");
    CHECK(nlohmann::json::parse(result.content[0]["text"].get<std::string>()) ==
          result.structured);
}

// ===========================================================================
// An answer that is cut short or stale says so (#133)
// ===========================================================================

namespace {

EntityId Id(const std::string& name) {
    return DeriveEntityId("A4H", CatalogDomain::Bw, "ADSO", name);
}

// `edges`: {from, to, kind}
std::shared_ptr<ICatalogStore> MakeGraphStore(
    const std::vector<std::array<std::string, 3>>& edges) {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    CatalogFeed feed;
    for (const auto& [from, to, kind] : edges) {
        CatalogEdge edge(Id(from), Id(to));
        edge.id = from + "->" + to;
        edge.kind = kind;
        edge.extracted_at = "2026-07-19T10:00:00Z";
        feed.edges.push_back(edge);
    }
    REQUIRE(store->WriteFeed(feed).IsOk());
    return store;
}

std::vector<std::string> EdgeIds(const nlohmann::json& edges) {
    std::vector<std::string> ids;
    for (const auto& edge : edges) ids.push_back(edge["id"]);
    return ids;
}

CatalogSyncRunSummary Run(const std::string& id, const std::string& day,
                          const std::string& status) {
    CatalogSyncRunSummary run;
    run.id = id;
    run.started_at = day + "T10:00:00Z";
    run.finished_at = day + "T11:00:00Z";
    run.scope = "package:" + id;
    run.status = status;
    return run;
}

} // namespace

TEST_CASE("catalog_lineage: follows every branch of the data flow", "[mcp][catalog][handlers]") {
    auto store = MakeGraphStore({{"A", "B", "lineage"}, {"A", "C", "uses"}, {"B", "D", "xref"},
                                 {"C", "D", "elem-provider"}, {"D", "A", "lineage"},
                                 {"A", "T", "fk"}, {"C", "U", "association"}});
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto j = ParseContent(CallTool(registry, "catalog_lineage", {{"id", Id("A").Value()}}));
    CHECK(EdgeIds(j["chain"]) ==
          std::vector<std::string>{"A->B", "A->C", "B->D", "C->D", "D->A"});
    CHECK(j["chain"][0]["depth"] == 1);
    CHECK(j["chain"][2]["depth"] == 2);
    CHECK(j["truncated"] == false);

    j = ParseContent(CallTool(registry, "catalog_lineage",
                              {{"id", Id("A").Value()}, {"max_depth", 1}}));
    CHECK(EdgeIds(j["chain"]) == std::vector<std::string>{"A->B", "A->C"});
    CHECK(j["truncated"] == true);
    CHECK(j["truncated_by"] == "max_depth");

    // The end of the flow is not a cut.
    j = ParseContent(CallTool(registry, "catalog_lineage",
                              {{"id", Id("A").Value()}, {"max_depth", 3}}));
    CHECK(j["truncated"] == false);
}

TEST_CASE("catalog_lineage: direction up walks the incoming data flow", "[mcp][catalog][handlers]") {
    auto store = MakeGraphStore({{"A", "B", "lineage"}, {"A", "C", "uses"}, {"B", "D", "xref"},
                                 {"C", "D", "elem-provider"}, {"D", "A", "lineage"},
                                 {"T", "D", "fk"}});
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto j = ParseContent(CallTool(registry, "catalog_lineage",
                                   {{"id", Id("D").Value()}, {"direction", "up"}}));
    CHECK(EdgeIds(j["chain"]) ==
          std::vector<std::string>{"B->D", "C->D", "A->B", "A->C", "D->A"});
    CHECK(j["direction"] == "up");
    CHECK(j["chain"][0]["depth"] == 1);
    CHECK(j["chain"][2]["depth"] == 2);
    CHECK(j["truncated"] == false);

    j = ParseContent(CallTool(
        registry, "catalog_lineage",
        {{"id", Id("D").Value()}, {"direction", "up"}, {"max_depth", 1}}));
    CHECK(EdgeIds(j["chain"]) == std::vector<std::string>{"B->D", "C->D"});
    CHECK(j["truncated_by"] == "max_depth");

    j = ParseContent(CallTool(registry, "catalog_lineage", {{"id", Id("A").Value()}}));
    CHECK(j["direction"] == "down");

    CHECK(CallTool(registry, "catalog_lineage",
                   {{"id", Id("A").Value()}, {"direction", "sideways"}})
              .is_error);
}

TEST_CASE("catalog_lineage: a very wide flow is cut with a sign", "[mcp][catalog][handlers]") {
    std::vector<std::array<std::string, 3>> edges;
    for (int i = 0; i < 1200; ++i) edges.push_back({"A", "B" + std::to_string(i), "lineage"});
    ToolRegistry registry;
    auto store = MakeGraphStore(edges);
    RegisterCatalogStoreTools(registry, store);

    size_t edges_seen = 0;
    nlohmann::json arguments = {{"id", Id("A").Value()}};
    for (;;) {
        const auto j = ParseContent(CallTool(registry, "catalog_lineage", arguments));
        edges_seen += j["chain"].size();
        CHECK(j["truncated"] == true);
        CHECK(j["truncated_by"] == "max_edges");
        if (!j.value("has_more", false)) break;
        arguments["cursor"] = j["next_cursor"];
    }
    CHECK(edges_seen == 1000);
}

TEST_CASE("catalog_where_used: pages through all users", "[mcp][catalog][handlers]") {
    auto store = MakeGraphStore({{"A", "Z", "association"}, {"B", "Z", "uses_iobj"}, {"C", "Z", "fk"}});
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    nlohmann::json arguments = {{"id", Id("Z").Value()}, {"max_results", 2}};
    auto j = ParseContent(CallTool(registry, "catalog_where_used", arguments));
    CHECK(EdgeIds(j["edges"]) == std::vector<std::string>{"A->Z", "B->Z"});
    CHECK(j["has_more"] == true);
    arguments["cursor"] = j["next_cursor"];
    j = ParseContent(CallTool(registry, "catalog_where_used", arguments));
    CHECK(EdgeIds(j["edges"]) == std::vector<std::string>{"C->Z"});
    CHECK(j["has_more"] == false);
    CHECK(j["next_cursor"].is_null());
}

TEST_CASE("catalog tools: only a complete sync makes the cache look synced",
          "[mcp][catalog][handlers]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto partial = Run("ZNEW", "2026-07-21", "partial");
    partial.incomplete_scopes = {"package:ZNEW"};
    partial.warnings = std::vector<std::string>(60, "table ZTAB: HTTP 500");
    partial.unchanged = 250;
    REQUIRE(store->RecordSyncRun(partial).IsOk());
    auto j = ParseContent(CallTool(registry, "catalog_stats", nlohmann::json::object()));
    CHECK(j["cache_synced_at"].is_null());
    CHECK(j["cache_last_run"]["status"] == "partial");

    REQUIRE(store->RecordSyncRun(Run("ZOLD", "2026-07-20", "ok")).IsOk());
    j = ParseContent(CallTool(registry, "catalog_stats", nlohmann::json::object()));
    CHECK(j["cache_synced_at"] == "2026-07-20 11:00:00");
    CHECK(j["cache_synced_scope"] == "package:ZOLD");
    CHECK(j["cache_last_run"]["status"] == "partial");
    CHECK(j["cache_last_run"]["scope"] == "package:ZNEW");

    // A failed run is the latest one too (O4): a monitor must see it.
    REQUIRE(store->RecordSyncRun(Run("ZBROKEN", "2026-07-22", "failed")).IsOk());
    j = ParseContent(CallTool(registry, "catalog_stats", nlohmann::json::object()));
    CHECK(j["cache_last_run"]["status"] == "failed");
    CHECK(j["cache_synced_at"] == "2026-07-20 11:00:00");
    CHECK(j["cache_synced_status"] == "ok");

    j = ParseContent(CallTool(registry, "catalog_sync_status", nlohmann::json::object()));
    REQUIRE(j["runs"].size() == 3);
    CHECK(j["runs"][1]["incomplete_scopes"] == nlohmann::json{"package:ZNEW"});
    CHECK(j["runs"][1]["warning_count"] == 60);
    CHECK(j["runs"][1]["unchanged"] == 250);
    CHECK(j["runs"][2]["unchanged"] == 0);
    CHECK(j["runs"][1]["warnings"].size() == 20);
}

// UC10: two ADSOs are the part providers of a CompositeProvider; what an ADSO
// feeds into is that CompositeProvider.
TEST_CASE("catalog_lineage follows hcpr_input", "[mcp][catalog][handlers]") {
    auto store = MakeGraphStore({{"ZSDR01", "ZSDC01", "hcpr_input"},
                                 {"ZSDR02", "ZSDC01", "hcpr_input"},
                                 {"ZSDC01", "ZSDQ01", "elem-provider"},
                                 {"ZSDR01", "0MATERIAL", "uses_iobj"},
                                 {"ZSDR01", "0COUNTRY", "attribute"},
                                 {"ZSDR01", "0CURRENCY", "unit_of"},
                                 {"ZSDR01", "ZTRFN", "trfn_lookup"}});
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    auto j = ParseContent(CallTool(registry, "catalog_lineage", {{"id", Id("ZSDR01").Value()}}));
    CHECK(EdgeIds(j["chain"]) ==
          std::vector<std::string>{"ZSDR01->ZSDC01", "ZSDC01->ZSDQ01"});
    REQUIRE(j["chain"].size() == 2);
    CHECK(j["chain"][0]["kind"] == "hcpr_input");
    CHECK(j["chain"][0]["depth"] == 1);
    CHECK(j["chain"][1]["depth"] == 2);
    CHECK(j["truncated"] == false);
}

// ===========================================================================
// Outgoing edges and endpoint names (catalog_edges)
// ===========================================================================

namespace {

// KF, CUBE and DAY are entities. GONE is only the far end of edges.
std::shared_ptr<ICatalogStore> MakeNamedGraphStore() {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    CatalogFeed feed;
    feed.system_sid = "A4H";
    for (const auto* name : {"KF", "CUBE", "DAY"}) {
        CatalogEntity entity(Id(name));
        entity.system_sid = "A4H";
        entity.domain = CatalogDomain::Bw;
        entity.object_type = std::string(name) == "CUBE" ? "HCPR" : "IOBJ";
        entity.technical_name = name;
        entity.display_name = std::string("Text of ") + name;
        entity.extracted_at = "2026-07-19T10:00:00Z";
        feed.entities.push_back(std::move(entity));
    }
    auto add = [&feed](const std::string& id, const std::string& from, const std::string& to,
                       const std::string& kind) {
        CatalogEdge edge(Id(from), Id(to));
        edge.id = id;
        edge.kind = kind;
        edge.extracted_at = "2026-07-19T10:00:00Z";
        feed.edges.push_back(std::move(edge));
    };
    add("e1", "KF", "DAY", "exception_ref");
    add("e2", "KF", "GONE", "unit_of");
    add("e3", "KF", "CUBE", "uses");
    add("e4", "CUBE", "DAY", "uses_iobj");
    feed.edges[1].resolution = "unresolved";
    REQUIRE(store->WriteFeed(feed).IsOk());
    return store;
}

nlohmann::json Call(const std::shared_ptr<ICatalogStore>& store, const std::string& tool,
                    const nlohmann::json& arguments) {
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);
    auto result = CallTool(registry, tool, arguments);
    REQUIRE_FALSE(result.is_error);
    return ParseContent(result);
}

void CheckNames(const nlohmann::json& edge, const std::string& side, const std::string& name,
                const std::string& type) {
    INFO("edge " << edge.dump() << " side " << side);
    CHECK(edge.value(side + "_technical_name", nlohmann::json()) == name);
    CHECK(edge.value(side + "_object_type", nlohmann::json()) == type);
    CHECK(edge.value(side + "_display_name", nlohmann::json()) == "Text of " + name);
}

void CheckNoNames(const nlohmann::json& edge, const std::string& side) {
    INFO("edge " << edge.dump() << " side " << side);
    for (const auto* field : {"_technical_name", "_object_type", "_display_name"}) {
        REQUIRE(edge.contains(side + field));
        CHECK(edge[side + field].is_null());
    }
}

} // namespace

TEST_CASE("catalog_edges: outgoing by default, incoming on request",
          "[mcp][catalog][edges]") {
    auto store = MakeNamedGraphStore();

    auto j = Call(store, "catalog_edges", {{"id", Id("KF").Value()}});
    CHECK(EdgeIds(j["edges"]) == std::vector<std::string>{"e1", "e2", "e3"});
    CHECK(j["has_more"] == false);
    CHECK(j["next_cursor"].is_null());
    CHECK(j.contains("cache_synced_at"));
    CHECK(Call(store, "catalog_edges", {{"id", Id("KF").Value()}, {"direction", "out"}}) == j);

    j = Call(store, "catalog_edges", {{"id", Id("DAY").Value()}, {"direction", "in"}});
    CHECK(EdgeIds(j["edges"]) == std::vector<std::string>{"e1", "e4"});

    // An end only the edges know is a node; an id nothing knows is an error.
    j = Call(store, "catalog_edges", {{"id", Id("GONE").Value()}, {"direction", "in"}});
    CHECK(EdgeIds(j["edges"]) == std::vector<std::string>{"e2"});
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);
    CHECK(CallTool(registry, "catalog_edges", {{"id", "nonexistent"}}).is_error);
}

TEST_CASE("catalog_edges: names resolved ends, null for a dangling one",
          "[mcp][catalog][edges]") {
    auto store = MakeNamedGraphStore();
    auto j = Call(store, "catalog_edges", {{"id", Id("KF").Value()}});
    REQUIRE(j["edges"].size() == 3);

    CheckNames(j["edges"][0], "from", "KF", "IOBJ");
    CheckNames(j["edges"][0], "to", "DAY", "IOBJ");
    CheckNames(j["edges"][1], "from", "KF", "IOBJ");
    CheckNoNames(j["edges"][1], "to");
    CHECK(j["edges"][1]["to_id"] == Id("GONE").Value());
    CHECK(j["edges"][1]["resolution"] == "unresolved");
    CheckNames(j["edges"][2], "to", "CUBE", "HCPR");
}

TEST_CASE("catalog_edges: kinds filter and paging", "[mcp][catalog][edges]") {
    auto store = MakeNamedGraphStore();
    nlohmann::json arguments = {{"id", Id("KF").Value()},
                                {"kinds", {"uses", "exception_ref"}},
                                {"max_results", 1}};

    auto j = Call(store, "catalog_edges", arguments);
    CHECK(EdgeIds(j["edges"]) == std::vector<std::string>{"e1"});
    CHECK(j["has_more"] == true);
    CHECK(j["next_cursor"] == 1);

    arguments["cursor"] = j["next_cursor"];
    j = Call(store, "catalog_edges", arguments);
    CHECK(EdgeIds(j["edges"]) == std::vector<std::string>{"e3"});
    CHECK(j["has_more"] == false);
    CHECK(j["next_cursor"].is_null());

    arguments["cursor"] = 99;
    CHECK(Call(store, "catalog_edges", arguments)["edges"].empty());

    // No kind wanted is no filter.
    j = Call(store, "catalog_edges",
             {{"id", Id("KF").Value()}, {"kinds", nlohmann::json::array()}});
    CHECK(j["edges"].size() == 3);
}

TEST_CASE("catalog_edges: rejects wrong arguments", "[mcp][catalog][edges]") {
    auto store = MakeNamedGraphStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);
    const auto id = Id("KF").Value();

    CHECK(CallTool(registry, "catalog_edges", nlohmann::json::object()).is_error);
    CHECK(CallTool(registry, "catalog_edges", {{"id", id}, {"direction", "both"}}).is_error);
    CHECK(CallTool(registry, "catalog_edges", {{"id", id}, {"direction", 1}}).is_error);
    CHECK(CallTool(registry, "catalog_edges", {{"id", id}, {"kinds", "uses"}}).is_error);
    CHECK(CallTool(registry, "catalog_edges", {{"id", id}, {"kinds", {1}}}).is_error);
}

TEST_CASE("catalog_where_used and catalog_lineage carry endpoint names",
          "[mcp][catalog][edges]") {
    auto store = MakeNamedGraphStore();

    auto j = Call(store, "catalog_where_used", {{"id", Id("DAY").Value()}});
    REQUIRE(j["edges"].size() == 2);
    CheckNames(j["edges"][0], "from", "KF", "IOBJ");
    CheckNames(j["edges"][1], "from", "CUBE", "HCPR");
    CheckNames(j["edges"][1], "to", "DAY", "IOBJ");
    // The keys from before stay.
    CHECK(j["edges"][1]["from_id"] == Id("CUBE").Value());
    CHECK(j["edges"][1]["kind"] == "uses_iobj");

    j = Call(store, "catalog_lineage", {{"id", Id("KF").Value()}});
    REQUIRE(j["chain"].size() == 1);
    CheckNames(j["chain"][0], "from", "KF", "IOBJ");
    CheckNames(j["chain"][0], "to", "CUBE", "HCPR");
    CHECK(j["chain"][0]["depth"] == 1);
}

TEST_CASE("catalog_edges is a listed read-only tool with an output schema",
          "[mcp][catalog][edges]") {
    auto store = MakeNamedGraphStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    bool listed = false;
    for (const auto& tool : registry.Tools()) {
        if (tool.name == "catalog_edges") {
            listed = true;
            CHECK(tool.title == "Read catalog edges");
            CHECK(tool.annotations.read_only);
            CHECK(!tool.annotations.destructive);
        }
        if (tool.name == "catalog_edges" || tool.name == "catalog_lineage") {
            INFO("tool: " << tool.name);
            REQUIRE(!tool.output_schema.is_null());
            const auto key = tool.name == "catalog_edges" ? "edges" : "chain";
            const auto& edge = tool.output_schema["properties"][key]["items"]["properties"];
            for (const auto* field :
                 {"from_technical_name", "from_object_type", "from_display_name",
                  "to_technical_name", "to_object_type", "to_display_name"}) {
                INFO("field: " << field);
                CHECK(edge.contains(field));
            }
        }
    }
    CHECK(listed);
}

// ===========================================================================
// Which SAP system the catalog describes
// ===========================================================================

TEST_CASE("catalog_get and catalog_search name the system of an entity",
          "[mcp][catalog][system]") {
    auto store = MakeNamedGraphStore();

    CHECK(Call(store, "catalog_get", {{"id", Id("KF").Value()}})
              .value("system_sid", "") == "A4H");
    auto j = Call(store, "catalog_search", {{"query", ""}});
    REQUIRE(j["hits"].size() == 3);
    for (const auto& hit : j["hits"]) CHECK(hit.value("system_sid", "") == "A4H");

    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);
    for (const auto& tool : registry.Tools()) {
        if (tool.name != "catalog_search") continue;
        CHECK(tool.output_schema["properties"]["hits"]["items"]["properties"].contains(
            "system_sid"));
    }
}

TEST_CASE("catalog_stats: names the systems in the catalog", "[mcp][catalog][system]") {
    auto store = MakeNamedGraphStore();
    auto j = Call(store, "catalog_stats", nlohmann::json::object());
    CHECK(j.value("system_sid", nlohmann::json()) == "A4H");
    CHECK(j.value("system_sids", nlohmann::json()) == nlohmann::json{"A4H"});

    // Two systems in one file: there is no single answer.
    CatalogEntity other(DeriveEntityId("B4H", CatalogDomain::Bw, "IOBJ", "AAA"));
    other.system_sid = "B4H";
    other.domain = CatalogDomain::Bw;
    other.object_type = "IOBJ";
    other.technical_name = "AAA";
    other.display_name = "Other system";
    other.extracted_at = "2026-07-19T10:00:00Z";
    REQUIRE(store->UpsertEntitiesAndFields({other}, {}).IsOk());
    j = Call(store, "catalog_stats", nlohmann::json::object());
    REQUIRE(j.contains("system_sid"));
    CHECK(j["system_sid"].is_null());
    CHECK(j.value("system_sids", nlohmann::json()) == nlohmann::json{"A4H", "B4H"});
}

TEST_CASE("catalog_stats: an empty catalog has no system", "[mcp][catalog][system]") {
    auto j = Call(MakeGraphStore({}), "catalog_stats", nlohmann::json::object());
    REQUIRE(j.contains("system_sid"));
    CHECK(j["system_sid"].is_null());
    CHECK(j.value("system_sids", nlohmann::json()) == nlohmann::json::array());
}

TEST_CASE("catalog_get names who last changed an entity in SAP", "[mcp][catalog][system]") {
    auto store = MakeNamedGraphStore();
    CatalogEntity entity(Id("CHANGED"));
    entity.system_sid = "A4H";
    entity.domain = CatalogDomain::Bw;
    entity.object_type = "ADSO";
    entity.technical_name = "CHANGED";
    entity.display_name = "Changed object";
    entity.changed_by = "DEVELOPER";
    entity.extracted_at = "2026-07-19T10:00:00Z";
    REQUIRE(store->UpsertEntitiesAndFields({entity}, {}).IsOk());

    CHECK(Call(store, "catalog_get", {{"id", Id("CHANGED").Value()}})
              .value("changed_by", "") == "DEVELOPER");
    // Unknown is left out, like the other optional fields.
    CHECK_FALSE(Call(store, "catalog_get", {{"id", Id("KF").Value()}}).contains("changed_by"));

    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);
    for (const auto& tool : registry.Tools()) {
        if (tool.name != "catalog_search") continue;
        CHECK(tool.output_schema["properties"]["hits"]["items"]["properties"].contains(
            "changed_by"));
    }
}

TEST_CASE("catalog_where_used: a where-used edge and the CompositeProvider input are one row",
          "[mcp][catalog][handlers]") {
    auto store = MakeSeededStore();
    const auto source = DeriveEntityId("A4H", CatalogDomain::Bw, "ADSO", "ZSRC");
    const auto target = DeriveEntityId("A4H", CatalogDomain::Bw, "HCPR", "ZCP");
    std::vector<CatalogEdge> edges;
    for (const char* kind : {"xref", "hcpr_input"}) {
        CatalogEdge edge(source, target);
        edge.id = std::string("e-") + kind;
        edge.kind = kind;
        edge.extracted_at = "2026-01-01T00:00:00Z";
        edges.push_back(edge);
    }
    REQUIRE(store->UpsertEdges(edges).IsOk());
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    for (const auto& [tool, arguments] :
         {std::pair<const char*, nlohmann::json>{"catalog_where_used",
                                                 {{"id", source.Value()}}},
          {"catalog_edges", {{"id", target.Value()}, {"direction", "in"}}},
          {"catalog_edges", {{"id", source.Value()}}}}) {
        const auto j = ParseContent(CallTool(registry, tool, arguments));
        REQUIRE(j["edges"].size() == 1);
        CHECK(j["edges"][0]["kind"] == "hcpr_input");
        CHECK(j["edges"][0]["kinds"] == nlohmann::json({"hcpr_input", "xref"}));
        CHECK(j["has_more"] == false);
    }
    const auto only = ParseContent(CallTool(
        registry, "catalog_edges", {{"id", source.Value()}, {"kinds", {"xref"}}}));
    REQUIRE(only["edges"].size() == 1);
    CHECK(only["edges"][0]["kinds"] == nlohmann::json({"xref"}));
}

TEST_CASE("catalog_lineage: an entity stored as feeding itself shows no loop",
          "[mcp][catalog][handlers][selfedge]") {
    auto store = MakeSeededStore();
    const auto mpro = DeriveEntityId("A4H", CatalogDomain::Bw, "MPRO", "ZMP");
    CatalogEntity entity(mpro);
    entity.system_sid = "A4H";
    entity.domain = CatalogDomain::Bw;
    entity.object_type = "MPRO";
    entity.technical_name = "ZMP";
    entity.extracted_at = "2026-01-01T00:00:00Z";
    REQUIRE(store->UpsertEntitiesAndFields({entity}, {}).IsOk());
    CatalogEdge edge(mpro, mpro);
    edge.id = "self";
    edge.kind = "xref";
    edge.extracted_at = "2026-01-01T00:00:00Z";
    REQUIRE(store->UpsertEdges({edge}).IsOk());
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    const auto j = ParseContent(
        CallTool(registry, "catalog_lineage", {{"id", mpro.Value()}}));
    CHECK(j["chain"].empty());
}

TEST_CASE("Catalog tools: an unknown entity is an error everywhere, a name stands for an id",
          "[mcp][catalog][ids]") {
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, MakeSeededStore());

    for (const std::string tool : {"catalog_get", "catalog_where_used", "catalog_edges",
                                   "catalog_lineage", "catalog_lineage_diagram",
                                   "catalog_driver_tree", "catalog_annotate",
                                   "catalog_field_lineage"}) {
        INFO(tool);
        for (const char* key : {"id", "technical_name"}) {
            const auto result = CallTool(registry, tool, {{key, "ZNOPE"}, {"owner", "x"}});
            CHECK(result.is_error);
            CHECK(result.content.at(0)["text"].get<std::string>().find("No entity with") !=
                  std::string::npos);
        }
    }
    for (const char* tool : {"catalog_get", "catalog_where_used", "catalog_edges",
                             "catalog_lineage"}) {
        INFO(tool);
        CHECK_FALSE(CallTool(registry, tool, {{"technical_name", "sflight"}}).is_error);
    }
}

TEST_CASE("catalog_get answers a large entity in parts", "[mcp][catalog][get]") {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    CatalogFeed feed;
    feed.system_sid = "A4H";
    feed.built_at = "2026-07-19T10:00:00Z";
    const auto id = DeriveEntityId("A4H", CatalogDomain::Ddic, "TABL", "ZWIDE");
    CatalogEntity entity(id);
    entity.system_sid = "A4H";
    entity.domain = CatalogDomain::Ddic;
    entity.object_type = "TABL";
    entity.technical_name = "ZWIDE";
    entity.extracted_at = feed.built_at;
    feed.entities.push_back(entity);
    for (int i = 0; i < 2000; ++i) {
        CatalogField field(id);
        field.name = "F" + std::to_string(10000 + i);
        field.id = id.Value() + "#" + field.name;
        field.description = "A field of a very wide table";
        feed.fields.push_back(std::move(field));
    }
    REQUIRE(store->WriteFeed(feed).IsOk());
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    const auto part = CallTool(registry, "catalog_get", {{"technical_name", "ZWIDE"}});
    REQUIRE_FALSE(part.is_error);
    CHECK(part.content.at(0)["text"].get<std::string>().size() < 60000);
    const auto json = ParseContent(part);
    CHECK(json["truncated"].get<bool>());
    CHECK(json["counts"]["fields"] == 2000);
    CHECK(json["fields"].size() < 2000);

    const auto whole = CallTool(registry, "catalog_get",
                                {{"id", id.Value()}, {"sections", {"all"}}});
    CHECK(ParseContent(whole)["fields"].size() == 2000);
    CHECK(CallTool(registry, "catalog_get", {{"id", id.Value()}, {"sections", {"nope"}}})
              .is_error);
}

// The export page reads what there is to export from the counts, not by
// paging through every object (U5).
TEST_CASE("catalog_stats: scopes counts the objects per package or InfoArea",
          "[mcp][catalog][handlers]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    CHECK_FALSE(ParseContent(CallTool(registry, "catalog_stats", nlohmann::json::object()))
                    .contains("scopes"));
    const auto j = ParseContent(CallTool(registry, "catalog_stats", {{"scopes", true}}));
    REQUIRE(j["scopes"].size() == 2);
    CHECK(j["scopes"][0] == nlohmann::json{{"domain", "ABAP"},
                                           {"system_sid", "A4H"},
                                           {"package_or_infoarea", ""},
                                           {"count", 1}});
    CHECK(j["scopes"][1]["domain"] == "DDIC");
}

TEST_CASE("a name shared with an RRCA entry means the provider", "[mcp][catalog][handlers]") {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    CatalogFeed feed;
    feed.system_sid = "A4H";
    feed.built_at = "2026-07-19T10:00:00Z";
    for (const std::string type : {"MPRO", "RRCA"}) {
        CatalogEntity entity(DeriveEntityId("A4H", CatalogDomain::Bw, type, "ZMP"));
        entity.system_sid = "A4H";
        entity.domain = CatalogDomain::Bw;
        entity.object_type = type;
        entity.technical_name = "ZMP";
        entity.extracted_at = feed.built_at;
        feed.entities.push_back(entity);
    }
    REQUIRE(store->WriteFeed(feed).IsOk());
    const auto found = ResolveCatalogEntity(*store, "", "ZMP");
    REQUIRE(found.IsOk());
    CHECK(found.Value().object_type == "MPRO");
    CHECK(ResolveCatalogEntity(*store, "", "ZMP", "RRCA").Value().object_type == "RRCA");
}

// ===========================================================================
// where-used answers with the consumers, whichever way the edge runs
// ===========================================================================

TEST_CASE("catalog_where_used: data flow users are what the entity feeds",
          "[mcp][catalog][whereused]") {
    auto store = MakeGraphStore({{"SAL", "HCPR", "hcpr_input"},
                                 {"SAL", "HCPR", "xref"},
                                 {"HCPR", "QUERY", "xref"},
                                 {"TRFN", "SAL", "lineage"},
                                 {"HCPR", "IOBJ", "uses_iobj"},
                                 {"OTHER", "HCPR", "uses_iobj"}});
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);
    const auto users = [&](const std::string& name) {
        const auto j = ParseContent(
            CallTool(registry, "catalog_where_used", {{"id", Id(name).Value()}}));
        CHECK(j["relation"] == "used-by");
        std::set<std::string> ids;
        for (const auto& edge : j["edges"]) ids.insert(edge["user_id"].get<std::string>());
        return ids;
    };
    // The query and the dependent object; not the input SAL.
    CHECK(users("HCPR") == std::set<std::string>{Id("QUERY").Value(), Id("OTHER").Value()});
    // The CompositeProvider; not the transformation that loads it.
    CHECK(users("SAL") == std::set<std::string>{Id("HCPR").Value()});
    CHECK(users("IOBJ") == std::set<std::string>{Id("HCPR").Value()});
    CHECK(users("QUERY").empty());
}

TEST_CASE("catalog_lineage: an empty chain says why", "[mcp][catalog][whereused]") {
    auto store = MakeGraphStore({{"A", "IOBJ", "uses_iobj"}});
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);
    const auto j = ParseContent(
        CallTool(registry, "catalog_lineage", {{"id", Id("IOBJ").Value()}}));
    CHECK(j["chain"].empty());
    CHECK(j["note"].get<std::string>().find("catalog_where_used") != std::string::npos);
}

TEST_CASE("catalog tools: a filter value the catalog does not have is an error",
          "[mcp][catalog][filters]") {
    auto store = MakeSeededStore();
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);
    for (const char* key : {"object_type", "subtype", "domain"}) {
        const auto result = CallTool(registry, "catalog_search", {{key, "NOPE"}});
        INFO(key);
        REQUIRE(result.is_error);
        CHECK(result.content[0]["text"].get<std::string>().find("NOPE") != std::string::npos);
    }
    const auto types = CallTool(registry, "catalog_search", {{"object_type", "elem"}});
    CHECK(types.content[0]["text"].get<std::string>().find("TABL") != std::string::npos);

    const auto kinds = CallTool(registry, "catalog_edges",
                                {{"technical_name", "SFLIGHT"}, {"kinds", {"usage"}}});
    REQUIRE(kinds.is_error);
    CHECK(kinds.content[0]["text"].get<std::string>().find("uses_iobj") != std::string::npos);
}

TEST_CASE("catalog tools: cache metadata is short outside stats and sync status",
          "[mcp][catalog][size]") {
    auto store = MakeSeededStore();
    REQUIRE(store->RecordSyncRun(Run("ZOK", "2026-07-20", "ok")).IsOk());
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);
    const auto j = ParseContent(CallTool(registry, "catalog_search", {{"query", ""}}));
    CHECK(j["cache_synced_at"] == "2026-07-20 11:00:00");
    CHECK_FALSE(j.contains("cache_last_run"));
    CHECK_FALSE(j.contains("cache_synced_scope"));
    CHECK_FALSE(j.contains("schema_version"));
    const auto stats = ParseContent(CallTool(registry, "catalog_stats", nlohmann::json::object()));
    CHECK(stats.contains("schema_version"));
    CHECK(stats.contains("cache_last_run"));
}

TEST_CASE("catalog_lineage: a long chain comes in pages that fit", "[mcp][catalog][size]") {
    std::vector<std::array<std::string, 3>> edges;
    for (int i = 0; i < 600; ++i) edges.push_back({"A", "B" + std::to_string(i), "lineage"});
    ToolRegistry registry;
    auto store = MakeGraphStore(edges);
    RegisterCatalogStoreTools(registry, store);

    std::set<std::string> seen;
    nlohmann::json arguments = {{"id", Id("A").Value()}};
    for (int page = 0; page < 100; ++page) {
        const auto result = CallTool(registry, "catalog_lineage", arguments);
        REQUIRE_FALSE(result.is_error);
        CHECK(result.content.dump().size() + result.structured.dump().size() <= 80000);
        const auto& j = result.structured;
        for (const auto& id : EdgeIds(j["chain"])) seen.insert(id);
        if (!j.value("has_more", false)) break;
        arguments["cursor"] = j["next_cursor"];
    }
    CHECK(seen.size() == 600);
}

TEST_CASE("catalog_export: the default answer fits a model, paged", "[mcp][catalog][size]") {
    std::vector<std::array<std::string, 3>> edges;
    for (int i = 0; i < 300; ++i) edges.push_back({"A", "B" + std::to_string(i), "lineage"});
    auto store = MakeGraphStore(edges);
    CatalogFeed feed;
    feed.system_sid = "A4H";
    feed.built_at = "2026-07-19T10:00:00Z";
    for (int i = 0; i < 300; ++i) {
        CatalogEntity entity(Id("E" + std::to_string(i)));
        entity.system_sid = "A4H";
        entity.domain = CatalogDomain::Bw;
        entity.object_type = "ADSO";
        entity.technical_name = "E" + std::to_string(i);
        entity.display_name = std::string(400, 'x');
        entity.extracted_at = feed.built_at;
        feed.entities.push_back(std::move(entity));
    }
    REQUIRE(store->WriteFeed(feed).IsOk());
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    const auto result = CallTool(registry, "catalog_export", nlohmann::json::object());
    REQUIRE_FALSE(result.is_error);
    CHECK(result.content.dump().size() + result.structured.dump().size() <= 80000);
    CHECK(result.structured["truncated"] == true);
    CHECK(result.structured.contains("next_offset"));
    const auto whole = CallTool(registry, "catalog_export", {{"max_chars", 0}});
    CHECK(whole.structured["truncated"] == false);

    // One object larger than a whole answer is named, and paging goes on.
    CatalogEntity huge(Id("0HUGE"));
    huge.system_sid = "A4H";
    huge.domain = CatalogDomain::Bw;
    huge.object_type = "ADSO";
    huge.technical_name = "HUGE";
    huge.raw_json = R"({"xml":")" + std::string(60000, 'x') + R"("})";
    huge.extracted_at = feed.built_at;
    CatalogFeed one;
    one.system_sid = "A4H";
    one.built_at = feed.built_at;
    one.entities.push_back(std::move(huge));
    std::shared_ptr<DuckDbCatalogStore> big(DuckDbCatalogStore::Open(":memory:").Value());
    REQUIRE(big->WriteFeed(one).IsOk());
    ToolRegistry other;
    RegisterCatalogStoreTools(other, big);
    const auto skipped = CallTool(other, "catalog_export", nlohmann::json::object());
    CHECK(skipped.content.dump().size() + skipped.structured.dump().size() <= 80000);
    CHECK(skipped.structured["entity_count"] == 0);
    CHECK(skipped.structured["skipped"].get<std::string>().find("catalog_get") !=
          std::string::npos);

    // The page stays a document of the format that was asked for. A table whose
    // name alone is too long is too much for every format.
    CatalogEntity wide(Id("0WIDE"));
    wide.system_sid = "A4H";
    wide.domain = CatalogDomain::Ddic;
    wide.object_type = "TABL";
    wide.technical_name = std::string(60000, 'y');
    wide.extracted_at = feed.built_at;
    CatalogFeed table;
    table.system_sid = "A4H";
    table.built_at = feed.built_at;
    table.entities.push_back(std::move(wide));
    std::shared_ptr<DuckDbCatalogStore> wide_store(DuckDbCatalogStore::Open(":memory:").Value());
    REQUIRE(wide_store->WriteFeed(table).IsOk());
    ToolRegistry wide_registry;
    RegisterCatalogStoreTools(wide_registry, wide_store);
    const std::vector<std::array<std::string, 3>> formats = {
        {"json", ".json", "application/json"},
        {"csv", ".csv", "text/csv"},
        {"openmetadata", "-openmetadata.json", "application/json"},
        {"mermaid", ".mmd", "text/vnd.mermaid"}};
    for (const auto& [format, suffix, mime] : formats) {
        INFO(format);
        const auto page = CallTool(wide_registry, "catalog_export", {{"format", format}});
        REQUIRE_FALSE(page.is_error);
        const auto& j = page.structured;
        CHECK(j["entity_count"] == 0);
        CHECK(j["total_entities"] == 1);
        CHECK(j["truncated"] == false);
        CHECK(j["mime_type"] == mime);
        const auto filename = j["filename"].get<std::string>();
        REQUIRE(filename.size() > suffix.size());
        CHECK(filename.substr(filename.size() - suffix.size()) == suffix);
        REQUIRE(j.contains("skipped"));
        CHECK(j["skipped"].get<std::string>().find(Id("0WIDE").Value()) != std::string::npos);
        const auto text = j["text"].get<std::string>();
        CHECK(text.find("yyyyyyyyyy") == std::string::npos);
        if (format == "json" || format == "openmetadata") {
            CHECK(nlohmann::json::accept(text));
        } else if (format == "csv") {
            CHECK(text.rfind("id,domain,", 0) == 0);
        } else {
            CHECK(text.rfind("graph LR", 0) == 0);
        }
    }
}

TEST_CASE("catalog tools refuse an integer that does not fit", "[mcp][catalog]") {
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, MakeSeededStore());
    for (const auto& value : {nlohmann::json(2147483648LL), nlohmann::json(4294967297LL),
                              nlohmann::json(18446744073709551615ULL)}) {
        INFO(value.dump());
        const auto result =
            CallTool(registry, "catalog_search", {{"query", "SFLIGHT"}, {"max_results", value}});
        REQUIRE(result.is_error);
        CHECK(result.content[0]["text"].get<std::string>().find("max_results") !=
              std::string::npos);
    }
}

TEST_CASE("catalog_stats lists at most 50 orphaned curations", "[mcp][catalog]") {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    std::vector<EntityId> ids;
    for (int i = 0; i < 51; ++i) {
        const auto name = "ZGONE" + std::to_string(i);
        CatalogEntity entity(DeriveEntityId("A4H", CatalogDomain::Bw, "ADSO", name));
        entity.system_sid = "A4H";
        entity.domain = CatalogDomain::Bw;
        entity.object_type = "ADSO";
        entity.technical_name = name;
        entity.extracted_at = "2026-07-19T10:00:00Z";
        REQUIRE(store->UpsertEntitiesAndFields({entity}, {}).IsOk());
        ICatalogStore::OverlayFields fields;
        fields.owner = "ann";
        REQUIRE(store->ApplyOverlay(entity.id, fields, "cli").IsOk());
        ids.push_back(entity.id);
    }
    REQUIRE(store->DeleteEntities(ids).IsOk());
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);
    const auto result = CallTool(registry, "catalog_stats", nlohmann::json::object());
    REQUIRE_FALSE(result.is_error);
    const auto j = nlohmann::json::parse(result.content[0]["text"].get<std::string>());
    CHECK(j["orphaned_curation_count"] == 51);
    REQUIRE(j["orphaned_curation"].size() == 50);
    CHECK(j["orphaned_curation"][0]["system_sid"] == "A4H");
    CHECK(j["orphaned_curation"][0]["object_type"] == "ADSO");
}

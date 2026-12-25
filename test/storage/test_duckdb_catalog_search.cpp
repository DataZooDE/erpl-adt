#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/catalog_ids.hpp>
#include <erpl_adt/adt/catalog_overlay.hpp>
#include <erpl_adt/storage/duckdb_catalog_store.hpp>

#ifndef DUCKDB_STATIC_BUILD
#define DUCKDB_STATIC_BUILD  // as the library is linked; needed by MSVC
#endif
#include <duckdb.hpp>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

using namespace erpl_adt;

namespace {

CatalogEntity Entity(const std::string& type, const std::string& name,
                     const std::string& description) {
    CatalogEntity e(DeriveEntityId("A4H", CatalogDomain::Bw, type, name));
    e.system_sid = "A4H";
    e.domain = CatalogDomain::Bw;
    e.object_type = type;
    e.technical_name = name;
    e.display_name = description;
    e.extracted_at = "2026-07-19T10:00:00Z";
    return e;
}

const std::string kTrfn = "0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG";
const std::string kDtp = "DTP_04TFNXDAAVGWBNWRLUQWMB4A1";

CatalogFeed SearchFeed() {
    CatalogFeed feed;
    feed.system_sid = "A4H";
    feed.built_at = "2026-07-19T10:00:00Z";
    auto add = [&feed](const std::string& type, const std::string& name,
                       const std::string& description) {
        feed.entities.push_back(Entity(type, name, description));
        return feed.entities.back().id;
    };
    add("MPRO", "0TCT_MC01", "Front-End and OLAP Statistics");
    add("ELEM", "0TCT_MC01_Q0111", "Runtimes of BI Applications");
    add("ELEM", "0TCT_MC01_Q0112", "Deviations in Runtimes of BI Applications");
    add("ELEM", "0TCT_MC01_CK110", "Threshold 0TCT_MC01 0TCT_MC01 Q0111");
    add("IOBJ", "0D_NW_SOLD", "Sold-to Party");
    add("IOBJ", "ZCUSTOMER", "Customer");
    add("IOBJ", "ZCUSTGRP", "Customer group");
    add("ADSO", "ZERPL_SAL", "Demo sales");
    add("DTPA", kDtp, "ZERPL_DS_SALES / ZERPL_FILE -> ZERPL_SAL");
    add("TRFN", kTrfn, "ZERPL_DS_SALES to ZERPL_SAL dtp");
    add("IOBJ", "ZDTPNOTE", "Note on the dtp");
    const auto provider = add("HCPR", "ZSDC01", "Orders and billing");
    CatalogField field(provider);
    field.id = provider.Value() + "#ZGEO";
    field.name = "ZGEO";
    field.description = "Customer: Country";
    feed.fields.push_back(std::move(field));
    return feed;
}

std::unique_ptr<DuckDbCatalogStore> SearchStore() {
    auto store = DuckDbCatalogStore::Open(":memory:").Value();
    REQUIRE(store->WriteFeed(SearchFeed()).IsOk());
    return store;
}

std::vector<std::string> Names(DuckDbCatalogStore& store, const std::string& query,
                               int max_results = 50) {
    auto hits = store.SearchFts(query, max_results);
    REQUIRE(hits.IsOk());
    std::vector<std::string> names;
    for (const auto& hit : hits.Value()) names.push_back(hit.entity.technical_name);
    return names;
}

// Full-text and stemmed matches need the fts extension, which is downloaded.
bool FtsAvailable() {
    // Opening a store registers the extensions linked into the binary.
    REQUIRE(DuckDbCatalogStore::Open(":memory:").IsOk());
    duckdb::DuckDB db(nullptr);
    duckdb::Connection con(db);
    return !con.Query("INSTALL fts; LOAD fts;")->HasError();
}

bool Has(const std::vector<std::string>& names, const std::string& name) {
    return std::find(names.begin(), names.end(), name) != names.end();
}

size_t Rank(const std::vector<std::string>& names, const std::string& name) {
    return static_cast<size_t>(std::find(names.begin(), names.end(), name) - names.begin());
}

EntityId IdOf(const std::string& type, const std::string& name) {
    return DeriveEntityId("A4H", CatalogDomain::Bw, type, name);
}

}  // namespace

TEST_CASE("search: the exact technical name comes first, in any case", "[storage][search]") {
    auto store = SearchStore();
    for (const auto& entity : SearchFeed().entities) {
        auto names = Names(*store, entity.technical_name);
        REQUIRE_FALSE(names.empty());
        CHECK(names[0] == entity.technical_name);
    }
    CHECK(Names(*store, "0tct_mc01").at(0) == "0TCT_MC01");
    CHECK(Names(*store, " zerpl_sal ").at(0) == "ZERPL_SAL");
}

TEST_CASE("search: prefixes and parts of a technical name", "[storage][search]") {
    auto store = SearchStore();
    auto names = Names(*store, "ZCUST");
    REQUIRE(names.size() >= 2);
    CHECK(names[0] == "ZCUSTGRP");
    CHECK(names[1] == "ZCUSTOMER");
    CHECK(Names(*store, "0D_NW_SOL").at(0) == "0D_NW_SOLD");
    CHECK(Names(*store, "NW_SOLD").at(0) == "0D_NW_SOLD");
    // A prefix ranks above an object that only mentions the name.
    CHECK(Names(*store, "0TCT_MC01_Q").at(0) == "0TCT_MC01_Q0111");
}

TEST_CASE("search: field descriptions are found, below names and descriptions",
          "[storage][search]") {
    if (!FtsAvailable()) SKIP("fts extension unavailable");
    auto store = SearchStore();
    auto names = Names(*store, "customer");
    CHECK(Has(names, "ZSDC01"));
    CHECK(Rank(names, "ZCUSTOMER") < Rank(names, "ZSDC01"));
}

TEST_CASE("search: a typo finds the object when nothing else does", "[storage][search]") {
    auto store = SearchStore();
    CHECK(Has(Names(*store, "custmer"), "ZCUSTOMER"));
    CHECK(Names(*store, "ZCUSTOMRE").at(0) == "ZCUSTOMER");
    CHECK(Names(*store, "qqqqqqq").empty());
}

TEST_CASE("search: generated ids are ranked by their description", "[storage][search]") {
    auto store = SearchStore();
    auto names = Names(*store, "dtp");
    CHECK(Rank(names, "ZDTPNOTE") < Rank(names, kDtp));
    // A pasted id, or the start of one, still finds it.
    CHECK(Names(*store, kDtp).at(0) == kDtp);
    CHECK(Names(*store, "DTP_04TFNX").at(0) == kDtp);
    CHECK(Names(*store, kTrfn).at(0) == kTrfn);
}

TEST_CASE("search: curation is searchable at once and a cleared field is NULL",
          "[storage][search]") {
    if (!FtsAvailable()) SKIP("fts extension unavailable");
    auto store = SearchStore();
    OverlayEntry entry;
    entry.entity_id = IdOf("ADSO", "ZERPL_SAL").Value();
    entry.definition = "Turnover per haberdashery";
    entry.owner = "Millinery Controlling";
    REQUIRE(ApplyOverlay(*store, {entry}, "steward").applied_count == 1);
    CHECK(Names(*store, "haberdashery") == std::vector<std::string>{"ZERPL_SAL"});
    CHECK(Names(*store, "millinery") == std::vector<std::string>{"ZERPL_SAL"});

    entry.definition = "";
    entry.owner = std::nullopt;
    REQUIRE(ApplyOverlay(*store, {entry}, "steward").applied_count == 1);
    CHECK(Names(*store, "haberdashery").empty());
    auto stored = store->GetEntity(IdOf("ADSO", "ZERPL_SAL")).Value();
    REQUIRE(stored.has_value());
    CHECK_FALSE(stored->biz_definition.has_value());
    CHECK(stored->biz_owner == "Millinery Controlling");
}

TEST_CASE("search: hits carry subtype and curation, and curated_only agrees",
          "[storage][search]") {
    auto store = SearchStore();
    ICatalogStore::OverlayFields fields;
    fields.owner = "Sales";
    REQUIRE(store->ApplyOverlay(IdOf("IOBJ", "ZCUSTOMER"), fields, "steward").IsOk());

    auto hit = store->SearchFts("ZCUSTOMER", 1).Value().at(0);
    CHECK(hit.entity.biz_owner == "Sales");
    CHECK(hit.entity.biz_curated_by == "steward");

    ICatalogStore::SearchOptions options;
    options.curated_only = true;
    auto page = store->SearchFtsPage("", options).Value();
    REQUIRE(page.hits.size() == 1);
    CHECK(page.hits[0].entity.technical_name == "ZCUSTOMER");
}

TEST_CASE("search: pages are a partition of the whole result, and counts match it",
          "[storage][search]") {
    auto store = SearchStore();
    for (const std::string query : {"customer", "0TCT_MC01", "custmer", "sales"}) {
        const auto all = Names(*store, query);
        std::vector<std::string> paged;
        for (int offset = 0;; ++offset) {
            ICatalogStore::SearchOptions options;
            options.max_results = 1;
            options.offset = offset;
            auto page = store->SearchFtsPage(query, options).Value();
            for (const auto& hit : page.hits) paged.push_back(hit.entity.technical_name);
            if (!page.has_more) break;
        }
        CHECK(paged == all);
        int64_t counted = 0;
        for (const auto& c : store->ListObjectTypeCounts(query).Value()) counted += c.count;
        CHECK(counted == static_cast<int64_t>(all.size()));
    }
}

#ifndef _WIN32  // setenv
TEST_CASE("search: names are found without the fts extension", "[storage][search]") {
    const auto dir = std::filesystem::temp_directory_path() / "erpl_adt_search_no_fts";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    const auto path = (dir / "catalog.duckdb").string();
    REQUIRE(DuckDbCatalogStore::Open(path).Value()->WriteFeed(SearchFeed()).IsOk());

    // An extension directory below a regular file cannot exist: nothing loads.
    std::ofstream(dir / "file") << "x";
    setenv("ERPL_ADT_DUCKDB_EXTENSION_DIR", (dir / "file" / "sub").string().c_str(), 1);
    {
        auto store = DuckDbCatalogStore::Open(path, /*read_only=*/true).Value();
        CHECK(Names(*store, "ZERPL_SAL").at(0) == "ZERPL_SAL");
        CHECK(Names(*store, "ZCUST").size() >= 2);
        CHECK(store->ListObjectTypeCounts("ZCUST").IsOk());
    }
    unsetenv("ERPL_ADT_DUCKDB_EXTENSION_DIR");
    std::filesystem::remove_all(dir);
}
#endif

TEST_CASE("search: a typo is found within the filter, whatever matches outside of it",
          "[storage][search]") {
    auto feed = SearchFeed();
    CatalogEntity table(DeriveEntityId("A4H", CatalogDomain::Ddic, "TABL", "ZMATERR"));
    table.system_sid = "A4H";
    table.domain = CatalogDomain::Ddic;
    table.object_type = "TABL";
    table.technical_name = "ZMATERR";
    table.display_name = "Error log";
    table.extracted_at = feed.built_at;
    feed.entities.push_back(table);
    feed.entities.push_back(Entity("IOBJ", "ZMATER", "Material"));
    auto store = DuckDbCatalogStore::Open(":memory:").Value();
    REQUIRE(store->WriteFeed(feed).IsOk());

    const auto names = [&](ICatalogStore::SearchOptions options) {
        auto page = store->SearchFtsPage("ZMATERR", options);
        REQUIRE(page.IsOk());
        std::vector<std::string> found;
        for (const auto& hit : page.Value().hits) found.push_back(hit.entity.technical_name);
        return found;
    };
    ICatalogStore::SearchOptions options;
    options.domain = "BW";
    CHECK(names(options) == std::vector<std::string>{"ZMATER"});
    options.domain = std::nullopt;
    options.object_type = "IOBJ";
    CHECK(names(options) == std::vector<std::string>{"ZMATER"});
    ICatalogStore::OverlayFields fields;
    fields.owner = "steward";
    REQUIRE(store->ApplyOverlay(IdOf("IOBJ", "ZMATER"), fields, "steward").IsOk());
    ICatalogStore::SearchOptions curated;
    curated.curated_only = true;
    CHECK(names(curated) == std::vector<std::string>{"ZMATER"});
}

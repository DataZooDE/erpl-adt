#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/catalog_ids.hpp>
#include <erpl_adt/adt/catalog_store_export.hpp>
#include <erpl_adt/mcp/catalog_server.hpp>
#include <erpl_adt/mcp/catalog_tool_handlers.hpp>
#include <erpl_adt/storage/duckdb_catalog_store.hpp>

#include <nlohmann/json.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>

using namespace erpl_adt;

namespace {

std::filesystem::path FreshDir(const std::string& name) {
    const auto dir = std::filesystem::temp_directory_path() /
                     ("erpl-" + name + "-" +
                      std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(dir);
    return dir;
}

}  // namespace

TEST_CASE("A catalog server file round-trips and is private", "[mcp][catalog_server]") {
    const auto dir = FreshDir("server-file");
    const auto db = (dir / "catalog.duckdb").string();
    CHECK(CatalogServerFilePath(db).filename().string() == "catalog.duckdb.server.json");

    const CatalogServerInfo info{CurrentProcessId(), "127.0.0.1", 8383, "tok", "2026-01-01T00:00:00Z"};
    const auto parsed = ParseCatalogServerInfo(RenderCatalogServerInfo(info));
    REQUIRE(parsed.has_value());
    CHECK(parsed->pid == info.pid);
    CHECK(parsed->port == 8383);
    CHECK(parsed->token == "tok");
    CHECK_FALSE(ParseCatalogServerInfo("not json").has_value());
    CHECK_FALSE(ParseCatalogServerInfo("{}").has_value());

    {
        auto published = CatalogServerFile::Publish(db, info);
        REQUIRE(published.IsOk());
        REQUIRE(FindCatalogServer(db).has_value());
#ifndef _WIN32
        const auto permissions =
            std::filesystem::status(CatalogServerFilePath(db)).permissions();
        CHECK((permissions & std::filesystem::perms::group_all) == std::filesystem::perms::none);
        CHECK((permissions & std::filesystem::perms::others_all) == std::filesystem::perms::none);
#endif
    }
    CHECK_FALSE(std::filesystem::exists(CatalogServerFilePath(db)));
    std::filesystem::remove_all(dir);
}

TEST_CASE("A server file of a process that is gone is ignored", "[mcp][catalog_server]") {
    const auto dir = FreshDir("server-stale");
    const auto db = (dir / "catalog.duckdb").string();
    std::ofstream(CatalogServerFilePath(db))
        << RenderCatalogServerInfo({999999999, "127.0.0.1", 1, "", ""});
    CHECK_FALSE(FindCatalogServer(db).has_value());
    std::filesystem::remove_all(dir);
}

TEST_CASE("Opening a catalog that does not exist creates nothing", "[mcp][catalog_server]") {
    const auto dir = FreshDir("server-missing");
    const auto db = (dir / "typo.duckdb").string();
    for (const bool read_only : {true, false}) {
        auto opened = OpenCatalogAccess(db, read_only);
        REQUIRE(opened.IsErr());
        CHECK(opened.Error().category == ErrorCategory::NotFound);
    }
    CHECK_FALSE(std::filesystem::exists(db));
    std::filesystem::remove_all(dir);
}

TEST_CASE("The stored catalog exports with its curation", "[mcp][catalog_export]") {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    CatalogFeed feed;
    feed.system_sid = "A4H";
    feed.built_at = "2026-07-19T10:00:00Z";
    CatalogEntity entity(DeriveEntityId("A4H", CatalogDomain::Abap, "CLAS", "=ZCL_X"));
    entity.system_sid = "A4H";
    entity.domain = CatalogDomain::Abap;
    entity.object_type = "CLAS";
    entity.technical_name = "=ZCL_X";  // a spreadsheet must not read it as a formula
    entity.display_name = "a, \"quoted\" name";
    entity.extracted_at = feed.built_at;
    feed.entities.push_back(entity);
    REQUIRE(store->WriteFeed(feed).IsOk());

    CatalogStoreExportOptions options;
    options.format = "csv";
    auto csv = ExportCatalogStore(*store, options);
    REQUIRE(csv.IsOk());
    CHECK(csv.Value().entity_count == 1);
    CHECK(csv.Value().filename == "catalog.csv");
    CHECK(csv.Value().mime_type == "text/csv");
    CHECK(csv.Value().text.find(",'=ZCL_X,") != std::string::npos);

    options.format = "openmetadata";
    auto om = ExportCatalogStore(*store, options);
    REQUIRE(om.IsOk());
    CHECK(nlohmann::json::parse(om.Value().text).contains("warnings"));

    options.format = "xml";
    CHECK(ExportCatalogStore(*store, options).IsErr());

    options.format = "json";
    options.package = "ZNOPE";
    auto none = ExportCatalogStore(*store, options);
    REQUIRE(none.IsErr());
    CHECK(none.Error().category == ErrorCategory::NotFound);
}

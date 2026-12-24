#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/catalog_ids.hpp>
#include <erpl_adt/adt/catalog_store_export.hpp>
#include <erpl_adt/mcp/catalog_server.hpp>
#include <erpl_adt/mcp/catalog_tool_handlers.hpp>
#include <erpl_adt/mcp/mcp_http_server.hpp>
#include <erpl_adt/storage/duckdb_catalog_store.hpp>

#include <nlohmann/json.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <set>
#include <thread>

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

namespace {

// A tool that says where it ran.
void RegisterMarker(ToolRegistry& registry, const std::string& name, const std::string& where) {
    registry.Register(name, where, {{"type", "object"}},
                      [where](const nlohmann::json&) {
                          return ToolResult{false, nlohmann::json::array(
                                                       {{{"type", "text"}, {"text", where}}})};
                      });
}

}  // namespace

TEST_CASE("Bridging to a served catalog keeps one tool per name and the live tools here",
          "[mcp][catalog_server]") {
    // What the other process serves: an `mcp --http` with SAP has all of these.
    ToolRegistry served;
    for (const char* name : {"catalog_search", "catalog_export", "catalog_build"}) {
        RegisterMarker(served, name, "served");
    }
    McpHttpServer server(std::move(served));
    const uint16_t port = 18563;
    REQUIRE(server.Bind("127.0.0.1", port));
    std::thread serving([&] { (void)server.Serve(); });

    ToolRegistry registry;
    RegisterMarker(registry, "catalog_export", "live");
    RegisterMarker(registry, "catalog_build", "live");
    auto remote = std::make_shared<RemoteCatalog>(
        CatalogServerInfo{CurrentProcessId(), "127.0.0.1", port, "", ""});
    const auto registered = RegisterRemoteCatalogTools(registry, remote, "mcp");

    std::multiset<std::string> names;
    for (const auto& tool : registry.Tools()) names.insert(tool.name);
    const auto text = [&](const std::string& name, const nlohmann::json& args) {
        return registry.Execute(name, args).content[0].value("text", std::string());
    };
    const auto with_sid = text("catalog_export", {{"sid", "A4H"}});
    const auto without_sid = text("catalog_export", nlohmann::json::object());
    const auto build = text("catalog_build", {{"sid", "A4H"}});
    const auto search = text("catalog_search", {{"query", "x"}});
    server.Stop();
    serving.join();

    REQUIRE(registered.IsOk());
    CHECK(names == std::multiset<std::string>{"catalog_build", "catalog_export",
                                              "catalog_search"});
    CHECK(with_sid == "live");
    CHECK(without_sid == "served");
    CHECK(build == "live");
    CHECK(search == "served");
}

TEST_CASE("A server file that names another machine is ignored", "[mcp][catalog_server]") {
    const auto dir = FreshDir("server-host");
    const auto db = (dir / "catalog.duckdb").string();
    for (const char* host : {"198.51.100.7", "example.invalid"}) {
        std::ofstream(CatalogServerFilePath(db))
            << RenderCatalogServerInfo({CurrentProcessId(), host, 8383, "tok", ""});
#ifndef _WIN32
        std::filesystem::permissions(CatalogServerFilePath(db),
                                     std::filesystem::perms::owner_read |
                                         std::filesystem::perms::owner_write);
#endif
        CHECK_FALSE(FindCatalogServer(db).has_value());
    }
    std::filesystem::remove_all(dir);
}

TEST_CASE("Opening a catalog for writing removes a server file left behind",
          "[mcp][catalog_server]") {
    const auto dir = FreshDir("server-left");
    const auto db = (dir / "catalog.duckdb").string();
    REQUIRE(DuckDbCatalogStore::Open(db).IsOk());
    const auto left = RenderCatalogServerInfo({999999999, "127.0.0.1", 1, "tok", ""});
    SECTION("by catalog commands and mcp") {
        std::ofstream(CatalogServerFilePath(db)) << left;
        REQUIRE(OpenCatalogAccess(db, /*read_only=*/false).IsOk());
        CHECK_FALSE(std::filesystem::exists(CatalogServerFilePath(db)));
    }
    SECTION("by a sync or build") {
        std::ofstream(CatalogServerFilePath(db)) << left;
        REQUIRE(OpenCatalogForWriting(db).IsOk());
        CHECK_FALSE(std::filesystem::exists(CatalogServerFilePath(db)));
    }
    std::filesystem::remove_all(dir);
}

// The DuckDB erpl-adt links: its version, that it still opens catalog files an
// older DuckDB wrote, and how it treats extensions.
#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/storage/duckdb_catalog_store.hpp>

#ifndef DUCKDB_STATIC_BUILD
#define DUCKDB_STATIC_BUILD  // as the library is linked; needed by MSVC
#endif
#include <duckdb.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>

using namespace erpl_adt;

namespace {

namespace fs = std::filesystem;

// A copy of the checked-in catalog of a DuckDB 1.4.3 build, so that a test may
// write into it.
struct OldCatalog {
    fs::path path;

    OldCatalog() {
        std::random_device random;
        path = fs::temp_directory_path() /
               ("erpl_adt_old_catalog_" + std::to_string(random()) + ".duckdb");
        fs::copy_file(ERPL_ADT_OLD_CATALOG, path);
    }
    ~OldCatalog() {
        std::error_code ignored;
        fs::remove(path, ignored);
        fs::remove(path.string() + ".wal", ignored);
    }
};

// The version of the library that wrote a file, from its main header.
std::string WriterVersion(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    file.seekg(52);
    char version[32] = {};
    file.read(version, sizeof(version) - 1);
    return version;
}

std::string Scalar(duckdb::Connection& con, const std::string& sql) {
    auto result = con.Query(sql);
    INFO(sql);
    if (result->HasError()) FAIL(result->GetError());
    REQUIRE(result->RowCount() == 1);
    return result->Collection().GetRows().GetValue(0, 0).ToString();
}

// The extensions linked into the binary are registered when the store is first
// opened; a test that uses DuckDB directly opens one first.
void OpenStoreOnce() {
    REQUIRE(DuckDbCatalogStore::Open(":memory:").IsOk());
}

void CheckStoredCatalog(DuckDbCatalogStore& store, int schema_version) {
    CHECK(store.SchemaVersion().Value() == schema_version);
    CHECK(store.EntityCount().Value() == 50);

    auto adso = EntityId::Create(
        "fc45d77212c98b7dfeb3965a993fffdd21a412f949f2820aebf42e26ef035046");
    auto hcpr = EntityId::Create(
        "76a12464fd7936c2b51990f57cc7b4088f3f890955914bd48789335273783284");
    REQUIRE(adso.IsOk());
    REQUIRE(hcpr.IsOk());

    auto entity = store.GetEntity(adso.Value());
    REQUIRE(entity.IsOk());
    REQUIRE(entity.Value().has_value());
    CHECK(entity.Value()->technical_name == "ZSDR01");
    CHECK(entity.Value()->object_type == "ADSO");

    auto edges = store.GetEdgesFrom(adso.Value(), 100);
    REQUIRE(edges.IsOk());
    bool found = false;
    for (const auto& edge : edges.Value()) {
        if (edge.to_id.Value() == hcpr.Value().Value() && edge.kind == "hcpr_input") found = true;
    }
    CHECK(found);

    // ZT133E1, an ADSO whose definition was read.
    auto described = EntityId::Create(
        "7722aa88e8ca8c24dd79a0eaa95b223e7b6b430de914ebaf38cedb5651d9c137");
    REQUIRE(described.IsOk());
    auto rows = store.GetBwRows(described.Value());
    REQUIRE(rows.IsOk());
    CHECK_FALSE(rows.Value().empty());
}

}  // namespace

TEST_CASE("DuckDB engine: version", "[storage][duckdb-engine]") {
    OpenStoreOnce();
    duckdb::DuckDB db(nullptr);
    duckdb::Connection con(db);
    CHECK(Scalar(con, "SELECT version()") == "v2.0.1");
}

// INSTALL asks the extension repository for this name; a build that reports
// another one finds no extension (fts, vss, anofox_visualization).
TEST_CASE("DuckDB engine: the platform is the one extensions are published for",
          "[storage][duckdb-engine]") {
#if defined(_WIN32)
    const std::string os = "windows";
#elif defined(__APPLE__)
    const std::string os = "osx";
#else
    const std::string os = "linux";
#endif
#if defined(__aarch64__) || defined(_M_ARM64)
    const std::string arch = "arm64";
#else
    const std::string arch = "amd64";
#endif
    OpenStoreOnce();
    duckdb::DuckDB db(nullptr);
    duckdb::Connection con(db);
    CHECK(Scalar(con, "PRAGMA platform") == os + "_" + arch);
}

TEST_CASE("DuckDB engine: the built-in extensions are linked",
          "[storage][duckdb-engine]") {
    OpenStoreOnce();
    duckdb::DuckDB db(nullptr);
    duckdb::Connection con(db);
    CHECK(Scalar(con,
                 "SELECT count(*) FROM duckdb_extensions() WHERE loaded AND "
                 "install_mode = 'STATICALLY_LINKED' AND "
                 "extension_name IN ('core_functions', 'parquet')") == "2");
}

TEST_CASE("DuckDB engine: a catalog written by DuckDB 1.4.3 opens read-only",
          "[storage][duckdb-engine]") {
    OldCatalog old;
    REQUIRE(WriterVersion(old.path) == "v1.4.3");

    auto store = DuckDbCatalogStore::Open(old.path.string(), /*read_only=*/true);
    REQUIRE(store.IsOk());
    CheckStoredCatalog(*store.Value(), 4);
}

// The file carries the full-text index of the build that wrote it.
TEST_CASE("DuckDB engine: full-text search on a catalog written by DuckDB 1.4.3",
          "[storage][duckdb-engine]") {
    OldCatalog old;
    auto store = DuckDbCatalogStore::Open(old.path.string(), /*read_only=*/true);
    REQUIRE(store.IsOk());
    // fts is downloaded; without network and cache there is nothing to check.
    OpenStoreOnce();
    duckdb::DuckDB db(nullptr);
    duckdb::Connection con(db);
    if (con.Query("INSTALL fts; LOAD fts;")->HasError()) SKIP("fts extension unavailable");

    auto hits = store.Value()->SearchFts("ZSDR01", 10);
    REQUIRE(hits.IsOk());
    REQUIRE_FALSE(hits.Value().empty());
    CHECK(hits.Value().front().entity.technical_name == "ZSDR01");
}

TEST_CASE("DuckDB engine: a catalog written by DuckDB 1.4.3 opens for writing",
          "[storage][duckdb-engine]") {
    OldCatalog old;
    {
        auto store = DuckDbCatalogStore::Open(old.path.string());
        REQUIRE(store.IsOk());
        CheckStoredCatalog(*store.Value(), 5);
        CatalogSyncRunSummary run;
        run.id = "engine-test";
        run.started_at = "2026-12-24 10:00:00";
        run.finished_at = "2026-12-24 10:00:01";
        run.mode = "incremental";
        run.scope = "test";
        run.status = "ok";
        REQUIRE(store.Value()->RecordSyncRun(run).IsOk());
    }
    {
        auto store = DuckDbCatalogStore::Open(old.path.string(), /*read_only=*/true);
        REQUIRE(store.IsOk());
        CheckStoredCatalog(*store.Value(), 5);
        CHECK(store.Value()->RecentSyncRuns(10).Value().size() == 2);
    }

    // Windows opens a file once: the store above has to be closed.
    duckdb::DuckDB db(old.path.string().c_str());
    duckdb::Connection con(db);
    CHECK(Scalar(con, "SELECT count(*) FROM edges") == "47");
    CHECK(Scalar(con, "SELECT count(*) FROM fields") == "49");
}

TEST_CASE("DuckDB engine: a failing INSTALL leaves the connection usable",
          "[storage][duckdb-engine]") {
    OpenStoreOnce();
    duckdb::DuckDB db(nullptr);
    duckdb::Connection con(db);
    REQUIRE_FALSE(con.Query("CREATE TABLE t AS SELECT 1 AS i")->HasError());

    // Below a regular file no directory can be created, with or without network.
    const auto file = fs::temp_directory_path() / "erpl_adt_engine_block_file";
    std::ofstream(file) << "not a directory";
    REQUIRE_FALSE(con.Query("SET extension_directory='" + (file / "sub").string() + "'")
                      ->HasError());

    CHECK(con.Query("INSTALL fts; LOAD fts;")->HasError());
    CHECK(Scalar(con, "SELECT count(*) FROM t") == "1");
    std::error_code ignored;
    fs::remove(file, ignored);
}

// Needs network (or a cached copy), hence only on request.
TEST_CASE("DuckDB engine: anofox_visualization loads from the community repository",
          "[storage][duckdb-engine]") {
    const char* requested = std::getenv("ADT_TEST_NETWORK_EXTENSIONS");
    if (requested == nullptr || std::string(requested).empty()) {
        SKIP("set ADT_TEST_NETWORK_EXTENSIONS=1 to run");
    }
    OpenStoreOnce();
    duckdb::DuckDB db(nullptr);
    duckdb::Connection con(db);
    auto loaded = con.Query(
        "INSTALL anofox_visualization FROM community; LOAD anofox_visualization;");
    if (loaded->HasError()) FAIL(loaded->GetError());
    CHECK(Scalar(con,
                 "SELECT count(*) > 0 FROM duckdb_functions() "
                 "WHERE function_name = 'anofox_plot_diagram'") == "true");
}

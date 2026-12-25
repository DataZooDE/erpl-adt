#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/catalog_ids.hpp>
#include <erpl_adt/storage/duckdb_catalog_store.hpp>
#include <erpl_adt/storage/duckdb_extensions.hpp>

#ifndef DUCKDB_STATIC_BUILD
#define DUCKDB_STATIC_BUILD  // as the library is linked; needed by MSVC
#endif
#include <duckdb.hpp>

#include <httplib.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <filesystem>
#include <mutex>
#include <thread>

using namespace erpl_adt;

extern "C" int32_t duckdb_register_static_extensions(void);

namespace {

void SetVariable(const char* name, const std::string& value) {
#ifdef _WIN32
    _putenv_s(name, value.c_str());
#else
    if (value.empty()) {
        unsetenv(name);
    } else {
        setenv(name, value.c_str(), 1);
    }
#endif
}

// A repository behind a firewall that drops the answer: it takes the request
// and says nothing.
class SilentRepository {
public:
    SilentRepository() {
        server_.Get(".*", [this](const httplib::Request&, httplib::Response& res) {
            ++requests_;
            std::unique_lock<std::mutex> lock(mutex_);
            released_.wait_for(lock, std::chrono::seconds(60), [this] { return release_; });
            res.status = 404;
        });
        port_ = server_.bind_to_any_port("127.0.0.1");
        thread_ = std::thread([this] { server_.listen_after_bind(); });
        server_.wait_until_ready();
    }
    ~SilentRepository() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            release_ = true;
        }
        released_.notify_all();
        server_.stop();
        thread_.join();
    }
    std::string Url() const { return "http://127.0.0.1:" + std::to_string(port_); }
    int Requests() const { return requests_.load(); }

private:
    httplib::Server server_;
    std::thread thread_;
    std::mutex mutex_;
    std::condition_variable released_;
    bool release_ = false;
    std::atomic<int> requests_{0};
    int port_ = 0;
};

struct EmptyDirectory {
    std::filesystem::path path;
    explicit EmptyDirectory(const std::string& name)
        : path(std::filesystem::temp_directory_path() /
               ("erpl_adt_ext_" + name + "_" +
                std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))) {
        std::filesystem::create_directories(path);
    }
    ~EmptyDirectory() {
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
    }
};

struct Database {
    duckdb::DuckDB db;
    duckdb::Connection con;
    explicit Database(const ExtensionOptions& options) : db((Register(), nullptr)), con(db) {
        ConfigureExtensions(db, con, options);
    }
    static void Register() { duckdb_register_static_extensions(); }
};

template <class F>
std::chrono::milliseconds Timed(F&& f) {
    const auto start = std::chrono::steady_clock::now();
    f();
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start);
}

ExtensionOptions Options(const EmptyDirectory& directory, const SilentRepository& repository) {
    ExtensionOptions options;
    options.directory = directory.path.string();
    options.repository = repository.Url();
    options.connect_timeout = std::chrono::seconds(1);
    options.read_timeout = std::chrono::seconds(1);
    return options;
}

}  // namespace

TEST_CASE("LoadExtension: a silent repository is waited for once, briefly",
          "[storage][extensions]") {
    SilentRepository repository;
    EmptyDirectory directory("silent");
    const auto options = Options(directory, repository);
    Database database(options);

    std::optional<std::string> first;
    const auto took = Timed([&] { first = LoadExtension(database.con, {"fts"}, options); });
    CHECK(first.has_value());
    CHECK(took < std::chrono::seconds(5));
    CHECK(repository.Requests() == 1);  // no retries

    // Also for another database of the process, and for another extension of
    // the repository that did not answer.
    Database other(options);
    CHECK(Timed([&] {
              CHECK(LoadExtension(other.con, {"fts"}, options).has_value());
              CHECK(LoadExtension(other.con, {"vss"}, options).has_value());
          }) < std::chrono::seconds(4));
    CHECK(repository.Requests() == 1);
}

namespace {

// A repository that answers with whatever `serve` writes.
class OddRepository {
public:
    explicit OddRepository(httplib::Server::Handler serve) {
        server_.Get(".*", std::move(serve));
        port_ = server_.bind_to_any_port("127.0.0.1");
        thread_ = std::thread([this] { server_.listen_after_bind(); });
        server_.wait_until_ready();
    }
    ~OddRepository() {
        server_.stop();
        thread_.join();
    }
    std::string Url() const { return "http://127.0.0.1:" + std::to_string(port_); }

private:
    httplib::Server server_;
    std::thread thread_;
    int port_ = 0;
};

}  // namespace

TEST_CASE("LoadExtension: a download that trickles is given up", "[storage][extensions]") {
    // A byte every 100 ms, so no single read ever times out.
    OddRepository repository([](const httplib::Request&, httplib::Response& res) {
        res.set_chunked_content_provider(
            "application/octet-stream", [](size_t offset, httplib::DataSink& sink) {
                if (offset >= 80) {
                    sink.done();
                    return true;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                return sink.write("x", 1);
            });
    });
    EmptyDirectory directory("trickle");
    ExtensionOptions options;
    options.directory = directory.path.string();
    options.repository = repository.Url();
    options.total_timeout = std::chrono::seconds(1);
    Database database(options);

    const auto failed = LoadExtension(database.con, {"fts"}, options);
    REQUIRE(failed.has_value());
    CHECK(failed->find("took longer than 1 s") != std::string::npos);
}

TEST_CASE("LoadExtension: an oversized download is given up", "[storage][extensions]") {
    OddRepository repository([](const httplib::Request&, httplib::Response& res) {
        res.set_content(std::string(2 * 1024 * 1024, 'x'), "application/octet-stream");
    });
    EmptyDirectory directory("oversized");
    ExtensionOptions options;
    options.directory = directory.path.string();
    options.repository = repository.Url();
    options.max_bytes = 1024 * 1024;
    Database database(options);

    const auto failed = LoadExtension(database.con, {"fts"}, options);
    REQUIRE(failed.has_value());
    CHECK(failed->find("larger than 1048576 bytes") != std::string::npos);
}

TEST_CASE("LoadExtension: nothing is downloaded when switched off or only reading",
          "[storage][extensions]") {
    SilentRepository repository;
    EmptyDirectory directory("off");
    auto options = Options(directory, repository);
    Database database(options);

    ExtensionRequest reading{"fts"};
    reading.may_install = false;
    CHECK(LoadExtension(database.con, reading, options).has_value());

    options.allow_install = false;
    for (const auto* name : {"fts", "vss"}) {
        const auto failed = LoadExtension(database.con, {name}, options);
        REQUIRE(failed.has_value());
        CHECK(failed->find("switched off") != std::string::npos);
    }
    // A query that needs an extension does not fetch it either.
    CHECK(database.con.Query("SELECT stem('flights', 'english')")->HasError());
    CHECK(repository.Requests() == 0);
}

TEST_CASE("DuckDbCatalogStore: a silent extension repository blocks neither write nor read",
          "[storage][catalog][extensions]") {
    SilentRepository repository;
    EmptyDirectory directory("store");
    SetVariable("ERPL_ADT_DUCKDB_EXTENSION_DIR", directory.path.string());
    SetVariable("ERPL_ADT_DUCKDB_EXTENSION_REPOSITORY", repository.Url());
    const auto file = (directory.path / "catalog.duckdb").string();

    CatalogFeed feed;
    feed.system_sid = "A4H";
    feed.built_at = "2026-07-19T10:00:00Z";
    CatalogEntity table(DeriveEntityId("A4H", CatalogDomain::Ddic, "TABL", "SFLIGHT"));
    table.system_sid = "A4H";
    table.domain = CatalogDomain::Ddic;
    table.object_type = "TABL";
    table.technical_name = "SFLIGHT";
    table.extracted_at = feed.built_at;
    feed.entities.push_back(table);

    // The read-only open comes first: it must not ask at all.
    {
        SetVariable("ERPL_ADT_NO_EXTENSION_INSTALL", "1");
        auto writer = DuckDbCatalogStore::Open(file);
        REQUIRE(writer.IsOk());
        REQUIRE(writer.Value()->WriteFeed(feed).IsOk());
        SetVariable("ERPL_ADT_NO_EXTENSION_INSTALL", "");
    }
    CHECK(repository.Requests() == 0);
    {
        auto reader = DuckDbCatalogStore::Open(file, /*read_only=*/true);
        REQUIRE(reader.IsOk());
        const auto hits = reader.Value()->SearchFts("SFLIGHT", 10);
        REQUIRE(hits.IsOk());
        CHECK(hits.Value().size() == 1);
    }
    CHECK(repository.Requests() == 0);

    // A write asks once; the default timeouts are short.
    const auto took = Timed([&] {
        auto writer = DuckDbCatalogStore::Open(file);
        REQUIRE(writer.IsOk());
        CHECK(writer.Value()->WriteFeed(feed).IsOk());
        CHECK(writer.Value()->WriteFeed(feed).IsOk());
    });
    CHECK(took < std::chrono::seconds(12));
    CHECK(repository.Requests() == 1);

    SetVariable("ERPL_ADT_DUCKDB_EXTENSION_DIR", "");
    SetVariable("ERPL_ADT_DUCKDB_EXTENSION_REPOSITORY", "");
}

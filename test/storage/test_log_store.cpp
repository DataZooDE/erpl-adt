#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <erpl_adt/storage/log_store.hpp>

#include <duckdb.hpp>

#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <string>

using namespace erpl_adt;
namespace fs = std::filesystem;

namespace {

struct TempDir {
    fs::path path = fs::temp_directory_path() / ("erpl-log-" + std::to_string(std::random_device{}()));
    TempDir() { fs::create_directories(path); }
    ~TempDir() {
        std::error_code ignored;
        fs::remove_all(path, ignored);
    }
};

std::string Read(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

void Write(const fs::path& path, const std::string& text) {
    std::ofstream(path, std::ios::binary | std::ios::trunc) << text;
}

LogEvent Event(const std::string& id, const std::string& text = "text") {
    LogEvent event;
    event.source = id.substr(0, id.find(':'));
    event.id = id;
    event.time = "2026-12-31T08:00:00Z";
    event.severity = "error";
    event.user = "DEVELOPER";
    event.object = "ALERT PROCESSING";
    event.text = text;
    event.system = "A4H/001";
    event.details = {{"external_id", "ORDERS-1"}, {"message_number", 1}};
    return event;
}

LogCheckpoint Checkpoint(const std::string& position) {
    LogCheckpoint checkpoint;
    checkpoint.system = "A4H/001";
    checkpoint.written = "2026-12-31T09:00:00Z";
    checkpoint.sources["app"] = {
        "2026-12-31T00:00:00Z", position, {{"00000000000000000007", 2, "2026-12-31T09:05:00Z"}}};
    checkpoint.sources["jobs"] = {"2026-12-31T00:00:00Z", position, {}};
    return checkpoint;
}

const std::string kNasty = "a \"quoted\", text;\r\nsecond line \xC3\xBC";

}  // namespace

TEST_CASE("Log store: what was written is the state of the next run", "[storage][logs]") {
    const auto [name, format] = GENERATE(std::pair{"logs.jsonl", LogFormat::Jsonl},
                                         std::pair{"logs.csv", LogFormat::Csv},
                                         std::pair{"logs.duckdb", LogFormat::DuckDb});
    INFO(name);
    const TempDir dir;
    const auto path = dir.path / name;
    {
        auto opened = OpenLogStore(path, format);
        REQUIRE(opened.IsOk());
        CHECK_FALSE(opened.Value().state.checkpoint);
        // Another writer is refused, not queued.
        CHECK(OpenLogStore(path, format).IsErr());
        auto store = std::move(opened).Value();
        REQUIRE(store.store->Append({}, Checkpoint("2026-12-31T00:00:00Z")).IsOk());
        REQUIRE(store.store
                    ->Append({Event("app:7:1"), Event("app:7:2", kNasty), Event("jobs:A:B:1:x")},
                             Checkpoint("2026-12-31T08:00:00Z"))
                    .IsOk());
    }
#ifndef _WIN32
    CHECK((fs::status(path).permissions() & (fs::perms::group_all | fs::perms::others_all)) ==
          fs::perms::none);
#endif
    auto again = OpenLogStore(path, format);
    REQUIRE(again.IsOk());
    const auto& state = again.Value().state;
    CHECK_FALSE(again.Value().repaired);
    REQUIRE(state.checkpoint);
    CHECK(state.checkpoint->system == "A4H/001");
    CHECK(state.checkpoint->sources.at("app").position == "2026-12-31T08:00:00Z");
    const auto& retry = state.checkpoint->sources.at("app").retry;
    REQUIRE(retry.size() == 1);
    CHECK(retry[0].log == "00000000000000000007");
    CHECK(retry[0].tries == 2);
    CHECK(retry[0].not_before == "2026-12-31T09:05:00Z");
    CHECK(state.app_messages.at("7").message == 2);
    CHECK(state.ids.count("jobs:A:B:1:x") == 1);
}

TEST_CASE("Log store: a torn end is removed, events without checkpoint count", "[storage][logs]") {
    const auto [name, format] = GENERATE(std::pair{"logs.jsonl", LogFormat::Jsonl},
                                         std::pair{"logs.csv", LogFormat::Csv});
    INFO(name);
    const TempDir dir;
    const auto path = dir.path / name;
    {
        const auto fresh = OpenLogStore(path, format).Value();
        REQUIRE(fresh.store->Append({}, Checkpoint("2026-12-31T00:00:00Z")).IsOk());
        REQUIRE(fresh.store
                    ->Append({Event("app:7:1", kNasty)}, Checkpoint("2026-12-31T01:00:00Z"))
                    .IsOk());
    }
    const auto whole = Read(path);
    const auto more = LogEventLine(Event("app:7:2", kNasty), format) + "\n";
    // Cut the next event at every byte.
    for (std::size_t cut = 1; cut < more.size(); ++cut) {
        Write(path, whole + more.substr(0, cut));
        const auto opened = OpenLogStore(path, format);
        REQUIRE(opened.IsOk());
        CHECK(opened.Value().repaired);
        CHECK(opened.Value().state.app_messages.at("7").message == 1);
        CHECK(Read(path) == whole);
    }
    Write(path, whole + more);
    CHECK(OpenLogStore(path, format).Value().state.app_messages.at("7").message == 2);
}

TEST_CASE("Log store: a rotated file knows the last events of the one before", "[storage][logs]") {
    const auto [name, format] = GENERATE(std::pair{"logs.jsonl", LogFormat::Jsonl},
                                         std::pair{"logs.csv", LogFormat::Csv},
                                         std::pair{"logs.duckdb", LogFormat::DuckDb});
    INFO(name);
    const TempDir dir;
    LogState earlier;
    earlier.Add("app:7:3", "2026-12-31T08:00:00Z");
    earlier.Add("app:5:1", "2026-12-01T08:00:00Z");
    earlier.Add("jobs:A:B:1:x", "2026-12-31T08:00:00Z");
    earlier.Add("jobs:no-time", "");
    auto first = Checkpoint("2026-12-31T08:00:00Z");
    first.carried = earlier.IdsSince("2026-12-30T00:00:00Z");
    CHECK(first.carried.size() == 3);
    {
        const auto fresh = OpenLogStore(dir.path / name, format).Value();
        REQUIRE(fresh.store->Append({}, first).IsOk());
        // Later checkpoints do not repeat it, and it is not lost.
        REQUIRE(fresh.store->Append({Event("app:8:1")}, Checkpoint("2026-12-31T09:00:00Z")).IsOk());
    }
    const auto state = ReadLogState(dir.path / name, format);
    REQUIRE(state.IsOk());
    CHECK(state.Value().app_messages.at("7").message == 3);
    CHECK(state.Value().app_messages.at("8").message == 1);
    CHECK(state.Value().app_messages.count("5") == 0);
    CHECK(state.Value().ids.size() == 2);
    // With their times: a third file two days later leaves them behind.
    const auto later = state.Value().IdsSince("2027-01-02T00:00:00Z");
    CHECK(later.size() == 1);  // the one without a time
}

TEST_CASE("Log store: a new file is there when it is an export, not before", "[storage][logs]") {
    const auto [name, format] = GENERATE(std::pair{"logs.jsonl", LogFormat::Jsonl},
                                         std::pair{"logs.csv", LogFormat::Csv},
                                         std::pair{"logs.duckdb", LogFormat::DuckDb});
    INFO(name);
    const TempDir dir;
    const auto path = dir.path / name;
    { const auto opened = OpenLogStore(path, format).Value(); }
    CHECK_FALSE(fs::exists(path));
    // The rest of a crash does not disturb.
    Write(path.string() + ".new", "torn");
    {
        const auto opened = OpenLogStore(path, format).Value();
        REQUIRE(opened.store->Append({}, Checkpoint("2026-12-31T08:00:00Z")).IsOk());
        CHECK_FALSE(fs::exists(path.string() + ".new"));
        REQUIRE(opened.store->Append({Event("app:1:2")}, Checkpoint("2026-12-31T08:00:00Z")).IsOk());
    }
    const auto state = ReadLogState(path, format);
    REQUIRE(state.IsOk());
    CHECK(state.Value().app_messages.at("1").message == 2);
#ifndef _WIN32
    CHECK((fs::status(path).permissions() & (fs::perms::group_all | fs::perms::others_all)) ==
          fs::perms::none);
    // Another name of the same file has the same lock.
    fs::create_symlink(path, dir.path / "link");
    const auto held = OpenLogStore(path, format);
    CHECK(held.IsOk());
    const auto second = OpenLogStore(dir.path / "link", format);
    REQUIRE(second.IsErr());
    CHECK(second.Error().category == ErrorCategory::LockConflict);
#endif
    // Waiting does not help here.
    const auto nowhere = OpenLogStore(path / name, format);
    REQUIRE(nowhere.IsErr());
    CHECK(nowhere.Error().category != ErrorCategory::LockConflict);
}

TEST_CASE("Log store: a file that is no log export stays as it is", "[storage][logs]") {
    const TempDir dir;
    for (const auto& [name, content] : std::vector<std::pair<std::string, std::string>>{
             {"a.jsonl", "{\"my\":1}\n"},
             {"b.jsonl", "no line end"},
             {"c.csv", "my,notes\n1,2\n"},
             {"d.jsonl", "{\"record\":\"checkpoint\",\"format\":99}\n"},
             {"e.jsonl", "[]\n"},
             {"g.jsonl", "{\"record\":1}\n"},
             {"h.jsonl", "{\"format\":1,\"messages\":true,\"record\":\"checkpoint\",\"sources\":{\"jobs\":{\"position\":\"x\",\"start\":\"2026-12-31T00:00:00Z\"}},\"system\":\"A4H/001\"}\n"},
             {"i.jsonl", "{\"format\":1,\"messages\":true,\"record\":\"checkpoint\",\"sources\":{\"jobs\":{\"position\":\"2026-12-31T00:00:00Z\",\"start\":\"2026-12-31T00:00:00Z\"}},\"system\":\"A4H/001\"}\n"
                         "{\"record\":\"event\",\"id\":\"jobs:x\",\"time\":\"x\"}\n"},
             {"f.duckdb", "not a database at all, only some text"}}) {
        INFO(name);
        const auto path = dir.path / name;
        Write(path, content);
        const auto format = ParseLogFormat(std::nullopt, path).Value();
        const auto opened = OpenLogStore(path, format);
        REQUIRE(opened.IsErr());
        CHECK(opened.Error().category == ErrorCategory::Validation);
        CHECK(opened.Error().hint.value_or("").find("not changed") != std::string::npos);
        CHECK(ReadLogState(path, format).IsErr());
        CHECK(Read(path) == content);
    }
    CHECK(ReadLogState(dir.path / "none.jsonl", LogFormat::Jsonl).IsErr());
    CHECK_FALSE(fs::exists(dir.path / "none.jsonl"));
}

TEST_CASE("Log store: DuckDB has a view per source without extensions", "[storage][logs]") {
    const TempDir dir;
    const auto path = dir.path / "logs.duckdb";
    REQUIRE(OpenLogStore(path, LogFormat::DuckDb)
                .Value()
                .store->Append({Event("app:7:1", kNasty)}, Checkpoint("2026-12-31T01:00:00Z"))
                .IsOk());
    duckdb::DuckDB db(path.string());
    duckdb::Connection con(db);
    auto rows = con.Query("SELECT external_id, message_number, text, user_name FROM log_app");
    INFO(rows->GetError());
    REQUIRE_FALSE(rows->HasError());
    for (auto& chunk : rows->Collection().Chunks()) {
        CHECK(chunk.GetValue(0, 0).ToString() == "ORDERS-1");
        CHECK(chunk.GetValue(1, 0).ToString() == "1");
        CHECK(chunk.GetValue(2, 0).ToString() == kNasty);
    }
    for (const auto* view : {"log_jobs", "log_gateway", "log_dumps"}) {
        CHECK_FALSE(con.Query(std::string("SELECT * FROM ") + view)->HasError());
    }
}

TEST_CASE("ParseLogFormat: the file name or --format says it", "[storage][logs]") {
    CHECK(ParseLogFormat(std::nullopt, "a/LOGS.CSV").Value() == LogFormat::Csv);
    CHECK(ParseLogFormat("DuckDB", "logs.db").Value() == LogFormat::DuckDb);
    CHECK(ParseLogFormat(std::nullopt, "logs").IsErr());
    CHECK(ParseLogFormat("xml", "logs").IsErr());
    CHECK(ParseLogFormat("csv", "logs.duckdb").IsErr());
}

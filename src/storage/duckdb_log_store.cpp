#include "duckdb_log_store.hpp"

#include <duckdb.hpp>
#include <duckdb/main/appender.hpp>

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>

#ifndef _WIN32
#include <sys/stat.h>
#endif

// See duckdb_catalog_store.cpp; it has no header.
extern "C" int32_t duckdb_register_static_extensions(void);

namespace erpl_adt::log_store {

namespace {

// `user` would be the function of that name in SQL, hence user_name.
constexpr const char* kSchema = R"sql(
CREATE TABLE log_events (
    source VARCHAR NOT NULL, id VARCHAR NOT NULL, time TIMESTAMP, severity VARCHAR,
    user_name VARCHAR, object VARCHAR, text VARCHAR, system VARCHAR, details VARCHAR,
    fields MAP(VARCHAR, VARCHAR),
    PRIMARY KEY (system, id));
CREATE TABLE log_export (checkpoint VARCHAR, carried VARCHAR);
COMMENT ON COLUMN log_events.time IS 'UTC';
COMMENT ON COLUMN log_events.details IS 'JSON';
COMMENT ON COLUMN log_events.fields IS 'The plain values of details, for queries without the json extension';
CREATE VIEW log_app AS SELECT time, fields['log'] AS log,
    CAST(fields['message_number'] AS INTEGER) AS message_number, severity, text, user_name,
    fields['object'] AS object, fields['subobject'] AS subobject,
    fields['external_id'] AS external_id, fields['program'] AS program, system, id
    FROM log_events WHERE source = 'app';
CREATE VIEW log_jobs AS SELECT time, fields['name'] AS name, fields['count'] AS count,
    fields['status'] AS status, fields['program'] AS program, user_name,
    CAST(fields['duration_seconds'] AS BIGINT) AS duration_seconds,
    fields['started_local'] AS started_local, fields['ended_local'] AS ended_local, system, id
    FROM log_events WHERE source = 'jobs';
CREATE VIEW log_gateway AS SELECT time, text, user_name, fields['request_uri'] AS request_uri,
    fields['type'] AS type, system, id FROM log_events WHERE source = 'gateway';
CREATE VIEW log_dumps AS SELECT time, fields['error'] AS error, text,
    fields['program'] AS program, user_name, system, id FROM log_events WHERE source = 'dumps';
)sql";

// Never fail on a text SAP sent in a broken encoding.
duckdb::Value Text(const std::string& value) {
    const auto valid =
        nlohmann::json(value).dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
    return duckdb::Value(nlohmann::json::parse(valid).get<std::string>());
}

duckdb::Value Fields(const nlohmann::json& details) {
    duckdb::vector<duckdb::Value> keys;
    duckdb::vector<duckdb::Value> values;
    for (const auto& [key, value] : details.items()) {
        if (value.is_structured() || value.is_null()) continue;
        keys.emplace_back(key);
        values.push_back(Text(value.is_string() ? value.get<std::string>() : value.dump()));
    }
    return duckdb::Value::MAP(duckdb::LogicalType::VARCHAR, duckdb::LogicalType::VARCHAR,
                              std::move(keys), std::move(values));
}

// The write-ahead log next to the database has log texts, too.
class OwnerOnlyFiles {
public:
#ifdef _WIN32
    OwnerOnlyFiles() = default;
    ~OwnerOnlyFiles() = default;
#else
    OwnerOnlyFiles() : before_(umask(077)) {}
    ~OwnerOnlyFiles() { umask(before_); }
#endif
    OwnerOnlyFiles(const OwnerOnlyFiles&) = delete;
    OwnerOnlyFiles& operator=(const OwnerOnlyFiles&) = delete;

#ifndef _WIN32
private:
    mode_t before_;
#endif
};

struct Database {
    std::unique_ptr<duckdb::DuckDB> db;
    std::unique_ptr<duckdb::Connection> con;
};

Database Open(const std::filesystem::path& path, bool read_only) {
    duckdb_register_static_extensions();
    duckdb::DBConfig config;
    if (read_only) config.options.access_mode = duckdb::AccessMode::READ_ONLY;
    Database database;
    database.db = std::make_unique<duckdb::DuckDB>(path.string(), &config);
    database.con = std::make_unique<duckdb::Connection>(*database.db);
    return database;
}

// A file that has other content is no matter of waiting. One that cannot be
// read here may be open elsewhere (Windows).
bool HasOtherContent(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::string start(12, '\0');
    if (!in || !std::filesystem::is_regular_file(path)) return false;
    in.read(start.data(), static_cast<std::streamsize>(start.size()));
    return !in.bad() && start.substr(8) != "DUCK";
}

struct FileIsBusy : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// While another program has the file open it cannot be opened for writing, and
// not even for reading if that one may write. Most queries are short.
Database OpenPatiently(const std::filesystem::path& path, bool read_only) {
    for (int attempt = 1;; ++attempt) {
        try {
            return Open(path, read_only);
        } catch (const std::exception& e) {
            if (attempt == 10) throw FileIsBusy(duckdb::ErrorData(e).Message());
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
}

void Must(duckdb::Connection& con, const std::string& sql) {
    const auto result = con.Query(sql);
    if (result->HasError()) throw std::runtime_error(result->GetError());
}

void ForEachRow(duckdb::Connection& con, const std::string& sql,
                const std::function<void(const duckdb::DataChunk&, duckdb::idx_t)>& use) {
    const auto result = con.Query(sql);
    if (result->HasError()) throw std::runtime_error(result->GetError());
    for (auto& chunk : result->Collection().Chunks()) {
        for (duckdb::idx_t row = 0; row < chunk.size(); ++row) use(chunk, row);
    }
}

template <typename T, typename Work>
Result<T, Error> Guarded(const std::filesystem::path& path, Work&& work) {
    try {
        return work();
    } catch (const FileIsBusy& e) {
        return Result<T, Error>::Err(StoreError(
            path, std::string("cannot be opened; another program may have it open (") +
                      e.what() + ")",
            ErrorCategory::LockConflict));
    } catch (const std::exception& e) {
        return Result<T, Error>::Err(StoreError(path, duckdb::ErrorData(e).Message()));
    }
}

}  // namespace

Result<LogState, Error> DuckDbLogStore::Load(const std::filesystem::path& path) {
    using R = Result<LogState, Error>;
    return Guarded<LogState>(path, [&]() -> R {
        if (HasOtherContent(path)) return R::Err(NoExport(path, "it is not a log export"));
        auto database = OpenPatiently(path, true);
        auto& con = *database.con;
        int64_t tables = 0;
        ForEachRow(con,
                   "SELECT count(*) FROM information_schema.tables "
                   "WHERE table_name IN ('log_events', 'log_export') AND table_type = 'BASE TABLE'",
                   [&](const auto& chunk, auto row) {
                       tables = chunk.GetValue(0, row).template GetValue<int64_t>();
                   });
        if (tables != 2) {
            return R::Err(NoExport(path, "it is not a log export"));
        }
        std::vector<std::string> saved;
        std::string carried;
        ForEachRow(con, "SELECT checkpoint, coalesce(carried, '') FROM log_export",
                   [&](const auto& chunk, auto row) {
                       saved.push_back(chunk.GetValue(0, row).ToString());
                       carried = chunk.GetValue(1, row).ToString();
                   });
        if (saved.size() != 1) {
            return R::Err(NoExport(path, "its checkpoint is damaged"));
        }
        LogState state;
        auto json = nlohmann::json::parse(saved[0], nullptr, false);
        if (json.is_object() && !carried.empty()) {
            json["carried"] = nlohmann::json::parse(carried, nullptr, false);
        }
        auto checkpoint = LogCheckpointFromJson(json);
        if (checkpoint.IsErr()) {
            return R::Err(NoExport(path, checkpoint.Error()));
        }
        state.checkpoint = std::move(checkpoint).Value();
        TakeCarried(state);
        // Of an application log the last message is enough.
        ForEachRow(con,
                   "WITH e AS (SELECT id, time, source, "
                   "try_cast(split_part(id, ':', 3) AS INTEGER) AS message FROM log_events) "
                   "SELECT id, coalesce(strftime(time, '%Y-%m-%dT%H:%M:%SZ'), '') FROM e "
                   "WHERE source <> 'app' OR message IS NULL UNION ALL "
                   "SELECT 'app:' || split_part(id, ':', 2) || ':' || max(message), "
                   "strftime(max(time), '%Y-%m-%dT%H:%M:%SZ') FROM e "
                   "WHERE source = 'app' AND message IS NOT NULL GROUP BY split_part(id, ':', 2)",
                   [&](const auto& chunk, auto row) {
                       state.Add(chunk.GetValue(0, row).ToString(),
                                 chunk.GetValue(1, row).ToString());
                   });
        return R::Ok(std::move(state));
    });
}

Result<void, Error> DuckDbLogStore::Append(const std::vector<LogEvent>& events,
                                           const LogCheckpoint& checkpoint) {
    [[maybe_unused]] const OwnerOnlyFiles owner_only;
    const auto path = is_new_ ? NewPath(path_) : path_;
    if (is_new_) {
        // What a crash may have left.
        std::error_code ignored;
        auto log = path;
        log += ".wal";
        std::filesystem::remove(path, ignored);
        std::filesystem::remove(log, ignored);
    }
    auto written = Guarded<void>(path_, [&] {
        auto database = OpenPatiently(path, false);
        auto& con = *database.con;
        con.BeginTransaction();
        if (is_new_) Must(con, kSchema);
        {
            duckdb::Appender appender(con, "log_events");
            for (const auto& event : events) {
                appender.BeginRow();
                appender.Append(Text(event.source));
                appender.Append(Text(event.id));
                if (event.time.empty()) {
                    appender.Append(duckdb::Value(duckdb::LogicalType::TIMESTAMP));
                } else {
                    appender.Append(duckdb::Value(event.time.substr(0, 19))
                                        .DefaultCastAs(duckdb::LogicalType::TIMESTAMP));
                }
                appender.Append(Text(event.severity));
                appender.Append(Text(event.user));
                appender.Append(Text(event.object));
                appender.Append(Text(event.text));
                appender.Append(Text(event.system));
                appender.Append(duckdb::Value(event.details.dump(
                    -1, ' ', false, nlohmann::json::error_handler_t::replace)));
                appender.Append(Fields(event.details));
                appender.EndRow();
            }
            appender.Close();
        }
        // `carried` is written once, with the first checkpoint, and stays.
        Must(con, "INSERT INTO log_export SELECT NULL, NULL WHERE NOT EXISTS (FROM log_export)");
        auto kept = LogCheckpointToJson(checkpoint);
        duckdb::Value carried{duckdb::LogicalType::VARCHAR};
        if (const auto at = kept.find("carried"); at != kept.end()) {
            carried = Text(at->dump(-1, ' ', false, nlohmann::json::error_handler_t::replace));
            kept.erase(at);
        }
        auto insert = con.Prepare(
            "UPDATE log_export SET checkpoint = $1, carried = coalesce(carried, $2)");
        if (insert->HasError()) throw std::runtime_error(insert->GetError());
        auto saved = insert->Execute(duckdb::Value(kept.dump()), carried);
        if (saved->HasError()) throw std::runtime_error(saved->GetError());
        con.Commit();
        return Result<void, Error>::Ok();
    });
    if (written.IsErr() || !is_new_) return written;
    OwnerOnly(path);
    auto placed = Place(path, path_);
    is_new_ = placed.IsErr();
    return placed;
}

}  // namespace erpl_adt::log_store

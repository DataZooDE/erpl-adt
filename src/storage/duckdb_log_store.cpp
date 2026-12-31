#include "duckdb_log_store.hpp"

#include <duckdb.hpp>
#include <duckdb/main/appender.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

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
CREATE TABLE log_export (checkpoint VARCHAR, before VARCHAR[]);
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
    } catch (const std::exception& e) {
        return Result<T, Error>::Err(StoreError(path, duckdb::ErrorData(e).Message()));
    }
}

}  // namespace

Result<LogState, Error> DuckDbLogStore::Load(const std::filesystem::path& path) {
    using R = Result<LogState, Error>;
    return Guarded<LogState>(path, [&]() -> R {
        auto database = Open(path, true);
        auto& con = *database.con;
        int64_t tables = 0;
        ForEachRow(con,
                   "SELECT count(*) FROM information_schema.tables "
                   "WHERE table_name IN ('log_events', 'log_export') AND table_type = 'BASE TABLE'",
                   [&](const auto& chunk, auto row) {
                       tables = chunk.GetValue(0, row).template GetValue<int64_t>();
                   });
        if (tables != 2) {
            return R::Err(StoreError(path, "it is not a log export", ErrorCategory::Validation));
        }
        std::vector<std::string> saved;
        std::vector<std::string> before;
        ForEachRow(con, "SELECT checkpoint, before FROM log_export",
                   [&](const auto& chunk, auto row) {
                       saved.push_back(chunk.GetValue(0, row).ToString());
                       const auto list = chunk.GetValue(1, row);
                       for (const auto& id : duckdb::ListValue::GetChildren(list)) {
                           before.push_back(id.ToString());
                       }
                   });
        // None: the run that created the file ended before its first record.
        if (saved.empty()) return R::Ok(LogState{});
        if (saved.size() > 1) {
            return R::Err(StoreError(path, "its checkpoint is damaged", ErrorCategory::Validation));
        }
        LogState state;
        auto checkpoint = LogCheckpointFromJson(nlohmann::json::parse(saved[0], nullptr, false));
        if (checkpoint.IsErr()) {
            return R::Err(StoreError(path, checkpoint.Error(), ErrorCategory::Validation));
        }
        state.checkpoint = std::move(checkpoint).Value();
        state.checkpoint->before = std::move(before);
        TakeBefore(state);
        ForEachRow(con,
                   "SELECT id, coalesce(strftime(time, '%Y-%m-%dT%H:%M:%SZ'), '') FROM log_events",
                   [&](const auto& chunk, auto row) {
                       state.Add(chunk.GetValue(0, row).ToString(),
                                 chunk.GetValue(1, row).ToString());
                   });
        return R::Ok(std::move(state));
    });
}

Result<void, Error> DuckDbLogStore::Create() {
    return Guarded<void>(path_, [&] {
        auto database = Open(path_, false);
        auto& con = *database.con;
        con.BeginTransaction();
        Must(con, kSchema);
        con.Commit();
        return Result<void, Error>::Ok();
    });
}

Result<void, Error> DuckDbLogStore::Append(const std::vector<LogEvent>& events,
                                           const LogCheckpoint& checkpoint) {
    return Guarded<void>(path_, [&] {
        auto database = Open(path_, false);
        auto& con = *database.con;
        con.BeginTransaction();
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
        // `before` is written once, with the first checkpoint, and stays.
        Must(con, "INSERT INTO log_export SELECT NULL, [] WHERE NOT EXISTS (FROM log_export)");
        auto kept = checkpoint;
        duckdb::vector<duckdb::Value> before;
        for (const auto& id : kept.before) before.push_back(Text(id));
        kept.before.clear();
        auto insert = con.Prepare(
            "UPDATE log_export SET checkpoint = $1, "
            "before = CASE WHEN len($2) > 0 THEN $2 ELSE before END");
        if (insert->HasError()) throw std::runtime_error(insert->GetError());
        auto saved = insert->Execute(
            duckdb::Value(LogCheckpointToJson(kept).dump()),
            duckdb::Value::LIST(duckdb::LogicalType::VARCHAR, std::move(before)));
        if (saved->HasError()) throw std::runtime_error(saved->GetError());
        con.Commit();
        return Result<void, Error>::Ok();
    });
}

}  // namespace erpl_adt::log_store

#pragma once

#include <erpl_adt/core/result.hpp>

#include <nlohmann/json.hpp>

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// The records of a log export, format version 1 (docs/log-export.md).
//
// An export has two kinds of records: events, and checkpoints that say how far
// each source was read. A checkpoint is written after the events it covers, so
// after a crash some events may stand behind the last checkpoint; they are
// recognised by their id. The state for the next run is in the export itself.
// ---------------------------------------------------------------------------
inline constexpr int kLogFormatVersion = 1;

struct LogEvent {
    std::string source;    // app, jobs, gateway, dumps
    std::string id;        // unique: "app:28724:1", "jobs:<name>:<count>:<start>:<status>", ...
    std::string time;      // UTC; "" when SAP cannot convert a job's time
    std::string severity;  // error, warning, information
    std::string user;
    std::string object;    // log object, or program
    std::string text;
    std::string system;    // "A4H/001"
    nlohmann::json details = nlohmann::json::object();
};

// An application log whose messages could not be read, or not all of them.
struct LogRetry {
    std::string log;         // its number
    int tries = 0;
    std::string not_before;  // UTC
};

struct LogPosition {
    std::string start;            // never read anything before this
    std::string position;         // everything up to this time is written, but for:
    std::vector<LogRetry> retry;
};

struct LogCheckpoint {
    std::string system;
    bool messages = true;                       // false: --no-messages
    std::map<std::string, LogPosition> sources;
    std::string written;                        // when, by the clock of this computer
    // In the first record of a file that continues another one: the ids of the
    // last events of that one, so that this file alone is enough to go on.
    std::vector<std::pair<std::string, std::string>> carried;  // id, time ("" unknown)
};

// What an export already holds.
struct LogState {
    std::optional<LogCheckpoint> checkpoint;             // the last one
    struct Seen {
        int message = 0;  // the highest one written
        std::int64_t time = 0;  // seconds since 1970
    };
    std::unordered_map<std::string, Seen> app_messages;  // by log number
    std::unordered_map<std::string, std::int64_t> ids;           // all others, with their time

    // `time` as in the event; "" counts as recent.
    void Add(const std::string& id, const std::string& time);
    [[nodiscard]] bool Has(const LogEvent& event) const;
    // The state of an earlier file of the same series.
    void Merge(LogState earlier);
    // The ids of everything from `since` on, for LogCheckpoint::carried.
    [[nodiscard]] std::vector<std::pair<std::string, std::string>> IdsSince(
        const std::string& since) const;
    // Drops the ids of a source from before `time`, but for application logs:
    // an old one can still grow.
    void Forget(const std::string& source, const std::string& time);
};

[[nodiscard]] const std::vector<std::string>& LogSources();

[[nodiscard]] nlohmann::json LogEventToJson(const LogEvent& event);
[[nodiscard]] nlohmann::json LogCheckpointToJson(const LogCheckpoint& checkpoint);
// An error for a record that is no checkpoint of a version we know.
[[nodiscard]] Result<LogCheckpoint, std::string> LogCheckpointFromJson(const nlohmann::json& json);

}  // namespace erpl_adt

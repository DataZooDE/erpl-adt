#pragma once

#include <erpl_adt/core/result.hpp>
#include <erpl_adt/workflow/log_events.hpp>

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace erpl_adt {

enum class LogFormat { Jsonl, Csv, DuckDb };

// "jsonl", "csv" or "duckdb"; else the extension of `path`. An unknown word, an
// unknown extension without a word, and a word that contradicts a known
// extension are errors.
[[nodiscard]] Result<LogFormat, Error> ParseLogFormat(const std::optional<std::string>& word,
                                                      const std::filesystem::path& path);

// A log export on disk. Files are created readable by their owner only.
class ILogStore {
public:
    virtual ~ILogStore() = default;
    // Writes the events and then the checkpoint; both are handed to the
    // operating system when it returns. After an error the file may hold a part of the events, which the
    // next run recognises (JSONL, CSV) or nothing of them (DuckDB). The error is
    // a LockConflict while another program has the DuckDB file open.
    [[nodiscard]] virtual Result<void, Error> Append(const std::vector<LogEvent>& events,
                                                     const LogCheckpoint& checkpoint) = 0;
};

struct OpenedLogStore {
    std::unique_ptr<ILogStore> store;
    LogState state;         // empty for a new file
    bool repaired = false;  // a torn record at the end was removed
};

// Opens an export for writing, or starts a new one, and holds its lock (a
// ".lock" file next to it) until the store is destroyed. A file that is not a
// log export is an error and stays as it is. A new file appears with the first
// Append.
[[nodiscard]] Result<OpenedLogStore, Error> OpenLogStore(const std::filesystem::path& path,
                                                         LogFormat format);

// The state of an earlier export, for --after. Never changes the file.
[[nodiscard]] Result<LogState, Error> ReadLogState(const std::filesystem::path& path,
                                                   LogFormat format);

// One event as a CSV or JSON line, without the line end.
[[nodiscard]] std::string LogEventLine(const LogEvent& event, LogFormat format);

}  // namespace erpl_adt

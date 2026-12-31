#include <erpl_adt/storage/log_store.hpp>

#include <erpl_adt/adt/log_time.hpp>
#include <erpl_adt/config/file_write_lock.hpp>

#include "duckdb_log_store.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <functional>
#include <utility>

namespace erpl_adt {

namespace {

namespace fs = std::filesystem;
using log_store::NoExport;
using log_store::StoreError;

constexpr std::array<std::pair<const char*, LogFormat>, 3> kFormats = {{
    {"jsonl", LogFormat::Jsonl}, {"csv", LogFormat::Csv}, {"duckdb", LogFormat::DuckDb}}};
constexpr const char* kCsvHeader = "record,source,id,time,severity,user,object,text,system,details";
constexpr std::size_t kCsvColumns = 10;

std::string Dump(const nlohmann::json& json) {
    return json.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
}

std::string CsvLine(const std::vector<std::string>& cells) {
    std::string line;
    for (const auto& cell : cells) {
        if (&cell != &cells.front()) line += ',';
        if (cell.find_first_of(",\"\r\n") == std::string::npos) {
            line += cell;
            continue;
        }
        line += '"';
        for (const char c : cell) {
            if (c == '"') line += '"';
            line += c;
        }
        line += '"';
    }
    return line;
}

std::string CheckpointLine(const LogCheckpoint& checkpoint, LogFormat format) {
    const auto json = LogCheckpointToJson(checkpoint);
    if (format == LogFormat::Jsonl) return Dump(json);
    return CsvLine({"checkpoint", "", "", checkpoint.written, "", "", "", "", checkpoint.system,
                    Dump(json)});
}

// Splits a stream into records: lines, or for CSV what ends outside quotes.
// Returns the number of bytes in complete records.
std::uintmax_t ForEachRecord(std::istream& in, LogFormat format,
                             const std::function<bool(const std::string&)>& use) {
    std::uintmax_t complete = 0;
    std::string record;
    bool quoted = false;
    std::array<char, 65536> buffer{};
    while (in.read(buffer.data(), static_cast<std::streamsize>(buffer.size())) || in.gcount() > 0) {
        for (std::streamsize i = 0; i < in.gcount(); ++i) {
            const char c = buffer[static_cast<std::size_t>(i)];
            if (format == LogFormat::Csv && c == '"') quoted = !quoted;
            if (c != '\n' || quoted) {
                record += c;
                continue;
            }
            const auto size = record.size() + 1;
            if (!use(record)) return complete;
            complete += size;
            record.clear();
        }
    }
    return complete;
}

std::vector<std::string> CsvCells(const std::string& record) {
    std::vector<std::string> cells(1);
    bool quoted = false;
    for (std::size_t i = 0; i < record.size(); ++i) {
        const char c = record[i];
        if (quoted) {
            if (c != '"') {
                cells.back() += c;
            } else if (i + 1 < record.size() && record[i + 1] == '"') {
                cells.back() += '"';
                ++i;
            } else {
                quoted = false;
            }
        } else if (c == '"') {
            quoted = true;
        } else if (c == ',') {
            cells.emplace_back();
        } else {
            cells.back() += c;
        }
    }
    return cells;
}

struct TextFile {
    LogState state;
    std::uintmax_t complete = 0;  // bytes
};

Result<TextFile, Error> LoadText(const fs::path& path, LogFormat format) {
    using R = Result<TextFile, Error>;
    std::ifstream in(path, std::ios::binary);
    if (!in) return R::Err(StoreError(path, "cannot be read"));
    TextFile file;
    std::string problem;
    std::size_t count = 0;
    file.complete = ForEachRecord(in, format, [&](const std::string& record) {
        ++count;
        nlohmann::json checkpoint;
        std::string id;
        std::string time;
        if (format == LogFormat::Csv) {
            if (count == 1) {
                if (record != kCsvHeader) problem = "it is not a log export";
                return problem.empty();
            }
            const auto cells = CsvCells(record);
            if (cells.size() != kCsvColumns) {
                problem = "record " + std::to_string(count) + " is damaged";
            } else if (cells[0] == "checkpoint") {
                checkpoint = nlohmann::json::parse(cells[9], nullptr, false);
            } else {
                id = cells[2];
                time = cells[3];
            }
        } else {
            auto json = nlohmann::json::parse(record, nullptr, false);
            if (json.is_object() && json.value("record", nlohmann::json()) == "event" &&
                json.value("id", nlohmann::json()).is_string()) {
                id = json["id"].get<std::string>();
                const auto at = json.find("time");
                if (at != json.end() && at->is_string()) time = at->get<std::string>();
            } else {
                checkpoint = std::move(json);
            }
        }
        if (!problem.empty()) return false;
        if (!id.empty() && file.state.checkpoint && (time.empty() || IsLogTime(time))) {
            file.state.Add(id, time);
            return true;
        }
        auto read = LogCheckpointFromJson(checkpoint);
        if (read.IsErr()) {
            problem = file.state.checkpoint ? "record " + std::to_string(count) + " is damaged"
                                            : read.Error();
            return false;
        }
        file.state.checkpoint = std::move(read).Value();
        log_store::TakeCarried(file.state);
        return true;
    });
    if (in.bad()) return R::Err(StoreError(path, "cannot be read to its end"));
    if (problem.empty() && !file.state.checkpoint) problem = "it is not a log export";
    if (!problem.empty()) return R::Err(NoExport(path, problem));
    return R::Ok(std::move(file));
}

class TextLogStore final : public ILogStore {
public:
    TextLogStore(fs::path path, LogFormat format, bool is_new)
        : path_(std::move(path)), format_(format), is_new_(is_new) {}

    Result<void, Error> Append(const std::vector<LogEvent>& events,
                               const LogCheckpoint& checkpoint) override {
        if (!is_new_) return Write(path_, events, checkpoint);
        // A crash must not leave a file that is no export yet.
        const auto fresh = log_store::NewPath(path_);
        {
            std::ofstream create(fresh, std::ios::binary | std::ios::trunc);
            log_store::OwnerOnly(fresh);
            if (format_ == LogFormat::Csv) create << kCsvHeader << '\n';
            create.flush();
            if (!create) return Result<void, Error>::Err(StoreError(path_, "cannot be written"));
        }
        auto written = Write(fresh, events, checkpoint);
        out_.close();
        if (written.IsErr()) return written;
        auto placed = log_store::Place(fresh, path_);
        is_new_ = placed.IsErr();
        return placed;
    }

private:
    Result<void, Error> Write(const fs::path& path, const std::vector<LogEvent>& events,
                              const LogCheckpoint& checkpoint) {
        if (!out_.is_open()) out_.open(path, std::ios::binary | std::ios::app);
        for (const auto& event : events) out_ << LogEventLine(event, format_) << '\n';
        out_ << CheckpointLine(checkpoint, format_) << '\n';
        out_.flush();
        if (!out_) {
            return Result<void, Error>::Err(StoreError(path_, "cannot be written; is the disk full?"));
        }
        return Result<void, Error>::Ok();
    }

    fs::path path_;
    LogFormat format_;
    bool is_new_;
    std::ofstream out_;
};

// Holds the lock as long as the store lives.
class LockedLogStore final : public ILogStore {
public:
    LockedLogStore(std::unique_ptr<FileWriteLock> lock, std::unique_ptr<ILogStore> store)
        : lock_(std::move(lock)), store_(std::move(store)) {}
    Result<void, Error> Append(const std::vector<LogEvent>& events,
                               const LogCheckpoint& checkpoint) override {
        return store_->Append(events, checkpoint);
    }

private:
    std::unique_ptr<FileWriteLock> lock_;  // released after the store is closed
    std::unique_ptr<ILogStore> store_;
};

}  // namespace

Error log_store::NoExport(const fs::path& path, const std::string& why) {
    auto error = StoreError(path, why, ErrorCategory::Validation);
    error.hint = "The file was not changed. Choose another --out.";
    return error;
}

void log_store::OwnerOnly(const fs::path& path) {
    std::error_code ignored;  // a file system without permissions
    fs::permissions(path, fs::perms::owner_read | fs::perms::owner_write, ignored);
}

fs::path log_store::NewPath(const fs::path& path) {
    auto fresh = path;
    fresh += ".new";
    return fresh;
}

Result<void, Error> log_store::Place(const fs::path& fresh, const fs::path& path) {
    std::error_code error;
    fs::rename(fresh, path, error);
    if (error) return Result<void, Error>::Err(StoreError(path, "cannot be created"));
    return Result<void, Error>::Ok();
}

void log_store::TakeCarried(LogState& state) {
    for (const auto& [id, time] : state.checkpoint->carried) state.Add(id, time);
    state.checkpoint->carried.clear();
}

Error log_store::StoreError(const fs::path& path, const std::string& message,
                            ErrorCategory category) {
    return Error{"LogExport", "", std::nullopt, path.string() + ": " + message, std::nullopt,
                 category};
}

Result<LogFormat, Error> ParseLogFormat(const std::optional<std::string>& word,
                                        const fs::path& path) {
    using R = Result<LogFormat, Error>;
    const auto find = [](std::string text) -> std::optional<LogFormat> {
        std::transform(text.begin(), text.end(), text.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        for (const auto& [name, format] : kFormats) {
            if (text == name) return format;
        }
        return std::nullopt;
    };
    const auto invalid = [](const std::string& message) {
        return R::Err(Error{"LogExport", "", std::nullopt, message, std::nullopt,
                            ErrorCategory::Validation});
    };
    const auto extension = path.extension().string();
    const auto by_name = find(extension.empty() ? "" : extension.substr(1));
    if (!word) {
        if (by_name) return R::Ok(*by_name);
        return invalid("The name '" + path.string() + "' does not say the format; end it in "
                       ".jsonl, .csv or .duckdb, or add --format jsonl|csv|duckdb");
    }
    const auto asked = find(*word);
    if (!asked) return invalid("--format '" + *word + "' is not known; use jsonl, csv or duckdb");
    if (by_name && *by_name != *asked) {
        return invalid("--format " + *word + " contradicts the file name '" + path.string() + "'");
    }
    return R::Ok(*asked);
}

std::string LogEventLine(const LogEvent& event, LogFormat format) {
    if (format != LogFormat::Csv) return Dump(LogEventToJson(event));
    return CsvLine({"event", event.source, event.id, event.time, event.severity, event.user,
                    event.object, event.text, event.system, Dump(event.details)});
}

Result<LogState, Error> ReadLogState(const fs::path& path, LogFormat format) {
    using R = Result<LogState, Error>;
    std::error_code error;
    if (!fs::is_regular_file(path, error)) {
        return R::Err(StoreError(path, "there is no such file", ErrorCategory::Validation));
    }
    if (format == LogFormat::DuckDb) return log_store::DuckDbLogStore::Load(path);
    auto file = LoadText(path, format);
    if (file.IsErr()) return R::Err(std::move(file).Error());
    return R::Ok(std::move(file.Value().state));
}

Result<OpenedLogStore, Error> OpenLogStore(const fs::path& name, LogFormat format) {
    using R = Result<OpenedLogStore, Error>;
    std::error_code error;
    // Two names of one file (a symbolic link) must have the same lock.
    auto path = fs::weakly_canonical(name, error);
    if (error) path = name;
    if (fs::exists(path, error) && !fs::is_regular_file(path, error)) {
        return R::Err(NoExport(path, "it is not a file"));
    }
    auto lock = AcquireFileWriteLock(path);
    if (lock.IsErr() && lock.Error().rfind("Storage is busy", 0) != 0) {
        return R::Err(StoreError(path, "cannot be written: " + lock.Error(),
                                 ErrorCategory::Validation));
    }
    if (lock.IsErr()) {
        return R::Err(StoreError(path, "is not free: " + lock.Error() +
                                           " A log export or tail may be writing it.",
                                 ErrorCategory::LockConflict));
    }

    OpenedLogStore opened;
    const auto size = fs::file_size(path, error);
    const bool is_new = error || size == 0;
    if (format == LogFormat::DuckDb) {
        auto store = std::make_unique<log_store::DuckDbLogStore>(path, is_new);
        if (!is_new) {
            auto state = log_store::DuckDbLogStore::Load(path);
            if (state.IsErr()) return R::Err(std::move(state).Error());
            opened.state = std::move(state).Value();
        }
        opened.store = std::make_unique<LockedLogStore>(std::move(lock).Value(), std::move(store));
        return R::Ok(std::move(opened));
    }

    if (!is_new) {
        auto file = LoadText(path, format);
        if (file.IsErr()) return R::Err(std::move(file).Error());
        if (file.Value().complete < size) {
            fs::resize_file(path, file.Value().complete, error);
            if (error) return R::Err(StoreError(path, "its torn last record cannot be removed"));
            opened.repaired = true;
        }
        opened.state = std::move(file.Value().state);
    }
    auto store = std::make_unique<TextLogStore>(path, format, is_new);
    opened.store = std::make_unique<LockedLogStore>(std::move(lock).Value(), std::move(store));
    return R::Ok(std::move(opened));
}

}  // namespace erpl_adt

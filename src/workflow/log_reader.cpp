#include <erpl_adt/workflow/log_reader.hpp>

#include <erpl_adt/adt/app_logs.hpp>
#include <erpl_adt/adt/background_jobs.hpp>
#include <erpl_adt/adt/data_preview.hpp>
#include <erpl_adt/adt/dumps.hpp>
#include <erpl_adt/adt/gateway_errors.hpp>
#include <erpl_adt/adt/log_time.hpp>

#include <algorithm>
#include <unordered_set>
#include <utility>

namespace erpl_adt {

namespace {

constexpr int kHeaderPage = 1000;
constexpr int kMaxFeed = 1000;
constexpr std::size_t kLogsPerBatch = 100;
constexpr std::size_t kEventsPerBatch = 5000;

std::string ShortNumber(const std::string& number) {
    const auto first = number.find_first_not_of('0');
    return first == std::string::npos ? "0" : number.substr(first);
}

std::string Severity(int errors, int warnings) {
    return errors > 0 ? "error" : warnings > 0 ? "warning" : "information";
}

// Errors that say nothing about this log: the connection, the logon, a server
// that is overloaded or restarting.
bool IsPassing(const Error& error) {
    if (!error.http_status) return error.category != ErrorCategory::Internal;
    const int status = *error.http_status;
    return status == 401 || status == 408 || status == 429 || status == 502 || status == 503 ||
           status == 504;
}

// An unknown log number answers 200, so these say that the service itself is
// inactive, missing or forbidden.
bool IsServiceMissing(const Error& error) {
    const int status = error.http_status.value_or(0);
    return status == 403 || status == 404;
}

void Refuse(LogSourceResult& result, const Error& error) {
    result.error = error;
    result.refused = IsServiceMissing(error);
}

nlohmann::json AppDetails(const AppLogHeader& log) {
    return {{"log", ShortNumber(log.number)},  {"object", log.object},
            {"subobject", log.subobject},      {"external_id", log.external_id},
            {"program", log.program},          {"transaction", log.transaction}};
}

LogEvent AppEvent(const AppLogHeader& log, int message_number) {
    LogEvent event;
    event.source = "app";
    event.id = "app:" + ShortNumber(log.number) + ":" + std::to_string(message_number);
    event.time = log.time;
    event.user = log.user;
    event.object = log.subobject.empty() ? log.object : log.object + " " + log.subobject;
    event.details = AppDetails(log);
    return event;
}

// A log as one event: without its messages, or because it has none.
LogEvent HeaderEvent(const AppLogHeader& log, const char* messages) {
    auto event = AppEvent(log, log.message_count);
    event.severity = Severity(log.error_count, log.warning_count);
    event.text = std::to_string(log.message_count) + " messages, " +
                 std::to_string(log.error_count) + " errors, " +
                 std::to_string(log.warning_count) + " warnings";
    event.details["messages"] = messages;
    event.details["message_count"] = log.message_count;
    event.details["error_count"] = log.error_count;
    event.details["warning_count"] = log.warning_count;
    return event;
}

LogEvent JobEvent(const JobEntry& job) {
    LogEvent event;
    event.source = "jobs";
    event.id = "jobs:" + job.name + ":" + job.count + ":" + job.started_local + ":" + job.status;
    event.time = job.ended.empty() ? job.started : job.ended;
    event.severity = job.status == "aborted" ? "error" : "information";
    event.user = job.user;
    event.object = job.program;
    event.text = "Job " + job.name + " " + job.status;
    event.details = JobToJson(job);
    return event;
}

LogEvent GatewayEvent(const GatewayError& error) {
    LogEvent event;
    event.source = "gateway";
    event.id = "gateway:" + error.id;
    event.time = error.time;
    event.severity = "error";
    event.user = error.user;
    if (!error.call_stack.empty()) event.object = error.call_stack.front().program;
    event.text = error.text;
    event.details = {{"type", error.type}, {"request_uri", error.request_uri}};
    event.details["call_stack"] = GatewayErrorToJson(error, true)["call_stack"];
    return event;
}

LogEvent DumpEvent(const DumpEntry& dump) {
    LogEvent event;
    event.source = "dumps";
    event.id = "dumps:" + dump.id;
    event.time = dump.time;
    event.severity = "error";
    event.user = dump.user;
    event.object = dump.program;
    event.text = dump.short_text.empty() ? dump.error : dump.error + ": " + dump.short_text;
    event.details = {{"error", dump.error}, {"program", dump.program}, {"dump", dump.id}};
    return event;
}

// The time an event stands for, also where only SAP's local time is known.
std::string SortTime(const LogEvent& event) {
    if (!event.time.empty()) return event.time;
    for (const char* key : {"ended_local", "started_local"}) {
        const auto at = event.details.find(key);
        if (at != event.details.end() && at->is_string()) return at->get<std::string>() + "Z";
    }
    return "";
}

}  // namespace

struct LogReader::Batch {
    std::vector<LogEvent> events;
    std::string position;           // "" keeps the old one
    std::vector<std::string> open;
};

Result<std::string, Error> ReadLogSystem(IAdtSession& session, const std::string& fallback) {
    using R = Result<std::string, Error>;
    const std::string path = "/sap/bc/adt/core/http/systeminformation";
    auto response = session.Get(
        path, {{"Accept", "application/vnd.sap.adt.core.http.systeminformation.v1+json"}});
    if (response.IsErr()) return R::Err(std::move(response).Error());
    const auto& http = response.Value();
    if (http.status_code == 401 || http.status_code >= 500) {
        return R::Err(Error::FromHttpStatus("LogExport", path, http.status_code, http.body));
    }
    const auto json = nlohmann::json::parse(http.body, nullptr, false);
    if (http.status_code == 200 && json.is_object() &&
        json.value("systemID", nlohmann::json()).is_string() &&
        json.value("client", nlohmann::json()).is_string()) {
        return R::Ok(json["systemID"].get<std::string>() + "/" + json["client"].get<std::string>());
    }
    return R::Ok(fallback);
}

LogReader::LogReader(IAdtSession& session, LogState& state, Write write, Clock now,
                     Options options)
    : session_(session),
      state_(state),
      write_(std::move(write)),
      now_(std::move(now)),
      options_(std::move(options)) {}

LogSourceResult LogReader::Read(const std::string& source) {
    LogSourceResult result;
    result.source = source;
    if (source == "app") ReadApp(result);
    if (source == "jobs") ReadJobs(result);
    if (source == "gateway") ReadGateway(result);
    if (source == "dumps") ReadDumps(result);
    return result;
}

std::string LogReader::From(const std::string& source) const {
    const auto& at = state_.checkpoint->sources.at(source);
    return std::max(at.start, EarlierBy(at.position, options_.overlap));
}

// Writes what is new in the batch. False: the source stops here.
bool LogReader::Commit(LogSourceResult& result, Batch& batch) {
    std::vector<LogEvent> fresh;
    std::unordered_set<std::string> here;
    for (auto& event : batch.events) {
        if (state_.Has(event) || !here.insert(event.id).second) continue;
        event.system = state_.checkpoint->system;
        fresh.push_back(std::move(event));
    }
    auto next = *state_.checkpoint;
    auto& at = next.sources.at(result.source);
    // A wrong clock on a server must not push the position into the future:
    // everything written until then would be skipped.
    const auto position = std::min(batch.position, DumpTime(now_()));
    const bool moved = position > at.position;
    if (moved) at.position = position;
    const bool changed = moved || at.open != batch.open;
    at.open = batch.open;
    if (fresh.empty() && !changed) return true;
    next.written = DumpTime(now_());
    auto written = write_(fresh, next);
    if (written.IsErr()) {
        result.error = std::move(written).Error();
        result.store_failed = true;
        return false;
    }
    for (const auto& event : fresh) state_.Add(event.id, SortTime(event));
    state_.checkpoint = std::move(next);
    result.events += fresh.size();
    return true;
}

void LogReader::ReadApp(LogSourceResult& result) {
    const bool with_messages = state_.checkpoint->messages;
    bool service_missing = false;
    Batch batch;

    // Adds the events of one log. False: stop, nothing of it was added.
    const auto add = [&](const AppLogHeader& log) {
        const auto known = state_.app_messages.find(ShortNumber(log.number));
        const int written = known == state_.app_messages.end() ? -1 : known->second.message;
        if (written >= log.message_count) return true;
        if (!with_messages || service_missing) {
            batch.events.push_back(HeaderEvent(log, with_messages ? "unavailable" : "not read"));
            return true;
        }
        if (log.message_count == 0) {
            batch.events.push_back(HeaderEvent(log, "none"));
            return true;
        }
        auto messages = GetAppLogMessages(session_, log.number);
        if (messages.IsErr()) {
            const auto error = messages.Error();
            result.error = error;
            if (IsPassing(error)) return false;
            if (IsServiceMissing(error)) {
                service_missing = true;
                result.warnings.push_back(
                    "SAP does not give the messages of application logs; the export has their "
                    "headers only. To export headers on purpose, start with --no-messages.");
                batch.events.push_back(HeaderEvent(log, "unavailable"));
            } else {
                if (std::find(batch.open.begin(), batch.open.end(), log.number) ==
                    batch.open.end()) {
                    batch.open.push_back(log.number);
                }
                result.warnings.push_back("The messages of log " + ShortNumber(log.number) +
                                          " could not be read; the next run tries again.");
            }
            return true;
        }
        const auto& list = messages.Value();
        if (list.size() != static_cast<std::size_t>(log.message_count)) {
            result.warnings.push_back("Log " + ShortNumber(log.number) + ": SAP sent " +
                                      std::to_string(list.size()) + " messages, the log counts " +
                                      std::to_string(log.message_count) + ".");
        }
        for (int i = std::max(written, 0); i < static_cast<int>(list.size()); ++i) {
            auto event = AppEvent(log, i + 1);
            event.severity = list[static_cast<std::size_t>(i)].severity;
            event.text = list[static_cast<std::size_t>(i)].text;
            event.details["message_number"] = i + 1;
            batch.events.push_back(std::move(event));
        }
        return true;
    };

    // What failed the last time.
    const auto open = state_.checkpoint->sources.at("app").open;
    for (std::size_t i = 0; i < open.size(); ++i) {
        auto header = GetAppLogHeader(session_, open[i]);
        if (header.IsErr() && header.Error().category == ErrorCategory::NotFound) continue;
        if (header.IsErr() || !add(header.Value())) {
            if (header.IsErr()) result.error = header.Error();
            batch.open.insert(batch.open.end(), open.begin() + static_cast<std::ptrdiff_t>(i),
                              open.end());
            static_cast<void>(Commit(result, batch));
            return;
        }
    }

    std::string from = From("app");
    for (int rows = kHeaderPage;;) {
        auto page = ReadAppLogsFrom(session_, from, options_.until, rows);
        if (page.IsErr()) {
            Refuse(result, page.Error());
            static_cast<void>(Commit(result, batch));
            return;
        }
        const auto& logs = page.Value().logs;
        for (std::size_t i = 0; i < logs.size(); ++i) {
            if (options_.interrupted() || !add(logs[i])) {
                static_cast<void>(Commit(result, batch));
                return;
            }
            batch.position = logs[i].time;
            const bool full = (i + 1) % kLogsPerBatch == 0 || batch.events.size() >= kEventsPerBatch;
            if (full) {
                if (!Commit(result, batch)) return;
                batch.events.clear();
            }
        }
        if (!Commit(result, batch)) return;
        batch.events.clear();
        if (!page.Value().truncated || logs.empty()) return;
        // The next page starts with the last second again: it may go on there.
        if (logs.back().time > from) {
            from = logs.back().time;
        } else if (rows < kMaxBulkPreviewRows) {
            rows = std::min(rows * 5, kMaxBulkPreviewRows);
        } else {
            result.error = Error{"LogExport", "", std::nullopt,
                                 "More than " + std::to_string(rows) +
                                     " application logs were saved in the second " + from,
                                 std::nullopt, ErrorCategory::Internal};
            return;
        }
    }
}

void LogReader::WriteAll(LogSourceResult& result, std::vector<LogEvent> events) {
    std::stable_sort(events.begin(), events.end(), [](const auto& a, const auto& b) {
        return SortTime(a) < SortTime(b);
    });
    Batch batch;
    if (!events.empty()) batch.position = SortTime(events.back());
    batch.events = std::move(events);
    static_cast<void>(Commit(result, batch));
}

void LogReader::ReadJobs(LogSourceResult& result) {
    JobQuery query;
    query.since = From("jobs");
    query.until = options_.until;
    query.bulk = true;
    query.max = kMaxBulkPreviewRows;
    if (options_.until) query.statuses = {"aborted", "finished"};  // what runs now is not "then"
    auto jobs = ListJobs(session_, query);
    if (jobs.IsErr()) {
        Refuse(result, jobs.Error());
        return;
    }
    result.warnings = jobs.Value().warnings;
    std::vector<LogEvent> events;
    for (const auto& job : jobs.Value().jobs) {
        // One that runs since long ago is not news; its end will be.
        if (job.status == "running" && !job.started.empty() && job.started < query.since) continue;
        events.push_back(JobEvent(job));
    }
    WriteAll(result, std::move(events));
    if (jobs.Value().truncated && !result.error) {
        result.error = Error{"LogExport", "", std::nullopt,
                             "There are more jobs since " + query.since +
                                 " than can be read at once; the oldest are missing",
                             std::nullopt, ErrorCategory::Internal};
    }
}

void LogReader::ReadGateway(LogSourceResult& result) {
    GatewayErrorQuery query;
    query.since = From("gateway");
    query.until = options_.until;
    query.max = kMaxFeed;
    auto errors = ListGatewayErrors(session_, query);
    if (errors.IsErr()) {
        Refuse(result, errors.Error());
        return;
    }
    std::vector<LogEvent> events;
    for (const auto& error : errors.Value().errors) events.push_back(GatewayEvent(error));
    WriteAll(result, std::move(events));
    if (errors.Value().truncated && !result.error) {
        result.error = Error{"LogExport", "", std::nullopt,
                             "SAP lists only the newest 1000 Gateway errors; older ones since " +
                                 query.since + " are missing. Export more often.",
                             std::nullopt, ErrorCategory::Internal};
    }
}

void LogReader::ReadDumps(LogSourceResult& result) {
    DumpListOptions query;
    query.since = From("dumps");
    query.max = kMaxFeed;
    auto dumps = ListDumps(session_, query);
    if (dumps.IsErr()) {
        Refuse(result, dumps.Error());
        return;
    }
    std::vector<LogEvent> events;
    for (const auto& dump : dumps.Value()) {
        if (!options_.until || dump.time <= *options_.until) events.push_back(DumpEvent(dump));
    }
    WriteAll(result, std::move(events));
    if (dumps.Value().size() >= static_cast<std::size_t>(kMaxFeed) && !result.error) {
        result.error = Error{"LogExport", "", std::nullopt,
                             "SAP lists only the newest 1000 dumps; older ones since " +
                                 *query.since + " may be missing. Export more often.",
                             std::nullopt, ErrorCategory::Internal};
    }
}

}  // namespace erpl_adt

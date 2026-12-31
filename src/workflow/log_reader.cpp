#include <erpl_adt/workflow/log_reader.hpp>

#include <erpl_adt/adt/app_logs.hpp>
#include <erpl_adt/adt/background_jobs.hpp>
#include <erpl_adt/adt/data_preview.hpp>
#include <erpl_adt/adt/dumps.hpp>
#include <erpl_adt/adt/gateway_errors.hpp>
#include <erpl_adt/adt/log_time.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <optional>
#include <unordered_set>
#include <utility>

namespace erpl_adt {

namespace {

constexpr int kHeaderPage = 1000;
constexpr int kMaxFeed = 1000;
constexpr std::size_t kLogsPerBatch = 100;
constexpr std::size_t kEventsPerBatch = 5000;
// The pauses before the messages of a log are asked for again.
constexpr std::array<std::chrono::minutes, 4> kRetryAfter = {
    std::chrono::minutes(1), std::chrono::minutes(5), std::chrono::minutes(15),
    std::chrono::minutes(60)};
constexpr std::size_t kMaxRetries = 100;  // more is no problem of single logs

std::string Severity(int errors, int warnings) {
    return errors > 0 ? "error" : warnings > 0 ? "warning" : "information";
}

bool IsTimeout(const Error& error) {
    const int status = error.http_status.value_or(0);
    return error.category == ErrorCategory::Timeout || status == 408 || status == 504;
}

// Errors that say nothing about this log: the connection, the logon, a server
// that is overloaded or restarting.
bool IsPassing(const Error& error) {
    if (!error.http_status) return error.category != ErrorCategory::Internal;
    const int status = *error.http_status;
    return status == 401 || status == 429 || status == 502 || status == 503;
}

// An unknown log number answers 200, and SAP checks no authorization for a
// single log, so these say that the service itself is inactive, missing or
// forbidden.
bool IsServiceMissing(const Error& error) {
    const int status = error.http_status.value_or(0);
    return status == 403 || status == 404;
}

void Refuse(LogSourceResult& result, const Error& error) {
    result.error = error;
    result.refused = IsServiceMissing(error);
}

nlohmann::json AppDetails(const AppLogHeader& log) {
    return {{"log", ShortLogNumber(log.number)},  {"object", log.object},
            {"subobject", log.subobject},      {"external_id", log.external_id},
            {"program", log.program},          {"transaction", log.transaction}};
}

LogEvent AppEvent(const AppLogHeader& log, int message_number) {
    LogEvent event;
    event.source = "app";
    event.id = "app:" + ShortLogNumber(log.number) + ":" + std::to_string(message_number);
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

Error Incomplete(const std::string& message, const std::string& hint) {
    Error error{"LogExport", "", std::nullopt, message, std::nullopt, ErrorCategory::Incomplete};
    error.hint = hint;
    return error;
}

constexpr const char* kNothingLost = "Nothing is lost: a later run of the same command reads them.";
constexpr const char* kGone =
    "They cannot be read any more; an event in the export says so. Export more often.";
constexpr const char* kGivenUp =
    "They cannot be read any more; an event in the export says so for each log.";

// Says in the export itself what is missing there.
LogEvent GapEvent(const std::string& source, const std::string& key, const std::string& time,
                  const std::string& text) {
    LogEvent event;
    event.source = source;
    event.id = source + ":gap:" + key;
    event.time = time;
    event.severity = "warning";
    event.text = text;
    event.details = {{"gap", true}};
    return event;
}

std::string UnreadId(const AppLogHeader& log, int from) {
    return "app:" + ShortLogNumber(log.number) + ":" + std::to_string(from) + "-" +
           std::to_string(log.message_count);
}

std::vector<LogEvent> NewJobs(const JobList& jobs, const std::string& since) {
    std::vector<LogEvent> events;
    for (const auto& job : jobs.jobs) {
        // One that runs since long ago is not news; its end will be.
        if (job.status == "running" && !job.started.empty() && job.started < since) continue;
        events.push_back(JobEvent(job));
    }
    return events;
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
    std::string position;  // "" keeps the old one
    std::vector<LogRetry> retry;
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
    // A tail runs for days: keep what an overlap or a new file can ask for.
    state_.Forget(source, EarlierBy(state_.checkpoint->sources.at(source).position,
                                    options_.overlap + std::chrono::hours(48)));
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
    auto position = std::min(batch.position, DumpTime(now_()));
    // Nor past the end that was asked for: a job can have ended after it.
    if (options_.until) position = std::min(position, *options_.until);
    const bool moved = position > at.position;
    if (moved) at.position = position;
    const auto same = [](const LogRetry& a, const LogRetry& b) {
        return a.log == b.log && a.tries == b.tries;
    };
    const bool changed = moved || !std::equal(at.retry.begin(), at.retry.end(), batch.retry.begin(),
                                              batch.retry.end(), same);
    at.retry = batch.retry;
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
    Batch batch;
    batch.retry = state_.checkpoint->sources.at("app").retry;
    const auto now = DumpTime(now_());
    bool timed_out = false;  // the log before
    bool gone = false;       // messages that no later run can read

    const auto flush = [&] {
        const bool written = Commit(result, batch);
        batch.events.clear();
        return written;
    };
    const auto find = [&](const std::string& number) {
        return std::find_if(batch.retry.begin(), batch.retry.end(),
                            [&](const LogRetry& retry) { return retry.log == number; });
    };
    const auto complete = [&](const AppLogHeader& log) {
        if (const auto done = find(log.number); done != batch.retry.end()) batch.retry.erase(done);
        return true;
    };
    // Notes that messages from number `from` on are missing. False: stop, too
    // many logs fail for it to be their fault.
    const auto later = [&](const AppLogHeader& log, int from, const std::string& why) {
        auto retry = find(log.number);
        if (retry == batch.retry.end()) {
            if (batch.retry.size() >= kMaxRetries) return false;
            retry = batch.retry.insert(batch.retry.end(), LogRetry{log.number, 0, ""});
        }
        const auto tries = static_cast<std::size_t>(++retry->tries);
        const auto name = "Log " + ShortLogNumber(log.number) + ": " + why;
        if (tries <= kRetryAfter.size()) {
            retry->not_before = DumpTime(now_() + kRetryAfter.at(tries - 1));
            result.warnings.push_back(name + "; it is tried again.");
            return true;
        }
        gone = true;
        batch.retry.erase(retry);
        auto event = AppEvent(log, 0);
        event.id = UnreadId(log, from);
        event.severity = Severity(log.error_count, log.warning_count);
        event.text = "Messages " + std::to_string(from) + " to " +
                     std::to_string(log.message_count) + " could not be read";
        event.details["messages"] = "unavailable";
        event.details["gap"] = true;
        batch.events.push_back(std::move(event));
        result.warnings.push_back(name + "; given up after " + std::to_string(tries) + " tries.");
        return true;
    };

    // Adds the events of one log. False: stop, the position stays before it.
    const auto add = [&](const AppLogHeader& log) {
        const auto known = state_.app_messages.find(ShortLogNumber(log.number));
        const int written = known == state_.app_messages.end() ? -1 : known->second.message;
        if (written >= log.message_count) return complete(log);
        const int first = std::max(written, 0) + 1;
        if (!state_.checkpoint->messages) {
            batch.events.push_back(HeaderEvent(log, "not read"));
            return true;
        }
        if (log.message_count == 0) {
            batch.events.push_back(HeaderEvent(log, "none"));
            return true;
        }
        if (state_.ids.count(UnreadId(log, first)) != 0) return true;  // given up
        const auto waiting = find(log.number);
        if (waiting != batch.retry.end() && waiting->not_before > now) return true;

        auto messages = GetAppLogMessages(session_, log.number);
        if (messages.IsErr()) {
            const auto error = messages.Error();
            // Of the source only if it stops here; else it is a matter of this log.
            const auto stop = [&] {
                result.error = error;
                return false;
            };
            if (IsServiceMissing(error)) {
                stop();
                result.refused = true;
                result.error->hint =
                    "SAP does not give the messages of application logs. " +
                    error.hint.value_or("") +
                    " An export of their headers only: start a new one with --no-messages.";
                return false;
            }
            // One log can be too large to be read in time; two in a row say
            // that SAP does not answer.
            const bool second = timed_out;
            timed_out = IsTimeout(error);
            if (timed_out ? second : IsPassing(error)) return stop();
            return later(log, first, "its messages could not be read") || stop();
        }
        timed_out = false;
        const auto& list = messages.Value();
        const int sent = static_cast<int>(list.size());
        for (int i = first; i <= sent; ++i) {
            const auto& message = list[static_cast<std::size_t>(i - 1)];
            auto event = AppEvent(log, i);
            event.severity = message.severity;
            event.text = message.text;
            event.details["message_number"] = i;
            batch.events.push_back(std::move(event));
            // The position stays before a log that is written in parts.
            if (batch.events.size() >= kEventsPerBatch && !flush()) return false;
        }
        if (sent < log.message_count) {
            if (later(log, std::max(first, sent + 1),
                      "SAP sent " + std::to_string(sent) + " of " +
                          std::to_string(log.message_count) + " messages")) {
                return true;
            }
            result.error = Incomplete("SAP did not send all messages of too many logs", kNothingLost);
            return false;
        }
        return complete(log);
    };
    const auto finish = [&] {
        // What the failed write held is still to be done.
        if (result.store_failed) return;
        if (!flush() || result.error) return;
        if (gone) {
            result.error = Incomplete("Messages of some logs are missing for good", kGivenUp);
            return;
        }
        if (batch.retry.empty()) return;
        std::string logs;
        for (const auto& retry : batch.retry) logs += " " + ShortLogNumber(retry.log);
        result.error =
            Incomplete("Not all messages of these logs could be read yet:" + logs, kNothingLost);
    };

    // What failed before.
    for (const auto& retry : std::vector<LogRetry>(batch.retry)) {
        if (retry.not_before > now) continue;
        auto header = GetAppLogHeader(session_, retry.log);
        // With an HTTP status it is the route that is missing, not the log.
        if (header.IsErr() && header.Error().category == ErrorCategory::NotFound &&
            !header.Error().http_status) {
            gone = true;
            batch.retry.erase(find(retry.log));
            batch.events.push_back(
                GapEvent("app", "log-" + ShortLogNumber(retry.log), now,
                         "Log " + ShortLogNumber(retry.log) +
                             " was deleted in SAP before all its messages could be read"));
            continue;
        }
        if (header.IsErr()) result.error = header.Error();
        if (header.IsErr() || !add(header.Value())) {
            finish();
            return;
        }
    }

    // So that the pages below know what was given up.
    if (!flush()) return;

    std::string from = From("app");
    for (int rows = kHeaderPage;;) {
        auto page = ReadAppLogsFrom(session_, from, options_.until, rows);
        if (page.IsErr()) {
            Refuse(result, page.Error());
            finish();
            return;
        }
        const auto& logs = page.Value().logs;
        for (std::size_t i = 0; i < logs.size(); ++i) {
            result.interrupted = options_.interrupted();
            if (result.interrupted || !add(logs[i])) {
                finish();
                return;
            }
            batch.position = logs[i].time;
            if ((i + 1) % kLogsPerBatch == 0 && !flush()) return;
        }
        if (!page.Value().truncated || logs.empty()) {
            finish();
            return;
        }
        if (!flush()) return;
        // The next page starts with the last second again: it may go on there.
        if (logs.back().time > from) {
            from = logs.back().time;
        } else if (rows < kMaxBulkPreviewRows) {
            rows = std::min(rows * 5, kMaxBulkPreviewRows);
        } else {
            result.error = Incomplete("More than " + std::to_string(rows) +
                                      " application logs were saved in the second " + from,
                                      "The export cannot go on past them; start a new one with a "
                                      "later --since.");
            return;
        }
    }
}

void LogReader::WriteAll(LogSourceResult& result, std::vector<LogEvent> events,
                         const std::string& to) {
    std::stable_sort(events.begin(), events.end(), [](const auto& a, const auto& b) {
        return SortTime(a) < SortTime(b);
    });
    Batch batch;
    batch.position = to;
    if (to.empty() && !events.empty()) batch.position = SortTime(events.back());
    batch.events = std::move(events);
    static_cast<void>(Commit(result, batch));
}

void LogReader::ReadJobs(LogSourceResult& result) {
    JobQuery query;
    query.since = From("jobs");
    query.until = options_.until;
    query.bulk = true;
    query.max = kMaxBulkPreviewRows;
    query.time_zone = time_zone_;
    if (options_.until) query.statuses = {"aborted", "finished"};  // what runs now is not "then"
    const auto jobs = ListJobs(session_, query);
    if (jobs.IsErr()) {
        Refuse(result, jobs.Error());
        return;
    }
    time_zone_ = jobs.Value().time_zone;
    result.warnings = jobs.Value().warnings;
    if (jobs.Value().truncated) {
        ReadJobsByDay(result, query.since);
        return;
    }
    WriteAll(result, NewJobs(jobs.Value(), query.since));
}

// After a long pause there can be more jobs than one answer holds.
void LogReader::ReadJobsByDay(LogSourceResult& result, const std::string& since) {
    const auto end = options_.until.value_or(DumpTime(now_()));
    for (auto from = since; from <= end;) {
        const auto midnight = from.substr(0, 10) + "T23:59:59Z";
        const bool last = midnight >= end;
        JobQuery query;
        query.since = from;
        query.until = last ? options_.until : std::optional<std::string>(midnight);
        query.bulk = true;
        query.max = kMaxBulkPreviewRows;
        query.time_zone = time_zone_;
        if (query.until) query.statuses = {"aborted", "finished"};
        const auto jobs = ListJobs(session_, query);
        if (jobs.IsErr()) {
            Refuse(result, jobs.Error());
            return;
        }
        for (const auto& warning : jobs.Value().warnings) {
            auto& all = result.warnings;
            if (std::find(all.begin(), all.end(), warning) == all.end()) all.push_back(warning);
        }
        auto events = NewJobs(jobs.Value(), since);
        if (jobs.Value().truncated) {
            const auto text = "Jobs between " + from + " and " + (last ? end : midnight) +
                              " are missing: there are more than " +
                              std::to_string(kMaxBulkPreviewRows);
            events.push_back(GapEvent("jobs", from, last ? end : midnight, text));
            result.error = Incomplete(text, kGone);
        }
        WriteAll(result, std::move(events), last ? "" : midnight);
        result.interrupted = options_.interrupted();
        if (last || result.store_failed || result.interrupted) return;
        from = EarlierBy(midnight, std::chrono::seconds(-1));
    }
}

void LogReader::WriteFeed(LogSourceResult& result, std::vector<LogEvent> events, bool truncated,
                          const std::string& what) {
    const auto position = state_.checkpoint->sources.at(result.source).position;
    std::string oldest = options_.until.value_or(DumpTime(now_()));
    for (const auto& event : events) oldest = std::min(oldest, event.time);
    // Without a gap only the second look at the overlap is cut short.
    const bool gap = truncated && oldest > position;
    const auto text = what + " between " + position + " and " + oldest +
                      " are missing: SAP lists only the newest " + std::to_string(kMaxFeed);
    if (gap) events.push_back(GapEvent(result.source, position, oldest, text));
    WriteAll(result, std::move(events));
    if (gap && !result.error) result.error = Incomplete(text, kGone);
}

void LogReader::ReadGateway(LogSourceResult& result) {
    GatewayErrorQuery query;
    query.since = From("gateway");
    query.until = options_.until;
    query.max = kMaxFeed;
    query.first_page = 1;  // mostly there is nothing new
    const auto errors = ListGatewayErrors(session_, query);
    if (errors.IsErr()) {
        Refuse(result, errors.Error());
        return;
    }
    std::vector<LogEvent> events;
    for (const auto& error : errors.Value().errors) events.push_back(GatewayEvent(error));
    WriteFeed(result, std::move(events), errors.Value().truncated, "Gateway errors");
}

void LogReader::ReadDumps(LogSourceResult& result) {
    DumpListOptions query;
    query.since = From("dumps");
    query.max = kMaxFeed;
    const auto dumps = ListDumps(session_, query);
    if (dumps.IsErr()) {
        Refuse(result, dumps.Error());
        return;
    }
    std::vector<LogEvent> events;
    for (const auto& dump : dumps.Value()) {
        if (!options_.until || dump.time <= *options_.until) events.push_back(DumpEvent(dump));
    }
    WriteFeed(result, std::move(events), dumps.Value().size() >= static_cast<std::size_t>(kMaxFeed),
              "Dumps");
}

}  // namespace erpl_adt

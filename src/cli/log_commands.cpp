#include <erpl_adt/cli/log_commands.hpp>

#include <erpl_adt/adt/app_logs.hpp>
#include <erpl_adt/adt/background_jobs.hpp>
#include <erpl_adt/adt/dumps.hpp>
#include <erpl_adt/adt/gateway_errors.hpp>
#include <erpl_adt/adt/log_time.hpp>
#include <erpl_adt/cli/output_formatter.hpp>
#include <erpl_adt/core/telemetry.hpp>
#include <erpl_adt/core/terminal.hpp>
#include <erpl_adt/storage/log_store.hpp>
#include <erpl_adt/workflow/log_lookup.hpp>
#include <erpl_adt/workflow/log_reader.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <csignal>
#include <ctime>
#include <filesystem>
#include <functional>
#include <initializer_list>
#include <map>
#include <memory>
#include <optional>
#include <ostream>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace erpl_adt {

namespace {

constexpr int kDefaultMax = 50;
constexpr int kMaxMax = 1000;

std::optional<std::string> Flag(const CommandArgs& args, const std::string& key) {
    const auto it = args.flags.find(key);
    if (it == args.flags.end()) return std::nullopt;
    return it->second;
}

bool IsSet(const CommandArgs& args, const std::string& key) {
    return Flag(args, key).value_or("") == "true";
}

OutputFormatter Formatter(const CommandArgs& args, const LogCommandContext& context) {
    const bool json = IsSet(args, "json");
    const bool color = !json && !IsSet(args, "no-color") && !NoColorEnvSet() &&
                       (IsSet(args, "color") || IsStdoutTty());
    return OutputFormatter(json, color, context.out, context.err);
}

Error Invalid(const std::string& message) {
    return Error{"Validation", "", std::nullopt, message, std::nullopt,
                 ErrorCategory::Validation};
}

int Fail(const OutputFormatter& fmt, const Error& error) {
    fmt.PrintError(error);
    return error.ExitCode();
}

// Data goes out even if a text is not valid UTF-8.
std::string Dump(const nlohmann::json& json) {
    return json.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
}

// Text from SAP for a terminal: one line, and no control sequences.
std::string Printable(std::string text) {
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto c = static_cast<unsigned char>(text[i]);
        const bool c1 = c == 0xC2U && i + 1 < text.size() &&
                        static_cast<unsigned char>(text[i + 1]) < 0xA0U;
        if (c < 0x20U || c == 0x7FU) text[i] = ' ';
        if (c1) text[i] = text[i + 1] = ' ';
    }
    return text;
}

// Cut for a table cell; JSON always has the whole text.
std::string Cell(const std::string& raw, std::size_t width) {
    const auto text = Printable(raw);
    if (text.size() <= width) return text;
    auto end = width - 2;
    while (end > 0 && (static_cast<unsigned char>(text[end]) & 0xC0U) == 0x80U) --end;
    return text.substr(0, end) + "..";
}

// "2026-12-31T08:00:00Z" -> "2026-12-31 08:00:00"; the heading says UTC.
std::string TableTime(std::string time) {
    if (time.size() == 20) {
        time[10] = ' ';
        time.pop_back();
    }
    return time;
}

Result<LogSeverity, Error> ParseSeverity(const std::string& text) {
    using R = Result<LogSeverity, Error>;
    if (text == "error") return R::Ok(LogSeverity::Error);
    if (text == "warning") return R::Ok(LogSeverity::Warning);
    if (text == "all") return R::Ok(LogSeverity::All);
    return R::Err(Invalid("--severity '" + text + "' is not known; use error, warning or all"));
}

Result<int, Error> ParseMax(const std::string& text) {
    const bool digits = !text.empty() && text.size() <= 4 &&
                        text.find_first_not_of("0123456789") == std::string::npos;
    const int value = digits ? std::stoi(text) : 0;
    if (value < 1 || value > kMaxMax) {
        return Result<int, Error>::Err(
            Invalid("--max '" + text + "' is not a number from 1 to " + std::to_string(kMaxMax)));
    }
    return Result<int, Error>::Ok(value);
}

struct Window {
    std::string since;
    std::optional<std::string> until;
};

// --since (default: the last 24 hours) and --until.
Result<Window, Error> ParseWindow(const CommandArgs& args,
                                  std::chrono::system_clock::time_point now) {
    using R = Result<Window, Error>;
    auto since = ParseLogTime(Flag(args, "since").value_or("24h"), LogBound::Since, now);
    if (since.IsErr()) return R::Err(Invalid("--since " + since.Error().message));
    Window window;
    window.since = std::move(since).Value();
    if (const auto text = Flag(args, "until")) {
        auto until = ParseLogTime(*text, LogBound::Until, now);
        if (until.IsErr()) return R::Err(Invalid("--until " + until.Error().message));
        if (until.Value() < window.since) {
            return R::Err(Invalid("--until " + until.Value() + " is before --since " +
                                  window.since));
        }
        window.until = std::move(until).Value();
    }
    return R::Ok(std::move(window));
}

// The flags that take a text; one without a value is an error.
Result<void, Error> ReadTexts(
    const CommandArgs& args,
    std::initializer_list<std::pair<const char*, std::optional<std::string>*>> texts) {
    for (const auto& [key, target] : texts) {
        *target = Flag(args, key);
        if (*target && (*target)->empty()) {
            return Result<void, Error>::Err(Invalid(std::string("--") + key + " has no value"));
        }
    }
    return Result<void, Error>::Ok();
}

std::string WindowText(const std::string& since, const std::optional<std::string>& until) {
    std::string text = " since " + TableTime(since) + " UTC";
    if (until) text += " until " + TableTime(*until) + " UTC";
    return text;
}

void NoticeMore(const LogCommandContext& context, std::size_t shown, const char* what) {
    context.err << "Only the newest " << shown << " " << what
                << " are shown; there are more. Raise --max or narrow the search.\n";
}

Result<AppLogQuery, Error> ParseAppQuery(const CommandArgs& args,
                                         std::chrono::system_clock::time_point now) {
    using R = Result<AppLogQuery, Error>;
    if (!args.positional.empty()) {
        return R::Err(Invalid("'" + args.positional[0] +
                              "' is not expected here. For one log: erpl-adt log show " +
                              args.positional[0]));
    }
    AppLogQuery query;
    auto texts = ReadTexts(args, {{"object", &query.object},
                                  {"subobject", &query.subobject},
                                  {"external-id", &query.external_id},
                                  {"owner", &query.owner}});
    if (texts.IsErr()) return R::Err(std::move(texts).Error());
    auto severity = ParseSeverity(Flag(args, "severity").value_or("all"));
    if (severity.IsErr()) return R::Err(std::move(severity).Error());
    query.severity = severity.Value();
    auto max = ParseMax(Flag(args, "max").value_or(std::to_string(kDefaultMax)));
    if (max.IsErr()) return R::Err(std::move(max).Error());
    query.max = max.Value();
    auto window = ParseWindow(args, now);
    if (window.IsErr()) return R::Err(std::move(window).Error());
    query.since = window.Value().since;
    query.until = window.Value().until;
    return R::Ok(std::move(query));
}

// "No application logs with errors of object ALERT by DEVELOPER since ... UTC."
std::string NothingFound(const AppLogQuery& query) {
    std::string text = "No application logs";
    if (query.severity == LogSeverity::Error) text += " with errors";
    if (query.severity == LogSeverity::Warning) text += " with errors or warnings";
    if (query.object) text += " of object " + *query.object;
    if (query.subobject) text += " / " + *query.subobject;
    if (query.external_id) text += " with external id '" + *query.external_id + "'";
    if (query.owner) text += " by " + *query.owner;
    text += WindowText(query.since, query.until);
    return text + ". Look further back with --since 7d, or drop a filter.";
}

int LogApp(const CommandArgs& args, const LogCommandContext& context) {
    const auto fmt = Formatter(args, context);
    auto parsed = ParseAppQuery(args, context.now());
    if (parsed.IsErr()) return Fail(fmt, parsed.Error());
    const auto& query = parsed.Value();

    auto session = context.open_session(args);
    if (session.IsErr()) return Fail(fmt, session.Error());
    auto listed = ListAppLogs(*session.Value(), query);
    if (listed.IsErr()) return Fail(fmt, listed.Error());
    const auto& list = listed.Value();

    if (fmt.IsJsonMode()) {
        nlohmann::json logs = nlohmann::json::array();
        for (const auto& log : list.logs) logs.push_back(AppLogHeaderToJson(log));
        nlohmann::json json = {{"logs", std::move(logs)},
                               {"since", query.since},
                               {"truncated", list.truncated}};
        if (query.until) json["until"] = *query.until;
        fmt.PrintJson(Dump(json));
        return 0;
    }
    if (list.logs.empty()) {
        context.err << NothingFound(query) << "\n";
        return 0;
    }
    std::vector<std::vector<std::string>> rows;
    for (const auto& log : list.logs) {
        const auto object = log.subobject.empty() ? log.object : log.object + " " + log.subobject;
        rows.push_back({TableTime(log.time), ShortLogNumber(log.number), Cell(object, 24),
                        Cell(log.external_id, 18), log.user, std::to_string(log.error_count),
                        std::to_string(log.message_count)});
    }
    fmt.PrintTable({"Time (UTC)", "Log", "Object", "External id", "User", "Errors", "Msgs"}, rows);
    if (list.truncated) NoticeMore(context, list.logs.size(), "logs");
    context.err << "Messages of a log: erpl-adt log show " << ShortLogNumber(list.logs[0].number)
                << "\n";
    return 0;
}

void PrintFields(std::ostream& out, const char* title, const std::vector<GatewayField>& fields) {
    int base = -1;
    for (std::size_t i = 0; i < fields.size(); ++i) {
        const auto& field = fields[i];
        const bool heading = i + 1 < fields.size() && fields[i + 1].level > field.level;
        if (field.value.empty() && !heading) continue;
        if (base < 0) {
            out << "\n" << title << "\n";
            base = field.level;
        }
        base = std::min(base, field.level);
        out << std::string(static_cast<std::size_t>(2 + field.level - base), ' ') << field.name;
        if (!field.value.empty()) out << ": " << Printable(field.value);
        out << "\n";
    }
}

int ShowGatewayError(const std::string& id, const CommandArgs& args,
                     const LogCommandContext& context) {
    const auto fmt = Formatter(args, context);
    auto session = context.open_session(args);
    if (session.IsErr()) return Fail(fmt, session.Error());
    const auto found = GetGatewayError(*session.Value(), id);
    if (found.IsErr()) return Fail(fmt, found.Error());
    const auto& error = found.Value();
    if (fmt.IsJsonMode()) {
        fmt.PrintJson(Dump(GatewayErrorToJson(error, true)));
        return 0;
    }
    auto& out = context.out;
    out << "Error        " << Printable(error.text) << "\n"
        << "Id           " << error.id << "\n";
    if (!error.time.empty()) out << "Time (UTC)   " << TableTime(error.time) << "\n";
    if (!error.type.empty()) out << "Type         " << error.type << "\n";
    if (!error.user.empty()) out << "User         " << error.user << "\n";
    if (!error.request_uri.empty()) out << "Request      " << Printable(error.request_uri) << "\n";
    PrintFields(out, "Service", error.service);
    PrintFields(out, "Context", error.context);
    if (!error.call_stack.empty()) out << "\nCall stack (innermost first)\n";
    for (const auto& call : error.call_stack) {
        out << "  " << call.level << "  " << call.event << "  " << call.program << "  " << call.name
            << "  line " << call.line << "\n";
    }
    return 0;
}

Result<GatewayErrorQuery, Error> ParseGatewayQuery(const CommandArgs& args,
                                                   std::chrono::system_clock::time_point now) {
    using R = Result<GatewayErrorQuery, Error>;
    if (!args.positional.empty()) {
        return R::Err(Invalid("'" + args.positional[0] +
                              "' is not expected here. For one error: erpl-adt log show " +
                              args.positional[0]));
    }
    GatewayErrorQuery query;
    auto texts = ReadTexts(args, {{"owner", &query.owner}});
    if (texts.IsErr()) return R::Err(std::move(texts).Error());
    auto max = ParseMax(Flag(args, "max").value_or(std::to_string(kDefaultMax)));
    if (max.IsErr()) return R::Err(std::move(max).Error());
    query.max = max.Value();
    auto window = ParseWindow(args, now);
    if (window.IsErr()) return R::Err(std::move(window).Error());
    query.since = window.Value().since;
    query.until = window.Value().until;
    return R::Ok(std::move(query));
}

int LogGateway(const CommandArgs& args, const LogCommandContext& context) {
    const auto fmt = Formatter(args, context);
    auto parsed = ParseGatewayQuery(args, context.now());
    if (parsed.IsErr()) return Fail(fmt, parsed.Error());
    const auto& query = parsed.Value();

    auto session = context.open_session(args);
    if (session.IsErr()) return Fail(fmt, session.Error());
    auto listed = ListGatewayErrors(*session.Value(), query);
    if (listed.IsErr()) return Fail(fmt, listed.Error());
    const auto& list = listed.Value();

    if (fmt.IsJsonMode()) {
        nlohmann::json errors = nlohmann::json::array();
        for (const auto& error : list.errors) errors.push_back(GatewayErrorToJson(error, false));
        nlohmann::json json = {{"errors", std::move(errors)},
                               {"since", query.since},
                               {"truncated", list.truncated}};
        if (query.until) json["until"] = *query.until;
        fmt.PrintJson(Dump(json));
        return 0;
    }
    if (list.errors.empty()) {
        context.err << "No Gateway errors" << (query.owner ? " of " + *query.owner : "")
                    << WindowText(query.since, query.until)
                    << ". Look further back with --since 7d"
                    << (query.owner ? ", or drop --owner" : "") << ".\n";
        return 0;
    }
    std::vector<std::vector<std::string>> rows;
    for (const auto& error : list.errors) {
        rows.push_back({TableTime(error.time), error.id, error.user, Cell(error.text, 60)});
    }
    fmt.PrintTable({"Time (UTC)", "Id", "User", "Error"}, rows);
    if (list.truncated) NoticeMore(context, list.errors.size(), "errors");
    context.err << "Request and call stack: erpl-adt log show " << list.errors[0].id << "\n";
    return 0;
}

// A job or a dump: its fields, one per line.
int ShowFields(const LogId& what, const CommandArgs& args, const LogCommandContext& context) {
    const auto fmt = Formatter(args, context);
    auto session = context.open_session(args);
    if (session.IsErr()) return Fail(fmt, session.Error());
    nlohmann::json json;
    if (what.source == "jobs") {
        const auto job = GetJob(*session.Value(), what.id, what.count);
        if (job.IsErr()) return Fail(fmt, job.Error());
        json = JobToJson(job.Value());
    } else {
        const auto dump = GetDump(*session.Value(), what.id, false);
        if (dump.IsErr()) return Fail(fmt, dump.Error());
        json = DumpDetailToJson(dump.Value());
    }
    if (fmt.IsJsonMode()) {
        fmt.PrintJson(Dump(json));
        return 0;
    }
    for (const auto& [name, value] : json.items()) {
        if (value.is_null() || value == "") continue;
        auto label = name;
        label.resize(std::max<std::size_t>(label.size(), 16), ' ');
        context.out << label << "  "
                    << Printable(value.is_string() ? value.get<std::string>() : Dump(value)) << "\n";
    }
    if (what.source == "dumps") {
        context.err << "The whole dump: erpl-adt dump show " << what.id << " --full\n";
    }
    return 0;
}

int LogShow(const CommandArgs& args, const LogCommandContext& context) {
    const auto fmt = Formatter(args, context);
    if (args.positional.size() != 1) {
        return Fail(fmt, Invalid("Give one id: erpl-adt log show <id> (ids: erpl-adt log app, "
                                 "erpl-adt log gateway)"));
    }
    const auto parsed = ParseLogId(args.positional[0]);
    if (parsed.IsErr()) return Fail(fmt, parsed.Error());
    const auto& what = parsed.Value();
    if (what.source == "gateway") return ShowGatewayError(what.id, args, context);
    if (what.source == "jobs" || what.source == "dumps") return ShowFields(what, args, context);

    auto session = context.open_session(args);
    if (session.IsErr()) return Fail(fmt, session.Error());
    auto found = GetAppLogHeader(*session.Value(), what.id);
    if (found.IsErr()) return Fail(fmt, found.Error());
    const auto& header = found.Value();
    const auto messages = GetAppLogMessages(*session.Value(), what.id);

    const auto status = MessagesStatus(header, messages);
    if (fmt.IsJsonMode()) {
        fmt.PrintJson(Dump(AppLogToJson(header, messages)));
    } else {
        auto& out = context.out;
        out << "Log          " << ShortLogNumber(header.number) << "\n"
            << "Time (UTC)   " << TableTime(header.time) << "\n"
            << "Object       " << header.object
            << (header.subobject.empty() ? "" : " / " + header.subobject) << "\n";
        if (!header.external_id.empty()) out << "External id  " << Printable(header.external_id) << "\n";
        out << "User         " << header.user << "\n";
        if (!header.program.empty()) out << "Program      " << header.program << "\n";
        out << "Messages     " << header.message_count << " (" << header.error_count << " errors, "
            << header.warning_count << " warnings)\n";
        if (messages.IsOk() && !messages.Value().empty()) {
            out << "\n";
            for (const auto& message : messages.Value()) {
                auto severity = message.severity;
                severity.resize(std::max<std::size_t>(severity.size(), 11), ' ');
                out << severity << "  " << Printable(message.text) << "\n";
            }
        }
    }
    if (messages.IsErr()) return Fail(fmt, messages.Error());
    if (status == "incomplete") {
        context.err << "Warning: SAP sent " << messages.Value().size() << " messages, the log counts "
                    << header.message_count
                    << ". It may still be written; run the command again.\n";
    }
    return 0;
}

Result<JobQuery, Error> ParseJobQuery(const CommandArgs& args,
                                      std::chrono::system_clock::time_point now) {
    using R = Result<JobQuery, Error>;
    if (!args.positional.empty()) {
        return R::Err(Invalid("'" + args.positional[0] +
                              "' is not expected here. For jobs by name: erpl-adt log jobs --name " +
                              args.positional[0]));
    }
    JobQuery query;
    auto texts = ReadTexts(args, {{"name", &query.name}, {"owner", &query.owner}});
    if (texts.IsErr()) return R::Err(std::move(texts).Error());
    if (const auto status = Flag(args, "status")) {
        auto parsed = ParseJobStatuses(*status);
        if (parsed.IsErr()) return R::Err(std::move(parsed).Error());
        query.statuses = std::move(parsed).Value();
    }
    auto max = ParseMax(Flag(args, "max").value_or(std::to_string(kDefaultMax)));
    if (max.IsErr()) return R::Err(std::move(max).Error());
    query.max = max.Value();
    auto window = ParseWindow(args, now);
    if (window.IsErr()) return R::Err(std::move(window).Error());
    query.since = window.Value().since;
    query.until = window.Value().until;
    return R::Ok(std::move(query));
}

std::string Duration(const std::optional<long>& seconds) {
    if (!seconds) return "";
    const long s = *seconds;
    if (s < 60) return std::to_string(s) + "s";
    if (s < 3600) return std::to_string(s / 60) + "m " + std::to_string(s % 60) + "s";
    return std::to_string(s / 3600) + "h " + std::to_string(s / 60 % 60) + "m";
}

int LogJobs(const CommandArgs& args, const LogCommandContext& context) {
    const auto fmt = Formatter(args, context);
    auto parsed = ParseJobQuery(args, context.now());
    if (parsed.IsErr()) return Fail(fmt, parsed.Error());
    const auto& query = parsed.Value();

    auto session = context.open_session(args);
    if (session.IsErr()) return Fail(fmt, session.Error());
    auto listed = ListJobs(*session.Value(), query);
    if (listed.IsErr()) return Fail(fmt, listed.Error());
    const auto& list = listed.Value();

    if (fmt.IsJsonMode()) {
        nlohmann::json jobs = nlohmann::json::array();
        for (const auto& job : list.jobs) jobs.push_back(JobToJson(job));
        nlohmann::json json = {{"jobs", std::move(jobs)},
                               {"since", query.since},
                               {"system_time_zone", list.time_zone},
                               {"truncated", list.truncated},
                               {"warnings", list.warnings}};
        if (query.until) json["until"] = *query.until;
        fmt.PrintJson(Dump(json));
        return 0;
    }
    if (list.jobs.empty()) {
        context.err << "No jobs" << (query.name ? " named " + *query.name + "*" : "")
                    << (query.owner ? " of " + *query.owner : "")
                    << (query.statuses.empty() ? "" : " with this status")
                    << WindowText(query.since, query.until)
                    << ". Look further back with --since 7d, or drop a filter.\n";
    } else {
        std::vector<std::vector<std::string>> rows;
        for (const auto& job : list.jobs) {
            const auto started = list.utc ? job.started : job.started_local;
            rows.push_back({started.empty() ? "-" : TableTime(started), Duration(job.seconds),
                            job.status, Cell(job.name, 28), Cell(job.program, 24), job.user});
        }
        fmt.PrintTable({list.utc ? "Started (UTC)" : "Started (SAP time)", "Took", "Status", "Job",
                        "Program", "User"},
                       rows);
        if (list.truncated) NoticeMore(context, list.jobs.size(), "jobs");
    }
    fmt.PrintWarnings(list.warnings);
    return 0;
}

// "app,jobs" -> the sources in their usual order; nullopt without the flag.
Result<std::optional<std::vector<std::string>>, Error> ParseSources(const CommandArgs& args) {
    using R = Result<std::optional<std::vector<std::string>>, Error>;
    const auto text = Flag(args, "source");
    if (!text) return R::Ok(std::nullopt);
    std::vector<std::string> asked;
    std::istringstream words(*text);
    for (std::string word; std::getline(words, word, ',');) asked.push_back(word);
    const auto& known = LogSources();
    for (const auto& word : asked) {
        if (std::find(known.begin(), known.end(), word) == known.end()) {
            asked.clear();
            break;
        }
    }
    if (asked.empty()) {
        return R::Err(Invalid("--source '" + *text +
                              "' is not known; use one or more of app, jobs, gateway, dumps"));
    }
    std::vector<std::string> sources;
    for (const auto& source : known) {
        if (std::find(asked.begin(), asked.end(), source) != asked.end()) sources.push_back(source);
    }
    return R::Ok(std::move(sources));
}

struct ExportRequest {
    std::string out;
    LogFormat format = LogFormat::Jsonl;
    std::vector<std::string> after;
    std::optional<std::vector<std::string>> sources;
    std::optional<std::string> since;
    std::optional<std::string> until;
    bool messages = true;
    std::chrono::seconds overlap{15 * 60};
};

Result<ExportRequest, Error> ParseExport(const CommandArgs& args,
                                         std::chrono::system_clock::time_point now) {
    using R = Result<ExportRequest, Error>;
    ExportRequest request;
    request.out = Flag(args, "out").value_or("");
    if (!args.positional.empty()) {
        return R::Err(Invalid("'" + args.positional[0] + "' is not expected here; name a file with --out"));
    }
    if (!request.out.empty()) {
        auto format = ParseLogFormat(Flag(args, "format"), request.out);
        if (format.IsErr()) return R::Err(std::move(format).Error());
        request.format = format.Value();
    }
    auto sources = ParseSources(args);
    if (sources.IsErr()) return R::Err(std::move(sources).Error());
    request.sources = std::move(sources).Value();
    std::istringstream files(Flag(args, "after").value_or(""));
    for (std::string file; std::getline(files, file);) request.after.push_back(file);
    if (Flag(args, "since")) {
        auto window = ParseWindow(args, now);
        if (window.IsErr()) return R::Err(std::move(window).Error());
        request.since = window.Value().since;
        request.until = window.Value().until;
    } else if (const auto text = Flag(args, "until")) {
        auto until = ParseLogTime(*text, LogBound::Until, now);
        if (until.IsErr()) return R::Err(Invalid("--until " + until.Error().message));
        request.until = until.Value();
    }
    if (const auto text = Flag(args, "overlap")) {
        const auto overlap = ParseLogAge(*text);
        if (!overlap) return R::Err(Invalid("--overlap '" + *text + "' is not a duration; use 15m or 2h"));
        request.overlap = *overlap;
    }
    request.messages = !IsSet(args, "no-messages");
    return R::Ok(std::move(request));
}

std::string Join(const std::vector<std::string>& words) {
    std::string text;
    for (const auto& word : words) text += (text.empty() ? "" : ",") + word;
    return text;
}

// An export goes on as it began: a file that changes what it holds half way
// would look complete and not be.
std::optional<Error> Contradiction(const ExportRequest& request, const LogCheckpoint& saved,
                                   const std::string& system) {
    const std::string other = " Use another --out for a new export.";
    if (saved.system != system) {
        return Invalid("The export is of system " + saved.system + ", this is " + system + "." +
                       other);
    }
    // The same command every time, as in cron, is fine: its start is in there.
    for (const auto& entry : saved.sources) {
        if (request.since && *request.since < entry.second.start) {
            return Invalid("The export starts at " + entry.second.start + ", so --since " +
                           *request.since + " cannot be added." + other);
        }
    }
    std::vector<std::string> sources;
    for (const auto& name : LogSources()) {
        if (saved.sources.count(name) != 0) sources.push_back(name);
    }
    if (request.sources && *request.sources != sources) {
        return Invalid("The export has the sources " + Join(sources) + ", not " +
                       Join(*request.sources) + "." + other);
    }
    if (!request.messages && saved.messages) {
        return Invalid("The export has messages, so --no-messages cannot be used." + other);
    }
    return std::nullopt;
}

// An export that is open and knows how far it goes.
struct RunningExport {
    std::unique_ptr<IAdtSession> session;
    std::unique_ptr<ILogStore> store;  // none: a tail that only prints
    LogState state;
    bool repaired = false;
};

// Takes what SAP has now as known, so that a tail starts with what comes next:
// also when the clocks differ, and when SAP stamped a log before the start and
// commits it later.
void TakeAsKnown(RunningExport& run, const ExportRequest& request,
                 const LogCommandContext& context) {
    auto& checkpoint = *run.state.checkpoint;
    const bool messages = checkpoint.messages;
    checkpoint.messages = false;  // the headers say how many there are
    LogReader::Options options;
    options.overlap = request.overlap;
    LogReader reader(
        *run.session, run.state,
        [](const auto&, const auto&) { return Result<void, Error>::Ok(); }, context.now,
        std::move(options));
    // The error itself comes again in the first round, and is told there.
    for (const auto& source : LogSources()) {
        if (checkpoint.sources.count(source) == 0 || !reader.Read(source).error) continue;
        context.err << source << ": what SAP has now could not be read; entries of the last minutes "
                                 "may be shown.\n";
    }
    checkpoint.messages = messages;
}

// `since`: where a new export starts; none: with what comes next.
Result<RunningExport, Error> StartExport(const ExportRequest& request,
                                         const std::optional<std::string>& since,
                                         const CommandArgs& args,
                                         const LogCommandContext& context) {
    using R = Result<RunningExport, Error>;
    // Everything about the files first: a wrong one needs no logon, and a
    // failed logon must not leave a new file behind.
    LogState earlier;
    for (const auto& file : request.after) {
        auto format = ParseLogFormat(std::nullopt, file);
        if (format.IsErr()) format = Result<LogFormat, Error>::Ok(request.format);
        auto state = ReadLogState(file, format.Value());
        if (state.IsErr()) return R::Err(std::move(state).Error());
        if (earlier.checkpoint && state.Value().checkpoint &&
            (earlier.checkpoint->system != state.Value().checkpoint->system ||
             earlier.checkpoint->messages != state.Value().checkpoint->messages)) {
            return R::Err(Invalid("The files of --after do not belong together: " + file +
                                  " is of another system, or only one of them has messages"));
        }
        earlier.Merge(std::move(state).Value());
    }
    RunningExport run;
    const auto open = [&]() -> std::optional<Error> {
        auto result = OpenLogStore(request.out, request.format);
        if (result.IsErr()) return std::move(result).Error();
        auto opened = std::move(result).Value();
        run.store = std::move(opened.store);
        run.state = std::move(opened.state);
        run.repaired = opened.repaired;
        return std::nullopt;
    };
    std::error_code ignored;
    if (!request.out.empty() && std::filesystem::exists(request.out, ignored)) {
        if (const auto error = open()) return R::Err(*error);
    }

    auto session = context.open_session(args);
    if (session.IsErr()) return R::Err(std::move(session).Error());
    run.session = std::move(session).Value();
    auto system = ReadLogSystem(*run.session, context.connection(args));
    if (system.IsErr()) return R::Err(std::move(system).Error());
    for (const auto* state : {&earlier, &run.state}) {
        if (!state->checkpoint) continue;
        if (const auto error = Contradiction(request, *state->checkpoint, system.Value())) {
            return R::Err(*error);
        }
    }
    if (!earlier.checkpoint && !run.state.checkpoint && since && request.until &&
        *request.until < *since) {
        return R::Err(Invalid("--until " + *request.until + " is before the start, " + *since +
                              "; say where to start with --since"));
    }
    if (!run.store && !request.out.empty()) {
        if (const auto error = open()) return R::Err(*error);
    }

    const bool new_file = !run.state.checkpoint;
    run.state.Merge(std::move(earlier));
    if (!run.state.checkpoint) {
        LogCheckpoint first;
        first.system = system.Value();
        first.messages = request.messages;
        first.written = DumpTime(context.now());
        const auto start = since.value_or(EarlierBy(first.written, request.overlap));
        for (const auto& source : request.sources.value_or(LogSources())) {
            first.sources[source] = {start, start, {}};
        }
        run.state.checkpoint = std::move(first);
        if (!since) TakeAsKnown(run, request, context);
    }
    if (run.store && new_file) {
        // What the earlier file has of the last days, so that the next run
        // needs only the new file.
        auto first = *run.state.checkpoint;
        if (!request.after.empty() || !since) {
            auto from = first.written;
            for (const auto& entry : first.sources) from = std::min(from, entry.second.position);
            first.carried = run.state.IdsSince(
                EarlierBy(from, std::max<std::chrono::seconds>(std::chrono::hours(48),
                                                               request.overlap)));
        }
        const auto written = run.store->Append({}, first);
        if (written.IsErr()) return R::Err(written.Error());
    }
    return R::Ok(std::move(run));
}

volatile std::sig_atomic_t g_stop = 0;
volatile std::time_t g_stop_time = 0;

// A second Ctrl-C ends at once, also in the middle of a request. Not one in the
// same moment: `timeout` sends its signal twice.
void OnStop(int signal) {
    const auto now = std::time(nullptr);
    if (g_stop != 0 && now - g_stop_time > 1) {
        std::signal(signal, SIG_DFL);
        std::raise(signal);
        return;
    }
    if (g_stop == 0) g_stop_time = now;
    g_stop = 1;
    std::signal(signal, OnStop);  // Windows takes the handler away
}

// Ctrl-C ends a command at the next safe point as long as this lives.
class StopOnSignal {
public:
    StopOnSignal() {
        g_stop = 0;
        std::signal(SIGINT, OnStop);
        std::signal(SIGTERM, OnStop);
    }
    ~StopOnSignal() {
        std::signal(SIGINT, SIG_DFL);
        std::signal(SIGTERM, SIG_DFL);
    }
    StopOnSignal(const StopOnSignal&) = delete;
    StopOnSignal& operator=(const StopOnSignal&) = delete;
};

int LogExport(const CommandArgs& args, const LogCommandContext& context) {
    const auto fmt = Formatter(args, context);
    auto parsed = ParseExport(args, context.now());
    if (parsed.IsErr()) return Fail(fmt, parsed.Error());
    const auto& request = parsed.Value();
    if (request.out.empty()) {
        return Fail(fmt, Invalid("Name the file with --out: erpl-adt log export --out logs.jsonl"));
    }
    const auto since =
        request.since.value_or(EarlierBy(DumpTime(context.now()), std::chrono::hours(24)));
    auto started = StartExport(request, since, args, context);
    if (started.IsErr()) return Fail(fmt, started.Error());
    auto run = std::move(started).Value();
    auto& state = run.state;
    if (run.repaired) {
        context.err << "The last record of " << request.out
                    << " was incomplete, from an interrupted run; it is read again.\n";
    }

    LogReader::Options options;
    options.until = request.until;
    options.overlap = request.overlap;
    const StopOnSignal stop;
    options.interrupted = [] { return g_stop != 0; };
    std::string reading;
    std::size_t written = 0;
    auto told = context.now();
    LogReader reader(
        *run.session, state,
        [&](const std::vector<LogEvent>& events, const LogCheckpoint& checkpoint) {
            auto stored = run.store->Append(events, checkpoint);
            written += events.size();
            if (stored.IsOk() && context.now() - told >= std::chrono::seconds(10)) {
                told = context.now();
                context.err << reading << ": " << written << " new events, read to "
                            << TableTime(checkpoint.sources.at(reading).position) << " UTC ...\n";
            }
            return stored;
        },
        context.now, std::move(options));
    std::vector<LogSourceResult> results;
    for (const auto& source : LogSources()) {
        if (state.checkpoint->sources.count(source) == 0) continue;
        reading = source;
        written = 0;
        results.push_back(reader.Read(source));
        if (results.back().store_failed || g_stop != 0) break;
    }

    int code = 0;
    bool only_incomplete = false;
    std::vector<std::vector<std::string>> rows;
    nlohmann::json summary = {{"out", request.out},
                              {"system", state.checkpoint->system},
                              {"sources", nlohmann::json::array()}};
    for (const auto& result : results) {
        const auto& at = state.checkpoint->sources.at(result.source);
        nlohmann::json entry = {{"source", result.source},
                                {"events", result.events},
                                {"read_to", at.position},
                                {"complete", !result.error && !result.interrupted},
                                {"warnings", result.warnings}};
        if (result.error) {
            entry["error"] = result.error->message;
            // An incomplete source must not hide one that failed.
            if (code == 0 || only_incomplete) {
                code = result.error->ExitCode();
                only_incomplete = result.error->category == ErrorCategory::Incomplete;
            }
        }
        summary["sources"].push_back(std::move(entry));
        rows.push_back({result.source, std::to_string(result.events),
                        at.position == at.start && result.events == 0 ? "-" : TableTime(at.position),
                        result.error || result.interrupted ? "incomplete" : "complete"});
    }
    if (fmt.IsJsonMode()) {
        fmt.PrintJson(Dump(summary));
    } else {
        fmt.PrintTable({"Source", "New events", "Up to (UTC)", "Status"}, rows);
        context.err << "Written to " << request.out
                    << ". Run the same command again for what comes next.\n";
    }
    if (g_stop != 0) {
        context.err << "Stopped; the same command continues where this one ended.\n";
        code = 130;
    }
    for (const auto& result : results) {
        std::vector<std::string> warnings;
        for (const auto& warning : result.warnings) warnings.push_back(result.source + ": " + warning);
        fmt.PrintWarnings(warnings);
        if (result.error) fmt.PrintError(*result.error);
    }
    return code;
}

// "10s" or "1m", at least two seconds.
std::optional<std::chrono::seconds> ParseInterval(const std::string& text) {
    if (text.size() < 2 || text.size() > 5) return std::nullopt;
    const auto digits = text.substr(0, text.size() - 1);
    if (digits.find_first_not_of("0123456789") != std::string::npos) return std::nullopt;
    if (text.back() != 's' && text.back() != 'm') return std::nullopt;
    const std::chrono::seconds interval(std::stoi(digits) * (text.back() == 'm' ? 60 : 1));
    if (interval < std::chrono::seconds(2)) return std::nullopt;
    return interval;
}

int Rank(const std::string& severity) {
    return severity == "error" ? 2 : severity == "warning" ? 1 : 0;
}

// "2026-12-31 12:00:01  error        DEVELOPER   app:28724:2  Order 4711 rejected"
std::string TailLine(const LogEvent& event, bool color) {
    const auto pad = [](std::string text, std::size_t width) {
        text.resize(std::max(text.size(), width), ' ');
        return text;
    };
    auto severity = pad(event.severity, 11);
    if (color && Rank(event.severity) > 0) {
        severity = (event.severity == "error" ? "\x1b[31m" : "\x1b[33m") + severity + "\x1b[0m";
    }
    return pad(event.time.empty() ? "-" : TableTime(event.time), 19) + "  " + severity + "  " +
           pad(event.user, 12) + "  " + Printable(event.id) + "  " + Printable(event.text);
}

// Errors of the connection that pass by themselves.
bool IsConnectionLost(const Error& error) {
    const int status = error.http_status.value_or(0);
    return error.category == ErrorCategory::Connection || error.category == ErrorCategory::Timeout ||
           status == 429 || status == 502 || status == 503 || status == 504;
}

int LogTail(const CommandArgs& args, const LogCommandContext& context) {
    const auto fmt = Formatter(args, context);
    auto parsed = ParseExport(args, context.now());
    if (parsed.IsErr()) return Fail(fmt, parsed.Error());
    const auto& request = parsed.Value();
    const auto severity = ParseSeverity(Flag(args, "severity").value_or("all"));
    if (severity.IsErr()) return Fail(fmt, severity.Error());
    const int least = severity.Value() == LogSeverity::Error     ? 2
                      : severity.Value() == LogSeverity::Warning ? 1
                                                                 : 0;
    const auto interval_text = Flag(args, "interval").value_or("10s");
    const auto interval = ParseInterval(interval_text);
    if (!interval) {
        return Fail(fmt, Invalid("--interval '" + interval_text +
                                 "' is not usable; use 2s or more, for example 10s or 1m"));
    }
    const bool color = !fmt.IsJsonMode() && !IsSet(args, "no-color") && !NoColorEnvSet() &&
                       (IsSet(args, "color") || IsStdoutTty());

    auto started = StartExport(request, request.since, args, context);
    if (started.IsErr()) return Fail(fmt, started.Error());
    auto run = std::move(started).Value();

    const StopOnSignal stop;
    const auto stopped = [&] { return g_stop != 0 || !context.out; };
    std::vector<std::string> sources;
    for (const auto& source : LogSources()) {
        if (run.state.checkpoint->sources.count(source) != 0) sources.push_back(source);
    }
    context.err << "Watching " << Join(sources) << " on " << run.state.checkpoint->system
                << " every " << interval->count() << " s"
                << (request.out.empty() ? "" : ", also writing to " + request.out)
                << ". Ctrl-C ends.\n";

    const auto write = [&](const std::vector<LogEvent>& events, const LogCheckpoint& checkpoint) {
        if (run.store) {
            auto stored = run.store->Append(events, checkpoint);
            if (stored.IsErr()) return stored;
        }
        for (const auto& event : events) {
            if (Rank(event.severity) < least) continue;
            context.out << (fmt.IsJsonMode() ? LogEventLine(event, LogFormat::Jsonl)
                                             : TailLine(event, color))
                        << "\n";
        }
        context.out.flush();
        return Result<void, Error>::Ok();
    };

    int code = 0;
    int failures = 0;           // rounds in a row without a connection
    bool logon_again = false;   // the logon after a 401 was already repeated
    bool busy = false;          // another program has the file open
    std::set<std::string> answered;           // sources that worked at least once
    std::map<std::string, std::string> told;  // the last problem of each source
    std::optional<LogReader> reader;
    while (!stopped() && !sources.empty()) {
        if (!reader) {
            if (!Flag(args, "timeout")) run.session->SetReadTimeout(std::chrono::seconds(60));
            LogReader::Options options;
            options.overlap = request.overlap;
            options.interrupted = stopped;
            reader.emplace(*run.session, run.state, write, context.now, std::move(options));
        }
        std::optional<Error> lost;
        std::optional<Error> logged_off;
        bool clean = true;  // every source was read to its end
        const auto round = sources;
        for (const auto& source : round) {
            if (stopped()) break;
            const auto result = reader->Read(source);
            if (result.store_failed && result.error->category == ErrorCategory::LockConflict) {
                if (!busy) {
                    context.err << request.out << " is open in another program; new entries are "
                                                  "written and shown when it is closed.\n";
                }
                busy = true;
                break;
            }
            if (result.store_failed) {
                code = Fail(fmt, *result.error);
                sources.clear();
                break;
            }
            clean = clean && !result.error;
            if (result.events > 0 && busy) {
                busy = false;
                context.err << request.out << " is written again.\n";
            }
            if (!result.error) {
                answered.insert(source);
                for (const auto& warning : result.warnings) {
                    if (told[source] != warning) fmt.PrintWarnings({source + ": " + warning});
                    told[source] = warning;
                }
                if (result.warnings.empty()) told.erase(source);
                continue;
            }
            const auto& error = *result.error;
            if (error.category == ErrorCategory::Authentication) {
                logged_off = error;
                break;
            }
            if (IsConnectionLost(error)) {
                lost = error;
                // One slow answer says nothing about the other sources.
                if (error.category == ErrorCategory::Timeout) continue;
                break;
            }
            if (told[source] != error.message) {
                fmt.PrintWarnings(result.warnings);
                fmt.PrintError(error);
            }
            told[source] = error.message;
            // One that worked before can come back, as after a restart of SAP.
            if (result.refused && answered.count(source) == 0) {
                context.err << "The source " << source << " is not watched any more.\n";
                sources.erase(std::find(sources.begin(), sources.end(), source));
                code = error.ExitCode();
            }
        }
        if (stopped() || sources.empty()) break;
        if (logged_off) {
            // Once: repeated logons with a wrong password lock the user.
            if (logon_again) {
                code = Fail(fmt, *logged_off);
                break;
            }
            logon_again = true;
            auto session = context.open_session(args);
            if (session.IsErr()) {
                code = Fail(fmt, session.Error());
                break;
            }
            reader.reset();
            run.session = std::move(session).Value();
            continue;
        }
        auto wait = *interval;
        if (lost) {
            if (failures == 0) {
                context.err << "No answer from SAP (" << lost->message << "); trying again.\n";
            }
            wait = std::min(std::max<std::chrono::seconds>(std::chrono::seconds(60), wait),
                            wait * (1 << std::min(failures, 5)));
            ++failures;
        } else {
            if (failures > 0) {
                context.err << "SAP answers again" << (clean ? "; nothing was missed" : "") << ".\n";
            }
            failures = 0;
            logon_again = false;
        }
        context.wait(wait, stopped);
    }
    return code;
}

// Name and duration of the command, nothing of its content.
int Measured(const char* op, const std::function<int()>& run) {
    const auto start = std::chrono::steady_clock::now();
    const int code = run();
    if (Telemetry::IsEnabled()) {
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start);
        Telemetry::Feature(feature::kLogRead,
                           {TelemetryProp::Str("op", op),
                            TelemetryProp::Num("duration_ms", static_cast<long long>(ms.count()))});
    }
    return code;
}

}  // namespace

void RegisterLogCommands(CommandRouter& router, LogCommandContext context) {
    router.SetGroupDescription("log", "SAP logs: application logs (SLG1), background jobs (SM37), Gateway errors");
    router.SetGroupExamples("log", {
        "$ erpl-adt log app --severity error --since 12h",
        "$ erpl-adt log show 28724",
        "$ erpl-adt log jobs --status aborted --since 1d",
        "$ erpl-adt log gateway --since 1h",
        "$ erpl-adt log export --out logs.jsonl",
        "$ erpl-adt log tail --severity error",
    });
    {
        CommandHelp help;
        help.usage = "erpl-adt log gateway [flags]";
        help.long_description =
            "Lists failed OData calls from the SAP Gateway error log (/IWFND/ERROR_LOG), newest "
            "first. `log show <id>` has the request, the context and the call stack.";
        help.flags = {
            {"owner", "<user>", "Only errors of this user (default: every user)", false},
            {"since", "<time>", "2026-12-31, 2026-12-31T08:00 (UTC), or an age: 15m, 2h, 1d "
                                "(default: 24h)", false},
            {"until", "<time>", "The same; a date covers the whole day (default: now)", false},
            {"max", "<n>", "Maximum number of errors, 1 to 1000 (default 50)", false},
        };
        help.examples = {
            "erpl-adt log gateway --since 1h",
            "erpl-adt --json log gateway --owner DEVELOPER",
        };
        router.Register("log", "gateway", "List failed OData calls (Gateway error log)",
                        [context](const CommandArgs& args) {
                            return Measured("gateway", [&] { return LogGateway(args, context); });
                        },
                        std::move(help));
    }
    {
        CommandHelp help;
        help.usage = "erpl-adt log app [flags]";
        help.long_description =
            "Lists the application logs (SLG1) of every component and user, newest first. Times are "
            "UTC, and are when a log was last saved. Reads table BALHDR over the data preview.";
        help.flags = {
            {"severity", "<level>", "error: logs with errors or aborts; warning: also with warnings; "
                                    "all (default)", false},
            {"object", "<name>", "Log object, e.g. ALERT", false},
            {"subobject", "<name>", "Subobject", false},
            {"external-id", "<text>", "External id the program gave the log, in its exact case", false},
            {"owner", "<user>", "Only logs of this user (default: every user)", false},
            {"since", "<time>", "2026-12-31, 2026-12-31T08:00 (UTC), or an age: 15m, 2h, 1d "
                                "(default: 24h)", false},
            {"until", "<time>", "The same; a date covers the whole day (default: now)", false},
            {"max", "<n>", "Maximum number of logs, 1 to 1000 (default 50)", false},
        };
        help.examples = {
            "erpl-adt log app --severity error --since 12h",
            "erpl-adt log app --object ALERT --owner DEVELOPER",
            "erpl-adt --json log app --since 2026-12-30 --until 2026-12-30",
        };
        router.Register("log", "app", "List application logs (SLG1)",
                        [context](const CommandArgs& args) {
                            return Measured("app", [&] { return LogApp(args, context); });
                        },
                        std::move(help));
    }
    {
        CommandHelp help;
        help.usage = "erpl-adt log jobs [flags]";
        help.long_description =
            "Lists background jobs (SM37) that started or ended in the time window, and the running "
            "ones, newest first. Jobs that wait are listed when their status is asked for, whatever "
            "the window. Reads the tables TBTCO and TBTCP over the data preview. The text of a job "
            "log is not available over ADT: see SM37.";
        help.flags = {
            {"status", "<list>", "Comma-separated: aborted, finished, running, ready, released, "
                                 "scheduled, suspended (default: aborted,finished,running)", false},
            {"name", "<prefix>", "Jobs whose name starts with this", false},
            {"owner", "<user>", "Only jobs scheduled by this user (default: every user)", false},
            {"since", "<time>", "2026-12-31, 2026-12-31T08:00 (UTC), or an age: 15m, 2h, 1d "
                                "(default: 24h)", false},
            {"until", "<time>", "The same; a date covers the whole day (default: now)", false},
            {"max", "<n>", "Maximum number of jobs, 1 to 1000 (default 50)", false},
        };
        help.examples = {
            "erpl-adt log jobs --status aborted --since 1d",
            "erpl-adt log jobs --name ORDER_IMPORT",
            "erpl-adt --json log jobs --status running",
        };
        router.Register("log", "jobs", "List background jobs (SM37)",
                        [context](const CommandArgs& args) {
                            return Measured("jobs", [&] { return LogJobs(args, context); });
                        },
                        std::move(help));
    }
    {
        CommandHelp help;
        help.usage = "erpl-adt log export --out <file> [flags]";
        help.long_description =
            "Writes application logs with their messages, background jobs, Gateway errors and short "
            "dumps to a file, and appends what is new when it is run again. The file itself "
            "remembers how far it goes. A source that cannot be read is named, the others are "
            "written, and the exit code is not 0. Logs can hold personal data: the file is "
            "readable by you only. Format and queries: docs/log-export.md.";
        help.flags = {
            {"out", "<file>", "logs.jsonl, logs.csv or logs.duckdb; an existing export is continued",
             true},
            {"format", "<name>", "jsonl, csv or duckdb, if the file name does not say it", false},
            {"source", "<list>", "app, jobs, gateway, dumps; comma-separated or repeated (default: "
                                 "all)", false},
            {"since", "<time>", "Where a new export starts: 2026-12-31, 2026-12-31T08:00 (UTC), or "
                                "an age: 15m, 2h, 1d (default: 24h)", false},
            {"until", "<time>", "Stop there (default: now)", false},
            {"after", "<file>", "Continue this earlier export in a new file; repeat for more", false},
            {"no-messages", "", "Application logs as one event each, without their messages", false},
            {"overlap", "<age>", "Look again at what is this much older than the last run, for logs "
                                 "that were saved late (default: 15m)", false},
        };
        help.examples = {
            "erpl-adt log export --out logs.jsonl",
            "erpl-adt log export --out logs.duckdb --source app,jobs --since 7d",
            "erpl-adt log export --out january.jsonl --after december.jsonl",
        };
        router.Register("log", "export", "Export logs to JSON lines, CSV or DuckDB, and continue",
                        [context](const CommandArgs& args) {
                            return Measured("export", [&] { return LogExport(args, context); });
                        },
                        std::move(help));
    }
    {
        CommandHelp help;
        help.usage = "erpl-adt log tail [flags]";
        help.long_description =
            "Prints new log entries of all sources as they appear, until Ctrl-C. Starts now, or at "
            "--since. A lost connection is tried again without a gap. With --out everything is also "
            "written to an export file, which log export and log tail can continue later. Notices "
            "go to stderr, so the output can be piped: --json prints one JSON object per line.";
        help.flags = {
            {"source", "<list>", "app, jobs, gateway, dumps; comma-separated or repeated (default: "
                                 "all)", false},
            {"severity", "<level>", "Print only error, or warning and error (default: all); the "
                                    "file of --out always has everything", false},
            {"interval", "<time>", "How often to ask SAP: 2s or more (default: 10s)", false},
            {"since", "<time>", "Start earlier: 2026-12-31T08:00 (UTC), or an age: 15m, 2h", false},
            {"out", "<file>", "Also write to logs.jsonl, logs.csv or logs.duckdb", false},
            {"format", "<name>", "jsonl, csv or duckdb, if the file name does not say it", false},
            {"no-messages", "", "Application logs as one line each, without their messages", false},
            {"after", "<file>", "Continue this earlier export in a new --out; repeat for more", false},
            {"overlap", "<age>", "Look again at what is this much older than the last round, for logs "
                                 "that were saved late (default: 15m)", false},
        };
        help.examples = {
            "erpl-adt log tail",
            "erpl-adt log tail --severity error --since 15m",
            "erpl-adt --json log tail --source app | jq -r .text",
            "erpl-adt log tail --interval 1m --out logs.duckdb",
        };
        router.Register("log", "tail", "Print new log entries as they appear",
                        [context](const CommandArgs& args) {
                            return Measured("tail", [&] { return LogTail(args, context); });
                        },
                        std::move(help));
    }
    {
        CommandHelp help;
        help.usage = "erpl-adt log show <id>";
        help.args_description = "<id>    Log number from `log app`, error id from `log gateway`, or the id of an "
                                "exported or tailed event, such as app:28724:2";
        help.long_description =
            "Shows one application log with its messages in the order they were written, or one "
            "Gateway error with its request, context and call stack. Where SAP's BW modeling "
            "service is inactive the messages cannot be read: the header is shown and the command "
            "fails. An id that does not exist exits 2.";
        help.examples = {
            "erpl-adt log show 28724",
            "erpl-adt log show 0242AC1100021FE281A22F5334388069",
            "erpl-adt --json log show 28724",
        };
        router.Register("log", "show", "Show one application log or Gateway error",
                        [context](const CommandArgs& args) {
                            return Measured("show", [&] { return LogShow(args, context); });
                        },
                        std::move(help));
    }
}

}  // namespace erpl_adt

#include <erpl_adt/cli/log_commands.hpp>

#include <erpl_adt/adt/app_logs.hpp>
#include <erpl_adt/adt/background_jobs.hpp>
#include <erpl_adt/adt/gateway_errors.hpp>
#include <erpl_adt/adt/log_time.hpp>
#include <erpl_adt/cli/output_formatter.hpp>
#include <erpl_adt/core/telemetry.hpp>
#include <erpl_adt/core/terminal.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <optional>
#include <ostream>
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

// Cut for a table cell; JSON always has the whole text.
std::string Cell(const std::string& text, std::size_t width) {
    if (text.size() <= width) return text;
    auto end = width - 2;
    while (end > 0 && (static_cast<unsigned char>(text[end]) & 0xC0U) == 0x80U) --end;
    return text.substr(0, end) + "..";
}

std::string ShortNumber(const std::string& number) {
    const auto first = number.find_first_not_of('0');
    return first == std::string::npos ? "0" : number.substr(first);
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
    if (since.IsErr()) return R::Err(std::move(since).Error());
    Window window;
    window.since = std::move(since).Value();
    if (const auto text = Flag(args, "until")) {
        auto until = ParseLogTime(*text, LogBound::Until, now);
        if (until.IsErr()) return R::Err(std::move(until).Error());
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
        rows.push_back({TableTime(log.time), ShortNumber(log.number), Cell(object, 24),
                        Cell(log.external_id, 18), log.user, std::to_string(log.error_count),
                        std::to_string(log.message_count)});
    }
    fmt.PrintTable({"Time (UTC)", "Log", "Object", "External id", "User", "Errors", "Msgs"}, rows);
    if (list.truncated) NoticeMore(context, list.logs.size(), "logs");
    context.err << "Messages of a log: erpl-adt log show " << ShortNumber(list.logs[0].number)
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
        if (!field.value.empty()) out << ": " << field.value;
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
    out << "Error        " << error.text << "\n"
        << "Id           " << error.id << "\n";
    if (!error.time.empty()) out << "Time (UTC)   " << TableTime(error.time) << "\n";
    if (!error.type.empty()) out << "Type         " << error.type << "\n";
    if (!error.user.empty()) out << "User         " << error.user << "\n";
    if (!error.request_uri.empty()) out << "Request      " << error.request_uri << "\n";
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

int LogShow(const CommandArgs& args, const LogCommandContext& context) {
    const auto fmt = Formatter(args, context);
    if (args.positional.size() != 1) {
        return Fail(fmt, Invalid("Give one id: erpl-adt log show <id> (ids: erpl-adt log app, "
                                 "erpl-adt log gateway)"));
    }
    if (const auto id = ParseGatewayErrorId(args.positional[0])) {
        return ShowGatewayError(*id, args, context);
    }
    auto number = NormalizeLogNumber(args.positional[0]);
    if (number.IsErr()) return Fail(fmt, number.Error());

    auto session = context.open_session(args);
    if (session.IsErr()) return Fail(fmt, session.Error());
    auto found = GetAppLogHeader(*session.Value(), number.Value());
    if (found.IsErr()) return Fail(fmt, found.Error());
    const auto& header = found.Value();
    const auto messages = GetAppLogMessages(*session.Value(), number.Value());

    std::string status = "unavailable";
    if (messages.IsOk()) {
        const bool all = messages.Value().size() == static_cast<std::size_t>(header.message_count);
        status = all ? "complete" : "incomplete";
    }
    if (fmt.IsJsonMode()) {
        auto json = AppLogHeaderToJson(header);
        json["messages_status"] = status;
        json["messages"] = nlohmann::json::array();
        if (messages.IsOk()) {
            for (const auto& message : messages.Value()) {
                json["messages"].push_back(
                    {{"severity", message.severity}, {"text", message.text}});
            }
        }
        fmt.PrintJson(Dump(json));
    } else {
        auto& out = context.out;
        out << "Log          " << ShortNumber(header.number) << "\n"
            << "Time (UTC)   " << TableTime(header.time) << "\n"
            << "Object       " << header.object
            << (header.subobject.empty() ? "" : " / " + header.subobject) << "\n";
        if (!header.external_id.empty()) out << "External id  " << header.external_id << "\n";
        out << "User         " << header.user << "\n";
        if (!header.program.empty()) out << "Program      " << header.program << "\n";
        out << "Messages     " << header.message_count << " (" << header.error_count << " errors, "
            << header.warning_count << " warnings)\n";
        if (messages.IsOk() && !messages.Value().empty()) {
            out << "\n";
            for (const auto& message : messages.Value()) {
                auto severity = message.severity;
                severity.resize(std::max<std::size_t>(severity.size(), 11), ' ');
                out << severity << "  " << message.text << "\n";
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
        help.usage = "erpl-adt log show <id>";
        help.args_description = "<id>    Log number from `log app`, or error id from `log gateway`";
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

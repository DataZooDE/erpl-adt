#include <erpl_adt/mcp/log_tools.hpp>

#include <erpl_adt/adt/app_logs.hpp>
#include <erpl_adt/adt/background_jobs.hpp>
#include <erpl_adt/adt/dumps.hpp>
#include <erpl_adt/adt/gateway_errors.hpp>
#include <erpl_adt/adt/log_time.hpp>
#include <erpl_adt/workflow/log_lookup.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace erpl_adt {

namespace {

constexpr int kDefaultMax = 20;
constexpr int kMaxMax = 200;
constexpr std::size_t kMaxMessages = 200;

ToolResult Answer(nlohmann::json json) {
    // Parsed again: a text in a broken encoding must not fail the call.
    const auto text = json.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
    return ToolResult{false, nlohmann::json::array({{{"type", "text"}, {"text", text}}}),
                      nlohmann::json::parse(text)};
}

ToolResult Failed(const Error& error) {
    return ToolResult{true, nlohmann::json::array({{{"type", "text"}, {"text", error.ToJson()}}}),
                      nlohmann::json()};
}

ToolResult Bad(const std::string& message) {
    return Failed(Error{"Logs", "", std::nullopt, message, std::nullopt, ErrorCategory::Validation});
}

// The filters each source has; one that does not apply is an error, because
// ignoring it would answer another question than the one asked.
const std::map<std::string, std::vector<std::string>>& Filters() {
    static const std::map<std::string, std::vector<std::string>> filters = {
        {"app", {"severity", "object", "subobject", "external_id"}},
        {"jobs", {"status", "name"}},
        {"gateway", {}}};
    return filters;
}

struct Arguments {
    std::string source = "app";
    std::map<std::string, std::string> texts;
    std::string since;
    std::optional<std::string> until;
    int max = kDefaultMax;

    std::optional<std::string> Text(const char* name) const {
        const auto it = texts.find(name);
        return it == texts.end() ? std::nullopt : std::optional<std::string>(it->second);
    }
};

std::optional<std::string> Read(const nlohmann::json& params, Arguments& arguments) {
    if (!params.is_object()) return "The arguments must be an object";
    for (const auto& [name, value] : params.items()) {
        if (value.is_null()) continue;
        if (name == "max") {
            if (!value.is_number_integer() || value.get<long long>() < 1 ||
                value.get<long long>() > kMaxMax) {
                return "max must be 1 to " + std::to_string(kMaxMax);
            }
            arguments.max = value.get<int>();
            continue;
        }
        if (!value.is_string() || value.get<std::string>().empty()) {
            return name + " must be a text that is not empty";
        }
        arguments.texts[name] = value.get<std::string>();
    }
    if (const auto source = arguments.Text("source")) arguments.source = *source;
    const auto filters = Filters().find(arguments.source);
    if (filters == Filters().end()) {
        return "source '" + arguments.source +
               "' is not known; use app, jobs or gateway (short dumps: adt_list_dumps)";
    }
    for (const auto& entry : arguments.texts) {
        const auto& name = entry.first;
        const auto& own = filters->second;
        if (name == "source" || name == "owner" || name == "since" || name == "until" ||
            std::find(own.begin(), own.end(), name) != own.end()) {
            continue;
        }
        return "'" + name + "' does not apply to source " + arguments.source;
    }
    const auto now = std::chrono::system_clock::now();
    auto since = ParseLogTime(arguments.Text("since").value_or("24h"), LogBound::Since, now);
    if (since.IsErr()) return "since " + since.Error().message;
    arguments.since = since.Value();
    if (const auto text = arguments.Text("until")) {
        auto until = ParseLogTime(*text, LogBound::Until, now);
        if (until.IsErr()) return "until " + until.Error().message;
        if (until.Value() < arguments.since) return "until is before since";
        arguments.until = until.Value();
    }
    return std::nullopt;
}

ToolResult ListLogs(IAdtSession& session, const nlohmann::json& params) {
    Arguments arguments;
    if (const auto wrong = Read(params, arguments)) return Bad(*wrong);
    nlohmann::json json = {{"source", arguments.source}, {"since", arguments.since}};
    auto& logs = json["logs"] = nlohmann::json::array();
    if (arguments.source == "app") {
        AppLogQuery query;
        query.object = arguments.Text("object");
        query.subobject = arguments.Text("subobject");
        query.external_id = arguments.Text("external_id");
        query.owner = arguments.Text("owner");
        const auto severity = arguments.Text("severity").value_or("all");
        if (severity == "error") {
            query.severity = LogSeverity::Error;
        } else if (severity == "warning") {
            query.severity = LogSeverity::Warning;
        } else if (severity != "all") {
            return Bad("severity is error, warning or all");
        }
        query.since = arguments.since;
        query.until = arguments.until;
        query.max = arguments.max;
        const auto list = ListAppLogs(session, query);
        if (list.IsErr()) return Failed(list.Error());
        for (const auto& log : list.Value().logs) logs.push_back(AppLogHeaderToJson(log));
        json["truncated"] = list.Value().truncated;
    } else if (arguments.source == "jobs") {
        JobQuery query;
        if (const auto status = arguments.Text("status")) {
            auto statuses = ParseJobStatuses(*status);
            if (statuses.IsErr()) return Bad(statuses.Error().message);
            query.statuses = statuses.Value();
        }
        query.name = arguments.Text("name");
        query.owner = arguments.Text("owner");
        query.since = arguments.since;
        query.until = arguments.until;
        query.max = arguments.max;
        const auto list = ListJobs(session, query);
        if (list.IsErr()) return Failed(list.Error());
        for (const auto& job : list.Value().jobs) logs.push_back(JobToJson(job));
        json["truncated"] = list.Value().truncated;
        json["warnings"] = list.Value().warnings;
    } else {
        GatewayErrorQuery query;
        query.owner = arguments.Text("owner");
        query.since = arguments.since;
        query.until = arguments.until;
        query.max = arguments.max;
        const auto list = ListGatewayErrors(session, query);
        if (list.IsErr()) return Failed(list.Error());
        for (const auto& error : list.Value().errors) {
            logs.push_back(GatewayErrorToJson(error, false));
        }
        json["truncated"] = list.Value().truncated;
    }
    return Answer(std::move(json));
}

ToolResult ShowLog(IAdtSession& session, const nlohmann::json& params) {
    const auto id = params.is_object() ? params.value("id", nlohmann::json()) : nlohmann::json();
    if (!id.is_string()) return Bad("Missing required parameter: id");
    const auto parsed = ParseLogId(id.get<std::string>());
    if (parsed.IsErr()) return Failed(parsed.Error());
    const auto& what = parsed.Value();
    if (what.source == "gateway") {
        const auto error = GetGatewayError(session, what.id);
        if (error.IsErr()) return Failed(error.Error());
        return Answer(GatewayErrorToJson(error.Value(), true));
    }
    if (what.source == "dumps") {
        const auto dump = GetDump(session, what.id, false);
        if (dump.IsErr()) return Failed(dump.Error());
        return Answer(DumpDetailToJson(dump.Value()));
    }
    if (what.source == "jobs") {
        const auto job = GetJob(session, what.id, what.count);
        if (job.IsErr()) return Failed(job.Error());
        return Answer(JobToJson(job.Value()));
    }
    const auto header = GetAppLogHeader(session, what.id);
    if (header.IsErr()) return Failed(header.Error());
    const auto messages = GetAppLogMessages(session, what.id);
    auto json = AppLogToJson(header.Value(), messages);
    // The header alone still helps, so this is an answer and not an error.
    if (messages.IsErr()) json["messages_error"] = messages.Error().message;
    auto& list = json["messages"];
    if (list.size() > kMaxMessages) {
        // Errors are what an agent looks for: they stay, wherever they are.
        nlohmann::json kept = nlohmann::json::array();
        const auto rank = [](const nlohmann::json& message) {
            const auto& severity = message["severity"];
            return severity == "error" ? 0 : severity == "warning" ? 1 : 2;
        };
        for (const int wanted : {0, 1, 2}) {
            for (std::size_t i = 0; i < list.size() && kept.size() < kMaxMessages; ++i) {
                if (rank(list[i]) != wanted) continue;
                kept.push_back(list[i]);
                kept.back()["number"] = i + 1;
            }
        }
        std::sort(kept.begin(), kept.end(),
                  [](const auto& a, const auto& b) { return a["number"] < b["number"]; });
        json["messages_omitted"] = list.size() - kept.size();
        list = std::move(kept);
    }
    return Answer(std::move(json));
}

}  // namespace

void RegisterLogTools(ToolRegistry& registry, IAdtSession& session) {
    const auto text = [](const char* description) {
        return nlohmann::json{{"type", "string"}, {"description", description}};
    };
    nlohmann::json properties;
    properties["source"] = text("app: application logs (SLG1), the default. jobs: background jobs "
                                "(SM37). gateway: failed OData calls");
    properties["source"]["enum"] = {"app", "jobs", "gateway"};
    properties["since"] = text("From this UTC time, e.g. 2026-12-31T08:00, or an age: 15m, 2h, 1d "
                               "(default: 24h)");
    properties["until"] = text("Up to this UTC time (default: now)");
    properties["owner"] = text("Only entries of this user (default: every user)");
    properties["max"] = {{"type", "integer"}, {"minimum", 1}, {"maximum", kMaxMax},
                         {"description", "Maximum number of entries (default: 20)"}};
    properties["severity"] = text("app: error = logs with errors, warning = also with warnings, all");
    properties["severity"]["enum"] = {"error", "warning", "all"};
    properties["object"] = text("app: log object, e.g. ALERT");
    properties["subobject"] = text("app: log subobject");
    properties["external_id"] = text("app: external id, in its exact case");
    properties["status"] = text("jobs: comma-separated: aborted, finished, running, ready, released, "
                                "scheduled, suspended (default: aborted,finished,running)");
    properties["name"] = text("jobs: only jobs whose name starts with this");
    nlohmann::json list_schema = {{"type", "object"}, {"required", nlohmann::json::array()}};
    list_schema["properties"] = std::move(properties);
    registry.Register(
        "adt_list_logs",
        "List application logs (SLG1), background jobs (SM37) or failed OData calls (SAP Gateway "
        "error log), newest first, UTC times. Use it to find out why an import, a job or an app "
        "failed; adt_show_log then has the messages or the call stack. truncated = there are more. "
        "Short dumps: adt_list_dumps.",
        list_schema,
        [&session](const nlohmann::json& params) { return ListLogs(session, params); });

    nlohmann::json show_schema = {{"type", "object"}, {"required", {"id"}}};
    show_schema["properties"] = {
        {"id", text("From adt_list_logs: the number of an application log or the id of a Gateway "
                    "error; or the id of an exported event of any source, e.g. app:28724:2")}};
    registry.Register(
        "adt_show_log",
        "Show one application log with its messages, or one Gateway error with request, context and "
        "call stack. messages_status is complete, incomplete or unavailable. Of more than 200 "
        "messages the errors come first in the choice; messages_omitted counts the rest.",
        show_schema, [&session](const nlohmann::json& params) { return ShowLog(session, params); });
}

}  // namespace erpl_adt

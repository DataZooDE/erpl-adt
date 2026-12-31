#include <erpl_adt/workflow/log_lookup.hpp>

#include <erpl_adt/adt/dumps.hpp>
#include <erpl_adt/adt/gateway_errors.hpp>

#include <optional>

namespace erpl_adt {

namespace {

// "jobs:<name>:<count>:<start, may be empty>:<status>"; the start has colons,
// and so may the name, so read it from the end.
std::optional<LogId> ParseJobId(const std::string& text) {
    const auto status = text.rfind(':');
    if (status == std::string::npos) return std::nullopt;
    auto rest = text.substr(0, status);
    constexpr std::size_t kStart = 19;  // 2026-12-31T08:00:00
    if (!rest.empty() && rest.back() == ':') {
        rest.pop_back();
    } else if (rest.size() > kStart && rest[rest.size() - kStart - 1] == ':') {
        rest.resize(rest.size() - kStart - 1);
    } else {
        return std::nullopt;
    }
    const auto count = rest.rfind(':');
    if (count == std::string::npos || count == 0 || count + 1 == rest.size()) return std::nullopt;
    return LogId{"jobs", rest.substr(0, count), rest.substr(count + 1)};
}

}  // namespace

Result<LogId, Error> ParseLogId(const std::string& text) {
    using R = Result<LogId, Error>;
    const auto colon = text.find(':');
    const auto source = colon == std::string::npos ? "" : text.substr(0, colon);
    const auto rest = colon == std::string::npos ? text : text.substr(colon + 1);
    if (source.empty() || source == "gateway") {
        if (const auto id = ParseGatewayErrorId(rest)) return R::Ok(LogId{"gateway", *id, ""});
    }
    if (source.empty() || source == "app") {
        // A message number behind the log number is of no interest here.
        auto number = NormalizeLogNumber(source.empty() ? rest : rest.substr(0, rest.find(':')));
        if (number.IsOk()) return R::Ok(LogId{"app", number.Value(), ""});
    }
    if (source == "jobs") {
        if (auto job = ParseJobId(rest)) return R::Ok(std::move(*job));
    }
    if (source == "dumps") {
        auto id = NormalizeDumpId(rest);
        if (id.IsOk()) return R::Ok(LogId{"dumps", id.Value(), ""});
    }
    if (rest.rfind("gap:", 0) == 0) {
        return R::Err(Error{"ShowLog", "", std::nullopt,
                            "'" + text + "' marks entries that SAP could not give; there is no "
                            "more than its text in the export",
                            std::nullopt, ErrorCategory::Validation});
    }
    return R::Err(Error{"ShowLog", "", std::nullopt,
                        "'" + text + "' is not an id; use the number of an application log, the id of a "
                        "Gateway error, or the id of an exported event such as app:28724:2",
                        std::nullopt, ErrorCategory::Validation});
}

std::string MessagesStatus(const AppLogHeader& header,
                           const Result<std::vector<AppLogMessage>, Error>& messages) {
    if (messages.IsErr()) return "unavailable";
    return messages.Value().size() == static_cast<std::size_t>(header.message_count) ? "complete"
                                                                                      : "incomplete";
}

nlohmann::json AppLogToJson(const AppLogHeader& header,
                            const Result<std::vector<AppLogMessage>, Error>& messages) {
    auto json = AppLogHeaderToJson(header);
    json["messages_status"] = MessagesStatus(header, messages);
    json["messages"] = nlohmann::json::array();
    if (messages.IsOk()) {
        for (const auto& message : messages.Value()) {
            json["messages"].push_back({{"severity", message.severity}, {"text", message.text}});
        }
    }
    return json;
}

}  // namespace erpl_adt

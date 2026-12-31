#pragma once

#include <erpl_adt/adt/app_logs.hpp>
#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <nlohmann/json.hpp>

#include <string>
#include <vector>

namespace erpl_adt {

// What an id of `log show` and adt_show_log names: an id as a list prints it
// ("28724", 32 hex digits), or the id of an exported event ("app:28724:2",
// "gateway:<hex>", "jobs:<name>:<count>:<start>:<status>", "dumps:<id>").
struct LogId {
    std::string source;  // app, jobs, gateway, dumps
    std::string id;      // log number, error id, dump id, or job name
    std::string count;   // of a job
};

[[nodiscard]] Result<LogId, Error> ParseLogId(const std::string& text);

// "complete", "incomplete" or "unavailable" (docs/log-export.md).
[[nodiscard]] std::string MessagesStatus(
    const AppLogHeader& header, const Result<std::vector<AppLogMessage>, Error>& messages);

[[nodiscard]] nlohmann::json AppLogToJson(
    const AppLogHeader& header, const Result<std::vector<AppLogMessage>, Error>& messages);

}  // namespace erpl_adt

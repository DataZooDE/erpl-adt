#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <nlohmann/json_fwd.hpp>

#include <optional>
#include <string>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// Application logs (SLG1) of every component.
//
//   Headers: table BALHDR over the data preview. TIM_STMP is the last save,
//   so a log that is appended moves forward.
//   Messages: GET /sap/bw/modeling/repo/is/applicationlog/<number>, which
//   reads every log, not only those of BW. In the order they were written,
//   not cut (measured with 3000); an append keeps the earlier ones. An
//   unknown number answers 200 and no messages: the header is the oracle.
// ---------------------------------------------------------------------------
struct AppLogHeader {
    std::string number;       // 20 digits
    std::string time;         // UTC, last saved
    std::string object;
    std::string subobject;
    std::string external_id;
    std::string user;
    std::string program;
    std::string transaction;
    int message_count = 0;
    int error_count = 0;      // errors and aborts
    int warning_count = 0;
};

// Error: logs with errors or aborts. Warning: also those with warnings.
enum class LogSeverity { All, Warning, Error };

struct AppLogQuery {
    std::optional<std::string> object;
    std::optional<std::string> subobject;
    std::optional<std::string> external_id;
    std::optional<std::string> owner;
    LogSeverity severity = LogSeverity::All;
    std::string since;                 // UTC, see ParseLogTime
    std::optional<std::string> until;
    int max = 50;                      // 1 .. 1000
};

struct AppLogList {
    std::vector<AppLogHeader> logs;  // newest first
    bool truncated = false;          // there are more than `max`
};

struct AppLogMessage {
    std::string severity;  // error, warning, information
    std::string text;
};

// "00000000000000028724" -> "28724", as people write it.
[[nodiscard]] std::string ShortLogNumber(const std::string& number);

// "28724" -> "00000000000000028724"; a validation error for anything else.
[[nodiscard]] Result<std::string, Error> NormalizeLogNumber(const std::string& number);

// The logs saved in [since, until], oldest first, at most `rows`
// (kMaxBulkPreviewRows); `truncated` when there are later ones.
[[nodiscard]] Result<AppLogList, Error> ReadAppLogsFrom(IAdtSession& session,
                                                        const std::string& since,
                                                        const std::optional<std::string>& until,
                                                        int rows);

[[nodiscard]] Result<AppLogList, Error> ListAppLogs(IAdtSession& session,
                                                    const AppLogQuery& query);

// The header of one log; NotFound when there is none.
[[nodiscard]] Result<AppLogHeader, Error> GetAppLogHeader(IAdtSession& session,
                                                          const std::string& number);

[[nodiscard]] Result<std::vector<AppLogMessage>, Error> GetAppLogMessages(
    IAdtSession& session, const std::string& number);

[[nodiscard]] nlohmann::json AppLogHeaderToJson(const AppLogHeader& header);

}  // namespace erpl_adt

#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <nlohmann/json_fwd.hpp>

#include <optional>
#include <string>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// Background jobs (SM37): tables TBTCO (jobs) and TBTCP (steps) over the data
// preview. Their times are in the time zone of the SAP system (TTZCU); SAP
// converts them to UTC in the query. The job log text has no ADT route.
// ---------------------------------------------------------------------------
struct JobEntry {
    std::string name;
    std::string count;    // name and count identify a job
    std::string status;   // aborted, finished, running, ready, released, ...
    std::string user;     // who scheduled it
    std::string program;  // of the aborted step, else of the first one
    std::string server;
    int steps = 0;
    std::string started;  // UTC; "" while it waits, or if there is no conversion
    std::string ended;
    std::string started_local;  // "2026-12-31T08:00:00" in the system's zone
    std::string ended_local;
    std::optional<long> seconds;
};

struct JobQuery {
    std::vector<std::string> statuses;  // words; empty: aborted, finished, running
    std::optional<std::string> name;    // prefix; in upper case, else as it is written
    std::optional<std::string> count;   // with it: exactly this job, whatever its age
    std::optional<std::string> owner;
    std::string since;                  // UTC, see ParseLogTime
    std::optional<std::string> until;
    int max = 50;                       // 1 .. 1000, or kMaxBulkPreviewRows with bulk
    bool bulk = false;                  // for the export: every job of the window
    std::string time_zone;              // of the SAP system, when known from an earlier list
};

struct JobList {
    std::vector<JobEntry> jobs;  // newest first
    bool truncated = false;
    bool utc = true;             // false: only the local times are known
    std::string time_zone;       // of the SAP system
    std::vector<std::string> warnings;
};

// "aborted,Running" -> {"aborted", "running"}; an unknown word is an error
// that names the known ones.
[[nodiscard]] Result<std::vector<std::string>, Error> ParseJobStatuses(const std::string& text);

[[nodiscard]] Result<JobList, Error> ListJobs(IAdtSession& session, const JobQuery& query);

// One job, in any status and of any age; NotFound when there is none.
[[nodiscard]] Result<JobEntry, Error> GetJob(IAdtSession& session, const std::string& name,
                                             const std::string& count);

[[nodiscard]] nlohmann::json JobToJson(const JobEntry& job);

}  // namespace erpl_adt

#include <erpl_adt/adt/background_jobs.hpp>

#include <erpl_adt/adt/data_preview.hpp>
#include <erpl_adt/adt/dumps.hpp>
#include <erpl_adt/adt/log_time.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iterator>
#include <map>
#include <sstream>
#include <tuple>
#include <utility>

namespace erpl_adt {

namespace {

// TBTCO-STATUS.
constexpr std::array<std::pair<const char*, const char*>, 7> kStatuses = {{
    {"aborted", "A"}, {"finished", "F"}, {"running", "R"}, {"ready", "Y"},
    {"released", "S"}, {"scheduled", "P"}, {"suspended", "Z"}}};

constexpr std::size_t kKeysPerQuery = 100;
constexpr int kFirstBulkRows = 300;

using Row = std::map<std::string, std::string>;

Error Invalid(const std::string& message) {
    return Error{"ListJobs", "", std::nullopt, message, std::nullopt, ErrorCategory::Validation};
}

std::string Case(std::string text, int (*change)(int)) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [change](unsigned char c) { return static_cast<char>(change(c)); });
    return text;
}

std::string StatusWord(const std::string& code) {
    for (const auto& [word, known] : kStatuses) {
        if (code == known) return word;
    }
    return code;
}

std::vector<Row> ToRows(const DataPreview& preview) {
    std::vector<Row> rows;
    for (const auto& cells : preview.rows) {
        Row row;
        for (std::size_t i = 0; i < preview.columns.size(); ++i) {
            const auto end = cells[i].find_last_not_of(' ');
            row[preview.columns[i].name] =
                end == std::string::npos ? "" : cells[i].substr(0, end + 1);
        }
        rows.push_back(std::move(row));
    }
    return rows;
}

bool IsMore(const DataPreview& preview, int asked) {
    const auto rows = static_cast<long long>(preview.rows.size());
    return preview.total_rows ? *preview.total_rows > rows : rows >= asked;
}

// The day `days` after a UTC time, as SAP keeps dates.
std::string Date(const std::string& utc, int days) {
    const auto moved = std::chrono::system_clock::time_point(std::chrono::seconds(UtcSeconds(utc))) +
                       std::chrono::hours(24 * days);
    return ToSapTimestamp(DumpTime(moved)).substr(0, 8);
}

// A date and a time column as "2026-12-31T08:00:00"; "" without a date.
std::string Local(const std::string& date, const std::string& time) {
    auto text = FromSapTimestamp(date + (time.empty() ? "000000" : time));
    if (!text.empty()) text.pop_back();
    return text;
}

class JobReader {
public:
    JobReader(IAdtSession& session, const JobQuery& query) : session_(session), query_(query) {}

    Result<JobList, Error> Read() {
        using R = Result<JobList, Error>;
        auto zone = ReadZone();
        if (zone.IsErr()) return R::Err(std::move(zone).Error());
        if (query_.count) return ReadOne();
        const auto ended = Codes({"aborted", "finished"});
        const auto running = Codes({"running"});
        const auto waiting = Codes({"ready", "released", "scheduled", "suspended"});
        // A job counts by its end and by its start: one that began long ago and
        // failed just now is news, and so is one that has just begun.
        for (const auto& [codes, date, time] :
             {std::tuple{ended, "ENDDATE", "ENDTIME"}, {ended, "STRTDATE", "STRTTIME"},
              {running, "", ""}, {waiting, "", ""}}) {
            if (codes.empty()) continue;
            // Up to now, what started in the window has also ended in it.
            if (std::string(date) == "STRTDATE" && !query_.until) continue;
            auto read = ReadSome(codes, date, time);
            if (read.IsErr()) return R::Err(std::move(read).Error());
        }
        Finish();
        auto steps = ReadSteps();
        if (steps.IsErr()) return R::Err(std::move(steps).Error());
        return R::Ok(std::move(list_));
    }

private:
    Result<JobList, Error> ReadOne() {
        using R = Result<JobList, Error>;
        std::vector<std::string> every;
        for (const auto& status : kStatuses) every.emplace_back(status.second);
        auto read = ReadSome(every, "", "");
        if (read.IsErr()) return R::Err(std::move(read).Error());
        auto& jobs = list_.jobs;
        jobs.erase(std::remove_if(jobs.begin(), jobs.end(),
                                  [&](const JobEntry& job) { return job.name != *query_.name; }),
                   jobs.end());
        auto steps = ReadSteps();
        if (steps.IsErr()) return R::Err(std::move(steps).Error());
        return R::Ok(std::move(list_));
    }

    Result<void, Error> ReadZone() {
        using R = Result<void, Error>;
        list_.time_zone = query_.time_zone;
        if (!list_.time_zone.empty()) return R::Ok();
        PreviewQuery query;
        query.table = "TTZCU";
        query.columns = {"TZONESYS"};
        query.rows = 1;
        auto read = ReadDataPreview(session_, query);
        if (read.IsOk()) {
            const auto rows = ToRows(read.Value());
            if (!rows.empty()) list_.time_zone = rows[0].at("TZONESYS");
        }
        if (read.IsErr()) {
            // Only a table that is missing or forbidden is a reason to go on
            // without: jobs of a run that lost the connection would keep a
            // wrong time for good.
            const int status = read.Error().http_status.value_or(0);
            if (status != 400 && status != 403 && status != 404) {
                return R::Err(std::move(read).Error());
            }
        }
        if (list_.time_zone.empty()) NoConversion("the time zone of the SAP system is not readable");
        return R::Ok();
    }

    void NoConversion(const std::string& why) {
        list_.utc = false;
        list_.warnings.push_back(
            "Job times are in the time zone of the SAP system, not UTC, and the time window is "
            "only accurate to a day: " + why + ".");
    }

    // The SAP codes of those of `words` that are asked for.
    std::vector<std::string> Codes(const std::vector<std::string>& words) const {
        static const std::vector<std::string> usual = {"aborted", "finished", "running"};
        const auto& asked = query_.statuses.empty() ? usual : query_.statuses;
        std::vector<std::string> codes;
        for (const auto& [word, code] : kStatuses) {
            const auto in = [&, w = std::string(word)](const std::vector<std::string>& list) {
                return std::find(list.begin(), list.end(), w) != list.end();
            };
            if (in(words) && in(asked)) codes.emplace_back(code);
        }
        return codes;
    }

    bool IsUtcSystem() const { return list_.time_zone == "UTC"; }

    // Jobs with one of `codes`; with `date`, only those of the time window. The
    // columns are local time, so other zones get a day more on both sides, and
    // InWindow cuts exactly.
    Result<void, Error> ReadSome(const std::vector<std::string>& codes, const std::string& date,
                                 const std::string& time) {
        using R = Result<void, Error>;
        PreviewQuery query;
        query.table = "TBTCO";
        query.columns = {"JOBNAME",  "JOBCOUNT", "STATUS",  "SDLUNAME", "STEPCOUNT",
                         "STRTDATE", "STRTTIME", "ENDDATE", "ENDTIME",  "EXECSERVER"};
        query.rows = kMaxPreviewRows;
        query.one_of = PreviewChoice{"STATUS", codes};
        if (query_.count) query.where.push_back({"JOBCOUNT", *query_.count});
        if (query_.owner) query.where.push_back({"SDLUNAME", Case(*query_.owner, std::toupper)});
        if (query_.name) {
            query.starts_with = PreviewFilter{"JOBNAME", *query_.name};
        }
        if (date.empty()) {
            query.newest_first = {"STRTDATE", "STRTTIME"};
        } else {
            const int margin = list_.utc && IsUtcSystem() ? 0 : 1;
            query.ranges.push_back(
                {date, PreviewCompare::AtLeast, Date(query_.since, -margin)});
            if (query_.until) {
                query.ranges.push_back(
                    {date, PreviewCompare::AtMost, Date(*query_.until, margin)});
            }
            query.newest_first = {date, time};
        }
        // Newest first, so that a small page usually reaches back far enough.
        query.bulk = query_.bulk;
        if (query_.bulk) query.rows = kFirstBulkRows;
        std::vector<Row> rows;
        for (;; query.rows = std::min(query.rows * 8, kMaxBulkPreviewRows)) {
            auto read = Preview(query);
            if (read.IsErr()) return R::Err(std::move(read).Error());
            rows = ToRows(read.Value());
            if (!IsMore(read.Value(), query.rows)) break;
            if (query_.bulk && !date.empty() && ReachesBack(rows.back(), date == "ENDDATE")) break;
            if (!query_.bulk || query.rows == kMaxBulkPreviewRows) {
                list_.truncated = true;
                break;
            }
        }
        for (auto& row : rows) {
            auto job = ToJob(row);
            // '_' in the name is a wildcard of LIKE.
            if (query_.name && job.name.rfind(*query_.name, 0) != 0) continue;
            if (date.empty() || InWindow(job)) list_.jobs.push_back(std::move(job));
        }
        return R::Ok();
    }

    // Whether everything after `row` is older than the window. The order is by
    // local time, which jumps back an hour in autumn: hence the margin.
    bool ReachesBack(Row& row, bool by_end) const {
        const auto job = ToJob(row);
        const auto& time = by_end ? job.ended : job.started;
        return list_.utc && !time.empty() && UtcSeconds(time) < UtcSeconds(query_.since) - 2 * 3600;
    }

    // With SAP converting the times, unless it cannot (an older release).
    Result<DataPreview, Error> Preview(const PreviewQuery& plain) {
        if (list_.utc && !IsUtcSystem()) {
            auto query = plain;
            query.utc = {{"STRTDATE", "STRTTIME", list_.time_zone, "STARTED_UTC"},
                         {"ENDDATE", "ENDTIME", list_.time_zone, "ENDED_UTC"}};
            auto read = ReadDataPreview(session_, query);
            if (read.IsOk() || read.Error().http_status.value_or(0) != 400) return read;
            auto again = ReadDataPreview(session_, plain);
            if (again.IsOk()) NoConversion("this release does not convert them");
            return again;
        }
        return ReadDataPreview(session_, plain);
    }

    JobEntry ToJob(Row& row) const {
        JobEntry job;
        job.name = row["JOBNAME"];
        job.count = row["JOBCOUNT"];
        job.status = StatusWord(row["STATUS"]);
        job.user = row["SDLUNAME"];
        job.steps = std::atoi(row["STEPCOUNT"].c_str());
        job.server = row["EXECSERVER"];
        job.started_local = Local(row["STRTDATE"], row["STRTTIME"]);
        job.ended_local = Local(row["ENDDATE"], row["ENDTIME"]);
        if (list_.utc && IsUtcSystem()) {
            if (!job.started_local.empty()) job.started = job.started_local + "Z";
            if (!job.ended_local.empty()) job.ended = job.ended_local + "Z";
        } else if (list_.utc) {
            job.started = FromSapTimestamp(row["STARTED_UTC"]);
            job.ended = FromSapTimestamp(row["ENDED_UTC"]);
        }
        const auto& from = list_.utc ? job.started : job.started_local;
        const auto& to = list_.utc ? job.ended : job.ended_local;
        if (!from.empty() && !to.empty()) job.seconds = static_cast<long>(std::max<std::int64_t>(0, UtcSeconds(to) - UtcSeconds(from)));
        return job;
    }

    bool InWindow(const JobEntry& job) const {
        if (!list_.utc) return true;  // the query cut to the day; the warning says so
        const auto in = [&](const std::string& time) {
            return !time.empty() && time >= query_.since &&
                   (!query_.until || time <= *query_.until);
        };
        return in(job.started) || in(job.ended);
    }

    // Newest first by the last thing that happened, each job once, at most `max`.
    void Finish() {
        const auto when = [](const JobEntry& j) {
            return std::max(j.started_local, j.ended_local);
        };
        auto& jobs = list_.jobs;
        std::sort(jobs.begin(), jobs.end(), [&](const JobEntry& a, const JobEntry& b) {
            return std::make_tuple(when(a), a.name, a.count) >
                   std::make_tuple(when(b), b.name, b.count);
        });
        jobs.erase(std::unique(jobs.begin(), jobs.end(),
                               [](const JobEntry& a, const JobEntry& b) {
                                   return a.name == b.name && a.count == b.count;
                               }),
                   jobs.end());
        if (jobs.size() > static_cast<std::size_t>(query_.max)) {
            jobs.resize(static_cast<std::size_t>(query_.max));
            list_.truncated = true;
        }
    }

    // The program of each job, from its steps.
    Result<void, Error> ReadSteps() {
        using R = Result<void, Error>;
        bool cut = false;
        std::map<std::pair<std::string, std::string>, std::string> aborted;
        std::map<std::pair<std::string, std::string>, std::pair<int, std::string>> first;
        for (std::size_t at = 0; at < list_.jobs.size(); at += kKeysPerQuery) {
            PreviewQuery query;
            query.table = "TBTCP";
            query.columns = {"JOBNAME", "JOBCOUNT", "STEPCOUNT", "PROGNAME", "STATUS"};
            query.rows = kMaxBulkPreviewRows;
            query.bulk = true;
            PreviewChoice counts{"JOBCOUNT", {}};
            const auto end = std::min(at + kKeysPerQuery, list_.jobs.size());
            for (auto i = at; i < end; ++i) counts.values.push_back(list_.jobs[i].count);
            query.one_of = std::move(counts);
            auto read = ReadDataPreview(session_, query);
            if (read.IsErr()) return R::Err(std::move(read).Error());
            cut = cut || IsMore(read.Value(), query.rows);
            for (auto& row : ToRows(read.Value())) {
                const auto key = std::pair{row["JOBNAME"], row["JOBCOUNT"]};
                const int step = std::atoi(row["STEPCOUNT"].c_str());
                if (row["STATUS"] == "A") aborted[key] = row["PROGNAME"];
                const auto known = first.find(key);
                if (known == first.end() || step < known->second.first) {
                    first[key] = {step, row["PROGNAME"]};
                }
            }
        }
        for (auto& job : list_.jobs) {
            const auto key = std::pair{job.name, job.count};
            if (const auto it = aborted.find(key); it != aborted.end()) {
                job.program = it->second;
            } else if (const auto step = first.find(key); step != first.end()) {
                job.program = step->second.second;
            }
        }
        if (cut) list_.warnings.emplace_back("The programs of some jobs could not all be read.");
        return R::Ok();
    }

    IAdtSession& session_;
    const JobQuery& query_;
    JobList list_;
};

}  // namespace

Result<std::vector<std::string>, Error> ParseJobStatuses(const std::string& text) {
    using R = Result<std::vector<std::string>, Error>;
    std::vector<std::string> statuses;
    std::istringstream words(text);
    for (std::string word; std::getline(words, word, ',');) {
        const auto lower = Case(word, std::tolower);
        const bool known = std::any_of(kStatuses.begin(), kStatuses.end(),
                                       [&](const auto& s) { return lower == s.first; });
        if (!known) {
            statuses.clear();
            break;
        }
        statuses.push_back(lower);
    }
    if (statuses.empty()) {
        std::string all;
        for (const auto& status : kStatuses) all += (all.empty() ? "" : ", ") + std::string(status.first);
        return R::Err(Invalid("--status '" + text + "' is not known; use one or more of " + all));
    }
    return R::Ok(std::move(statuses));
}

Result<JobList, Error> ListJobs(IAdtSession& session, const JobQuery& query) {
    const int most = query.bulk ? kMaxBulkPreviewRows : kMaxPreviewRows;
    if (query.max < 1 || query.max > most) {
        return Result<JobList, Error>::Err(
            Invalid("The maximum must be 1 to " + std::to_string(most)));
    }
    if (!query.name || query.count) return JobReader(session, query).Read();
    // Programs can give a job a name in lower case, but few do.
    auto upper = query;
    upper.name = Case(*query.name, std::toupper);
    auto jobs = JobReader(session, upper).Read();
    if (jobs.IsErr() || !jobs.Value().jobs.empty() || *upper.name == *query.name) return jobs;
    return JobReader(session, query).Read();
}

Result<JobEntry, Error> GetJob(IAdtSession& session, const std::string& name,
                               const std::string& count) {
    using R = Result<JobEntry, Error>;
    JobQuery query;
    query.name = name;
    query.count = count;
    auto jobs = ListJobs(session, query);
    if (jobs.IsErr()) return R::Err(std::move(jobs).Error());
    if (jobs.Value().jobs.empty()) {
        return R::Err(Error{"GetJob", "", std::nullopt,
                            "There is no job " + name + " with the number " + count +
                                "; SAP may have deleted it",
                            std::nullopt, ErrorCategory::NotFound});
    }
    return R::Ok(jobs.Value().jobs.front());
}

nlohmann::json JobToJson(const JobEntry& job) {
    nlohmann::json json = {{"name", job.name},
                           {"count", job.count},
                           {"status", job.status},
                           {"user", job.user},
                           {"program", job.program},
                           {"steps", job.steps},
                           {"server", job.server},
                           {"started", nullptr},
                           {"ended", nullptr},
                           {"started_local", nullptr},
                           {"ended_local", nullptr},
                           {"duration_seconds", nullptr}};
    if (!job.started.empty()) json["started"] = job.started;
    if (!job.ended.empty()) json["ended"] = job.ended;
    if (!job.started_local.empty()) json["started_local"] = job.started_local;
    if (!job.ended_local.empty()) json["ended_local"] = job.ended_local;
    if (job.seconds) json["duration_seconds"] = *job.seconds;
    return json;
}

}  // namespace erpl_adt

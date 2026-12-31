#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>
#include <erpl_adt/workflow/log_events.hpp>

#include <chrono>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace erpl_adt {

// "A4H/001" from /sap/bc/adt/core/http/systeminformation;
// `fallback` where a release does not have it.
[[nodiscard]] Result<std::string, Error> ReadLogSystem(IAdtSession& session,
                                                       const std::string& fallback);

struct LogSourceResult {
    std::string source;
    std::size_t events = 0;
    std::optional<Error> error;         // the source was not read to its end
    bool store_failed = false;          // the error is one of the export file
    bool refused = false;               // SAP answered 403 or 404 for the source itself
    bool interrupted = false;
    std::vector<std::string> warnings;
};

// Reads what is new since the last checkpoint and hands it to `write`, in
// batches, oldest first. The position of a source moves only with a batch that
// was written, so whatever interrupts a run, the next one continues without a
// gap; what it reads twice is recognised by the id. The messages of a log that
// could not be read are asked for again, with growing pauses. What SAP cannot
// give any more becomes an event of its own ("gateway:gap:..."), so that the
// export shows it.
class LogReader {
public:
    using Write =
        std::function<Result<void, Error>(const std::vector<LogEvent>&, const LogCheckpoint&)>;
    using Clock = std::function<std::chrono::system_clock::time_point()>;

    struct Options {
        std::optional<std::string> until;  // UTC
        // SAP writes a log's time before it commits, and servers' clocks differ:
        // read again what is this much older than the position.
        std::chrono::seconds overlap{15 * 60};
        std::function<bool()> interrupted = [] { return false; };
    };

    // `state` must have a checkpoint with a position for every source read.
    LogReader(IAdtSession& session, LogState& state, Write write, Clock now, Options options);

    [[nodiscard]] LogSourceResult Read(const std::string& source);

private:
    struct Batch;
    [[nodiscard]] std::string From(const std::string& source) const;
    [[nodiscard]] bool Commit(LogSourceResult& result, Batch& batch);
    void ReadApp(LogSourceResult& result);
    void ReadJobs(LogSourceResult& result);
    void ReadGateway(LogSourceResult& result);
    void ReadDumps(LogSourceResult& result);
    void ReadJobsByDay(LogSourceResult& result, const std::string& since);
    // `to`: how far the events reach; "" is the time of the last one.
    void WriteAll(LogSourceResult& result, std::vector<LogEvent> events, const std::string& to = "");
    void WriteFeed(LogSourceResult& result, std::vector<LogEvent> events, bool truncated,
                   const std::string& what);

    IAdtSession& session_;
    LogState& state_;
    Write write_;
    Clock now_;
    Options options_;
    std::string time_zone_;  // of the SAP system, for the jobs
};

}  // namespace erpl_adt

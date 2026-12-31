#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/workflow/log_reader.hpp>

#include "../../test/mocks/mock_adt_session.hpp"

#include <algorithm>
#include <string>
#include <vector>

using namespace erpl_adt;
using namespace erpl_adt::testing;

namespace {

using Response = Result<HttpResponse, Error>;

Response Http(int status, const std::string& body) {
    return Response::Ok(HttpResponse{status, {}, body});
}

// The answer to a query of any table: one row per job {name, status, start, end},
// times as "20261231080000". The columns of TTZCU and TBTCP are in it, too.
Response Jobs(const std::vector<std::vector<std::string>>& jobs, int total = -1) {
    const std::vector<std::pair<std::string, std::size_t>> columns = {
        {"JOBNAME", 0}, {"STATUS", 1}, {"STRTDATE", 2}, {"STRTTIME", 2}, {"ENDDATE", 3},
        {"ENDTIME", 3}, {"JOBCOUNT", 9}, {"SDLUNAME", 9}, {"STEPCOUNT", 9}, {"EXECSERVER", 9},
        {"PROGNAME", 9}, {"TZONESYS", 8}};
    std::string xml = "<p:tableData xmlns:p=\"x\"><p:totalRows>" +
                      std::to_string(total < 0 ? static_cast<int>(jobs.size()) : total) +
                      "</p:totalRows>";
    for (const auto& [name, at] : columns) {
        xml += "<p:columns><p:metadata p:name=\"" + name + "\"/><p:dataSet>";
        for (const auto& job : jobs) {
            auto value = at == 9 ? "1" : at == 8 ? "UTC" : job[at];
            if (name.find("DATE") != std::string::npos) value = value.substr(0, 8);
            if (name.find("TIME") != std::string::npos && !value.empty()) value = value.substr(8);
            xml += "<p:data>" + value + "</p:data>";
        }
        xml += "</p:dataSet></p:columns>";
    }
    return Http(200, xml + "</p:tableData>");
}

struct Log {
    std::string number;
    std::string time;  // as SAP keeps it
    int messages;
};

// A page of BALHDR; `total` as SAP reports it.
Response Headers(const std::vector<Log>& logs, int total = -1) {
    const std::vector<std::string> names = {"LOGNUMBER", "TIM_STMP", "OBJECT", "SUBOBJECT",
                                            "EXTNUMBER", "ALUSER", "ALPROG", "ALTCODE",
                                            "MSG_CNT_AL", "MSG_CNT_A", "MSG_CNT_E", "MSG_CNT_W"};
    std::string xml = "<p:tableData xmlns:p=\"x\"><p:totalRows>" +
                      std::to_string(total < 0 ? static_cast<int>(logs.size()) : total) +
                      "</p:totalRows>";
    for (const auto& name : names) {
        xml += "<p:columns><p:metadata p:name=\"" + name + "\"/><p:dataSet>";
        for (const auto& log : logs) {
            const auto count = std::to_string(log.messages);
            xml += "<p:data>" + (name == "LOGNUMBER"    ? log.number
                                 : name == "TIM_STMP"   ? log.time
                                 : name == "MSG_CNT_AL" ? count
                                 : name[0] == 'M'       ? "0"
                                                        : "X") + "</p:data>";
        }
        xml += "</p:dataSet></p:columns>";
    }
    return Http(200, xml + "</p:tableData>");
}

Response Messages(int count) {
    std::string xml = "<a:feed xmlns:a=\"x\">";
    for (int i = 1; i <= count; ++i) {
        xml += "<a:entry><a:title>message " + std::to_string(i) + "</a:title></a:entry>";
    }
    return Http(200, xml + "</a:feed>");
}

// "10:59" -> an entry of the Gateway feed of that time.
std::string Clock(int minutes) {
    const auto two = [](int n) { return (n < 10 ? "0" : "") + std::to_string(n); };
    return two(minutes / 60) + ":" + two(minutes % 60);
}

// The newest `count` errors, one a minute, the newest at `newest` minutes of the day.
Response Gateway(int newest, int count) {
    std::string xml = "<a:feed xmlns:a=\"x\">";
    for (int i = 0; i < count; ++i) {
        const auto minute = std::to_string(newest - i);
        xml += "<a:entry><a:id>FrontendError/" + std::string(32 - minute.size(), '0') + minute +
               "</a:id><a:updated>2026-12-31T" + Clock(newest - i) +
               ":00Z</a:updated><a:title>failed</a:title></a:entry>";
    }
    return Http(200, xml + "</a:feed>");
}

struct Run {
    MockAdtSession mock;
    LogState state;
    std::vector<LogEvent> written;
    int writes = 0;
    bool disk_full = false;
    int fail_after = 99;  // writes

    Run() {
        LogCheckpoint checkpoint;
        checkpoint.system = "A4H/001";
        for (const auto& source : LogSources()) {
            checkpoint.sources[source] = {"2026-12-31T00:00:00Z", "2026-12-31T00:00:00Z", {}};
        }
        state.checkpoint = checkpoint;
    }

    long now = 1798718400;  // 2026-12-31T12:00:00Z

    std::optional<std::string> until;

    LogSourceResult Read(const std::string& source = "app") {
        LogReader::Options options;
        options.until = until;
        LogReader reader(
            mock, state,
            [this](const std::vector<LogEvent>& events, const LogCheckpoint&) {
                if (disk_full || writes == fail_after) {
                    ++writes;
                    return Result<void, Error>::Err(
                        Error{"LogExport", "", std::nullopt, "disk full", std::nullopt,
                              ErrorCategory::Internal});
                }
                ++writes;
                written.insert(written.end(), events.begin(), events.end());
                return Result<void, Error>::Ok();
            },
            [this] { return std::chrono::system_clock::time_point(std::chrono::seconds(now)); },
            options);
        return reader.Read(source);
    }

    std::vector<std::string> Ids() const {
        std::vector<std::string> ids;
        for (const auto& event : written) ids.push_back(event.id);
        return ids;
    }
    const LogPosition& At(const std::string& source = "app") const {
        return state.checkpoint->sources.at(source);
    }
};

using Ids = std::vector<std::string>;

}  // namespace

TEST_CASE("LogReader: a second run adds only what is new", "[workflow][logs]") {
    Run run;
    run.mock.EnqueuePost(Headers({{"07", "20261231080000", 2}}));
    run.mock.EnqueueGet(Messages(2));
    auto result = run.Read();
    CHECK(result.events == 2);
    CHECK_FALSE(result.error);
    CHECK(run.Ids() == Ids{"app:7:1", "app:7:2"});
    CHECK(run.written[0].system == "A4H/001");
    CHECK(run.At().position == "2026-12-31T08:00:00Z");

    // Log 7 again because of the overlap: its messages are not even fetched.
    // Log 6 was saved late, with an older time.
    run.mock.EnqueuePost(Headers({{"06", "20261231075500", 1}, {"07", "20261231080000", 2}}));
    run.mock.EnqueueGet(Messages(1));
    CHECK(run.Read().events == 1);
    CHECK(run.Ids().back() == "app:6:1");
    CHECK(run.mock.GetCallCount() == 2);
    CHECK(run.mock.PostCalls().back().body.find("'20261231074500'") != std::string::npos);

    // Log 7 has grown: only its new message.
    run.mock.EnqueuePost(Headers({{"07", "20261231081000", 3}}));
    run.mock.EnqueueGet(Messages(3));
    CHECK(run.Read().events == 1);
    CHECK(run.Ids().back() == "app:7:3");

    // Nothing new: nothing is written.
    const int writes = run.writes;
    run.mock.EnqueuePost(Headers({{"07", "20261231081000", 3}}));
    CHECK(run.Read().events == 0);
    CHECK(run.writes == writes);
}

TEST_CASE("LogReader: never reads before the start of the export", "[workflow][logs]") {
    Run run;
    run.mock.EnqueuePost(Headers({}));
    CHECK_FALSE(run.Read().error);
    CHECK(run.mock.PostCalls()[0].body.find("'20261231000000'") != std::string::npos);
}

TEST_CASE("LogReader: an interruption leaves no gap", "[workflow][logs]") {
    Run run;
    const std::vector<Log> logs = {{"1", "20261231080000", 1}, {"2", "20261231080100", 1},
                                   {"3", "20261231080200", 1}};
    run.mock.EnqueuePost(Headers(logs));
    run.mock.EnqueueGet(Messages(1));
    run.mock.EnqueueGet(Http(503, ""));
    auto result = run.Read();
    REQUIRE(result.error);
    CHECK(run.Ids() == Ids{"app:1:1"});
    CHECK(run.At().position == "2026-12-31T08:00:00Z");
    CHECK(run.At().retry.empty());

    run.mock.EnqueuePost(Headers(logs));
    run.mock.EnqueueGet(Messages(1));
    run.mock.EnqueueGet(Messages(1));
    CHECK_FALSE(run.Read().error);
    CHECK(run.Ids() == Ids{"app:1:1", "app:2:1", "app:3:1"});
}

TEST_CASE("LogReader: one broken log does not stop the others", "[workflow][logs]") {
    Run run;
    run.mock.EnqueuePost(Headers({{"1", "20261231080000", 1}, {"2", "20261231080100", 1}}));
    run.mock.EnqueueGet(Http(500, "dump"));
    run.mock.EnqueueGet(Messages(1));
    auto result = run.Read();
    CHECK(result.error);
    CHECK(run.Ids() == Ids{"app:2:1"});
    REQUIRE(run.At().retry.size() == 1);
    CHECK(run.At().retry[0].log == "1");
    CHECK(run.At().retry[0].not_before == "2026-12-31T12:01:00Z");

    // Not at once: SAP may write a dump each time.
    run.mock.EnqueuePost(Headers({{"1", "20261231080000", 1}}));
    CHECK(run.Read().error);
    CHECK(run.mock.GetCallCount() == 2);

    // It is tried again, although the position has long passed it.
    run.now += 60;
    run.mock.EnqueuePost(Headers({{"1", "20261231080000", 1}}));
    run.mock.EnqueueGet(Messages(1));
    run.mock.EnqueuePost(Headers({}));
    CHECK_FALSE(run.Read().error);
    CHECK(run.Ids().back() == "app:1:1");
    CHECK(run.At().retry.empty());
}

TEST_CASE("LogReader: without the message service nothing counts as read", "[workflow][logs]") {
    Run run;
    const std::vector<Log> logs = {{"1", "20261231080000", 4}, {"2", "20261231080100", 1}};
    for (const int status : {404, 403}) {
        run.mock.EnqueuePost(Headers(logs));
        run.mock.EnqueueGet(Http(status, "<html>inactive</html>"));
        const auto result = run.Read();
        REQUIRE(result.error);
        CHECK(result.error->hint.value_or("").find("--no-messages") != std::string::npos);
        CHECK(run.written.empty());
        CHECK(run.At().position == "2026-12-31T00:00:00Z");
    }
    // The service is back: everything comes.
    run.mock.EnqueuePost(Headers(logs));
    run.mock.EnqueueGet(Messages(4));
    run.mock.EnqueueGet(Messages(1));
    CHECK_FALSE(run.Read().error);
    CHECK(run.Ids() == Ids{"app:1:1", "app:1:2", "app:1:3", "app:1:4", "app:2:1"});
}

TEST_CASE("LogReader: missing messages are asked for again", "[workflow][logs]") {
    Run run;
    run.mock.EnqueuePost(Headers({{"1", "20261231080000", 4}, {"2", "20261231100000", 1}}));
    run.mock.EnqueueGet(Messages(2));
    run.mock.EnqueueGet(Messages(1));
    CHECK(run.Read().error);
    CHECK(run.Ids() == Ids{"app:1:1", "app:1:2", "app:2:1"});

    // Log 1 is far behind the overlap now, and still not forgotten.
    run.now += 3600;
    run.mock.EnqueuePost(Headers({{"1", "20261231080000", 4}}));
    run.mock.EnqueueGet(Messages(4));
    run.mock.EnqueuePost(Headers({{"2", "20261231100000", 1}}));
    CHECK_FALSE(run.Read().error);
    CHECK(run.Ids() == Ids{"app:1:1", "app:1:2", "app:2:1", "app:1:3", "app:1:4"});
}

TEST_CASE("LogReader: a log that never answers does not stop the others", "[workflow][logs]") {
    Run run;
    const auto timeout = [] {
        return Response::Err(Error{"Get", "", std::nullopt, "timed out", std::nullopt,
                                   ErrorCategory::Timeout});
    };
    run.mock.EnqueuePost(Headers({{"1", "20261231080000", 9}, {"2", "20261231080100", 1}}));
    run.mock.EnqueueGet(timeout());
    run.mock.EnqueueGet(Messages(1));
    CHECK(run.Read().error);
    CHECK(run.Ids() == Ids{"app:2:1"});
}

TEST_CASE("LogReader: what SAP cannot list any more is a visible gap", "[workflow][logs]") {
    Run run;
    // 01:00 was read; since then more than the feed can hold.
    run.state.checkpoint->sources["gateway"].position = "2026-12-31T01:00:00Z";
    for (int i = 0; i < 9; ++i) run.mock.EnqueueGet(Gateway(1200, 1000));
    run.now += 24 * 3600;
    const auto result = run.Read("gateway");
    REQUIRE(result.error);
    REQUIRE(run.written.size() > 900);
    const auto gap = std::find_if(run.written.begin(), run.written.end(), [](const auto& event) {
        return event.id.find(":gap:") != std::string::npos;
    });
    REQUIRE(gap != run.written.end());
    CHECK(gap->severity == "warning");
    CHECK(gap->source == "gateway");
    CHECK(gap->text.find("2026-12-31T01:00:00Z") != std::string::npos);
}

TEST_CASE("LogReader: --no-messages, and a log without any", "[workflow][logs]") {
    Run run;
    run.state.checkpoint->messages = false;
    run.mock.EnqueuePost(Headers({{"1", "20261231080000", 4}, {"2", "20261231080100", 0}}));
    CHECK_FALSE(run.Read().error);
    CHECK(run.Ids() == Ids{"app:1:4", "app:2:0"});
    CHECK(run.mock.GetCallCount() == 0);
    run.mock.EnqueuePost(Headers({{"1", "20261231080000", 4}, {"2", "20261231080100", 0}}));
    CHECK(run.Read().events == 0);
}

TEST_CASE("LogReader: a page that ends inside one second", "[workflow][logs]") {
    Run run;
    run.mock.EnqueuePost(Headers({{"1", "20261231080000", 0}, {"2", "20261231080100", 0}}, 3));
    run.mock.EnqueuePost(Headers({{"2", "20261231080100", 0}, {"3", "20261231080100", 0}}));
    CHECK_FALSE(run.Read().error);
    CHECK(run.Ids() == Ids{"app:1:0", "app:2:0", "app:3:0"});
    CHECK(run.mock.PostCalls()[1].body.find("'20261231080100'") != std::string::npos);
}

TEST_CASE("LogReader: a time in the future does not move the position there", "[workflow][logs]") {
    Run run;
    run.mock.EnqueuePost(Headers({{"1", "20271231080000", 0}}));
    CHECK(run.Read().events == 1);
    CHECK(run.At().position == "2026-12-31T12:00:00Z");
}

TEST_CASE("LogReader: what was not written is not taken as written", "[workflow][logs]") {
    Run run;
    run.disk_full = true;
    run.mock.EnqueuePost(Headers({{"1", "20261231080000", 0}}));
    const auto result = run.Read();
    CHECK(result.store_failed);
    CHECK(result.events == 0);
    CHECK(run.state.app_messages.empty());
    CHECK(run.At().position == "2026-12-31T00:00:00Z");
}

TEST_CASE("LogReader: a log that can never be read becomes a visible gap", "[workflow][logs]") {
    Run run;
    const std::vector<Log> logs = {{"1", "20261231080000", 3}};
    for (int i = 0; i < 5; ++i) {
        if (i > 0) run.mock.EnqueuePost(Headers(logs));  // the header, for the retry
        if (i == 0) run.mock.EnqueuePost(Headers(logs));
        run.mock.EnqueueGet(Http(500, "dump"));
        if (i > 0) run.mock.EnqueuePost(Headers(logs));
        const auto result = run.Read();
        REQUIRE(result.error);
        CHECK(result.error->category == ErrorCategory::Incomplete);
        // "Nothing is lost" is true until the last try.
        CHECK((result.error->hint.value_or("").find("Nothing is lost") != std::string::npos) ==
              (i < 4));
        run.now += 3600;
    }
    CHECK(run.Ids() == Ids{"app:1:1-3"});
    CHECK(run.written[0].details["messages"] == "unavailable");
    CHECK(run.written[0].details["gap"] == true);
    CHECK(run.At().retry.empty());
    CHECK(run.mock.GetCallCount() == 5);

    // That is known now; and when the log grows, there is a new attempt.
    run.mock.EnqueuePost(Headers(logs));
    CHECK_FALSE(run.Read().error);
    CHECK(run.mock.GetCallCount() == 5);
    run.mock.EnqueuePost(Headers({{"1", "20261231110000", 4}}));
    run.mock.EnqueueGet(Messages(4));
    CHECK_FALSE(run.Read().error);
    CHECK(run.Ids() == Ids{"app:1:1-3", "app:1:1", "app:1:2", "app:1:3", "app:1:4"});
}

TEST_CASE("LogReader: a large log is written in parts and continued", "[workflow][logs]") {
    Run run;
    run.mock.EnqueuePost(Headers({{"1", "20261231080000", 12000}}));
    run.mock.EnqueueGet(Messages(12000));
    CHECK(run.Read().events == 12000);
    CHECK(run.writes == 3);

    Run broken;
    broken.fail_after = 1;
    broken.mock.EnqueuePost(Headers({{"1", "20261231080000", 12000}}));
    broken.mock.EnqueueGet(Messages(12000));
    CHECK(broken.Read().store_failed);
    CHECK(broken.written.size() == 5000);
    CHECK(broken.At().position == "2026-12-31T00:00:00Z");
    broken.fail_after = 99;
    broken.mock.EnqueuePost(Headers({{"1", "20261231080000", 12000}}));
    broken.mock.EnqueueGet(Messages(12000));
    CHECK(broken.Read().events == 7000);
    CHECK(broken.written.back().id == "app:1:12000");
    CHECK(broken.written.size() == 12000);
}

TEST_CASE("LogReader: a log that needs no retry any more is not kept", "[workflow][logs]") {
    Run run;
    run.mock.EnqueuePost(Headers({{"1", "20261231080000", 4}}));
    run.mock.EnqueueGet(Messages(2));
    CHECK(run.Read().error);
    run.now += 60;
    // SAP corrected the count: there never were more.
    run.mock.EnqueuePost(Headers({{"1", "20261231080000", 2}}));
    run.mock.EnqueuePost(Headers({{"1", "20261231080000", 2}}));
    CHECK_FALSE(run.Read().error);
    CHECK(run.At().retry.empty());
}

TEST_CASE("LogReader: a failed write forgets no other log", "[workflow][logs]") {
    Run run;
    const std::vector<Log> logs = {{"1", "20261231080000", 1}, {"2", "20261231080100", 6000}};
    run.mock.EnqueuePost(Headers(logs));
    run.mock.EnqueueGet(Http(500, "dump"));
    run.mock.EnqueueGet(Http(500, "dump"));
    CHECK(run.Read().error);
    REQUIRE(run.At().retry.size() == 2);

    // Both come now, but the file is busy in the middle of it.
    run.now += 60;
    run.fail_after = run.writes;
    run.mock.EnqueuePost(Headers({logs[0]}));
    run.mock.EnqueueGet(Messages(1));
    run.mock.EnqueuePost(Headers({logs[1]}));
    run.mock.EnqueueGet(Messages(6000));
    CHECK(run.Read().store_failed);
    CHECK(run.written.empty());
    CHECK(run.At().retry.size() == 2);
}

TEST_CASE("LogReader: a missing route is not a deleted log", "[workflow][logs]") {
    Run run;
    run.mock.EnqueuePost(Headers({{"1", "20261231080000", 1}}));
    run.mock.EnqueueGet(Http(500, "dump"));
    CHECK(run.Read().error);
    run.now += 60;
    for (int i = 0; i < 4; ++i) run.mock.EnqueuePost(Http(404, "<html>restarting</html>"));
    CHECK(run.Read().error);
    CHECK(run.written.empty());
    CHECK(run.At().retry.size() == 1);
}

TEST_CASE("LogReader: --until is also the end of the position", "[workflow][logs]") {
    Run run;
    run.now += 5 * 86400;
    run.until = "2026-12-31T23:59:59Z";
    // Started in the window, ended two days after it.
    const auto job = Jobs({{"LONG", "F", "20261231100000", "20270102100000"}});
    for (int i = 0; i < 4; ++i) run.mock.EnqueuePost(job);
    const auto result = run.Read("jobs");
    INFO(result.error.value_or(Error{}).message);
    CHECK(run.Ids().size() == 1);
    CHECK(run.At("jobs").position == "2026-12-31T23:59:59Z");
}

TEST_CASE("LogReader: more jobs than one answer holds are read day by day", "[workflow][logs]") {
    Run run;
    run.now += 86400;  // 2027-01-01T12:00
    const std::vector<std::string> first = {"A", "F", "20261231100000", "20261231110000"};
    const std::vector<std::string> second = {"B", "F", "20270101100000", "20270101110000"};
    const std::vector<std::string> running = {"C", "R", "20261231090000", ""};
    const auto one = [&](const std::vector<std::string>& job, int total = -1) {
        run.mock.EnqueuePost(Jobs({job}, total));
    };
    one(first);  // the time zone
    for (int i = 0; i < 5; ++i) {  // the page grows until it cannot
        one(second, 30000);
        if (i == 4) break;
    }
    run.mock.EnqueuePost(Jobs({running}));
    one(first);  // steps
    // The first day by end and start, its steps; the second by end, running, steps.
    one(first); one(first); one(first);
    one(second); one(running); one(second);
    const auto result = run.Read("jobs");
    INFO(result.error.value_or(Error{}).message);
    std::string ids;
    for (const auto& id : run.Ids()) ids += id + " ";
    INFO(ids << run.mock.PostCallCount());
    CHECK(ids.find("jobs:A:") != std::string::npos);
    CHECK(ids.find("jobs:B:") != std::string::npos);
    CHECK(ids.find("jobs:C:") != std::string::npos);
}

TEST_CASE("LogReader: messages that never come are not promised", "[workflow][logs]") {
    Run run;
    const std::vector<Log> logs = {{"1", "20261231080000", 4}};
    std::string hint;
    for (int i = 0; i < 5; ++i) {
        run.mock.EnqueuePost(Headers(logs));
        run.mock.EnqueueGet(Messages(2));
        if (i > 0) run.mock.EnqueuePost(Headers(logs));
        const auto result = run.Read();
        REQUIRE(result.error);
        CHECK(result.error->category == ErrorCategory::Incomplete);
        hint = result.error->hint.value_or("");
        CHECK((hint.find("Nothing is lost") != std::string::npos) == (i < 4));
        run.now += 3600;
    }
    CHECK(run.Ids() == Ids{"app:1:1", "app:1:2", "app:1:3-4"});
    CHECK(hint.find("cannot be read any more") != std::string::npos);
}

TEST_CASE("LogReader: a log deleted before it was read is told once", "[workflow][logs]") {
    Run run;
    run.mock.EnqueuePost(Headers({{"1", "20261231080000", 1}}));
    run.mock.EnqueueGet(Http(500, "dump"));
    CHECK(run.Read().error);
    run.now += 60;
    run.mock.EnqueuePost(Headers({}));
    run.mock.EnqueuePost(Headers({}));
    const auto result = run.Read();
    REQUIRE(result.error);
    CHECK(result.error->category == ErrorCategory::Incomplete);
    CHECK(run.Ids() == Ids{"app:gap:log-1"});
    CHECK(run.At().retry.empty());
    run.mock.EnqueuePost(Headers({}));
    CHECK_FALSE(run.Read().error);
    CHECK(run.written.size() == 1);
}

TEST_CASE("LogReader: a connection that breaks is no incomplete log", "[workflow][logs]") {
    Run run;
    run.mock.EnqueuePost(Headers({{"1", "20261231080000", 1}}));
    run.mock.EnqueueGet(Http(503, "restarting"));
    const auto result = run.Read();
    REQUIRE(result.error);
    CHECK(result.error->category != ErrorCategory::Incomplete);
    CHECK(run.At().retry.empty());
}

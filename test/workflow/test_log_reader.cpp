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

struct Run {
    MockAdtSession mock;
    LogState state;
    std::vector<LogEvent> written;
    int writes = 0;
    bool disk_full = false;

    Run() {
        LogCheckpoint checkpoint;
        checkpoint.system = "A4H/001";
        checkpoint.sources["app"] = {"2026-12-31T00:00:00Z", "2026-12-31T00:00:00Z", {}};
        state.checkpoint = checkpoint;
    }

    LogSourceResult Read() {
        LogReader reader(
            mock, state,
            [this](const std::vector<LogEvent>& events, const LogCheckpoint&) {
                if (disk_full) {
                    return Result<void, Error>::Err(
                        Error{"LogExport", "", std::nullopt, "disk full", std::nullopt,
                              ErrorCategory::Internal});
                }
                ++writes;
                written.insert(written.end(), events.begin(), events.end());
                return Result<void, Error>::Ok();
            },
            // 2026-12-31T12:00:00Z
            [] { return std::chrono::system_clock::time_point(std::chrono::seconds(1798718400)); },
            {});
        return reader.Read("app");
    }

    std::vector<std::string> Ids() const {
        std::vector<std::string> ids;
        for (const auto& event : written) ids.push_back(event.id);
        return ids;
    }
    const LogPosition& At() const { return state.checkpoint->sources.at("app"); }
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
    CHECK(run.At().open.empty());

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
    CHECK(run.At().open == std::vector<std::string>{"1"});

    // It is tried again, although the position has long passed it.
    run.mock.EnqueuePost(Headers({{"1", "20261231080000", 1}}));
    run.mock.EnqueueGet(Messages(1));
    run.mock.EnqueuePost(Headers({}));
    CHECK_FALSE(run.Read().error);
    CHECK(run.Ids().back() == "app:1:1");
    CHECK(run.At().open.empty());
}

TEST_CASE("LogReader: without the message service, headers that say so", "[workflow][logs]") {
    Run run;
    run.mock.EnqueuePost(Headers({{"1", "20261231080000", 4}, {"2", "20261231080100", 1}}));
    run.mock.EnqueueGet(Http(404, "<html>inactive</html>"));
    const auto result = run.Read();
    CHECK(result.error);
    CHECK(result.warnings.size() == 1);
    CHECK(run.Ids() == Ids{"app:1:4", "app:2:1"});
    CHECK(run.written[0].details["messages"] == "unavailable");
    CHECK(run.mock.GetCallCount() == 1);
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

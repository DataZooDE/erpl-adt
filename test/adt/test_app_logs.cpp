#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/app_logs.hpp>
#include <erpl_adt/adt/log_time.hpp>

#include "../../test/mocks/mock_adt_session.hpp"

#include <chrono>
#include <fstream>
#include <sstream>
#include <string>

using namespace erpl_adt;
using namespace erpl_adt::testing;

// Fixtures captured on A4H, 2026-12-31.
namespace {

std::string Fixture(const std::string& name) {
    std::string here = __FILE__;
    here = here.substr(0, here.find_last_of("/\\"));
    std::ifstream in(here.substr(0, here.find_last_of("/\\")) + "/testdata/logs/" + name);
    REQUIRE(in.good());
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

Result<HttpResponse, Error> Http(int status, const std::string& body) {
    return Result<HttpResponse, Error>::Ok(HttpResponse{status, {}, body});
}


// 2026-12-31T12:00:00Z
const auto kNow = std::chrono::system_clock::time_point(std::chrono::seconds(1798718400));

AppLogQuery Query(LogSeverity severity = LogSeverity::All) {
    AppLogQuery query;
    query.severity = severity;
    query.since = "2026-12-31T08:00:00Z";
    return query;
}

}  // namespace

TEST_CASE("ParseLogTime: dates, times and ages", "[adt][logs]") {
    const auto since = [](const char* text) {
        auto r = ParseLogTime(text, LogBound::Since, kNow);
        return r.IsOk() ? r.Value() : r.Error().message;
    };
    CHECK(since("15m") == "2026-12-31T11:45:00Z");
    CHECK(since("2h") == "2026-12-31T10:00:00Z");
    CHECK(since("1d") == "2026-12-30T12:00:00Z");
    CHECK(since("2026-12-30") == "2026-12-30T00:00:00Z");
    CHECK(since("2026-12-30T08:15") == "2026-12-30T08:15:00Z");
    CHECK(ParseLogTime("2026-12-30", LogBound::Until, kNow).Value() == "2026-12-30T23:59:59Z");
    CHECK(ParseLogTime("2026-12-30T08:15", LogBound::Until, kNow).Value() ==
          "2026-12-30T08:15:00Z");
    for (const auto* bad : {"", "h", "2w", "-2h", "99999999d", "yesterday", "2026-02-30"}) {
        INFO(bad);
        const auto wrong = ParseLogTime(bad, LogBound::Until, kNow);
        REQUIRE(wrong.IsErr());
        CHECK(wrong.Error().message.find("--until '" + std::string(bad) + "'") == 0);
    }
    CHECK(ToSapTimestamp("2026-12-31T08:00:00Z") == "20261231080000");
    CHECK(FromSapTimestamp("20261231080000 ") == "2026-12-31T08:00:00Z");
    CHECK(FromSapTimestamp("00000000000000").empty());
    CHECK(FromSapTimestamp("").empty());
}

TEST_CASE("ListAppLogs: reads the headers SAP sends", "[adt][logs]") {
    MockAdtSession mock;
    mock.EnqueuePost(Http(200, Fixture("balhdr_errors.xml")));
    auto query = Query();
    query.object = "/iwfnd/";
    query.owner = "developer";
    query.external_id = "Mixed Case";
    const auto list = ListAppLogs(mock, query);
    REQUIRE(list.IsOk());
    REQUIRE(list.Value().logs.size() == 2);
    const auto& log = list.Value().logs[0];
    CHECK(log.number == "00000000000000028537");
    CHECK(log.time == "2026-12-31T09:17:39Z");
    CHECK(log.object == "/IWFND/");
    CHECK(log.subobject == "RUNTIM");
    CHECK(log.external_id == "No request ID has been provided");
    CHECK(log.user == "DEVELOPER");
    CHECK(log.message_count == 2);
    CHECK(log.error_count == 2);
    CHECK(log.warning_count == 0);

    const auto& sql = mock.PostCalls().at(0).body;
    CHECK(sql.find("OBJECT =\n'/IWFND/'") != std::string::npos);
    CHECK(sql.find("ALUSER =\n'DEVELOPER'") != std::string::npos);
    CHECK(sql.find("EXTNUMBER =\n'Mixed Case'") != std::string::npos);
    CHECK(sql.find("TIM_STMP >=\n'20261231080000'") != std::string::npos);
}

TEST_CASE("ListAppLogs: a severity asks for each counter once and merges", "[adt][logs]") {
    MockAdtSession mock;
    const auto page = Fixture("balhdr_errors.xml");
    mock.EnqueuePost(Http(200, page));
    mock.EnqueuePost(Http(200, page));  // the same logs also have aborts
    const auto list = ListAppLogs(mock, Query(LogSeverity::Error));
    REQUIRE(list.IsOk());
    CHECK(list.Value().logs.size() == 2);
    REQUIRE(mock.PostCallCount() == 2);
    CHECK(mock.PostCalls()[0].body.find("MSG_CNT_E <>") != std::string::npos);
    CHECK(mock.PostCalls()[1].body.find("MSG_CNT_A <>") != std::string::npos);

    // One counter that cannot be read: no list that looks complete.
    mock.EnqueuePost(Http(200, page));
    mock.EnqueuePost(Http(500, ""));
    CHECK(ListAppLogs(mock, Query(LogSeverity::Error)).IsErr());
}

TEST_CASE("ListAppLogs: says when there are more", "[adt][logs]") {
    MockAdtSession mock;
    const auto page = Fixture("balhdr_errors.xml");
    const auto total = page.find("totalRows>") + 10;
    const auto end = page.find('<', total);
    const auto with_total = [&](const std::string& n) {
        return page.substr(0, total) + n + page.substr(end);
    };
    mock.EnqueuePost(Http(200, with_total("2")));
    CHECK_FALSE(ListAppLogs(mock, Query()).Value().truncated);
    mock.EnqueuePost(Http(200, with_total("7")));
    CHECK(ListAppLogs(mock, Query()).Value().truncated);
    mock.EnqueuePost(Http(200, with_total("2")));
    auto one = Query();
    one.max = 1;
    const auto cut = ListAppLogs(mock, one);
    CHECK(cut.Value().truncated);
    CHECK(cut.Value().logs.size() == 1);
}

TEST_CASE("GetAppLogMessages: texts and severities in order", "[adt][logs]") {
    MockAdtSession mock;
    mock.EnqueueGet(Http(200, Fixture("messages.xml")));
    const auto read = GetAppLogMessages(mock, "28537");
    REQUIRE(read.IsOk());
    REQUIRE(read.Value().size() == 2);
    CHECK(read.Value()[0].severity == "error");
    CHECK(read.Value()[0].text ==
          "Exception of type /IWBEP/CX_V4_ACCESS_CHECK has occurred. See details for more "
          "information");
    CHECK(mock.GetCalls()[0].path ==
          "/sap/bw/modeling/repo/is/applicationlog/00000000000000028537");

    mock.EnqueueGet(Http(200, Fixture("messages_unknown.xml")));
    CHECK(GetAppLogMessages(mock, "9").Value().empty());
    mock.EnqueueGet(Http(200, "no xml"));
    CHECK(GetAppLogMessages(mock, "9").IsErr());
}

TEST_CASE("GetAppLogHeader: an unknown number is not found", "[adt][logs]") {
    MockAdtSession mock;
    // The answer for no rows: the columns with empty data sets.
    auto none = Fixture("balhdr_errors.xml");
    for (auto at = none.find("<dataPreview:dataSet>"); at != std::string::npos;
         at = none.find("<dataPreview:dataSet>", at + 1)) {
        const auto close = none.find("</dataPreview:dataSet>", at);
        none.erase(at + 21, close - at - 21);
    }
    mock.EnqueuePost(Http(200, none));
    const auto missing = GetAppLogHeader(mock, "9");
    REQUIRE(missing.IsErr());
    CHECK(missing.Error().category == ErrorCategory::NotFound);
    for (const auto* bad : {"", "12a", "123456789012345678901", "1' OR '1'='1"}) {
        const auto wrong = GetAppLogHeader(mock, bad);
        REQUIRE(wrong.IsErr());
        CHECK(wrong.Error().category == ErrorCategory::Validation);
    }
    CHECK(mock.PostCallCount() == 1);
}

TEST_CASE("GetAppLogMessages: a free text is put together again", "[adt][logs]") {
    // SAP keeps a free text in four parts of 50 characters and this service
    // joins them with blanks (T100 BL 001 is "& & & &"); unused parts leave
    // trailing blanks. Measured on A4H.
    const auto read = [](const std::string& title) {
        MockAdtSession mock;
        mock.EnqueueGet(Http(200, "<a:feed xmlns:a=\"x\"><a:entry><a:title>" + title +
                                      "</a:title></a:entry></a:feed>"));
        const auto messages = GetAppLogMessages(mock, "1");
        REQUIRE(messages.IsOk());
        return messages.Value().at(0).text;
    };
    CHECK(read("300 orders read   ") == "300 orders read");
    CHECK(read("Order 4711 rejected: customer 0000100042 is blocke d  ") ==
          "Order 4711 rejected: customer 0000100042 is blocked");
    // The 50th character is a blank: SAP drops it, and the join puts it back.
    const std::string words = "aaaaaaaaa bbbbbbbbb ccccccccc ddddddddd eeeeeeeee";  // 49
    CHECK(read(words + " next part  ") == words + " next part");
    // The next part starts with a blank.
    const std::string fifty(50, 'x');
    CHECK(read(fifty + "  and more  ") == fifty + " and more");
    // Four parts; characters are counted, not bytes.
    std::string umlauts;
    for (int i = 0; i < 50; ++i) umlauts += "\xC3\xBC";
    CHECK(read(umlauts + " " + fifty + " " + fifty + " end") == umlauts + fifty + fifty + "end");
    // Ordinary messages keep a blank that happens to be the 51st character.
    CHECK(read(fifty + " is a normal message") == fifty + " is a normal message");
    CHECK(read(fifty + fifty + " ") == fifty + fifty);
}

#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/background_jobs.hpp>

#include "../../test/mocks/mock_adt_session.hpp"

#include <string>
#include <vector>

using namespace erpl_adt;
using namespace erpl_adt::testing;

namespace {

using Table = std::vector<std::vector<std::string>>;  // one per column: name, values

// The shape of the data preview (see test_data_preview.cpp for a captured one).
Result<HttpResponse, Error> Page(const Table& columns) {
    std::string xml = "<p:tableData xmlns:p=\"x\"><p:totalRows>" +
                      std::to_string(columns[0].size() - 1) + "</p:totalRows>";
    for (const auto& column : columns) {
        xml += "<p:columns><p:metadata p:name=\"" + column[0] + "\"/><p:dataSet>";
        for (std::size_t i = 1; i < column.size(); ++i) xml += "<p:data>" + column[i] + "</p:data>";
        xml += "</p:dataSet></p:columns>";
    }
    return Result<HttpResponse, Error>::Ok(HttpResponse{200, {}, xml + "</p:tableData>"});
}

Table Job(const std::string& count, const std::string& status, const std::string& start,
          const std::string& end, const std::string& end_utc = "") {
    const auto half = [](const std::string& t, std::size_t at, std::size_t n) {
        return t.empty() ? "" : t.substr(at, n);
    };
    return {{"JOBNAME", "ORDER_IMPORT"}, {"JOBCOUNT", count}, {"STATUS", status},
            {"SDLUNAME", "BATCH"}, {"STEPCOUNT", "1 "},
            {"STRTDATE", half(start, 0, 8)}, {"STRTTIME", half(start, 8, 6)},
            {"ENDDATE", half(end, 0, 8)}, {"ENDTIME", half(end, 8, 6)}, {"EXECSERVER", "srv"},
            {"STARTED_UTC", ""}, {"ENDED_UTC", end_utc}};
}

Table Steps(const std::string& count) {
    return {{"JOBNAME", "ORDER_IMPORT", "ORDER_IMPORT", "OTHER"}, {"JOBCOUNT", count, count, count},
            {"STEPCOUNT", "2 ", "1 ", "1 "}, {"PROGNAME", "ZIMPORT", "ZPREPARE", "ZNO"},
            {"STATUS", "A", "F", "F"}};
}

JobQuery Query() {
    JobQuery query;
    query.since = "2026-12-31T08:00:00Z";
    query.name = "order_import";
    query.statuses = {"aborted"};
    query.until = "2026-12-31T12:00:00Z";
    return query;
}

}  // namespace

TEST_CASE("ParseJobStatuses: words, and the known ones in the error", "[adt][logs]") {
    CHECK(ParseJobStatuses("Aborted,running").Value() ==
          std::vector<std::string>{"aborted", "running"});
    for (const auto* bad : {"", "abort", "aborted,A"}) {
        const auto wrong = ParseJobStatuses(bad);
        REQUIRE(wrong.IsErr());
        CHECK(wrong.Error().message.find("aborted, finished, running, ready") !=
              std::string::npos);
    }
}

TEST_CASE("ListJobs: one job found by its end and its start is one job", "[adt][logs]") {
    MockAdtSession mock;
    mock.EnqueuePost(Page({{"TZONESYS", "UTC"}}));
    // Started the day before, aborted in the window.
    mock.EnqueuePost(Page(Job("1", "A", "20261230230000", "20261231090130")));
    mock.EnqueuePost(Page(Job("1", "A", "20261230230000", "20261231090130")));
    mock.EnqueuePost(Page(Steps("1")));
    const auto list = ListJobs(mock, Query());
    REQUIRE(list.IsOk());
    REQUIRE(list.Value().jobs.size() == 1);
    const auto& job = list.Value().jobs[0];
    CHECK(job.status == "aborted");
    CHECK(job.program == "ZIMPORT");  // the step that aborted, not the first
    CHECK(job.started == "2026-12-30T23:00:00Z");
    CHECK(job.ended == "2026-12-31T09:01:30Z");
    CHECK(job.seconds == 36090);
    CHECK(list.Value().warnings.empty());

    const auto& sql = mock.PostCalls().at(1).body;
    CHECK(sql.find("ENDDATE >=\n'20261231'") != std::string::npos);
    CHECK(sql.find("JOBNAME LIKE\n'ORDER_IMPORT%'") != std::string::npos);
    CHECK(sql.find("dats_tims") == std::string::npos);  // a UTC system needs none
}

TEST_CASE("ListJobs: a system in another time zone", "[adt][logs]") {
    MockAdtSession mock;
    mock.EnqueuePost(Page({{"TZONESYS", "CET"}}));
    // 08:30 in Berlin is 07:30 UTC: before the window, though 08:30 looks inside.
    mock.EnqueuePost(Page(Job("1", "A", "", "20261231083000", "20261231073000")));
    mock.EnqueuePost(Page(Job("2", "A", "", "20261231093000", "20261231083000")));
    mock.EnqueuePost(Page(Steps("2")));
    const auto list = ListJobs(mock, Query());
    REQUIRE(list.IsOk());
    REQUIRE(list.Value().jobs.size() == 1);
    CHECK(list.Value().jobs[0].count == "2");
    CHECK(list.Value().jobs[0].ended == "2026-12-31T08:30:00Z");
    CHECK(list.Value().jobs[0].ended_local == "2026-12-31T09:30:00");
    const auto& sql = mock.PostCalls().at(1).body;
    CHECK(sql.find("ENDDATE >=\n'20261230'") != std::string::npos);  // a day of margin
    CHECK(sql.find("tzone = CAST(\n'CET'") != std::string::npos);
    CHECK(sql.find("set_to_null") != std::string::npos);
}

TEST_CASE("ListJobs: a release that cannot convert says so", "[adt][logs]") {
    MockAdtSession mock;
    mock.EnqueuePost(Page({{"TZONESYS", "CET"}}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(HttpResponse{400, {}, "syntax"}));
    mock.EnqueuePost(Page(Job("1", "A", "20261231080000", "20261231083000")));
    mock.EnqueuePost(Page(Job("1", "A", "20261231080000", "20261231083000")));
    mock.EnqueuePost(Page(Steps("1")));
    const auto list = ListJobs(mock, Query());
    REQUIRE(list.IsOk());
    CHECK_FALSE(list.Value().utc);
    CHECK(list.Value().warnings.size() == 1);
    REQUIRE(list.Value().jobs.size() == 1);
    CHECK(list.Value().jobs[0].ended.empty());
    CHECK(list.Value().jobs[0].ended_local == "2026-12-31T08:30:00");
    CHECK(list.Value().jobs[0].seconds == 1800);
}

TEST_CASE("GetJob: the name keeps its case", "[adt][logs]") {
    MockAdtSession mock;
    mock.EnqueuePost(Page({{"TZONESYS", "UTC"}}));
    auto job = Job("1", "F", "20261230230000", "20261231090130");
    job[0][1] = "Daily Billing";
    mock.EnqueuePost(Page(job));
    auto steps = Steps("1");
    mock.EnqueuePost(Page(steps));
    const auto found = GetJob(mock, "Daily Billing", "1");
    REQUIRE(found.IsOk());
    CHECK(found.Value().name == "Daily Billing");
    CHECK(mock.PostCalls()[1].body.find("Daily Billing") != std::string::npos);
}

TEST_CASE("ListJobs: a lost connection is not a missing time zone", "[adt][logs]") {
    for (const int status : {401, 500, 503}) {
        MockAdtSession mock;
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok(HttpResponse{status, {}, ""}));
        CHECK(ListJobs(mock, Query()).IsErr());
        CHECK(mock.PostCallCount() == 1);
    }
}

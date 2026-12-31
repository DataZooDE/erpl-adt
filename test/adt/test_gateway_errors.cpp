#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/gateway_errors.hpp>

#include "../../test/mocks/mock_adt_session.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>

using namespace erpl_adt;
using namespace erpl_adt::testing;

// Captured on A4H, 2026-12-31 (without SAP's source code extract).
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

std::string Entries(int count, const std::string& time) {
    std::string xml;
    for (int i = 0; i < count; ++i) {
        xml += "<a:entry><a:id>FrontendError/" + std::string(32, 'A') + "</a:id><a:updated>" + time +
               "</a:updated></a:entry>";
    }
    return xml;
}

std::string Feed(const std::string& entries) {
    return "<a:feed xmlns:a=\"x\">" + entries + "</a:feed>";
}

GatewayErrorQuery Since(const std::string& time) {
    GatewayErrorQuery query;
    query.since = time;
    return query;
}

constexpr const char* kV2 = "0242AC1100021FE281A22F5334388069";

}  // namespace

TEST_CASE("ListGatewayErrors: reads the entries SAP sends", "[adt][logs]") {
    MockAdtSession mock;
    mock.EnqueueGet(Http(200, Fixture("gateway_errors.xml")));
    auto query = Since("2026-12-31T00:00:00Z");
    query.owner = "developer";
    const auto list = ListGatewayErrors(mock, query);
    REQUIRE(list.IsOk());
    REQUIRE(list.Value().errors.size() == 3);
    CHECK_FALSE(list.Value().truncated);
    const auto& v2 = list.Value().errors[1];
    CHECK(v2.id == kV2);
    CHECK(v2.type == "FrontendError");
    CHECK(v2.user == "DEVELOPER");
    CHECK(v2.time == "2026-12-31T11:58:23Z");
    CHECK(v2.text ==
          "No service found for namespace '', name 'ZORDER_APP_19258', version '0001'");
    CHECK(v2.request_uri == "/sap/opu/odata/sap/ZORDER_APP_19258/$metadata");
    const auto& client = list.Value().errors[2];
    CHECK(client.type == "ClientError");
    CHECK(client.request_uri.empty());
    CHECK(mock.GetCalls()[0].path ==
          "/sap/bc/adt/gw/errorlog?$top=51&$query=and%28equals%28username%2cDEVELOPER%29%29");
}

TEST_CASE("ListGatewayErrors: the time window is ours, the feed ignores it", "[adt][logs]") {
    MockAdtSession mock;
    mock.EnqueueGet(Http(200, Fixture("gateway_errors.xml")));
    auto query = Since("2026-12-31T08:00:00Z");
    query.until = "2026-12-31T09:00:00Z";
    CHECK(ListGatewayErrors(mock, query).Value().errors.size() == 1);

    // A full page that does not reach back to --since: ask for more.
    query.max = 1;
    mock.EnqueueGet(Http(200, Feed(Entries(2, "2026-12-31T10:00:00Z"))));
    mock.EnqueueGet(Http(200, Feed(Entries(2, "2026-12-31T10:00:00Z") +
                                   Entries(1, "2026-12-31T08:30:00Z"))));
    const auto grown = ListGatewayErrors(mock, query);
    CHECK(grown.Value().errors.size() == 1);
    CHECK_FALSE(grown.Value().truncated);
    CHECK(mock.GetCalls().back().path == "/sap/bc/adt/gw/errorlog?$top=8");

    // More than asked for.
    mock.EnqueueGet(Http(200, Feed(Entries(2, "2026-12-31T08:30:00Z"))));
    CHECK(ListGatewayErrors(mock, query).Value().truncated);
}

TEST_CASE("ListGatewayErrors: errors are errors", "[adt][logs]") {
    MockAdtSession mock;
    auto query = Since("2026-12-31T00:00:00Z");
    query.owner = "A),B(";
    CHECK(ListGatewayErrors(mock, query).IsErr());
    CHECK(mock.GetCallCount() == 0);
    query.owner.reset();
    mock.EnqueueGet(Http(404, ""));
    CHECK(ListGatewayErrors(mock, query).IsErr());
    mock.EnqueueGet(Http(200, "<html"));
    CHECK(ListGatewayErrors(mock, query).IsErr());
}

TEST_CASE("GetGatewayError: context and call stack", "[adt][logs]") {
    MockAdtSession mock;
    mock.EnqueueGet(Http(200, Fixture("gateway_errors.xml")));
    const auto read = GetGatewayError(mock, std::string("gateway:FrontendError/") + kV2);
    REQUIRE(read.IsOk());
    const auto& error = read.Value();
    REQUIRE(error.call_stack.size() == 7);
    CHECK(error.call_stack[0].program == "/IWFND/CL_MED_SRG_DB_ACCESS");
    CHECK(error.call_stack[0].name == "GET_INSTANCE_BY_EXTERNAL_NAME");
    CHECK(error.call_stack[0].line == 111);
    const auto uri = std::find_if(error.context.begin(), error.context.end(),
                                  [](const auto& f) { return f.name == "REQUEST_URI"; });
    REQUIRE(uri != error.context.end());
    CHECK(uri->value == "/sap/opu/odata/sap/ZORDER_APP_19258/$metadata");
    const auto heading = std::find_if(error.context.begin(), error.context.end(),
                                      [](const auto& f) { return f.name == "SYSTEM_INFO"; });
    REQUIRE(heading != error.context.end());
    CHECK(heading->level < uri->level);
}

TEST_CASE("GetGatewayError: SAP's empty form means not found", "[adt][logs]") {
    MockAdtSession mock;
    mock.EnqueueGet(Http(200, Fixture("gateway_errors.xml")));
    mock.EnqueueGet(Http(200, Fixture("gateway_detail_unknown.html")));
    const auto missing = GetGatewayError(mock, std::string(32, '0'));
    REQUIRE(missing.IsErr());
    CHECK(missing.Error().category == ErrorCategory::NotFound);
}

TEST_CASE("GetGatewayError: no control characters or tags from the page", "[adt][logs]") {
    MockAdtSession mock;
    mock.EnqueueGet(Http(200, Feed("")));
    mock.EnqueueGet(Http(200, "<h4 id=\"CONTEXT\">x</h4><table><tr><td>&nbsp;&nbsp;<b>ERROR_INFO"
                              "</b></td><td>a &lt;b&gt; &amp;\x1b[31m  c</td></tr><tr><td>open"));
    const auto read = GetGatewayError(mock, std::string(32, 'a'));
    REQUIRE(read.IsOk());
    CHECK(read.Value().text == "a <b> & [31m c");
    CHECK(read.Value().time.empty());
}

TEST_CASE("ParseGatewayErrorId: what is an id", "[adt][logs]") {
    CHECK(ParseGatewayErrorId("0242ac1100021fe281a22f5334388069") == kV2);
    CHECK_FALSE(ParseGatewayErrorId("28537"));
    CHECK_FALSE(ParseGatewayErrorId("FrontendError/"));
    CHECK_FALSE(ParseGatewayErrorId(""));
    CHECK_FALSE(ParseGatewayErrorId(std::string(31, 'A') + "G"));
}

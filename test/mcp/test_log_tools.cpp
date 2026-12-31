#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/mcp/log_tools.hpp>
#include <erpl_adt/workflow/log_lookup.hpp>

#include "../../test/mocks/mock_adt_session.hpp"

#include <fstream>
#include <sstream>
#include <string>

using namespace erpl_adt;
using namespace erpl_adt::testing;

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

ToolResult Call(MockAdtSession& mock, const std::string& tool, const nlohmann::json& params) {
    ToolRegistry registry;
    RegisterLogTools(registry, mock);
    return registry.Execute(tool, params);
}

}  // namespace

TEST_CASE("ParseLogId: ids of the lists and of exported events", "[workflow][logs]") {
    const auto id = [](const std::string& text) {
        const auto parsed = ParseLogId(text);
        return parsed.IsErr() ? "error" : parsed.Value().source + "|" + parsed.Value().id + "|" +
                                              parsed.Value().count;
    };
    const std::string hex = "0242AC1100021FE281A22F5334388069";
    CHECK(id("28537") == "app|00000000000000028537|");
    CHECK(id("app:28537:12") == "app|00000000000000028537|");
    CHECK(id(hex) == "gateway|" + hex + "|");
    CHECK(id("gateway:" + hex) == "gateway|" + hex + "|");
    CHECK(id("jobs:ORDER_IMPORT:11420601:2026-12-31T11:42:06:finished") ==
          "jobs|ORDER_IMPORT|11420601");
    CHECK(id("jobs:A:B C:11420601::running") == "jobs|A:B C|11420601");
    CHECK(id("dumps:20261231%20X") == "dumps|20261231%20X|");
    for (const auto* bad : {"", "app:", "jobs:", "jobs:A", "jobs:::", "gateway:12", "dumps:", "x:1",
                            "dumps:../../x"}) {
        INFO(bad);
        CHECK(id(bad) == "error");
    }
}

TEST_CASE("adt_list_logs: logs and Gateway errors as data", "[mcp][logs]") {
    MockAdtSession mock;
    mock.EnqueuePost(Http(200, Fixture("balhdr_errors.xml")));
    const auto app = Call(mock, "adt_list_logs", {{"since", "2026-12-31"}});
    REQUIRE_FALSE(app.is_error);
    CHECK(app.structured["logs"].size() == 2);
    CHECK(app.structured["source"] == "app");
    mock.EnqueueGet(Http(200, Fixture("gateway_errors.xml")));
    const auto gateway =
        Call(mock, "adt_list_logs", {{"source", "gateway"}, {"since", "2026-12-31"}});
    REQUIRE_FALSE(gateway.is_error);
    CHECK(gateway.structured["logs"].size() == 3);
}

TEST_CASE("adt_list_logs: a filter that does not apply is an error", "[mcp][logs]") {
    MockAdtSession mock;
    for (const auto& params : std::vector<nlohmann::json>{
             {{"source", "jobs"}, {"severity", "error"}}, {{"source", "gateway"}, {"name", "X"}},
             {{"source", "sm21"}}, {{"max", 0}}, {{"max", 5000}}, {{"since", "soon"}},
             {{"owner", 7}}, {{"unknown", "x"}}, {{"severity", "fatal"}},
             {{"source", "jobs"}, {"status", "A"}}}) {
        INFO(params.dump());
        CHECK(Call(mock, "adt_list_logs", params).is_error);
    }
    CHECK(mock.PostCallCount() + mock.GetCallCount() == 0);
}

TEST_CASE("adt_show_log: without the message service the header still helps", "[mcp][logs]") {
    MockAdtSession mock;
    mock.EnqueuePost(Http(200, Fixture("balhdr_errors.xml")));
    mock.EnqueueGet(Http(404, "<html>inactive</html>"));
    const auto shown = Call(mock, "adt_show_log", {{"id", "28537"}});
    REQUIRE_FALSE(shown.is_error);
    CHECK(shown.structured["messages_status"] == "unavailable");
    CHECK_FALSE(shown.structured["messages_error"].get<std::string>().empty());
    CHECK(Call(mock, "adt_show_log", nlohmann::json::object()).is_error);
}

TEST_CASE("adt_show_log: a long log keeps its errors", "[mcp][logs]") {
    MockAdtSession mock;
    mock.EnqueuePost(Http(200, Fixture("balhdr_errors.xml")));
    // The entry of an error as captured, behind 300 others.
    const auto captured = Fixture("messages.xml");
    const auto first = captured.find("<atom:entry");
    const auto end = captured.find("</atom:entry>", first) + 13;
    std::string body = captured.substr(0, first);
    for (int i = 0; i < 300; ++i) body += "<atom:entry><atom:title>info</atom:title></atom:entry>";
    body += captured.substr(first, end - first) + captured.substr(captured.rfind("</atom:feed>"));
    mock.EnqueueGet(Http(200, body));
    const auto shown = Call(mock, "adt_show_log", {{"id", "28537"}});
    REQUIRE_FALSE(shown.is_error);
    const auto& messages = shown.structured["messages"];
    CHECK(messages.size() == 200);
    CHECK(messages.back()["severity"] == "error");
    CHECK(messages.back()["number"] == 301);
    CHECK(shown.structured["messages_omitted"].get<std::size_t>() + messages.size() == 301);
}

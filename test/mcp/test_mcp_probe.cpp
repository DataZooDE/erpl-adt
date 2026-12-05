#include <catch2/catch_test_macros.hpp>
#include <erpl_adt/mcp/mcp_probe.hpp>
#include <deque>

using namespace erpl_adt;
namespace {
using Json = nlohmann::json;
class ProbeChannel final : public IMcpProbeChannel {
public:
    std::deque<Result<Json, McpProbeFailure>> responses;
    std::vector<Json> sent;
    Result<Json, McpProbeFailure> Request(const Json& request, ProbeDeadline) override {
        sent.push_back(request);
        REQUIRE_FALSE(responses.empty());
        auto response = std::move(responses.front());
        responses.pop_front();
        return response;
    }
    Result<void, McpProbeFailure> Notify(const Json& message, ProbeDeadline) override {
        sent.push_back(message);
        return Result<void, McpProbeFailure>::Ok();
    }
};
Json Initialized() {
    return {{"jsonrpc", "2.0"}, {"id", 1}, {"result", {
        {"protocolVersion", "2025-03-26"}, {"capabilities", {{"tools", Json::object()}}},
        {"serverInfo", {{"name", "erpl-adt"}, {"version", "test"}}}}}};
}
Json ToolReply(int id, bool failed = false) {
    const Json payload = id == 2 ? Json{{"workspaces", Json::array({
        {{"services", Json::array({{{"href", "/sap/bc/adt/oo/classes"}}})}}})}}
        : Json{{"name", "CL_ABAP_RANDOM"}, {"type", "CLAS/OC"}};
    return {{"jsonrpc", "2.0"}, {"id", id}, {"result", {
        {"isError", failed}, {"content", Json::array({{{"type", "text"}, {"text", payload.dump()}}})}}}};
}
McpProbeReport Probe(ProbeChannel& channel) {
    return VerifyMcp(channel, ObjectUri::Create("/sap/bc/adt/oo/classes/cl_abap_random").Value(),
                     std::chrono::steady_clock::now() + std::chrono::seconds(5));
}
}
TEST_CASE("MCP probe initializes before discovery and object read", "[mcp][probe]") {
    ProbeChannel channel;
    for (auto reply : {Initialized(), ToolReply(2), ToolReply(3)})
        channel.responses.push_back(Result<Json, McpProbeFailure>::Ok(std::move(reply)));
    const auto report = Probe(channel);
    REQUIRE(report.checks.size() == 3);
    CHECK(report.Success());
    REQUIRE(channel.sent.size() == 4);
    CHECK(channel.sent[0]["method"] == "initialize");
    CHECK(channel.sent[1]["method"] == "notifications/initialized");
    CHECK(channel.sent[2]["params"]["name"] == "adt_discover");
    CHECK(channel.sent[3]["params"]["arguments"]["uri"] == "/sap/bc/adt/oo/classes/cl_abap_random");
}
TEST_CASE("MCP probe does not confuse initialization with SAP acceptance", "[mcp][probe]") {
    ProbeChannel channel;
    channel.responses.push_back(Result<Json, McpProbeFailure>::Ok(Initialized()));
    channel.responses.push_back(Result<Json, McpProbeFailure>::Ok(ToolReply(2, true)));
    const auto report = Probe(channel);
    REQUIRE(report.checks.size() == 2);
    CHECK_FALSE(report.Success());
    CHECK(report.checks[0].passed);
    CHECK_FALSE(report.checks[1].passed);
    CHECK(report.checks[1].stage == McpProbeStage::Discovery);
    CHECK(channel.sent.size() == 3);
}
TEST_CASE("MCP probe rejects malformed initialization without printing peer data", "[mcp][probe]") {
    for (const auto& reply : {Json::array(), Json{{"jsonrpc", "2.0"}, {"id", 99}, {"result", Initialized()["result"]}},
                             Json{{"jsonrpc", "2.0"}, {"id", 1}, {"error", {{"message", "PRIVATE_TOKEN"}}}},
                             Json{{"jsonrpc", "2.0"}, {"id", 1}, {"result", {{"protocolVersion", "unsupported"}}}}}) {
        ProbeChannel channel;
        channel.responses.push_back(Result<Json, McpProbeFailure>::Ok(reply));
        const auto report = Probe(channel);
        CHECK_FALSE(report.Success());
        REQUIRE(report.checks.size() == 1);
        CHECK(report.checks[0].message.find("PRIVATE_TOKEN") == std::string::npos);
        CHECK(channel.sent.size() == 1);
    }
}
TEST_CASE("MCP probe preserves transport timeout classification", "[mcp][probe]") {
    ProbeChannel channel;
    channel.responses.push_back(Result<Json, McpProbeFailure>::Err(McpProbeFailure::Timeout));
    const auto report = Probe(channel);
    CHECK_FALSE(report.Success());
    REQUIRE(report.checks.size() == 1);
    CHECK(report.checks[0].failure == McpProbeFailure::Timeout);
}
TEST_CASE("MCP probe rejects successful tool envelopes with unusable payloads", "[mcp][probe]") {
    for (const auto& content : {Json::array(), Json::array({{{"type", "text"}, {"text", "PRIVATE_TOKEN"}}}),
                               Json::array({{{"type", "text"}, {"text", "{}"}}})}) {
        ProbeChannel channel;
        channel.responses.push_back(Result<Json, McpProbeFailure>::Ok(Initialized()));
        auto response = ToolReply(2);
        response["result"]["content"] = content;
        channel.responses.push_back(Result<Json, McpProbeFailure>::Ok(response));
        channel.responses.push_back(Result<Json, McpProbeFailure>::Ok(ToolReply(3)));
        const auto report = Probe(channel);
        CHECK_FALSE(report.Success());
        REQUIRE(report.checks.size() == 2);
        CHECK(report.checks[1].failure == McpProbeFailure::Protocol);
        CHECK(report.checks[1].message.find("PRIVATE_TOKEN") == std::string::npos);
    }
}
TEST_CASE("MCP probe tells a missing credential from a SAP failure", "[mcp][probe]") {
    const auto reply = [](const Json& payload) {
        return Json{{"jsonrpc", "2.0"}, {"id", 2}, {"result", {{"isError", true},
            {"content", Json::array({{{"type", "text"}, {"text", payload.is_string() ? payload.get<std::string>() : payload.dump()}}})}}}};
    };
    const std::vector<std::pair<Json, McpProbeFailure>> cases = {
        {Json{{"error", {{"operation", "MCP credentials"}, {"message", "no credential"}}}}, McpProbeFailure::Credential},
        {Json{{"operation", "MCP credentials"}}, McpProbeFailure::Credential},
        {Json{{"error", {{"operation", "Discovery"}}}}, McpProbeFailure::Sap},
        {Json("not json at all"), McpProbeFailure::Sap},
    };
    for (const auto& [payload, expected] : cases) {
        INFO(payload.dump());
        ProbeChannel channel;
        channel.responses.push_back(Result<Json, McpProbeFailure>::Ok(Initialized()));
        channel.responses.push_back(Result<Json, McpProbeFailure>::Ok(reply(payload)));
        const auto report = Probe(channel);
        REQUIRE(report.checks.size() == 2);
        CHECK(report.checks[1].failure == expected);
        if (expected == McpProbeFailure::Credential)
            CHECK(report.checks[1].message.find("--named-profile") != std::string::npos);
    }
}

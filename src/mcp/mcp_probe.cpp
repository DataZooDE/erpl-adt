#include <erpl_adt/mcp/mcp_probe.hpp>

namespace erpl_adt {
namespace {
using Json = nlohmann::json;
bool ReplyEnvelope(const Json& reply, int id) {
    return reply.is_object() && reply.contains("jsonrpc") && reply["jsonrpc"] == "2.0" &&
           reply.contains("id") && reply["id"].is_number_integer() && reply["id"] == id &&
           !reply.contains("error") && reply.contains("result") && reply["result"].is_object();
}
bool Initialization(const Json& reply) {
    if (!ReplyEnvelope(reply, 1)) return false;
    const auto& result = reply["result"];
    if (!result.contains("protocolVersion") || !result["protocolVersion"].is_string()) return false;
    const auto& version = result["protocolVersion"];
    return (version == "2025-06-18" || version == "2025-03-26" || version == "2024-11-05") &&
           result.contains("capabilities") && result["capabilities"].is_object() &&
           result["capabilities"].contains("tools") && result["capabilities"]["tools"].is_object() &&
           result.contains("serverInfo") && result["serverInfo"].is_object() &&
           result["serverInfo"].contains("name") && result["serverInfo"]["name"].is_string() &&
           result["serverInfo"].contains("version") && result["serverInfo"]["version"].is_string();
}
McpProbeCheck Failed(McpProbeStage stage, McpProbeFailure failure) {
    McpProbeCheck check;
    check.stage = stage;
    check.failure = failure;
    switch (failure) {
        case McpProbeFailure::Timeout: check.message = "MCP verification timed out; check server startup and SAP reachability."; break;
        case McpProbeFailure::Closed: check.message = "MCP server stopped; check the executable, profile and client environment."; break;
        case McpProbeFailure::Protocol: check.message = "MCP server returned an invalid or unsuccessful protocol response."; break;
        case McpProbeFailure::Sap: check.message = "SAP tool call failed; run doctor with the same profile and environment."; break;
        case McpProbeFailure::Credential: check.message = "The server has no SAP credential in this environment; use setup mcp --named-profile, or pass the password variable on to the client."; break;
    }
    return check;
}
void Passed(McpProbeReport& report, McpProbeStage stage, const char* message) {
    McpProbeCheck check;
    check.stage = stage;
    check.passed = true;
    check.message = message;
    report.checks.push_back(std::move(check));
}
std::optional<McpProbeFailure> ToolFailure(const Json& reply, int id) {
    if (!ReplyEnvelope(reply, id)) return McpProbeFailure::Protocol;
    const auto& result = reply["result"];
    if (!result.contains("content") || !result["content"].is_array()) return McpProbeFailure::Protocol;
    if (result.contains("isError")) {
        if (!result["isError"].is_boolean()) return McpProbeFailure::Protocol;
        if (result["isError"] == true) {
            // Our own credential error (DeferredCredentialSession) is told
            // apart: the remedy is the client's environment, not SAP.
            for (const auto& content : result["content"]) {
                if (!content.is_object() || !content.contains("text") || !content["text"].is_string()) continue;
                const auto payload = Json::parse(content["text"].get_ref<const std::string&>(), nullptr, false);
                const auto& error = payload.is_object() && payload.contains("error") ? payload["error"] : payload;
                if (error.is_object() && error.contains("operation") && error["operation"] == "MCP credentials")
                    return McpProbeFailure::Credential;
            }
            return McpProbeFailure::Sap;
        }
    }
    for (const auto& content : result["content"]) {
        if (!content.is_object() || !content.contains("type") || content["type"] != "text" ||
            !content.contains("text") || !content["text"].is_string()) continue;
        const auto payload = Json::parse(content["text"].get_ref<const std::string&>(), nullptr, false);
        if (!payload.is_object()) continue;
        if (id == 3) {
            if (payload.contains("name") && payload["name"].is_string() && !payload["name"].get_ref<const std::string&>().empty() &&
                payload.contains("type") && payload["type"].is_string() && !payload["type"].get_ref<const std::string&>().empty()) return std::nullopt;
        } else if (payload.contains("workspaces") && payload["workspaces"].is_array()) {
            for (const auto& workspace : payload["workspaces"]) {
                if (!workspace.is_object() || !workspace.contains("services") || !workspace["services"].is_array()) continue;
                for (const auto& service : workspace["services"]) {
                    if (service.is_object() && service.contains("href") && service["href"].is_string() &&
                        !service["href"].get_ref<const std::string&>().empty()) return std::nullopt;
                }
            }
        }
    }
    return McpProbeFailure::Protocol;
}
} // namespace
bool McpProbeReport::Success() const {
    if (checks.size() != 3) return false;
    for (const auto& check : checks) if (!check.passed) return false;
    return true;
}
McpProbeReport VerifyMcp(IMcpProbeChannel& channel, const ObjectUri& object, ProbeDeadline deadline) {
    McpProbeReport report;
    const Json initialize = {{"jsonrpc", "2.0"}, {"id", 1}, {"method", "initialize"},
        {"params", {{"protocolVersion", "2025-06-18"}, {"capabilities", Json::object()},
                    {"clientInfo", {{"name", "erpl-adt-setup"}, {"version", "1"}}}}}};
    const auto initialized = channel.Request(initialize, deadline);
    if (initialized.IsErr() || !Initialization(initialized.Value())) {
        report.checks.push_back(Failed(McpProbeStage::Initialize,
            initialized.IsErr() ? initialized.Error() : McpProbeFailure::Protocol));
        return report;
    }
    const auto notified = channel.Notify({{"jsonrpc", "2.0"}, {"method", "notifications/initialized"}}, deadline);
    if (notified.IsErr()) {
        report.checks.push_back(Failed(McpProbeStage::Initialize, notified.Error()));
        return report;
    }
    Passed(report, McpProbeStage::Initialize, "MCP initialization succeeded; SAP access is not yet verified.");
    for (int id = 2; id <= 3; ++id) {
        const auto stage = id == 2 ? McpProbeStage::Discovery : McpProbeStage::ObjectRead;
        const Json arguments = id == 2 ? Json::object() : Json{{"uri", object.Value()}};
        const Json request = {{"jsonrpc", "2.0"}, {"id", id}, {"method", "tools/call"},
            {"params", {{"name", id == 2 ? "adt_discover" : "adt_read_object"}, {"arguments", arguments}}}};
        const auto response = channel.Request(request, deadline);
        const auto failure = response.IsErr() ? std::optional<McpProbeFailure>(response.Error()) : ToolFailure(response.Value(), id);
        if (failure) {
            report.checks.push_back(Failed(stage, *failure));
            return report;
        }
        Passed(report, stage, id == 2 ? "SAP discovery tool succeeded." : "SAP object read tool succeeded.");
    }
    return report;
}
} // namespace erpl_adt

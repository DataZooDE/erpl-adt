#include <erpl_adt/config/mcp_client_config.hpp>

namespace erpl_adt {
Result<nlohmann::ordered_json, std::string> MergeMcpClientConfig(
    const nlohmann::ordered_json& existing, const McpClientLaunch& launch, bool replace_server) {
    using Json = nlohmann::ordered_json;
    using Merged = Result<Json, std::string>;
    if (launch.client != "claude-code" && launch.client != "claude-desktop") {
        return Merged::Err("Unsupported client; use claude-code or claude-desktop.");
    }
    if (!existing.is_object()) return Merged::Err("Client configuration must be a JSON object.");
    auto document = existing;
    if (document.contains("mcpServers") && !document["mcpServers"].is_object()) {
        return Merged::Err("Client configuration mcpServers must be an object.");
    }
    if (!document.contains("mcpServers")) document["mcpServers"] = Json::object();
    Json entry = {{"command", launch.executable},
                            {"args", {"--config", launch.profile, "mcp"}}};
    if (launch.client == "claude-code") entry["type"] = "stdio";
    auto& servers = document["mcpServers"];
    bool matches = false;
    if (servers.contains(launch.name) && servers[launch.name].is_object()) {
        const auto& previous = servers[launch.name];
        matches = previous.contains("command") && previous["command"] == entry["command"] &&
                  previous.contains("args") && previous["args"] == entry["args"] &&
                  (entry.contains("type") ? (previous.contains("type") && previous["type"] == entry["type"])
                                          : !previous.contains("type"));
    }
    if (servers.contains(launch.name) && !matches && !replace_server) {
        return Merged::Err("Server name already exists; select another --name or explicitly use --replace-server.");
    }
    if (servers.contains(launch.name) && servers[launch.name].is_object()) {
        auto preserved = servers[launch.name];
        preserved.erase("url");
        preserved.erase("headers");
        preserved["command"] = entry["command"];
        preserved["args"] = entry["args"];
        if (entry.contains("type")) preserved["type"] = entry["type"];
        else preserved.erase("type");
        servers[launch.name] = std::move(preserved);
    } else {
        servers[launch.name] = std::move(entry);
    }
    return Merged::Ok(std::move(document));
}
} // namespace erpl_adt

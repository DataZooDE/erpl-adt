#pragma once

#include <erpl_adt/core/result.hpp>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

namespace erpl_adt {
// One MCP server launch, written into a client's own configuration format.
// Clients: claude-code, claude-desktop and agy keep JSON (`mcpServers`);
// codex keeps TOML (`[mcp_servers.NAME]`).
struct McpClientLaunch {
    std::string client;
    std::string name;
    std::string executable;
    std::vector<std::string> arguments;  // e.g. --config <yaml> mcp, or --profile <name> mcp
    // Variable names the client must pass on to the server. Only Codex has a
    // setting for that (env_vars); it starts servers with a minimal environment.
    std::vector<std::string> forwarded_variables;
};

[[nodiscard]] bool IsSupportedMcpClient(const std::string& client);
[[nodiscard]] bool UsesTomlConfig(const std::string& client);

[[nodiscard]] Result<nlohmann::ordered_json, std::string> MergeMcpClientConfig(
    const nlohmann::ordered_json& existing, const McpClientLaunch& launch, bool replace_server);

// The TOML table for Codex. Values are quoted; nothing secret is written.
[[nodiscard]] Result<std::string, std::string> CodexServerToml(const McpClientLaunch& launch);
// Appends that table to an existing config.toml. A server of the same name is
// never edited in place: TOML is not rewritten here, so a conflict is refused.
[[nodiscard]] Result<std::string, std::string> AppendCodexServer(const std::string& existing,
                                                                 const McpClientLaunch& launch);
} // namespace erpl_adt

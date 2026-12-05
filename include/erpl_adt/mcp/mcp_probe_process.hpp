#pragma once
#include <erpl_adt/mcp/mcp_probe.hpp>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>
namespace erpl_adt {
// Starts `executable arguments...`. With `environment`, the child gets exactly
// these NAME=VALUE entries instead of a copy of this process's environment.
[[nodiscard]] Result<std::unique_ptr<IMcpProbeChannel>, McpProbeFailure> StartMcpProbe(
    const std::filesystem::path& executable, const std::vector<std::string>& arguments,
    ProbeDeadline deadline, const std::optional<std::vector<std::string>>& environment = std::nullopt);
}

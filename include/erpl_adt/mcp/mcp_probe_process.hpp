#pragma once
#include <erpl_adt/mcp/mcp_probe.hpp>
#include <filesystem>
#include <memory>
namespace erpl_adt {
[[nodiscard]] Result<std::unique_ptr<IMcpProbeChannel>, McpProbeFailure> StartMcpProbe(
    const std::filesystem::path& executable, const std::filesystem::path& profile,
    ProbeDeadline deadline);
}

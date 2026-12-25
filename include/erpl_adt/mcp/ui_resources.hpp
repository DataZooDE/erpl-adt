#pragma once

#include <erpl_adt/mcp/tool_registry.hpp>

#include <optional>
#include <string>

#include <nlohmann/json.hpp>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// MCP Apps (`ui://`, SEP-1865) static resources.
//
// The views are single-file HTML documents from
// packages/erpl-adt-ui/dist/mcp-apps, embedded into the binary, so they render offline: no external script, style or domain.
// A view is only offered when the registry has a tool that links to it, so a
// server started without --catalog-db offers none.
// ---------------------------------------------------------------------------

inline constexpr const char* kMcpAppMimeType = "text/html;profile=mcp-app";
inline constexpr const char* kMcpUiExtensionId = "io.modelcontextprotocol/ui";

// The view a tool's result is rendered with, if any.
[[nodiscard]] std::optional<std::string> UiResourceUriForTool(
    const std::string& tool_name);

// The `resources` array of a resources/list result.
[[nodiscard]] nlohmann::json ListUiResources(const ToolRegistry& registry);

// The result of resources/read, or nullopt when `uri` is not offered.
[[nodiscard]] std::optional<nlohmann::json> ReadUiResource(
    const ToolRegistry& registry, const std::string& uri);

}  // namespace erpl_adt

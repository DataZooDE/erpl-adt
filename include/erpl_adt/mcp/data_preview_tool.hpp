#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/mcp/tool_registry.hpp>

#include <string>

namespace erpl_adt {

// adt_data_preview: the first rows of a table, view, ADSO, InfoObject or
// DataSource, read live. `system` names where the rows come from ("host:port,
// client 001") and is part of the JSON answer; empty: not said.
// `session` must outlive the registry.
void RegisterDataPreviewTool(ToolRegistry& registry, IAdtSession& session,
                             const std::string& system = "");

}  // namespace erpl_adt

#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/mcp/tool_registry.hpp>

namespace erpl_adt {

// adt_list_logs and adt_show_log: application logs, background jobs and
// Gateway errors, as `log app|jobs|gateway|show`. Read only. `session` must
// outlive the registry.
void RegisterLogTools(ToolRegistry& registry, IAdtSession& session);

}  // namespace erpl_adt

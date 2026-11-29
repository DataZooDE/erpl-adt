#pragma once
#include <erpl_adt/config/app_config.hpp>
#include <nlohmann/json.hpp>

namespace erpl_adt {
// Serialize connection settings without resolving secrets. Plaintext passwords
// must first pass through the explicit, transactional migration workflow.
[[nodiscard]] Result<nlohmann::ordered_json, std::string> ExportProfileConnection(
    const ConnectionConfig& connection);
}

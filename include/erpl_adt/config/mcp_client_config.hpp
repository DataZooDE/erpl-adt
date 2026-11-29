#pragma once

#include <erpl_adt/core/result.hpp>
#include <nlohmann/json.hpp>
#include <string>

namespace erpl_adt {
struct McpClientLaunch {
    std::string client;
    std::string name;
    std::string executable;
    std::string profile;
};
Result<nlohmann::ordered_json, std::string> MergeMcpClientConfig(
    const nlohmann::ordered_json& existing, const McpClientLaunch& launch, bool replace_server);
} // namespace erpl_adt

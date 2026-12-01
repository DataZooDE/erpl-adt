#pragma once
#include <erpl_adt/core/http_proxy.hpp>
#include <nlohmann/json.hpp>
#include <optional>

namespace erpl_adt {
[[nodiscard]] Result<std::optional<HttpProxyOptions>, std::string> ParseProxyConfiguration(
    const nlohmann::ordered_json& fields);
[[nodiscard]] nlohmann::ordered_json ExportProxyConfiguration(const HttpProxyOptions& options);
}

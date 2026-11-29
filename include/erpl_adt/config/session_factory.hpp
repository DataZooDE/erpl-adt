#pragma once

#include <erpl_adt/config/app_config.hpp>
#include <map>
#include <memory>

namespace erpl_adt {

struct SessionConfiguration {
    ConnectionConfig connection;
    AdtSessionOptions options;
};

// Shared CLI/MCP resolution: flags > environment > selected profile > defaults.
// Explicit --config replaces .adt.creds; only explicit sources authorize SNC libraries.
[[nodiscard]] Result<SessionConfiguration, Error> ResolveSessionConfiguration(
    const std::map<std::string, std::string>& flags,
    const std::string& credentials_path = ".adt.creds",
    std::chrono::seconds default_read_timeout = std::chrono::seconds(kDefaultReadTimeoutSeconds));

[[nodiscard]] Result<std::unique_ptr<IAdtSession>, Error> CreateAdtSession(
    const SessionConfiguration& configuration);

} // namespace erpl_adt

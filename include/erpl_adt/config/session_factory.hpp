#pragma once

#include <erpl_adt/config/app_config.hpp>
#include <erpl_adt/config/profile_selection.hpp>
#include <erpl_adt/adt/rfc_tunnel_session.hpp>
#include <functional>
#include <map>
#include <memory>

namespace erpl_adt {

struct SessionConfiguration {
    ConnectionConfig connection;
    AdtSessionOptions options;
    std::map<std::string, std::string> sources;
    std::optional<ProfileSelection> selected_profile;
    bool credential_reuse_allowed = true;
    bool requires_native_credentials = false;
};
enum class CredentialResolution { Resolve, ReferencesOnly };

// Shared CLI/MCP resolution: flags > environment > selected profile > defaults.
// Explicit --config bypasses named profiles and .adt.creds. Named selection is
// flag > ERPL_ADT_PROFILE > deliberately selected default > legacy credentials.
// Imported named profiles and explicit sources authorize SNC libraries.
[[nodiscard]] Result<SessionConfiguration, Error> ResolveSessionConfiguration(
    const std::map<std::string, std::string>& flags,
    const std::string& credentials_path = ".adt.creds",
    std::chrono::seconds default_read_timeout = std::chrono::seconds(kDefaultReadTimeoutSeconds),
    CredentialResolution credentials = CredentialResolution::Resolve);

using RfcTunnelClientFactory = std::function<Result<std::unique_ptr<IRfcTunnelClient>, Error>(
    const std::map<std::string, std::string>&)>;

[[nodiscard]] Result<std::unique_ptr<IAdtSession>, Error> CreateAdtSession(
    const SessionConfiguration& configuration,
    const RfcTunnelClientFactory& rfc_factory = CreateRfcTunnelClient);

} // namespace erpl_adt

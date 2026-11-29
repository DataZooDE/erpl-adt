#pragma once
#include <erpl_adt/config/app_config.hpp>
#include <erpl_adt/config/profile_id.hpp>

namespace erpl_adt {
// This payload contains plaintext in memory. Only an OS credential store may
// persist it; it must never be written into the profile JSON or diagnostic logs.
[[nodiscard]] Result<std::string, std::string> EncodeProfileCredential(
    const ProfileId& id, const ConnectionConfig& connection, std::string_view password);
[[nodiscard]] Result<std::string, std::string> DecodeProfileCredential(
    const ProfileId& id, const ConnectionConfig& connection, bool disable_tls_verify,
    std::string_view payload);
}

#pragma once
#include <erpl_adt/config/app_config.hpp>
#include <filesystem>

namespace erpl_adt {
struct LegacyProfileSnapshot {
    ConnectionConfig connection;
    std::string contents;
};
// Reads only this file; never applies environment/default profile overrides.
[[nodiscard]] Result<LegacyProfileSnapshot, std::string> ReadLegacyBasicProfile(
    const std::filesystem::path& path);
}

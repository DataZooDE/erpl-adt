#pragma once
#include <erpl_adt/core/result.hpp>
#include <filesystem>
#include <functional>

namespace erpl_adt {
using ProfileEnvironment = std::function<std::optional<std::string>(const char*)>;
[[nodiscard]] Result<std::filesystem::path, std::string> ResolveProfileStorePath(
    const ProfileEnvironment& environment);
}

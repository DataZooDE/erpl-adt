#pragma once
#include <erpl_adt/config/profile_location.hpp>
#include <erpl_adt/config/profile_selection.hpp>
#include <erpl_adt/config/profile_id.hpp>
#include <nlohmann/json.hpp>

namespace erpl_adt {
struct SelectedProfile {
    ProfileSelection selection;
    ProfileId id;
    nlohmann::ordered_json record;
};
[[nodiscard]] Result<std::optional<SelectedProfile>, std::string> ResolveStoredProfile(
    const std::optional<std::string>& command_line, bool explicit_config,
    const ProfileEnvironment& environment);
}

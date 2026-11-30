#pragma once
#include <erpl_adt/config/profile_name.hpp>
#include <optional>

namespace erpl_adt {
enum class ProfileSelectionSource { CommandLine, Environment, SelectedDefault, LegacyReference };
struct ProfileSelection {
    ProfileName name;
    ProfileSelectionSource source;
};
struct ProfileSelectionSources {
    std::optional<ProfileName> command_line;
    std::optional<ProfileName> environment;
    std::optional<ProfileName> selected_default;
    bool explicit_config = false;
};
// No selection means the existing explicit-YAML/legacy workflow remains in
// charge. A selected-but-missing profile must be an error at repository lookup.
[[nodiscard]] Result<std::optional<ProfileSelection>, std::string> ResolveProfileSelection(
    const ProfileSelectionSources& sources);
}

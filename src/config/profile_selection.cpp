#include <erpl_adt/config/profile_selection.hpp>

namespace erpl_adt {
Result<std::optional<ProfileSelection>, std::string> ResolveProfileSelection(
    const ProfileSelectionSources& sources) {
    using Selection = Result<std::optional<ProfileSelection>, std::string>;
    if (sources.explicit_config) {
        if (sources.command_line)
            return Selection::Err("Choose either --config or --profile; explicit destinations cannot be combined.");
        return Selection::Ok(std::nullopt);
    }
    if (sources.command_line)
        return Selection::Ok(ProfileSelection{*sources.command_line, ProfileSelectionSource::CommandLine});
    if (sources.environment)
        return Selection::Ok(ProfileSelection{*sources.environment, ProfileSelectionSource::Environment});
    if (sources.selected_default)
        return Selection::Ok(ProfileSelection{*sources.selected_default, ProfileSelectionSource::SelectedDefault});
    return Selection::Ok(std::nullopt);
}
}

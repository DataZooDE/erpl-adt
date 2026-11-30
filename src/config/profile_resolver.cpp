#include <erpl_adt/config/profile_resolver.hpp>
#include <erpl_adt/config/profile_store.hpp>

namespace erpl_adt {
Result<SelectedProfile, std::string> ResolveLegacyProfileReference(
    const nlohmann::json& document, const ProfileEnvironment& environment) {
    using Resolution = Result<SelectedProfile, std::string>;
    if (!document.is_object() || document.size() != 2 ||
        !document.contains("schema_version") || !document["schema_version"].is_number_integer() ||
        document["schema_version"] != 1 || !document.contains("profile_reference"))
        return Resolution::Err("Invalid migrated profile reference.");
    const auto& reference = document["profile_reference"];
    if (!reference.is_object() || reference.size() != 2 ||
        !reference.contains("name") || !reference["name"].is_string() ||
        !reference.contains("id") || !reference["id"].is_string())
        return Resolution::Err("Invalid migrated profile reference.");
    const auto name = ProfileName::Create(reference["name"].get<std::string>());
    const auto id = ProfileId::Create(reference["id"].get<std::string>());
    if (name.IsErr() || id.IsErr()) return Resolution::Err("Invalid migrated profile reference.");
    auto resolved = ResolveStoredProfile(name.Value().Value(), false, environment);
    const std::string recovery = " Check profile list or supply --profile/--config explicitly. "
        "Use logout to remove this directory's .adt.creds reference.";
    if (resolved.IsErr()) return Resolution::Err(resolved.Error() + recovery);
    if (!resolved.Value() || resolved.Value()->id.Value() != id.Value().Value())
        return Resolution::Err("The migrated profile identity no longer exists; no fallback destination was used." + recovery);
    auto selected = *resolved.Value();
    selected.selection.source = ProfileSelectionSource::LegacyReference;
    return Resolution::Ok(std::move(selected));
}

Result<std::optional<SelectedProfile>, std::string> ResolveStoredProfile(
    const std::optional<std::string>& command_line, bool explicit_config,
    const ProfileEnvironment& environment) {
    using Resolution = Result<std::optional<SelectedProfile>, std::string>;
    if (explicit_config) {
        if (command_line) return Resolution::Err("Choose either --config or --profile; explicit destinations cannot be combined.");
        return Resolution::Ok(std::nullopt);
    }
    ProfileSelectionSources sources;
    if (command_line) {
        const auto name = ProfileName::Create(*command_line);
        if (name.IsErr()) return Resolution::Err(name.Error());
        sources.command_line = name.Value();
    } else if (const auto variable = environment("ERPL_ADT_PROFILE")) {
        const auto name = ProfileName::Create(*variable);
        if (name.IsErr()) return Resolution::Err(name.Error());
        sources.environment = name.Value();
    }
    const auto location = ResolveProfileStorePath(environment);
    if (location.IsErr()) {
        // Headless legacy/explicit-flag callers need no home directory. An
        // explicitly configured profile/store must never silently fall back.
#ifdef _WIN32
        const bool configured_root = environment("LOCALAPPDATA").has_value();
#elif defined(__APPLE__)
        const bool configured_root = environment("HOME").has_value();
#else
        const bool configured_root = environment("HOME").has_value() || environment("XDG_CONFIG_HOME").has_value();
#endif
        if (sources.command_line || sources.environment || environment("ERPL_ADT_PROFILE_STORE") || configured_root)
            return Resolution::Err(location.Error());
        return Resolution::Ok(std::nullopt);
    }
    const auto document = ProfileStore(location.Value()).Read();
    if (document.IsErr()) return Resolution::Err(document.Error());
    if (document.Value().contains("selected"))
        sources.selected_default = ProfileName::Create(document.Value()["selected"].get<std::string>()).Value();
    const auto selection = ResolveProfileSelection(sources);
    if (selection.IsErr()) return Resolution::Err(selection.Error());
    if (!selection.Value()) return Resolution::Ok(std::nullopt);
    const auto& profiles = document.Value()["profiles"];
    const auto& name = selection.Value()->name.Value();
    if (!profiles.contains(name)) return Resolution::Err("The requested profile does not exist; no fallback destination was used.");
    const auto id = ProfileId::Create(profiles[name]["id"].get<std::string>());
    if (id.IsErr()) return Resolution::Err(id.Error());
    return Resolution::Ok(SelectedProfile{*selection.Value(), id.Value(), profiles[name]});
}
}

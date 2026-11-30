#include <erpl_adt/config/profile_location.hpp>
#include <erpl_adt/core/text_validation.hpp>

namespace erpl_adt {
Result<std::filesystem::path, std::string> ResolveProfileStorePath(const ProfileEnvironment& environment) {
    namespace fs = std::filesystem;
    using Location = Result<fs::path, std::string>;
    const auto absolute = [](const std::string& value) -> Location {
        if (value.empty() || ValidateUtf8Text(value, false))
            return Location::Err("Profile storage location must be a nonempty UTF-8 absolute path.");
        auto path = fs::u8path(value);
        if (!path.is_absolute()) return Location::Err("Profile storage location must be absolute.");
        return Location::Ok(std::move(path));
    };
    if (const auto override_path = environment("ERPL_ADT_PROFILE_STORE")) return absolute(*override_path);
#ifdef _WIN32
    const auto home = environment("LOCALAPPDATA");
    const fs::path suffix = fs::path("erpl-adt") / "profiles.json";
#elif defined(__APPLE__)
    const auto home = environment("HOME");
    const fs::path suffix = fs::path("Library") / "Application Support" / "erpl-adt" / "profiles.json";
#else
    if (const auto config = environment("XDG_CONFIG_HOME")) {
        const auto root = absolute(*config);
        if (root.IsErr()) return root;
        return Location::Ok(root.Value() / "erpl-adt" / "profiles.json");
    }
    const auto home = environment("HOME");
    const fs::path suffix = fs::path(".config") / "erpl-adt" / "profiles.json";
#endif
    if (!home) return Location::Err("Cannot locate profile storage; set ERPL_ADT_PROFILE_STORE to an absolute file path.");
    const auto root = absolute(*home);
    if (root.IsErr()) return root;
    return Location::Ok(root.Value() / suffix);
}
}

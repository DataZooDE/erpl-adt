#include <catch2/catch_test_macros.hpp>
#include <erpl_adt/config/profile_selection.hpp>
#include <erpl_adt/config/profile_resolver.hpp>
using namespace erpl_adt;

TEST_CASE("Named profile selection has explicit and inspectable precedence", "[config][profiles]") {
    ProfileSelectionSources sources;
    sources.selected_default = ProfileName::Create("DEFAULT").Value();
    sources.environment = ProfileName::Create("ENV").Value();
    sources.command_line = ProfileName::Create("CLI").Value();
    auto selected = ResolveProfileSelection(sources);
    REQUIRE(selected.IsOk());
    REQUIRE(selected.Value());
    CHECK(selected.Value()->name.Value() == "CLI");
    CHECK(selected.Value()->source == ProfileSelectionSource::CommandLine);
    sources.command_line.reset();
    selected = ResolveProfileSelection(sources);
    REQUIRE(selected.IsOk());
    REQUIRE(selected.Value());
    CHECK(selected.Value()->name.Value() == "ENV");
    CHECK(selected.Value()->source == ProfileSelectionSource::Environment);
    sources.environment.reset();
    selected = ResolveProfileSelection(sources);
    REQUIRE(selected.IsOk());
    REQUIRE(selected.Value());
    CHECK(selected.Value()->name.Value() == "DEFAULT");
    CHECK(selected.Value()->source == ProfileSelectionSource::SelectedDefault);
}
TEST_CASE("Explicit YAML bypasses ambient named profiles", "[config][profiles]") {
    ProfileSelectionSources sources;
    sources.explicit_config = true;
    sources.selected_default = ProfileName::Create("QAS").Value();
    sources.environment = ProfileName::Create("DEV").Value();
    const auto result = ResolveProfileSelection(sources);
    REQUIRE(result.IsOk());
    CHECK_FALSE(result.Value());
}
TEST_CASE("Conflicting explicit destinations fail instead of silently choosing", "[config][profiles]") {
    ProfileSelectionSources sources;
    sources.explicit_config = true;
    sources.command_line = ProfileName::Create("DEV").Value();
    const auto result = ResolveProfileSelection(sources);
    REQUIRE(result.IsErr());
    CHECK(result.Error().find("--config") != std::string::npos);
    CHECK(result.Error().find("--profile") != std::string::npos);
}
TEST_CASE("Absent named selection leaves existing explicit and legacy workflows available", "[config][profiles]") {
    const auto result = ResolveProfileSelection(ProfileSelectionSources{});
    REQUIRE(result.IsOk());
    CHECK_FALSE(result.Value());
}

TEST_CASE("Invalid configured profile roots never fall back to a different destination", "[config][profiles]") {
    std::string variable;
#ifdef _WIN32
    variable = "LOCALAPPDATA";
#elif defined(__APPLE__)
    variable = "HOME";
#else
    SECTION("home") { variable = "HOME"; }
    SECTION("XDG configuration") { variable = "XDG_CONFIG_HOME"; }
#endif
    const auto environment = [&](const char* name) -> std::optional<std::string> {
        if (name == variable) return "relative-profile-root";
        return std::nullopt;
    };
    const auto resolved = ResolveStoredProfile(std::nullopt, false, environment);
    REQUIRE(resolved.IsErr());
    CHECK(resolved.Error().find("absolute") != std::string::npos);
    const auto explicit_yaml = ResolveStoredProfile(std::nullopt, true, environment);
    REQUIRE(explicit_yaml.IsOk());
    CHECK_FALSE(explicit_yaml.Value());
}

TEST_CASE("Headless callers without any profile root retain legacy resolution", "[config][profiles]") {
    const auto resolved = ResolveStoredProfile(std::nullopt, false,
        [](const char*) -> std::optional<std::string> { return std::nullopt; });
    REQUIRE(resolved.IsOk());
    CHECK_FALSE(resolved.Value());
}

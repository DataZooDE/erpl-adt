#include <catch2/catch_test_macros.hpp>
#include <erpl_adt/config/profile_name.hpp>

using namespace erpl_adt;

TEST_CASE("Profile names preserve explicit case and distinguish destinations", "[config][profiles]") {
    const auto dev = ProfileName::Create("DEV_001");
    const auto qa = ProfileName::Create("qas-040");
    REQUIRE(dev.IsOk());
    REQUIRE(qa.IsOk());
    CHECK(dev.Value().Value() == "DEV_001");
    CHECK(qa.Value().Value() == "qas-040");
    CHECK(ProfileName::Create(std::string(64, 'a')).IsOk());
}

TEST_CASE("Invalid profile names cannot become selectors or filesystem paths", "[config][profiles]") {
    for (const auto& name : {std::string(), std::string("../other"), std::string("/absolute"),
                            std::string("a/b"), std::string("a\\b"), std::string("--flag"),
                            std::string("DEV QAS"), std::string("a\nb"), std::string("."),
                            std::string("a\0b", 3), std::string(65, 'a')}) {
        INFO("name length=" << name.size());
        const auto result = ProfileName::Create(name);
        REQUIRE(result.IsErr());
        CHECK(result.Error().find("profile name") != std::string::npos);
        CHECK(result.Error().find('\n') == std::string::npos);
    }
}

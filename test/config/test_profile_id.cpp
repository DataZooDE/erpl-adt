#include <catch2/catch_test_macros.hpp>
#include <erpl_adt/config/profile_id.hpp>

using namespace erpl_adt;
TEST_CASE("Profile IDs provide a canonical credential-store key independent of names", "[config][profiles]") {
    const auto identifier = ProfileId::Create("0123456789abcdef0123456789abcdef");
    REQUIRE(identifier.IsOk());
    CHECK(identifier.Value().Value() == "0123456789abcdef0123456789abcdef");
    for (const auto* invalid : {"", "DEV", "dev", "../secret", "0123456789ABCDEF0123456789ABCDEF",
                               "0123456789abcdef0123456789abcdeg", "0123456789abcdef0123456789abcdef00"})
        CHECK(ProfileId::Create(invalid).IsErr());
}

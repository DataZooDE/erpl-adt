#include <catch2/catch_test_macros.hpp>
#include "../../src/adt/windows_proxy_policy.hpp"

using erpl_adt::detail::SelectWindowsHttpsProxy;

TEST_CASE("Windows HTTPS proxy selection does not silently choose an HTTP-only route", "[proxy][windows-proxy]") {
    const auto result = SelectWindowsHttpsProxy("http=plain.example:8080;socks=socks.example:1080");
    REQUIRE(result.IsErr());
}
TEST_CASE("Windows HTTPS route takes precedence over other scheme assignments", "[proxy][windows-proxy]") {
    const auto result = SelectWindowsHttpsProxy("http=plain.example:8080;https=secure.example:8443;socks=socks.example:1080");
    REQUIRE(result.IsOk());
    CHECK(result.Value() == "secure.example:8443");
}
TEST_CASE("Windows manual proxy uses exactly one route and validates it", "[proxy][windows-proxy]") {
    SECTION("single proxy and default port") {
        const auto result = SelectWindowsHttpsProxy("proxy.example");
        REQUIRE(result.IsOk());
        CHECK(result.Value() == "proxy.example:80");
    }
    SECTION("IPv6") {
        const auto result = SelectWindowsHttpsProxy("https=[::1]:8080");
        REQUIRE(result.IsOk());
        CHECK(result.Value() == "[::1]:8080");
    }
    SECTION("first route only") {
        const auto result = SelectWindowsHttpsProxy("first.example:8080 second.example:8081");
        REQUIRE(result.IsOk());
        CHECK(result.Value() == "first.example:8080");
    }
    SECTION("credentials rejected") { CHECK(SelectWindowsHttpsProxy("user:secret@proxy.example:8080").IsErr()); }
    SECTION("non-HTTP transport rejected") { CHECK(SelectWindowsHttpsProxy("https=socks://proxy.example:1080").IsErr()); }
    SECTION("empty HTTPS mapping rejected") { CHECK(SelectWindowsHttpsProxy("http=plain.example:80;https=").IsErr()); }
    SECTION("fallback DIRECT is not a proxy") { CHECK(SelectWindowsHttpsProxy("https=DIRECT").IsErr()); }
}

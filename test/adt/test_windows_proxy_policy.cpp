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

TEST_CASE("Windows explicit routing preferences precede automatic discovery", "[proxy][windows-proxy]") {
    using erpl_adt::detail::SelectWindowsProxySource;
    using erpl_adt::detail::WindowsProxySource;
    CHECK(SelectWindowsProxySource(true, true, true) == WindowsProxySource::Pac);
    CHECK(SelectWindowsProxySource(false, true, true) == WindowsProxySource::Manual);
    CHECK(SelectWindowsProxySource(false, false, true) == WindowsProxySource::AutoDetect);
    CHECK(SelectWindowsProxySource(false, false, false) == WindowsProxySource::Direct);
}
TEST_CASE("Windows PAC evaluation never discloses an ADT resource or query", "[proxy][windows-proxy]") {
    using erpl_adt::detail::WindowsPacEvaluationUrl;
    CHECK(WindowsPacEvaluationUrl("sap.example", 443) == "https://sap.example/");
    CHECK(WindowsPacEvaluationUrl("::1", 8443) == "https://[::1]:8443/");
}

TEST_CASE("Windows active proxies reject implicit loopback routing", "[proxy][windows-proxy]") {
    using erpl_adt::detail::WindowsProxyTargetIsLoopback;
    for (const auto* host : {"localhost", "LOCALHOST.", "dev.localhost", "127.0.0.1", "127.42.3.4", "::1", "[::1]", "0:0:0:0:0:0:0:1", "0::1", "0000:0::0001", "::ffff:7f00:1", "::ffff:127.0.0.1", "0.0.0.0", "::", "2130706433", "0177.0.0.1", "0x7f000001", "::1%1", "127.0x0.0.1", "0177.0x0.0.1", "0x7f.1", "::7f00:1", "::ffff:0.0.0.0", "10.010.0.1", "\xef\xbd\x8cocalhost"}) {
        INFO(host);
        CHECK(WindowsProxyTargetIsLoopback(host));
    }
    for (const auto* host : {"sap.example", "proxy-test.invalid", "localhost.example", "128.0.0.1", "10.0.0.1"}) {
        INFO(host);
        CHECK_FALSE(WindowsProxyTargetIsLoopback(host));
    }
}
TEST_CASE("Windows system bypass resolves only configured exceptions", "[proxy][windows-proxy]") {
    using erpl_adt::detail::WindowsSystemProxyBypasses;
    CHECK(WindowsSystemProxyBypasses("localhost", "localhost"));
    CHECK(WindowsSystemProxyBypasses("SAP.EXAMPLE", "other;*.example"));
    CHECK(WindowsSystemProxyBypasses("sap", "<local>"));
    CHECK_FALSE(WindowsSystemProxyBypasses("localhost", "other.example"));
    CHECK_FALSE(WindowsSystemProxyBypasses("sap.example", "<local>"));
    CHECK_FALSE(WindowsSystemProxyBypasses("::1", "<local>"));
    CHECK_FALSE(WindowsSystemProxyBypasses("localhost", ""));
    CHECK_FALSE(WindowsSystemProxyBypasses("sap", "sa?"));
    CHECK(WindowsSystemProxyBypasses("aab", "*a*b"));
}

#include <catch2/catch_test_macros.hpp>
#include <erpl_adt/core/http_proxy.hpp>
using namespace erpl_adt;
TEST_CASE("Proxy endpoints are explicit credential-free HTTP authorities", "[proxy]") {
    const auto valid = ProxyEndpoint::Create("http://proxy.example:3128");
    REQUIRE(valid.IsOk());
    CHECK(valid.Value().Host() == "proxy.example");
    CHECK(valid.Value().Port() == 3128);
    CHECK(valid.Value().Url() == "http://proxy.example:3128");
    const auto ipv6 = ProxyEndpoint::Create("http://[::1]:8080");
    REQUIRE(ipv6.IsOk());
    CHECK(ipv6.Value().Host() == "::1");
    CHECK(ipv6.Value().Url() == "http://[::1]:8080");
    for (const auto* invalid : {"proxy:8080", "https://proxy:8080", "http://user:secret@proxy:8080",
          "http://proxy/path", "http://proxy:0", "http://proxy:65536", "http://proxy:80?query",
          "http://proxy:80#fragment", "http://proxy:80/", "http://proxy:80\r\nHost:x",
          "http://:80", "http://bad..host:80", "http://[bad]:80", "http://proxy", "http://proxy:+80"}) {
        INFO(invalid);
        CHECK(ProxyEndpoint::Create(invalid).IsErr());
    }
}
TEST_CASE("Proxy bypass is exact or domain-bounded and never a loose substring", "[proxy]") {
    HttpProxyOptions options;
    options.bypass = {"sap.example", ".internal.example", "[::1]", "<local>"};
    CHECK(ProxyBypasses(options, "SAP.EXAMPLE"));
    CHECK(ProxyBypasses(options, "sap.example."));
    CHECK(ProxyBypasses(options, "app.internal.example"));
    CHECK(ProxyBypasses(options, "internal.example"));
    CHECK(ProxyBypasses(options, "::1"));
    CHECK(ProxyBypasses(options, "localhost"));
    CHECK_FALSE(ProxyBypasses(options, "evilsap.example"));
    CHECK_FALSE(ProxyBypasses(options, "notinternal.example"));
    CHECK_FALSE(ProxyBypasses(options, "sap.example.evil"));
    CHECK_FALSE(ProxyBypasses(options, "192.0.2.4"));
}
TEST_CASE("Proxy settings reject ambiguous routes and orphaned secrets", "[proxy]") {
    HttpProxyOptions options;
    CHECK(ValidateHttpProxyOptions(options).IsOk());
    options.mode = HttpProxyMode::Explicit;
    CHECK(ValidateHttpProxyOptions(options).IsErr());
    options.endpoint = ProxyEndpoint::Create("http://localhost:8080").Value();
    CHECK(ValidateHttpProxyOptions(options).IsOk());
    options.password_env = "PROXY_PASSWORD";
    CHECK(ValidateHttpProxyOptions(options).IsErr());
    options.username = "proxy-user";
    CHECK(ValidateHttpProxyOptions(options).IsOk());
    options.password_env = "BAD=NAME";
    CHECK(ValidateHttpProxyOptions(options).IsErr());
    options.password_env = "PROXY_PASSWORD";
    options.mode = HttpProxyMode::Direct;
    CHECK(ValidateHttpProxyOptions(options).IsErr());
    options = HttpProxyOptions{};
    options.mode = HttpProxyMode::Pac;
    CHECK(ValidateHttpProxyOptions(options).IsErr());
    options.pac_url = "http://localhost:8080/proxy.pac";
    CHECK(ValidateHttpProxyOptions(options).IsOk());
    options.pac_url = "http://user:secret@localhost/proxy.pac";
    CHECK(ValidateHttpProxyOptions(options).IsErr());
    options = HttpProxyOptions{};
    options.mode = HttpProxyMode::System;
    CHECK(ValidateHttpProxyOptions(options).IsOk());
    for (const auto* entry : {"*", "*.example", "http://example", "example:80", "10.0.0.0/8", "bad..host"}) {
        options.bypass = {entry};
        CHECK(ValidateHttpProxyOptions(options).IsErr());
    }
}

TEST_CASE("Proxy secrets use a dedicated environment namespace", "[proxy]") {
    HttpProxyOptions options;
    options.mode = HttpProxyMode::Explicit;
    options.endpoint = ProxyEndpoint::Create("http://localhost:3128").Value();
    options.username = "proxy-user";
    for (const auto* name : {"SAP_PASSWORD", "ERPL_ADT_PASSWORD", "GITHUB_TOKEN", "AWS_SECRET_ACCESS_KEY"}) {
        options.password_env = name;
        CHECK(ValidateHttpProxyOptions(options).IsErr());
    }
    for (const auto* name : {"PROXY_PASSWORD", "CORPORATE_PROXY_PASSWORD", "ERPL_ADT_PROXY_PASSWORD"}) {
        options.password_env = name;
        CHECK(ValidateHttpProxyOptions(options).IsOk());
    }
}

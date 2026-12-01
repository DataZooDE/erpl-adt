#include <catch2/catch_test_macros.hpp>
#include <erpl_adt/config/proxy_config.hpp>
#include <erpl_adt/config/config_loader.hpp>

using namespace erpl_adt;

TEST_CASE("Proxy configuration roundtrips only a credential reference", "[config][proxy]") {
    const nlohmann::ordered_json fields = {{"proxy_mode", "explicit"},
        {"proxy_url", "http://proxy.example:3128"}, {"proxy_bypass", "localhost,.internal"},
        {"proxy_user", "test-user"}, {"proxy_password_env", "TEST_PROXY_PASSWORD"}};
    const auto parsed = ParseProxyConfiguration(fields);
    REQUIRE(parsed.IsOk());
    REQUIRE(parsed.Value());
    REQUIRE(nlohmann::json(ExportProxyConfiguration(*parsed.Value())) == nlohmann::json(fields));
}

TEST_CASE("Proxy fields cannot silently disappear", "[config][proxy]") {
    for (const auto* value : {",localhost", "localhost,", "localhost,   ", "localhost,  ,example.test", "localhost,,example.test"}) {
        const auto result = ParseProxyConfiguration({{"proxy_mode", "explicit"},
            {"proxy_url", "http://proxy.example:3128"}, {"proxy_bypass", value}});
        REQUIRE(result.IsErr());
    }
}

TEST_CASE("RFC SNC cannot accidentally accept HTTP proxy routing", "[config][proxy]") {
    ConnectionConfig connection;
    connection.host = "sap.example.test";
    connection.auth = AuthenticationMode::Snc;
    connection.snc_library = "/tmp/provider";
    connection.snc_partner = "p:CN=test";
    connection.proxy = ParseProxyConfiguration({{"proxy_mode", "explicit"},
        {"proxy_url", "http://proxy.example:3128"}}).Value();
    const auto result = ValidateAuthentication(connection);
    REQUIRE(result.IsErr());
    REQUIRE(result.Error().message.find("proxy") != std::string::npos);
}

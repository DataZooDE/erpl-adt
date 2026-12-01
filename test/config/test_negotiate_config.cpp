#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <erpl_adt/config/config_loader.hpp>
#include <erpl_adt/config/session_factory.hpp>
#include <erpl_adt/config/profile_connection.hpp>
#include <erpl_adt/core/kerberos_principal.hpp>

using namespace erpl_adt;

TEST_CASE("Negotiate configuration selects explicit passwordless authentication", "[config][negotiate]") {
    auto mode = ParseAuthenticationMode("negotiate");
    REQUIRE(mode.IsOk());
    CHECK(mode.Value() == AuthenticationMode::Negotiate);
    CHECK(AuthenticationModeName(mode.Value()) == "negotiate");
    AppConfig config;
    config.connection.auth = mode.Value();
    config.connection.password = "saved-basic-secret";
    config.connection.password_env = "ERPL_TEST_MISSING_PASSWORD";
    const auto resolved = ResolvePasswordEnv(config);
    REQUIRE(resolved.IsOk());
    CHECK(resolved.Value().connection.password.empty());
    CHECK_FALSE(resolved.Value().connection.password_env);
}

TEST_CASE("Negotiate principal preserves exact spelling and rejects ambiguous input", "[config][negotiate]") {
    const auto principal = KerberosServicePrincipal::Create("HTTP/Sap.MixedCase.test@EXAMPLE.TEST");
    REQUIRE(principal.IsOk());
    CHECK(principal.Value().Value() == "HTTP/Sap.MixedCase.test@EXAMPLE.TEST");
    for (const auto* invalid : {"", "HTTP/host", "HTTP/@REALM", "HTTP/host@", "HTTP/host@R@X",
                               "HTTP/host/extra@R", "HTTP/ho st@R", "HTTP/host\\x@R", "ldap/host@R"}) {
        CHECK(KerberosServicePrincipal::Create(invalid).IsErr());
    }
}

TEST_CASE("Negotiate requires verified HTTPS and an explicit principal", "[config][negotiate]") {
    ConnectionConfig connection;
    connection.auth = AuthenticationMode::Negotiate;
    connection.host = "sap.example.test";
    connection.use_https = true;
    connection.kerberos_principal = KerberosServicePrincipal::Create("HTTP/sap.example.test@EXAMPLE.TEST").Value();
    SECTION("valid") { CHECK(ValidateAuthentication(connection).IsOk()); }
    SECTION("HTTP") { connection.use_https = false; CHECK(ValidateAuthentication(connection).IsErr()); }
    SECTION("unverified TLS") { CHECK(ValidateAuthentication(connection, true).IsErr()); }
    SECTION("missing principal") { connection.kerberos_principal.reset(); CHECK(ValidateAuthentication(connection).IsErr()); }
    SECTION("mixed certificate") { connection.client_certificate = "client.pem"; CHECK(ValidateAuthentication(connection).IsErr()); }
    SECTION("mixed SNC") { connection.snc_partner = "p:CN=SAP"; CHECK(ValidateAuthentication(connection).IsErr()); }
    SECTION("principal under Basic") { connection.auth = AuthenticationMode::Basic; CHECK(ValidateAuthentication(connection).IsErr()); }
}

TEST_CASE("Negotiate cannot fall through to generic HTTP before transport integration", "[config][negotiate]") {
    SessionConfiguration config;
    config.connection.auth = AuthenticationMode::Negotiate;
    config.connection.host = "sap.example.test";
    config.connection.use_https = true;
    config.connection.client = SapClient::Create("001").Value();
    config.connection.user = "DEVELOPER";
    config.connection.password = "must-not-be-sent";
    config.connection.kerberos_principal = KerberosServicePrincipal::Create("HTTP/sap.example.test@EXAMPLE.TEST").Value();
    const auto created = CreateAdtSession(config);
    REQUIRE(created.IsErr());
    CHECK(created.Error().message.find("Negotiate") != std::string::npos);
    CHECK(created.Error().message.find("must-not-be-sent") == std::string::npos);
}

TEST_CASE("Negotiate YAML and deploy CLI preserve the explicit principal", "[config][negotiate]") {
    const auto path = std::filesystem::path(__FILE__).parent_path().parent_path() / "testdata/negotiate_config.yaml";
    auto yaml = LoadFromYaml(path.string());
    REQUIRE(yaml.IsOk());
    REQUIRE(yaml.Value().connection.kerberos_principal);
    CHECK(yaml.Value().connection.kerberos_principal->Value() == "HTTP/Sap.MixedCase.test@EXAMPLE.TEST");
    CHECK(ValidateConfig(yaml.Value()).IsOk());
    const char* argv[] = {"erpl-adt", "--host", "sap.example.test", "--https", "--client", "001",
        "--auth", "negotiate", "--kerberos-principal", "HTTP/sap.example.test@EXAMPLE.TEST",
        "--repo", "https://github.com/example/example.git", "--package", "ZEXAMPLE"};
    auto cli = LoadFromCli(static_cast<int>(sizeof(argv) / sizeof(argv[0])), argv);
    REQUIRE(cli.IsOk());
    REQUIRE(cli.Value().connection.kerberos_principal);
    CHECK(ValidateConfig(cli.Value()).IsOk());
    auto merged = MergeConfigs(yaml.Value(), cli.Value());
    REQUIRE(merged.connection.kerberos_principal);
    CHECK(merged.connection.kerberos_principal->Value() == "HTTP/sap.example.test@EXAMPLE.TEST");
}

TEST_CASE("Negotiate CLI and MCP resolver ignore passwords and preserve principal provenance", "[config][negotiate]") {
    const auto path = std::filesystem::path(__FILE__).parent_path().parent_path() / "testdata/negotiate_config.yaml";
    const auto resolved = ResolveSessionConfiguration({{"config", path.string()}, {"password", "must-not-be-sent"},
        {"kerberos-principal", "HTTP/override.example.test@EXAMPLE.TEST"}});
    REQUIRE(resolved.IsOk());
    REQUIRE(resolved.Value().connection.kerberos_principal);
    CHECK(resolved.Value().connection.kerberos_principal->Value() == "HTTP/override.example.test@EXAMPLE.TEST");
    CHECK(resolved.Value().sources.at("kerberos_principal") == "flag:kerberos-principal");
    CHECK(resolved.Value().connection.password.empty());
    CHECK_FALSE(resolved.Value().connection.password_env);
    CHECK(ResolveSessionConfiguration({{"config", path.string()}, {"insecure", "true"}}).IsErr());
    CHECK(ResolveSessionConfiguration({{"config", path.string()}, {"kerberos-principal", "HTTP/host"}}).IsErr());
}

TEST_CASE("Negotiate named-profile export retains principal without password references", "[config][negotiate]") {
    ConnectionConfig connection;
    connection.host = "sap.example.test";
    connection.use_https = true;
    connection.auth = AuthenticationMode::Negotiate;
    connection.kerberos_principal = KerberosServicePrincipal::Create("HTTP/Sap.MixedCase.test@EXAMPLE.TEST").Value();
    auto profile = ExportProfileConnection(connection);
    REQUIRE(profile.IsOk());
    CHECK(profile.Value().at("auth") == "negotiate");
    CHECK(profile.Value().at("kerberos_principal") == "HTTP/Sap.MixedCase.test@EXAMPLE.TEST");
    CHECK_FALSE(profile.Value().contains("password"));
    CHECK_FALSE(profile.Value().contains("password_env"));
}

TEST_CASE("Negotiate destination overrides cannot reuse a lower-precedence principal", "[config][negotiate]") {
    const auto path = std::filesystem::path(__FILE__).parent_path().parent_path() / "testdata/negotiate_config.yaml";
    for (const auto& change : {std::pair<std::string, std::string>{"host", "other.example.test"},
                               {"port", "8443"}}) {
        CHECK(ResolveSessionConfiguration({{"config", path.string()}, change}).IsErr());
        CHECK(ResolveSessionConfiguration({{"config", path.string()}, change,
            {"kerberos-principal", "HTTP/other.example.test@EXAMPLE.TEST"}}).IsOk());
    }
    auto yaml = LoadFromYaml(path.string());
    REQUIRE(yaml.IsOk());
    AppConfig overrides;
    overrides.connection.host = "other.example.test";
    auto merged = MergeConfigs(yaml.Value(), overrides);
    CHECK_FALSE(merged.connection.kerberos_principal);
    CHECK(ValidateAuthentication(merged.connection).IsErr());
    overrides.connection.kerberos_principal = KerberosServicePrincipal::Create("HTTP/other.example.test@EXAMPLE.TEST").Value();
    CHECK(ValidateAuthentication(MergeConfigs(yaml.Value(), overrides).connection).IsOk());
}

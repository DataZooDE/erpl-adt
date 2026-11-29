#include <catch2/catch_test_macros.hpp>
#include <erpl_adt/config/config_loader.hpp>

#include <erpl_adt/config/session_factory.hpp>
#include <nlohmann/json.hpp>

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>

using namespace erpl_adt;

TEST_CASE("X509 YAML permits passwordless deploy configuration", "[config][sso]") {
    const auto path = std::filesystem::path(__FILE__).parent_path().parent_path() /
                      "testdata/x509_config.yaml";
    auto loaded = LoadFromYaml(path.string());
    REQUIRE(loaded.IsOk());
    const auto valid = ValidateConfig(loaded.Value());
    INFO((valid.IsErr() ? valid.Error().message : "valid"));
    CHECK(valid.IsOk());
    const auto resolved = ResolvePasswordEnv(loaded.Value());
    INFO((resolved.IsErr() ? resolved.Error().message : "resolved"));
    REQUIRE(resolved.IsOk());
    CHECK(resolved.Value().connection.password.empty());
}

TEST_CASE("X509 command line accepts explicit certificate authentication", "[config][sso]") {
    const char* argv[] = {"erpl-adt", "--host", "sap.example.test", "--https",
        "--client", "040", "--auth", "x509", "--client-certificate", "client.pem",
        "--client-key", "client.key", "--ca-certificate", "ca.pem",
        "--repo", "https://github.com/example/example.git", "--package", "ZEXAMPLE"};
    auto loaded = LoadFromCli(static_cast<int>(sizeof(argv) / sizeof(argv[0])), argv);
    INFO((loaded.IsErr() ? loaded.Error().message : "loaded"));
    REQUIRE(loaded.IsOk());
    CHECK(ValidateConfig(loaded.Value()).IsOk());
}

TEST_CASE("SNC command line accepts a passwordless RFC destination", "[config][sso]") {
    const char* argv[] = {"erpl-adt", "--host", "sap.example.test", "--client", "040",
        "--auth", "snc", "--sysnr", "00", "--snc-library", "sapcrypto.dll",
        "--snc-partner", "p:CN=SAPSERVER", "--snc-qop", "9",
        "--repo", "https://github.com/example/example.git", "--package", "ZEXAMPLE"};
    auto loaded = LoadFromCli(static_cast<int>(sizeof(argv) / sizeof(argv[0])), argv);
    INFO((loaded.IsErr() ? loaded.Error().message : "loaded"));
    REQUIRE(loaded.IsOk());
    CHECK(ValidateConfig(loaded.Value()).IsOk());
}


namespace {
class ProfileFixture {
public:
    ProfileFixture() : directory_(std::filesystem::temp_directory_path() /
        ("erpl-auth-profile-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))) {
        std::filesystem::create_directory(directory_);
    }
    ~ProfileFixture() { std::error_code error; std::filesystem::remove_all(directory_, error); }
    std::string Write(const std::string& name, const std::string& text) const {
        const auto path = directory_ / name;
        std::ofstream(path) << text;
        return path.string();
    }
private:
    std::filesystem::path directory_;
};
}

TEST_CASE("Connection profiles parse YAML booleans without silently selecting HTTP", "[config][sso][review-config]") {
    ProfileFixture files;
    const auto saved = files.Write(".adt.creds", "{}");
    for (const auto* spelling : {"true", "True", "TRUE", "yes", "Yes", "on", "ON"}) {
        INFO(spelling);
        const auto yaml = files.Write("profile.yaml", std::string("connection:\n  https: ") + spelling + "\n  insecure: " + spelling + "\n");
        const auto result = ResolveSessionConfiguration({{"config", yaml}}, saved);
        REQUIRE(result.IsOk());
        CHECK(result.Value().connection.use_https);
        CHECK(result.Value().options.disable_tls_verify);
    }
    for (const auto* spelling : {"false", "False", "no", "off"}) {
        const auto yaml = files.Write("profile.yaml", std::string("connection:\n  https: ") + spelling + "\n");
        const auto result = ResolveSessionConfiguration({{"config", yaml}}, saved);
        REQUIRE(result.IsOk());
        CHECK_FALSE(result.Value().connection.use_https);
    }
    for (const auto* spelling : {"1", "typo", "null"}) {
        INFO(spelling);
        const auto yaml = files.Write("profile.yaml", std::string("connection:\n  https: ") + spelling + "\n");
        CHECK(ResolveSessionConfiguration({{"config", yaml}}, saved).IsErr());
    }
}

TEST_CASE("Explicit authentication switches discard credentials of the previous saved mode", "[config][sso][review-config]") {
    ProfileFixture files;
    for (const auto* previous : {"basic", "x509", "snc"}) {
        for (const auto* next : {"basic", "x509", "snc"}) {
            if (std::string(previous) == next) continue;
            INFO(std::string(previous) + " -> " + next);
            nlohmann::json profile = {{"auth", previous}, {"host", "example.test"}, {"user", "PREVIOUS"}};
            if (std::string(previous) != "snc") profile["use_https"] = true;
            if (std::string(previous) == "x509") { profile["client_certificate"] = "old.pem"; profile["client_key"] = "old.key"; }
            if (std::string(previous) == "snc") { profile["snc_library"] = "old.so"; profile["snc_partner"] = "p:CN=OLD"; profile["sysnr"] = "01"; }
            const auto saved = files.Write(".adt.creds", profile.dump());
            std::map<std::string, std::string> flags{{"auth", next}};
            if (std::string(next) == "snc") { flags["snc-library"] = "trusted.so"; flags["snc-partner"] = "p:CN=NEW"; }
            const auto result = ResolveSessionConfiguration(flags, saved);
            REQUIRE(result.IsOk());
            CHECK_FALSE(result.Value().connection.client_certificate.has_value());
            CHECK_FALSE(result.Value().connection.client_key.has_value());
            CHECK(result.Value().connection.user != "PREVIOUS");
            if (std::string(next) == "snc") CHECK_FALSE(result.Value().connection.use_https);
            else CHECK_FALSE(result.Value().connection.snc_partner.has_value());
        }
    }
}

TEST_CASE("Explicit config replaces even a malformed implicit profile", "[config][sso][review-config]") {
    ProfileFixture files;
    const auto saved = files.Write(".adt.creds", "malformed");
    const auto yaml = files.Write("profile.yaml", "connection:\n  host: explicitly-selected.test\n");
    CHECK(ResolveSessionConfiguration({}, saved).IsErr());
    const auto result = ResolveSessionConfiguration({{"config", yaml}}, saved);
    REQUIRE(result.IsOk());
    CHECK(result.Value().connection.host == "explicitly-selected.test");
}

TEST_CASE("Implicit profiles cannot authorize loading an SNC native library", "[config][sso][review-config]") {
    ProfileFixture files;
    const auto saved = files.Write(".adt.creds", R"({"auth":"snc","snc_library":"untrusted.so","snc_partner":"p:CN=SAP"})");
    const auto implicit = ResolveSessionConfiguration({}, saved);
    REQUIRE(implicit.IsErr());
    CHECK(implicit.Error().message.find("--snc-library") != std::string::npos);
    const auto explicit_flag = ResolveSessionConfiguration({{"snc-library", "trusted.so"}}, saved);
    REQUIRE(explicit_flag.IsOk());
    CHECK(explicit_flag.Value().connection.snc_library == "trusted.so");
    const auto yaml = files.Write("profile.yaml", "connection:\n  auth: snc\n  snc_library: configured.so\n  snc_partner: p:CN=SAP\n");
    const auto explicit_config = ResolveSessionConfiguration({{"config", yaml}}, saved);
    REQUIRE(explicit_config.IsOk());
    CHECK(explicit_config.Value().connection.snc_library == "configured.so");
}

TEST_CASE("Explicit incompatible credentials remain visible to authentication validation", "[config][sso][review-config]") {
    ProfileFixture files;
    const auto saved = files.Write(".adt.creds", R"({"auth":"x509","client_certificate":"old.pem","client_key":"old.key"})");
    const auto result = ResolveSessionConfiguration({{"auth", "basic"}, {"password", "DUMMY"}, {"client-certificate", "explicit.pem"}}, saved);
    REQUIRE(result.IsOk());
    CHECK(result.Value().connection.client_certificate == "explicit.pem");
    const auto session = CreateAdtSession(result.Value());
    REQUIRE(session.IsErr());
    CHECK(session.Error().message.find("requires --auth x509") != std::string::npos);
}

TEST_CASE("Windows thumbprint selection tolerates certmgr formatting without hiding invalid characters", "[config][sso][review-config]") {
    ProfileFixture files;
    const auto saved = files.Write(".adt.creds", "{}");
    const std::string thumbprint = "0123456789abcdef0123456789abcdef01234567";
    const auto resolved = ResolveSessionConfiguration({{"auth", "x509"}, {"https", "true"},
        {"client-certificate-thumbprint", "\xE2\x80\x8E" + thumbprint.substr(0, 20) + " " + thumbprint.substr(20)}}, saved);
    REQUIRE(resolved.IsOk());
    CHECK(resolved.Value().connection.client_certificate_thumbprint == thumbprint);
    CHECK(ValidateAuthentication(resolved.Value().connection).IsOk());
    auto invalid = resolved.Value().connection;
    invalid.client_certificate_thumbprint = thumbprint + "!";
    CHECK(ValidateAuthentication(invalid).IsErr());
}

TEST_CASE("Explicit boolean flags reject malformed values instead of disabling TLS", "[config][sso][review-config]") {
    ProfileFixture files;
    const auto saved = files.Write(".adt.creds", "{}");
    CHECK(ResolveSessionConfiguration({{"https", "nonsense"}}, saved).IsErr());
    CHECK(ResolveSessionConfiguration({{"insecure", "nonsense"}}, saved).IsErr());
    const auto valid = ResolveSessionConfiguration({{"https", "True"}}, saved);
    REQUIRE(valid.IsOk());
    CHECK(valid.Value().connection.use_https);
}

TEST_CASE("Explicit YAML profile does not inherit conflicting saved credentials", "[config][sso][review-config]") {
    ProfileFixture files;
    const auto saved = files.Write(".adt.creds", R"({"auth":"snc","snc_library":"old.so","snc_partner":"p:CN=OLD"})");
    const auto yaml = files.Write("profile.yaml", "connection:\n  auth: basic\n  user: DUMMY\n  password: DUMMY\n");
    const auto result = ResolveSessionConfiguration({{"config", yaml}}, saved);
    REQUIRE(result.IsOk());
    CHECK_FALSE(result.Value().connection.snc_library.has_value());
    CHECK_FALSE(result.Value().connection.snc_partner.has_value());
    CHECK(ValidateAuthentication(result.Value().connection).IsOk());
}

TEST_CASE("SNC library and HTTPS environment settings are explicit trusted inputs", "[config][sso][review-config]") {
    class EnvironmentValue {
    public:
        EnvironmentValue(std::string name, const std::string& value) : name_(std::move(name)) {
            if (const auto* previous = std::getenv(name_.c_str())) previous_ = previous;
            Set(value.c_str());
        }
        ~EnvironmentValue() { Set(previous_ ? previous_->c_str() : nullptr); }
        EnvironmentValue(const EnvironmentValue&) = delete;
        EnvironmentValue& operator=(const EnvironmentValue&) = delete;
    private:
        void Set(const char* value) const {
#ifdef _WIN32
            _putenv_s(name_.c_str(), value ? value : "");
#else
            if (value) ::setenv(name_.c_str(), value, 1);
            else ::unsetenv(name_.c_str());
#endif
        }
        std::string name_;
        std::optional<std::string> previous_;
    };
    ProfileFixture files;
    const auto saved = files.Write(".adt.creds", R"({"auth":"snc","snc_library":"untrusted.so","snc_partner":"p:CN=SAP"})");
    const EnvironmentValue library("ERPL_ADT_SNC_LIBRARY", "trusted-env.so");
    const auto snc = ResolveSessionConfiguration({}, saved);
    REQUIRE(snc.IsOk());
    CHECK(snc.Value().connection.snc_library == "trusted-env.so");
    {
        const EnvironmentValue https("ERPL_ADT_HTTPS", "True");
        const auto resolved = ResolveSessionConfiguration({{"auth", "basic"}}, saved);
        REQUIRE(resolved.IsOk());
        CHECK(resolved.Value().connection.use_https);
    }
    {
        const EnvironmentValue https("ERPL_ADT_HTTPS", "typo");
        CHECK(ResolveSessionConfiguration({{"auth", "basic"}}, saved).IsErr());
    }
}

TEST_CASE("Windows certificate selection discards only inherited CA trust", "[config][sso][review-d5]") {
    ProfileFixture files;
    const auto saved = files.Write(".adt.creds",
        R"({"auth":"basic","use_https":true,"ca_certificate":"previous-ca.pem","user":"OLD"})");
    std::map<std::string, std::string> flags{{"auth", "x509"},
        {"client-certificate-thumbprint", "0123456789abcdef0123456789abcdef01234567"}};
    SECTION("saved Basic CA cannot block an explicit native certificate selection") {
        const auto resolved = ResolveSessionConfiguration(flags, saved);
        REQUIRE(resolved.IsOk());
        CHECK_FALSE(resolved.Value().connection.ca_certificate.has_value());
        CHECK(ValidateAuthentication(resolved.Value().connection).IsOk());
    }
    SECTION("an explicitly supplied CA remains an incompatible configuration") {
        flags["ca-certificate"] = "explicit-ca.pem";
        const auto resolved = ResolveSessionConfiguration(flags, saved);
        REQUIRE(resolved.IsOk());
        CHECK(resolved.Value().connection.ca_certificate == "explicit-ca.pem");
        CHECK(ValidateAuthentication(resolved.Value().connection).IsErr());
    }
    SECTION("explicit YAML trust is not silently ignored") {
        flags["config"] = files.Write("native.yaml", "connection:\n  auth: x509\n  https: true\n  ca_certificate: yaml-ca.pem\n");
        const auto resolved = ResolveSessionConfiguration(flags, saved);
        REQUIRE(resolved.IsOk());
        CHECK(resolved.Value().connection.ca_certificate == "yaml-ca.pem");
        CHECK(ValidateAuthentication(resolved.Value().connection).IsErr());
    }
    SECTION("PEM authentication retains the saved server CA") {
        flags.erase("client-certificate-thumbprint");
        flags["client-certificate"] = "new.pem";
        flags["client-key"] = "new.key";
        const auto resolved = ResolveSessionConfiguration(flags, saved);
        REQUIRE(resolved.IsOk());
        CHECK(resolved.Value().connection.ca_certificate == "previous-ca.pem");
        CHECK(ValidateAuthentication(resolved.Value().connection).IsOk());
    }
}

TEST_CASE("Explicit X509 selectors replace the saved credential family only", "[config][sso][review-selector]") {
    ProfileFixture files;
    const std::string thumbprint = "0123456789abcdef0123456789abcdef01234567";
    const auto pem_saved = files.Write("pem.creds",
        R"({"auth":"x509","use_https":true,"client_certificate":"saved.pem","client_key":"saved.key","ca_certificate":"saved-ca.pem"})");
    const auto native_saved = files.Write("native.creds", nlohmann::json({
        {"auth", "x509"}, {"use_https", true}, {"client_certificate_thumbprint", thumbprint}}).dump());
    SECTION("native selector replaces the implicit PEM pair and CA") {
        const auto resolved = ResolveSessionConfiguration({{"client-certificate-thumbprint", thumbprint}}, pem_saved);
        REQUIRE(resolved.IsOk());
        CHECK_FALSE(resolved.Value().connection.client_certificate.has_value());
        CHECK_FALSE(resolved.Value().connection.client_key.has_value());
        CHECK_FALSE(resolved.Value().connection.ca_certificate.has_value());
        CHECK(ValidateAuthentication(resolved.Value().connection).IsOk());
    }
    SECTION("PEM selector replaces the implicit native thumbprint") {
        const auto resolved = ResolveSessionConfiguration(
            {{"client-certificate", "new.pem"}, {"client-key", "new.key"}}, native_saved);
        REQUIRE(resolved.IsOk());
        CHECK_FALSE(resolved.Value().connection.client_certificate_thumbprint.has_value());
        CHECK(ValidateAuthentication(resolved.Value().connection).IsOk());
    }
    SECTION("an explicit incomplete PEM pair does not fall back to saved native identity") {
        const auto resolved = ResolveSessionConfiguration({{"client-certificate", "new.pem"}}, native_saved);
        REQUIRE(resolved.IsOk());
        CHECK_FALSE(resolved.Value().connection.client_certificate_thumbprint.has_value());
        CHECK(ValidateAuthentication(resolved.Value().connection).IsErr());
    }
    SECTION("two explicitly selected credential families still reject") {
        const auto resolved = ResolveSessionConfiguration({{"client-certificate", "new.pem"},
            {"client-key", "new.key"}, {"client-certificate-thumbprint", thumbprint}}, pem_saved);
        REQUIRE(resolved.IsOk());
        CHECK(ValidateAuthentication(resolved.Value().connection).IsErr());
    }
    SECTION("selected YAML credentials are explicit and cannot be silently discarded") {
        const auto yaml = files.Write("pem.yaml", "connection:\n  auth: x509\n  https: true\n  client_certificate: configured.pem\n  client_key: configured.key\n");
        const auto resolved = ResolveSessionConfiguration({{"config", yaml}, {"client-certificate-thumbprint", thumbprint}}, native_saved);
        REQUIRE(resolved.IsOk());
        CHECK(resolved.Value().connection.client_certificate == "configured.pem");
        CHECK(ValidateAuthentication(resolved.Value().connection).IsErr());
    }
}

TEST_CASE("Message-server YAML retains a complete SNC route without a direct host", "[config][sso][message-server]") {
    ProfileFixture files;
    const auto path = files.Write("group.yaml",
        "connection:\n  auth: snc\n  client: '001'\n  snc_library: /opt/sap/libsapcrypto.so\n"
        "  snc_partner: p:CN=A4H\n  message_server_host: ms.example.test\n"
        "  message_server_service: '3601'\n  system_id: A4H\n  logon_group: PUBLIC\n");
    const auto loaded = LoadFromYaml(path);
    REQUIRE(loaded.IsOk());
    REQUIRE(loaded.Value().connection.message_server);
    CHECK(loaded.Value().connection.host.empty());
    CHECK(loaded.Value().connection.message_server->LogonGroup() == "PUBLIC");
    CHECK(ValidateAuthentication(loaded.Value().connection, false).IsOk());
}

TEST_CASE("Message-server YAML cannot silently ignore a partial route", "[config][sso][message-server]") {
    ProfileFixture files;
    for (const auto* field : {"message_server_host: ms.example.test", "message_server_service: '3601'",
                              "system_id: A4H", "logon_group: PUBLIC"}) {
        const auto path = files.Write("partial.yaml", std::string("connection:\n  auth: snc\n  ") + field + "\n");
        CHECK(LoadFromYaml(path).IsErr());
    }
}

TEST_CASE("Message-server routes reject conflicting direct and HTTP authentication settings", "[config][sso][message-server]") {
    ConnectionConfig connection;
    connection.auth = AuthenticationMode::Snc;
    connection.snc_library = "/opt/sap/libsapcrypto.so";
    connection.snc_partner = "p:CN=A4H";
    connection.message_server = MessageServerRoute::Create("ms.example.test", "3601", "A4H", "PUBLIC").Value();
    REQUIRE(ValidateAuthentication(connection, false).IsOk());
    SECTION("Direct host") { connection.host = "direct.example.test"; }
    SECTION("Direct system number") { connection.sysnr = "00"; }
    SECTION("Basic authentication") { connection.auth = AuthenticationMode::Basic; connection.snc_library.reset(); connection.snc_partner.reset(); }
    CHECK(ValidateAuthentication(connection, false).IsErr());
}

TEST_CASE("Deploy CLI accepts message-server routing instead of a direct host", "[config][sso][message-server]") {
    const char* argv[] = {"erpl-adt", "--auth", "snc", "--client", "001",
        "--message-server-host", "ms.example.test", "--message-server-service", "3601",
        "--message-server-sid", "A4H", "--logon-group", "PUBLIC",
        "--snc-library", "/opt/sap/libsapcrypto.so", "--snc-partner", "p:CN=A4H",
        "--repo", "https://github.com/example/example.git", "--package", "ZEXAMPLE"};
    const auto loaded = LoadFromCli(static_cast<int>(sizeof(argv) / sizeof(argv[0])), argv);
    REQUIRE(loaded.IsOk());
    REQUIRE(loaded.Value().connection.message_server);
    CHECK(loaded.Value().connection.message_server->Host() == "ms.example.test");
    CHECK(ValidateConfig(loaded.Value()).IsOk());
}

TEST_CASE("Deploy merges replace route families without retaining the previous destination", "[config][sso][message-server]") {
    AppConfig base;
    base.connection.auth = AuthenticationMode::Snc;
    base.connection.snc_library = "/opt/sap/libsapcrypto.so";
    base.connection.snc_partner = "p:CN=A4H";
    AppConfig override;
    const auto route = MessageServerRoute::Create("ms.test", "3601", "A4H", "PUBLIC").Value();
    SECTION("group replaces direct") {
        base.connection.host = "old.test";
        base.connection.sysnr = "07";
        override.connection.message_server = route;
        const auto merged = MergeConfigs(base, override);
        REQUIRE(merged.connection.message_server);
        CHECK(merged.connection.host.empty());
        CHECK_FALSE(merged.connection.sysnr);
        CHECK(ValidateAuthentication(merged.connection, false).IsOk());
    }
    SECTION("direct replaces group") {
        base.connection.message_server = route;
        override.connection.host = "new.test";
        const auto merged = MergeConfigs(base, override);
        CHECK_FALSE(merged.connection.message_server);
        CHECK(merged.connection.host == "new.test");
        CHECK(ValidateAuthentication(merged.connection, false).IsOk());
    }
    SECTION("same source ambiguity is rejected") {
        override.connection.message_server = route;
        override.connection.host = "new.test";
        CHECK(ValidateAuthentication(MergeConfigs(base, override).connection, false).IsErr());
    }
}

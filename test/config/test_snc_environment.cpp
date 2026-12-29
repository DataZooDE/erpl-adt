// SNC-only settings from the environment (GitHub #153). SAP_SYSNR is a common
// name that other SAP tools read for RFC, so finding it in the environment is
// no request for SNC. A flag or a configuration file is one.
#include <catch2/catch_test_macros.hpp>
#include <erpl_adt/config/config_loader.hpp>
#include <erpl_adt/config/session_factory.hpp>

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace erpl_adt;

namespace {

class ScopedEnvironment {
public:
    ScopedEnvironment(std::string name, const std::string& value) : name_(std::move(name)) {
        if (const auto* previous = std::getenv(name_.c_str())) previous_ = previous;
        Set(value.c_str());
    }
    ~ScopedEnvironment() { Set(previous_ ? previous_->c_str() : nullptr); }
    ScopedEnvironment(const ScopedEnvironment&) = delete;
    ScopedEnvironment& operator=(const ScopedEnvironment&) = delete;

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

class TemporaryFile {
public:
    explicit TemporaryFile(const std::string& text)
        : path_(std::filesystem::temp_directory_path() / ("erpl-snc-env-" +
              std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".yaml")) {
        std::ofstream(path_) << text;
    }
    ~TemporaryFile() { std::error_code error; std::filesystem::remove(path_, error); }
    TemporaryFile(const TemporaryFile&) = delete;
    TemporaryFile& operator=(const TemporaryFile&) = delete;
    std::string Path() const { return path_.string(); }

private:
    std::filesystem::path path_;
};

const std::string kNoSavedProfile = "does-not-exist/.adt.creds";
const std::map<std::string, std::string> kBasic{
    {"host", "sap.test"}, {"user", "DEMO"}, {"password", "x"}, {"client", "001"}};
const std::map<std::string, std::string> kSnc{
    {"auth", "snc"}, {"client", "001"}, {"snc-library", "/opt/sap/libsapcrypto.so"}, {"snc-partner", "p:CN=A4H"}};
const std::string kGroupYaml =
    "connection:\n  auth: snc\n  client: '001'\n  snc_library: /opt/sap/libsapcrypto.so\n"
    "  snc_partner: p:CN=A4H\n  message_server_host: ms.test\n  message_server_service: '3601'\n"
    "  system_id: A4H\n  logon_group: PUBLIC\n";

}  // namespace

TEST_CASE("Basic authentication ignores each SNC setting of the environment", "[config][sso][issue-153]") {
    const std::vector<std::pair<std::string, std::string>> settings = {
        {"SYSNR", "sysnr"}, {"SNC_LIBRARY", "snc_library"}, {"SNC_PARTNER", "snc_partner"},
        {"SNC_NAME", "snc_name"}, {"SNC_QOP", "snc_qop"},
        {"MESSAGE_SERVER_HOST", "message_server_host"}, {"MESSAGE_SERVER_SERVICE", "message_server_service"},
        {"MESSAGE_SERVER_SID", "system_id"}, {"LOGON_GROUP", "logon_group"}};
    for (const auto& setting : settings) {
        for (const std::string prefix : {"SAP_", "ERPL_ADT_"}) {
            const auto name = prefix + setting.first;
            INFO(name);
            const ScopedEnvironment variable(name, "00");
            const auto resolved = ResolveSessionConfiguration(kBasic, kNoSavedProfile);
            INFO((resolved.IsErr() ? resolved.Error().message : "resolved"));
            CHECK(resolved.IsOk());
            if (resolved.IsErr()) continue;
            CHECK(resolved.Value().connection.host == "sap.test");
            CHECK(resolved.Value().sources.at(setting.second) == "ignored:environment:" + name);
            CHECK(CreateAdtSession(resolved.Value()).IsOk());
        }
    }
}

TEST_CASE("Basic authentication ignores a complete message-server route of the environment", "[config][sso][issue-153]") {
    const ScopedEnvironment host("SAP_MESSAGE_SERVER_HOST", "ms.test");
    const ScopedEnvironment service("SAP_MESSAGE_SERVER_SERVICE", "3601");
    const ScopedEnvironment sid("SAP_MESSAGE_SERVER_SID", "A4H");
    const ScopedEnvironment group("SAP_LOGON_GROUP", "PUBLIC");
    const auto resolved = ResolveSessionConfiguration(kBasic, kNoSavedProfile);
    INFO((resolved.IsErr() ? resolved.Error().message : "resolved"));
    REQUIRE(resolved.IsOk());
    CHECK_FALSE(resolved.Value().connection.message_server.has_value());
    CHECK(resolved.Value().connection.host == "sap.test");
}

TEST_CASE("SNC still reads its settings from the environment", "[config][sso][issue-153]") {
    auto flags = kSnc;
    flags["host"] = "sap.test";
    const ScopedEnvironment sysnr("SAP_SYSNR", "42");
    const ScopedEnvironment qop("SAP_SNC_QOP", "3");
    const auto resolved = ResolveSessionConfiguration(flags, kNoSavedProfile);
    REQUIRE(resolved.IsOk());
    CHECK(resolved.Value().connection.sysnr == "42");
    CHECK(resolved.Value().connection.snc_qop == "3");
    CHECK(resolved.Value().sources.at("sysnr") == "environment:SAP_SYSNR");
}

TEST_CASE("An SNC setting typed or configured without SNC is refused by name and origin", "[config][sso][issue-153]") {
    auto flags = kBasic;
    std::string expected;
    std::optional<TemporaryFile> file;
    SECTION("flag") {
        flags["sysnr"] = "00";
        expected = "sysnr (flag:sysnr)";
    }
    SECTION("flag while the environment has it, too") {
        flags["snc-partner"] = "p:CN=A4H";
        expected = "snc_partner (flag:snc-partner)";
    }
    SECTION("configuration file") {
        file.emplace("connection:\n  host: sap.test\n  sysnr: '00'\n");
        flags["config"] = file->Path();
        expected = "sysnr (config)";
    }
    const ScopedEnvironment sysnr("SAP_SYSNR", "42");
    const ScopedEnvironment partner("SAP_SNC_PARTNER", "p:CN=OTHER");
    const auto resolved = ResolveSessionConfiguration(flags, kNoSavedProfile);
    REQUIRE(resolved.IsOk());
    const auto session = CreateAdtSession(resolved.Value());
    REQUIRE(session.IsErr());
    INFO(session.Error().message);
    CHECK(session.Error().message == "SNC settings require --auth snc: " + expected);
}

TEST_CASE("A system number of the environment does not compete with a logon group", "[config][sso][issue-153]") {
    const ScopedEnvironment sysnr("SAP_SYSNR", "42");
    SECTION("route of a configuration file") {
        const TemporaryFile file(kGroupYaml);
        const auto resolved = ResolveSessionConfiguration({{"config", file.Path()}}, kNoSavedProfile);
        INFO((resolved.IsErr() ? resolved.Error().message : "resolved"));
        REQUIRE(resolved.IsOk());
        REQUIRE(resolved.Value().connection.message_server.has_value());
        CHECK(resolved.Value().connection.message_server->Host() == "ms.test");
        CHECK_FALSE(resolved.Value().connection.sysnr.has_value());
    }
    SECTION("route of the environment") {
        const ScopedEnvironment host("SAP_MESSAGE_SERVER_HOST", "ms.test");
        const ScopedEnvironment service("SAP_MESSAGE_SERVER_SERVICE", "3601");
        const ScopedEnvironment sid("SAP_MESSAGE_SERVER_SID", "A4H");
        const ScopedEnvironment group("SAP_LOGON_GROUP", "PUBLIC");
        const auto resolved = ResolveSessionConfiguration(kSnc, kNoSavedProfile);
        INFO((resolved.IsErr() ? resolved.Error().message : "resolved"));
        REQUIRE(resolved.IsOk());
        CHECK(resolved.Value().connection.message_server.has_value());
    }
    SECTION("an explicit direct host still replaces the route and takes the number") {
        const TemporaryFile file(kGroupYaml);
        const auto resolved = ResolveSessionConfiguration(
            {{"config", file.Path()}, {"host", "direct.test"}}, kNoSavedProfile);
        REQUIRE(resolved.IsOk());
        CHECK_FALSE(resolved.Value().connection.message_server.has_value());
        CHECK(resolved.Value().connection.sysnr == "42");
    }
    SECTION("a typed system number still needs a host") {
        const TemporaryFile file(kGroupYaml);
        CHECK(ResolveSessionConfiguration({{"config", file.Path()}, {"sysnr", "00"}}, kNoSavedProfile).IsErr());
    }
}

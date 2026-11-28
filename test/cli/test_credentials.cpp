#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/cli/command_executor.hpp>
#include <nlohmann/json.hpp>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

#ifdef _WIN32
#include <stdlib.h>  // _putenv_s
#endif

using namespace erpl_adt;

// ===========================================================================
// Helper: RAII cleanup of .adt.creds in a temp directory
// ===========================================================================

namespace {

namespace fs = std::filesystem;

// Change to a temp directory and restore on destruction.
struct TempDirGuard {
    fs::path original_dir;
    fs::path temp_dir;

    explicit TempDirGuard(const fs::path& dir) {
        original_dir = fs::current_path();
        temp_dir = dir;
        fs::current_path(temp_dir);
    }
    ~TempDirGuard() {
        // Clean up .adt.creds if it exists.
        std::remove(".adt.creds");
        fs::current_path(original_dir);
    }
};

fs::path MakeTempDir() {
    auto base = fs::temp_directory_path() / "erpl_adt_test";
    fs::create_directories(base);
    // Use a unique subdir per call.
    static int counter = 0;
    auto dir = base / std::to_string(++counter);
    fs::create_directories(dir);
    return dir;
}

void SetEnv(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}

void UnsetEnv(const char* name) {
#ifdef _WIN32
    _putenv_s(name, "");
#else
    unsetenv(name);
#endif
}

} // namespace

// ===========================================================================
// HandleLogin / HandleLogout via CLI dispatch
// ===========================================================================

TEST_CASE("login: saves .adt.creds file", "[cli][credentials]") {
    auto tmp = MakeTempDir();
    TempDirGuard guard(tmp);

    const char* argv[] = {
        "erpl-adt", "login",
        "--host", "myhost.example.com",
        "--port", "44300",
        "--user", "DEVUSER",
        "--password", "secret123",
        "--client", "100",
        "--https=true"
    };
    int rc = HandleLogin(13, argv);
    CHECK(rc == 0);

    // Verify file exists and contains expected JSON.
    std::ifstream ifs(".adt.creds");
    REQUIRE(ifs.good());
    std::string content((std::istreambuf_iterator<char>(ifs)),
                        std::istreambuf_iterator<char>());
    REQUIRE(!content.empty());

    // Parse and verify fields.
    auto j = nlohmann::json::parse(content);
    CHECK(j["host"] == "myhost.example.com");
    CHECK(j["port"] == 44300);
    CHECK(j["user"] == "DEVUSER");
    CHECK(j["password"] == "secret123");
    CHECK(j["client"] == "100");
    CHECK(j["use_https"] == true);
}

TEST_CASE("login: default port and client", "[cli][credentials]") {
    auto tmp = MakeTempDir();
    TempDirGuard guard(tmp);

    const char* argv[] = {
        "erpl-adt", "login",
        "--host", "myhost",
        "--user", "DEV",
        "--password", "pass"
    };
    int rc = HandleLogin(8, argv);
    CHECK(rc == 0);

    std::ifstream ifs(".adt.creds");
    REQUIRE(ifs.good());
    auto j = nlohmann::json::parse(ifs);
    CHECK(j["port"] == 50000);
    CHECK(j["client"] == "001");
    CHECK(j["use_https"] == false);
}

TEST_CASE("login: missing --host returns 99", "[cli][credentials]") {
    auto tmp = MakeTempDir();
    TempDirGuard guard(tmp);

    const char* argv[] = {
        "erpl-adt", "login",
        "--user", "DEV",
        "--password", "pass"
    };
    int rc = HandleLogin(6, argv);
    CHECK(rc == 99);
}

TEST_CASE("login: missing --password returns 99", "[cli][credentials]") {
    auto tmp = MakeTempDir();
    TempDirGuard guard(tmp);

    // Ensure SAP_PASSWORD env var doesn't interfere.
    UnsetEnv("SAP_PASSWORD");

    const char* argv[] = {
        "erpl-adt", "login",
        "--host", "myhost",
        "--user", "DEV"
    };
    int rc = HandleLogin(6, argv);
    CHECK(rc == 99);
}

TEST_CASE("login: invalid --port returns 99", "[cli][credentials]") {
    auto tmp = MakeTempDir();
    TempDirGuard guard(tmp);

    const char* argv[] = {
        "erpl-adt", "login",
        "--host", "myhost",
        "--user", "DEV",
        "--password", "pass",
        "--port", "not-a-number"
    };
    int rc = HandleLogin(10, argv);
    CHECK(rc == 99);

    std::ifstream ifs(".adt.creds");
    CHECK_FALSE(ifs.good());
}

TEST_CASE("login: invalid --client returns 99", "[cli][credentials]") {
    auto tmp = MakeTempDir();
    TempDirGuard guard(tmp);

    const char* argv[] = {
        "erpl-adt", "login",
        "--host", "myhost",
        "--user", "DEV",
        "--password", "pass",
        "--client", "12"
    };
    int rc = HandleLogin(10, argv);
    CHECK(rc == 99);

    std::ifstream ifs(".adt.creds");
    CHECK_FALSE(ifs.good());
}

TEST_CASE("logout: deletes .adt.creds file", "[cli][credentials]") {
    auto tmp = MakeTempDir();
    TempDirGuard guard(tmp);

    // Create a dummy creds file.
    {
        std::ofstream ofs(".adt.creds");
        ofs << R"({"host":"x"})";
    }

    int rc = HandleLogout();
    CHECK(rc == 0);

    // File should be gone.
    std::ifstream ifs(".adt.creds");
    CHECK_FALSE(ifs.good());
}

TEST_CASE("logout: succeeds even when no creds file", "[cli][credentials]") {
    auto tmp = MakeTempDir();
    TempDirGuard guard(tmp);

    int rc = HandleLogout();
    CHECK(rc == 0);
}

TEST_CASE("login: password-env fallback works", "[cli][credentials]") {
    auto tmp = MakeTempDir();
    TempDirGuard guard(tmp);

    SetEnv("TEST_LOGIN_PW", "envpass");

    const char* argv[] = {
        "erpl-adt", "login",
        "--host", "myhost",
        "--user", "DEV",
        "--password-env", "TEST_LOGIN_PW"
    };
    int rc = HandleLogin(8, argv);
    CHECK(rc == 0);

    std::ifstream ifs(".adt.creds");
    REQUIRE(ifs.good());
    auto j = nlohmann::json::parse(ifs);
    CHECK(j["password"] == "envpass");

    UnsetEnv("TEST_LOGIN_PW");
}

// ===========================================================================
// IsNewStyleCommand does NOT match login/logout
// ===========================================================================

TEST_CASE("IsNewStyleCommand: login is NOT a new-style command",
          "[cli][credentials]") {
    const char* argv[] = {"erpl-adt", "login", "--host", "x"};
    CHECK_FALSE(IsNewStyleCommand(4, argv));
}

TEST_CASE("IsNewStyleCommand: logout is NOT a new-style command",
          "[cli][credentials]") {
    const char* argv[] = {"erpl-adt", "logout"};
    CHECK_FALSE(IsNewStyleCommand(2, argv));
}

// ===========================================================================
// CredentialsFileHasLooseMode — POSIX permission audit
// ===========================================================================

#ifndef _WIN32
#include <sys/stat.h>

TEST_CASE("CredentialsFileHasLooseMode: chmod 600 is tight", "[cli][credentials]") {
    auto tmp = MakeTempDir();
    auto path = (tmp / "creds_600.json").string();
    {
        std::ofstream ofs(path);
        ofs << "{}";
    }
    chmod(path.c_str(), S_IRUSR | S_IWUSR);
    CHECK_FALSE(CredentialsFileHasLooseMode(path));
    std::remove(path.c_str());
}

TEST_CASE("CredentialsFileHasLooseMode: chmod 644 is loose", "[cli][credentials]") {
    auto tmp = MakeTempDir();
    auto path = (tmp / "creds_644.json").string();
    {
        std::ofstream ofs(path);
        ofs << "{}";
    }
    chmod(path.c_str(), S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
    CHECK(CredentialsFileHasLooseMode(path));
    std::remove(path.c_str());
}

TEST_CASE("CredentialsFileHasLooseMode: chmod 640 group-readable is loose",
          "[cli][credentials]") {
    auto tmp = MakeTempDir();
    auto path = (tmp / "creds_640.json").string();
    {
        std::ofstream ofs(path);
        ofs << "{}";
    }
    chmod(path.c_str(), S_IRUSR | S_IWUSR | S_IRGRP);
    CHECK(CredentialsFileHasLooseMode(path));
    std::remove(path.c_str());
}

TEST_CASE("CredentialsFileHasLooseMode: nonexistent file returns false",
          "[cli][credentials]") {
    CHECK_FALSE(CredentialsFileHasLooseMode("/tmp/erpl_adt_does_not_exist_xyz"));
}
#endif

TEST_CASE("login: X509 stores references without a password or assumed user", "[cli][credentials][sso]") {
    auto tmp = MakeTempDir();
    TempDirGuard guard(tmp);
    // macOS resolves /var to /private/var when reporting the working directory.
    const auto directory = fs::current_path();
    const char* argv[] = {"erpl-adt", "login", "--host", "sap.example.test",
        "--https=true", "--auth", "x509", "--client-certificate", "client.pem",
        "--client-key", "client.key", "--ca-certificate", "ca.pem"};
    const int rc = HandleLogin(static_cast<int>(sizeof(argv) / sizeof(argv[0])), argv);
    REQUIRE(rc == 0);
    std::ifstream input(".adt.creds");
    REQUIRE(input.good());
    const auto saved = nlohmann::json::parse(input);
    CHECK(saved.at("auth") == "x509");
    CHECK(saved.at("client_certificate") == (directory / "client.pem").string());
    CHECK(saved.at("client_key") == (directory / "client.key").string());
    CHECK(saved.at("ca_certificate") == (directory / "ca.pem").string());
    CHECK(saved.value("password", "").empty());
    CHECK(saved.value("user", "").empty());
}

TEST_CASE("login: SNC stores destination references without password", "[cli][credentials][sso]") {
    auto tmp = MakeTempDir();
    TempDirGuard guard(tmp);
    const char* argv[] = {"erpl-adt", "login", "--host", "sap.example.test", "--auth", "snc",
        "--sysnr", "00", "--snc-library", "sapcrypto", "--snc-partner", "p:CN=server"};
    const int rc = HandleLogin(static_cast<int>(sizeof(argv) / sizeof(argv[0])), argv);
    REQUIRE(rc == 0);
    std::ifstream input(".adt.creds");
    const auto saved = nlohmann::json::parse(input);
    CHECK(saved.at("auth") == "snc");
    CHECK(saved.at("sysnr") == "00");
    CHECK(saved.at("snc_partner") == "p:CN=server");
    CHECK_FALSE(saved.contains("password"));
    CHECK_FALSE(saved.contains("snc_library"));
}

TEST_CASE("login: explicit insecure choice persists in the saved profile", "[cli][credentials][sso]") {
    auto tmp = MakeTempDir();
    TempDirGuard guard(tmp);
    const char* argv[] = {"erpl-adt", "login", "--host", "sap.example.test",
        "--https", "--insecure", "--auth", "x509", "--client-certificate", "client.pem",
        "--client-key", "client.key"};
    REQUIRE(HandleLogin(static_cast<int>(sizeof(argv) / sizeof(argv[0])), argv) == 0);
    std::ifstream input(".adt.creds");
    const auto saved = nlohmann::json::parse(input);
    CHECK(saved.value("insecure", false));
}

TEST_CASE("login: Windows certmgr thumbprint formatting is normalized", "[cli][credentials][sso]") {
    auto tmp = MakeTempDir();
    TempDirGuard guard(tmp);
    const char* argv[] = {"erpl-adt", "login", "--host", "sap.example.test",
        "--https", "--auth", "x509", "--client-certificate-thumbprint",
        ("\xE2\x80\x8E" "11 22 33 44 55 66 77 88 99 AA BB CC DD EE FF 00 11 22 33 44")};
    REQUIRE(HandleLogin(static_cast<int>(sizeof(argv) / sizeof(argv[0])), argv) == 0);
    std::ifstream input(".adt.creds");
    const auto saved = nlohmann::json::parse(input);
    CHECK(saved.at("client_certificate_thumbprint") == "112233445566778899AABBCCDDEEFF0011223344");
}

TEST_CASE("login: TLS booleans cannot silently downgrade a saved connection", "[cli][credentials][sso]") {
    auto tmp = MakeTempDir();
    TempDirGuard guard(tmp);
    SECTION("valid alternate spelling") {
        const char* argv[] = {"erpl-adt", "login", "--host", "sap.example.test",
            "--user", "DUMMY", "--password", "DUMMY", "--https=True"};
        REQUIRE(HandleLogin(static_cast<int>(sizeof(argv) / sizeof(argv[0])), argv) == 0);
        std::ifstream input(".adt.creds");
        CHECK(nlohmann::json::parse(input).at("use_https") == true);
    }
    SECTION("invalid spelling is rejected") {
        const char* argv[] = {"erpl-adt", "login", "--host", "sap.example.test",
            "--user", "DUMMY", "--password", "DUMMY", "--https=typo"};
        CHECK(HandleLogin(static_cast<int>(sizeof(argv) / sizeof(argv[0])), argv) != 0);
        CHECK_FALSE(fs::exists(".adt.creds"));
    }
}

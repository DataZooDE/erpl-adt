#include <catch2/catch_test_macros.hpp>
#include <erpl_adt/config/profile_connection.hpp>
#include <filesystem>

using namespace erpl_adt;
TEST_CASE("Profile export retains credential references but never resolves passwords", "[config][profiles]") {
    ConnectionConfig connection;
    connection.host = "sap.example.test";
    connection.user = "DEVELOPER";
    connection.password_env = "PROFILE114_PASSWORD";
    const auto result = ExportProfileConnection(connection);
    REQUIRE(result.IsOk());
    CHECK(result.Value()["host"] == "sap.example.test");
    CHECK(result.Value()["password_env"] == "PROFILE114_PASSWORD");
    CHECK_FALSE(result.Value().contains("password"));
}
TEST_CASE("Plaintext password import requires the explicit migration workflow", "[config][profiles]") {
    ConnectionConfig connection;
    connection.host = "sap.example.test";
    connection.password = "PROFILE114_PRIVATE_PASSWORD";
    const auto result = ExportProfileConnection(connection);
    REQUIRE(result.IsErr());
    CHECK(result.Error().find("migration") != std::string::npos);
    CHECK(result.Error().find(connection.password) == std::string::npos);
    CHECK(connection.password == "PROFILE114_PRIVATE_PASSWORD");
}
TEST_CASE("SSO references remain separate from Basic credential references", "[config][profiles]") {
    ConnectionConfig connection;
    connection.host = "sap.example.test";
    connection.auth = AuthenticationMode::Snc;
    connection.sysnr = "00";
    connection.snc_library = (std::filesystem::temp_directory_path() / "libsapcrypto.so").u8string();
    connection.snc_partner = "p:CN=SAP";
    connection.snc_qop = "9";
    const auto result = ExportProfileConnection(connection);
    REQUIRE(result.IsOk());
    CHECK(result.Value()["auth"] == "snc");
    CHECK(result.Value()["snc_library"] == *connection.snc_library);
    CHECK_FALSE(result.Value().contains("password_env"));
    CHECK_FALSE(result.Value().contains("password"));
}

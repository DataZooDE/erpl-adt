#include <catch2/catch_test_macros.hpp>
#include <erpl_adt/config/profile_credential.hpp>
#include <nlohmann/json.hpp>

using namespace erpl_adt;
namespace {
ConnectionConfig Destination() {
    ConnectionConfig connection;
    connection.host = "sap.example.test";
    connection.port = 44300;
    connection.use_https = true;
    connection.user = "DEVELOPER";
    connection.client = SapClient::Create("040").Value();
    return connection;
}
const auto Id = ProfileId::Create("0123456789abcdef0123456789abcdef").Value();
}

TEST_CASE("Native credential payload preserves a password only for its original identity", "[config][profiles][credentials]") {
    auto connection = Destination();
    SECTION("system trust") {}
    SECTION("custom CA") { connection.ca_certificate = "/trusted-ca.pem"; }
    const auto encoded = EncodeProfileCredential(Id, connection, "Planted-credential-114");
    REQUIRE(encoded.IsOk());
    connection.language = SapLanguage::Create("DE").Value();
    const auto recovered = DecodeProfileCredential(Id, connection, false, encoded.Value());
    REQUIRE(recovered.IsOk());
    CHECK(recovered.Value() == "Planted-credential-114");
}

TEST_CASE("Edited profile destinations cannot retarget a native password", "[config][profiles][credentials]") {
    auto connection = Destination();
    const auto encoded = EncodeProfileCredential(Id, connection, "Planted-credential-114");
    REQUIRE(encoded.IsOk());
    auto id = Id;
    bool insecure = false;
    SECTION("host") { connection.host = "other.example.test"; }
    SECTION("port") { connection.port = 44301; }
    SECTION("TLS downgrade") { connection.use_https = false; }
    SECTION("TLS verification disabled") { insecure = true; }
    SECTION("trusted CA override") { connection.ca_certificate = "/replacement-ca.pem"; }
    SECTION("user") { connection.user = "OTHER"; }
    SECTION("client") { connection.client = SapClient::Create("100").Value(); }
    SECTION("authentication mode") { connection.auth = AuthenticationMode::Snc; }
    SECTION("another profile ID") { id = ProfileId::Create("abcdef0123456789abcdef0123456789").Value(); }
    const auto recovered = DecodeProfileCredential(id, connection, insecure, encoded.Value());
    REQUIRE(recovered.IsErr());
    CHECK(recovered.Error().find("Planted") == std::string::npos);
}

TEST_CASE("Malformed native credential payloads fail without exposing content", "[config][profiles][credentials]") {
    const auto connection = Destination();
    const auto encoded = EncodeProfileCredential(Id, connection, "Planted-credential-114");
    REQUIRE(encoded.IsOk());
    auto document = nlohmann::json::parse(encoded.Value());
    std::string payload;
    SECTION("invalid JSON") { payload = "Planted-private-malformed"; }
    SECTION("missing password") { document.erase("password"); payload = document.dump(); }
    SECTION("non-string password") { document["password"] = 123; payload = document.dump(); }
    SECTION("unknown version") { document["schema_version"] = 2; payload = document.dump(); }
    SECTION("floating version") { document["schema_version"] = 1.0; payload = document.dump(); }
    SECTION("floating port") { document["identity"]["port"] = 44300.0; payload = document.dump(); }
    SECTION("escaped control") { document["password"] = "private\a"; payload = document.dump(); }
    SECTION("non-object") { payload = "[]"; }
    SECTION("extra field") { document["extra"] = "Planted-private"; payload = document.dump(); }
    SECTION("oversized record") { payload = std::string(65536, 'x'); }
    SECTION("duplicate password") {
        payload = encoded.Value();
        payload.insert(1, "\"password\":\"Planted-private\",");
    }
    const auto recovered = DecodeProfileCredential(Id, connection, false, payload);
    REQUIRE(recovered.IsErr());
    CHECK(recovered.Error().find("Planted") == std::string::npos);
}

TEST_CASE("Native password enrollment rejects unusable identities and credentials", "[config][profiles][credentials]") {
    auto connection = Destination();
    std::string password = "Planted-credential-114";
    SECTION("missing host") { connection.host.clear(); }
    SECTION("missing user") { connection.user.clear(); }
    SECTION("empty password") { password.clear(); }
    SECTION("SSO") { connection.auth = AuthenticationMode::X509; }
    SECTION("invalid encoding") { password = std::string(1, '\xff'); }
    SECTION("oversized password") { password = std::string(65536, 'x'); }
    SECTION("JSON expansion exceeds record limit") { password = std::string(1500, '"'); }
    const auto encoded = EncodeProfileCredential(Id, connection, password);
    REQUIRE(encoded.IsErr());
    CHECK(encoded.Error().find("Planted") == std::string::npos);
}

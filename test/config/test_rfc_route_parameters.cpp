#include <erpl_adt/config/session_factory.hpp>
#include <catch2/catch_test_macros.hpp>

using namespace erpl_adt;
TEST_CASE("Session factory sends only the selected RFC route and preserves SNC policy", "[config][message-server]") {
    SessionConfiguration config;
    auto& connection = config.connection;
    connection.auth = AuthenticationMode::Snc;
    connection.client = SapClient::Create("040").Value();
    connection.language = SapLanguage::Create("DE").Value();
    connection.snc_library = "/provider";
    connection.snc_partner = "p:CN=PRD";
    connection.snc_name = "p:CN=Client";
    connection.snc_qop = "3";
    config.options.connect_timeout = std::chrono::seconds(7);
    config.options.read_timeout = std::chrono::seconds(13);
    bool grouped = false;
    SECTION("message server") {
        grouped = true;
        connection.message_server = MessageServerRoute::Create("ms.test", "3601", "PRD", "PUBLIC").Value();
    }
    SECTION("direct") { connection.host = "direct.test"; connection.sysnr = "07"; }
    int calls = 0;
    auto session = CreateAdtSession(config, [&](const auto& parameters) {
        ++calls;
        CHECK(parameters.at("client") == "040");
        CHECK(parameters.at("lang") == "DE");
        CHECK(parameters.at("snc_partnername") == "p:CN=PRD");
        CHECK(parameters.at("snc_myname") == "p:CN=Client");
        CHECK(parameters.at("snc_qop") == "3");
        CHECK(parameters.at("snc_mode") == "1");
        CHECK(parameters.at("snc_sso") == "1");
        CHECK(parameters.at("erpl_connect_timeout") == "7");
        CHECK(parameters.at("erpl_io_timeout") == "13");
        CHECK(parameters.count("passwd") == 0);
        if (grouped) {
            CHECK(parameters.at("mshost") == "ms.test");
            CHECK(parameters.at("msserv") == "3601");
            CHECK(parameters.at("sysid") == "PRD");
            CHECK(parameters.at("group") == "PUBLIC");
            CHECK(parameters.count("ashost") == 0);
            CHECK(parameters.count("sysnr") == 0);
        } else {
            CHECK(parameters.at("ashost") == "direct.test");
            CHECK(parameters.at("sysnr") == "07");
            CHECK(parameters.count("mshost") == 0);
            CHECK(parameters.count("group") == 0);
        }
        Error error;
        error.message = "Selection failed; do not retry with a direct route";
        return Result<std::unique_ptr<IRfcTunnelClient>, Error>::Err(std::move(error));
    });
    CHECK(calls == 1);
    REQUIRE(session.IsErr());
    CHECK(session.Error().message == "Selection failed; do not retry with a direct route");
}

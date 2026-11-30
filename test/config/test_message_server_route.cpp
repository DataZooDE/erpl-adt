#include <erpl_adt/config/message_server_route.hpp>
#include <catch2/catch_test_macros.hpp>

using namespace erpl_adt;

TEST_CASE("Message-server routes preserve the selected group and normalize the system ID", "[config][message-server]") {
    const auto route = MessageServerRoute::Create("message.example.test", "3601", "a4h", "PUBLIC");
    REQUIRE(route.IsOk());
    CHECK(route.Value().Host() == "message.example.test");
    CHECK(route.Value().Port() == 3601);
    CHECK(route.Value().SystemId() == "A4H");
    CHECK(route.Value().LogonGroup() == "PUBLIC");
    CHECK(MessageServerRoute::Create("[::1]", "3601", "A4H", "Group Two").IsOk());
}

TEST_CASE("Message-server routes reject incomplete and ambiguous addresses", "[config][message-server]") {
    for (const auto* host : {"", "https://message.test", "/H/router/S/3299/H/server", "server:3601", "server name", "user@server", "[server]", "[::xyz]", "*", "host..test", "-host.test"}) {
        CHECK(MessageServerRoute::Create(host, "3601", "A4H", "PUBLIC").IsErr());
    }
    for (const auto* service : {"", "0", "65536", "-1", "3601x", "sapmsA4H"}) {
        CHECK(MessageServerRoute::Create("message.test", service, "A4H", "PUBLIC").IsErr());
    }
    for (const auto* sid : {"", "AH", "ABCD", "1AB", "A_H"}) {
        CHECK(MessageServerRoute::Create("message.test", "3601", sid, "PUBLIC").IsErr());
    }
    for (const auto* group : {"", " PUBLIC", "PUBLIC ", "GROUP\n", "THIS_GROUP_IS_TOO_LONG"}) {
        CHECK(MessageServerRoute::Create("message.test", "3601", "A4H", group).IsErr());
    }
}

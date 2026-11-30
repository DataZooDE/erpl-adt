#include <erpl_adt/config/connection_destination.hpp>
#include <catch2/catch_test_macros.hpp>
#include <set>

using namespace erpl_adt;
TEST_CASE("Deployment records distinguish group routes and retain direct namespaces", "[config][message-server]") {
    ConnectionConfig connection;
    connection.host = "direct.test";
    connection.port = 50000;
    const auto client = SapClient::Create("001").Value();
    CHECK(ConnectionDestinationKey(connection, client) == "direct.test:50000/001");
    connection.host.clear();
    std::set<std::string> keys;
    for (const auto* group : {"PUBLIC", "A/B", "A_B"}) {
        for (const auto* host : {"ms1.test", "ms2.test"}) {
            connection.message_server = MessageServerRoute::Create(host, "3601", "A4H", group).Value();
            const auto key = ConnectionDestinationKey(connection, client);
            CHECK(key.size() < 100);
            CHECK(keys.insert(key).second);
        }
    }
    const auto key = ConnectionDestinationKey(connection, client);
    CHECK(key != ConnectionDestinationKey(connection, SapClient::Create("040").Value()));
    connection.message_server = MessageServerRoute::Create("ms2.test", "3602", "A4H", "A_B").Value();
    CHECK(key != ConnectionDestinationKey(connection, client));
    connection.message_server = MessageServerRoute::Create("ms2.test", "3601", "PRD", "A_B").Value();
    CHECK(key != ConnectionDestinationKey(connection, client));
}

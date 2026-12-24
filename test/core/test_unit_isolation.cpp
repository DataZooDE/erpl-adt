#include "../helpers/unit_isolation.hpp"

#include <erpl_adt/config/session_factory.hpp>

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <cstdlib>
#include <filesystem>

#ifdef __linux__
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#endif

using namespace erpl_adt;

#ifdef __linux__
TEST_CASE("unit isolation: a connect to a SAP system is refused and recorded",
          "[isolation]") {
    const int fd = socket(AF_INET, SOCK_STREAM, 0);
    REQUIRE(fd >= 0);
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(50000);
    REQUIRE(inet_pton(AF_INET, "127.0.0.1", &address.sin_addr) == 1);
    const int result = connect(fd, reinterpret_cast<const sockaddr*>(&address), sizeof(address));
    const int error = errno;
    close(fd);
    CHECK(result == -1);
    CHECK(error == ECONNREFUSED);
    const auto blocked = test::TakeBlockedConnections();
    REQUIRE(blocked.size() == 1);
    CHECK(blocked[0] == "127.0.0.1 port 50000");
}
#endif

TEST_CASE("unit isolation: no developer credentials are visible to unit tests",
          "[isolation]") {
    CHECK_FALSE(std::filesystem::exists(".adt.creds"));
    CHECK(std::getenv("SAP_PASSWORD") == nullptr);
    CHECK(std::getenv("ERPL_ADT_PASSWORD") == nullptr);
    const auto resolved = ResolveSessionConfiguration({}, ".adt.creds", std::chrono::seconds(1),
                                                      CredentialResolution::Resolve);
    REQUIRE(resolved.IsOk());
    CHECK(resolved.Value().connection.password.empty());
}

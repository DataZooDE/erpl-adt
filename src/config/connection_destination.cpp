#include <erpl_adt/config/connection_destination.hpp>
#include <openssl/sha.h>
#include <array>

namespace erpl_adt {
std::string ConnectionDestinationKey(const ConnectionConfig& connection, const SapClient& client) {
    if (!connection.message_server)
        return connection.host + ":" + std::to_string(connection.port) + "/" + client.Value();
    const auto& route = *connection.message_server;
    std::string identity;
    for (const auto& field : {route.Host(), std::to_string(route.Port()), route.SystemId(),
                              route.LogonGroup(), client.Value()})
        identity += std::to_string(field.size()) + ":" + field;
    // Fixed, filesystem-safe length, even for long DNS names and group punctuation.
    // Length prefixes keep field boundaries unambiguous before hashing.
    std::array<unsigned char, SHA256_DIGEST_LENGTH> digest{};
    SHA256(reinterpret_cast<const unsigned char*>(identity.data()), identity.size(), digest.data());
    constexpr char digits[] = "0123456789abcdef";
    std::string key = "ms-";
    for (const auto byte : digest) {
        key += digits[byte >> 4];
        key += digits[byte & 15];
    }
    return key;
}
}

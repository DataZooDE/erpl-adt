#pragma once

#include <erpl_adt/core/result.hpp>
#include <cstdint>
#include <string>
#include <string_view>

namespace erpl_adt {

// A complete, validated message-server route. It cannot represent a partial
// route or silently substitute a direct application-server destination.
class MessageServerRoute {
public:
    [[nodiscard]] static Result<MessageServerRoute, std::string> Create(
        std::string_view host, std::string_view service,
        std::string_view system_id, std::string_view logon_group);
    const std::string& Host() const { return host_; }
    uint16_t Port() const { return port_; }
    const std::string& SystemId() const { return system_id_; }
    const std::string& LogonGroup() const { return logon_group_; }
private:
    MessageServerRoute(std::string host, uint16_t port, std::string system_id,
                       std::string logon_group);
    std::string host_;
    uint16_t port_;
    std::string system_id_;
    std::string logon_group_;
};
}  // namespace erpl_adt

#pragma once

#include <erpl_adt/core/result.hpp>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace erpl_adt {
enum class HttpProxyMode { Direct, Explicit, System, Pac };

class ProxyEndpoint {
public:
    [[nodiscard]] static Result<ProxyEndpoint, std::string> Create(std::string_view url);
    [[nodiscard]] const std::string& Host() const { return host_; }
    [[nodiscard]] uint16_t Port() const { return port_; }
    [[nodiscard]] std::string Url() const;
private:
    ProxyEndpoint(std::string host, uint16_t port) : host_(std::move(host)), port_(port) {}
    std::string host_;
    uint16_t port_;
};

struct HttpProxyOptions {
    HttpProxyMode mode = HttpProxyMode::Direct;
    std::optional<ProxyEndpoint> endpoint;
    std::vector<std::string> bypass;
    std::optional<std::string> pac_url;
    std::optional<std::string> username;
    // Only the environment variable name is persisted; never its secret value.
    std::optional<std::string> password_env;
};
[[nodiscard]] Result<void, std::string> ValidateHttpProxyOptions(const HttpProxyOptions& options);
[[nodiscard]] bool ProxyBypasses(const HttpProxyOptions& options, std::string_view host);
} // namespace erpl_adt

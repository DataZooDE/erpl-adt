#pragma once

#include <erpl_adt/core/result.hpp>

#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace erpl_adt {
struct AdtSessionOptions;

namespace detail {
// Repeated headers (especially Set-Cookie) remain distinct across the boundary.
using TransportHeaders = std::vector<std::pair<std::string, std::string>>;
struct TransportRequest {
    std::string method;
    std::string path;
    TransportHeaders headers;
    std::string body;
    // Request verified TLS binding; an expected value additionally pins it before headers are sent.
    bool require_tls_channel_binding = false;
    std::optional<std::string> expected_tls_server_end_point;
    // Instead of the session's read timeout, for this request.
    std::optional<std::chrono::seconds> read_timeout;
};
struct TransportResponse {
    int status = 0;
    TransportHeaders headers;
    std::string body;
    std::optional<std::string> tls_server_end_point;
};
class IHttpTransport {
public:
    virtual ~IHttpTransport() = default;
    [[nodiscard]] virtual Result<TransportResponse, Error> Send(const TransportRequest& request) = 0;
    // Identity of the validated, loaded certificate; empty for Basic auth.
    [[nodiscard]] virtual std::string CertificateIdentity() const = 0;
};
class IHttpTransportFactory {
public:
    virtual ~IHttpTransportFactory() = default;
    [[nodiscard]] virtual Result<std::unique_ptr<IHttpTransport>, Error> Create(
        const std::string& host, uint16_t port, bool use_https,
        const std::string& user, const std::string& password,
        const AdtSessionOptions& options) const = 0;
};
} // namespace detail
} // namespace erpl_adt

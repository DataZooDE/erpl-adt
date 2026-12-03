#pragma once

#include <erpl_adt/adt/adt_session.hpp>
#include <erpl_adt/adt/i_http_transport.hpp>

namespace erpl_adt::detail {
[[nodiscard]] Result<std::unique_ptr<IHttpTransport>, Error> CreateHttpTransport(
    const std::string& host, uint16_t port, bool use_https,
    const std::string& user, const std::string& password, const AdtSessionOptions& options);
[[nodiscard]] Result<std::unique_ptr<IHttpTransport>, Error> CreateWindowsCertificateTransport(
    const std::string& host, uint16_t port, const AdtSessionOptions& options);
} // namespace erpl_adt::detail

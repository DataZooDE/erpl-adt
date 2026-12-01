#pragma once
#include "negotiate_exchange.hpp"

namespace erpl_adt::detail {
// Local provider validation only; never acquires credentials or contacts a server.
[[nodiscard]] Result<void, Error> CheckGssNegotiateSupport();
// Explicit HTTP/hostname@REALM principal: no host-based DNS canonicalization.
// tls_endpoint_digest is the binary digest of the verified peer certificate,
// without the tls-server-end-point: prefix. Never use an unverified peer here.
[[nodiscard]] Result<std::unique_ptr<INegotiateSecurityContext>, Error>
CreateGssNegotiateContext(const std::string& principal, const std::string& tls_endpoint_digest);
} // namespace erpl_adt::detail

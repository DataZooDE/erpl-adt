#pragma once
#include "negotiate_exchange.hpp"

namespace erpl_adt::detail {
enum class KerberosContextMode { MutualSpnego, TlsAuthenticatedKerberos };
// TlsAuthenticatedKerberos is an explicit one-token Kerberos exchange, not
// mutual authentication or an automatic fallback. Callers must enforce the
// TLS trust and mapped-identity policy before using it for an HTTP session.
// Local provider validation only; never acquires credentials or contacts a server.
[[nodiscard]] Result<void, Error> CheckGssNegotiateSupport();
// Explicit HTTP/hostname@REALM principal: no host-based DNS canonicalization.
// tls_endpoint_digest is the binary digest of the verified peer certificate,
// without the tls-server-end-point: prefix. Never use an unverified peer here.
[[nodiscard]] Result<std::unique_ptr<INegotiateSecurityContext>, Error>
CreateGssNegotiateContext(const std::string& principal, const std::string& tls_endpoint_digest,
                         KerberosContextMode mode = KerberosContextMode::MutualSpnego);
} // namespace erpl_adt::detail

#pragma once

#include <erpl_adt/adt/i_http_transport.hpp>
#include <erpl_adt/core/result.hpp>
#include <optional>
#include <string>

namespace erpl_adt::detail {
struct NegotiateChallenge {
    // Absent for the initial bare challenge; otherwise canonical base64.
    std::optional<std::string> token;
};

// Parses origin WWW-Authenticate only. Repeated Negotiate challenges (even
// identical ones) fail closed. Never returns challenge content in errors.
// This validates framing, not the SPNEGO mechanism: providers must restrict
// negotiation to Kerberos before consuming any token and verify its outcome.
[[nodiscard]] Result<std::optional<NegotiateChallenge>, Error> ParseNegotiateChallenge(
    const TransportHeaders& headers);
} // namespace erpl_adt::detail

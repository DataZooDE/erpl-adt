#pragma once

#include "negotiate_challenge.hpp"
#include <erpl_adt/core/kerberos_principal.hpp>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace erpl_adt::detail {

enum class KerberosContextMode { MutualSpnego, TlsAuthenticatedKerberos };
enum class SecurityContextState { Continue, Complete };
enum class SecurityMechanism { Unknown, Kerberos, Other };
struct SecurityContextStep {
    SecurityContextState state = SecurityContextState::Continue;
    std::string output_token; // Binary, never logged.
    SecurityMechanism mechanism = SecurityMechanism::Unknown;
    bool mutual_authenticated = false;
    bool delegated = false;
};

// One fresh context per handshake, already scoped to a validated origin/SPN
// and verified TLS channel binding by its factory. Implementations restrict
// negotiation to Kerberos BEFORE consuming any input, and disable delegation.
// Unknown is only valid while negotiation is incomplete. Errors must contain
// sanitized diagnostics, never raw token or credential contents.
class INegotiateSecurityContext {
public:
    virtual ~INegotiateSecurityContext() = default;
    [[nodiscard]] virtual Result<SecurityContextStep, Error> Step(
        std::optional<std::string_view> server_token) = 0;
};

class INegotiateContextFactory {
public:
    virtual ~INegotiateContextFactory() = default;
    [[nodiscard]] virtual Result<void, Error> CheckSupport() const = 0;
    [[nodiscard]] virtual Result<std::unique_ptr<INegotiateSecurityContext>, Error> Create(
        const KerberosServicePrincipal& principal, const std::string& verified_tls_binding) const = 0;
};

struct NegotiateAction {
    // Present only when another safe authentication GET is required.
    // Never use this to replay a mutation or a request across origins.
    std::optional<std::string> authorization;
    bool authenticated = false;
    bool mutual_authenticated = false;
};

// Pure bounded origin-authentication exchange for a dedicated safe GET probe
// that is expected to return 2xx when authenticated (e.g. ADT discovery).
// Do not pass ordinary application responses through this state machine.
// The caller must enforce verified TLS continuity, redirect/proxy isolation,
// safe preauthentication GETs and
// stateful-session failure policy. This does not send or retry HTTP requests.
// TlsAuthenticatedKerberos additionally requires explicit TLS trust and expected
// SAP identity checks in the caller. It must never be selected as a fallback.
class NegotiateExchange final {
public:
    explicit NegotiateExchange(std::unique_ptr<INegotiateSecurityContext> context,
                               KerberosContextMode mode = KerberosContextMode::MutualSpnego);
    [[nodiscard]] Result<NegotiateAction, Error> Receive(
        int origin_status, const TransportHeaders& origin_headers);
private:
    std::unique_ptr<INegotiateSecurityContext> context_;
    KerberosContextMode mode_;
    unsigned int tokens_sent_ = 0;
    bool context_complete_ = false;
    bool mutual_authenticated_ = false;
    bool terminal_ = false;
};
} // namespace erpl_adt::detail

#include "negotiate_exchange.hpp"
#include <openssl/evp.h>

namespace erpl_adt::detail {
namespace {
using ExchangeResult = Result<NegotiateAction, Error>;

ExchangeResult Failure(const std::string& message, int status) {
    Error error;
    error.category = ErrorCategory::Authentication;
    error.operation = "Negotiate";
    error.http_status = status;
    error.message = message;
    error.hint = "Check the Kerberos identity and SAP HTTP Negotiate configuration; a new handshake requires a fresh security context.";
    return ExchangeResult::Err(std::move(error));
}

std::string DecodeToken(const std::string& canonical_base64) {
    // ParseNegotiateChallenge already enforced canonical base64 and size.
    std::string bytes(canonical_base64.size() / 4 * 3, '\0');
    const auto length = EVP_DecodeBlock(reinterpret_cast<unsigned char*>(bytes.data()),
        reinterpret_cast<const unsigned char*>(canonical_base64.data()),
        static_cast<int>(canonical_base64.size()));
    if (length < 0) return {};
    std::size_t padding = 0;
    if (canonical_base64.back() == '=') ++padding;
    if (canonical_base64[canonical_base64.size() - 2] == '=') ++padding;
    bytes.resize(static_cast<std::size_t>(length) - padding);
    return bytes;
}

std::string EncodeToken(const std::string& bytes) {
    std::string encoded(4 * ((bytes.size() + 2) / 3) + 1, '\0');
    const auto length = EVP_EncodeBlock(reinterpret_cast<unsigned char*>(encoded.data()),
        reinterpret_cast<const unsigned char*>(bytes.data()), static_cast<int>(bytes.size()));
    if (length <= 0) return {};
    encoded.resize(static_cast<std::size_t>(length));
    return encoded;
}
} // namespace

NegotiateExchange::NegotiateExchange(std::unique_ptr<INegotiateSecurityContext> context, KerberosContextMode mode)
    : context_(std::move(context)), mode_(mode) {}

ExchangeResult NegotiateExchange::Receive(int origin_status, const TransportHeaders& origin_headers) {
    if (terminal_ || !context_) return Failure("HTTP Negotiate exchange is no longer usable", origin_status);
    // Every error is terminal, including provider errors. Retain a context only
    // when an explicitly valid next round is produced below.
    terminal_ = true;
    const auto fail = [&](const std::string& message) {
        context_.reset();
        return Failure(message, origin_status);
    };
    if (mode_ != KerberosContextMode::MutualSpnego && mode_ != KerberosContextMode::TlsAuthenticatedKerberos) {
        return fail("Unsupported HTTP Negotiate authentication policy");
    }
    const bool success = origin_status >= 200 && origin_status < 300;
    if (origin_status != 401 && !success) {
        return fail("HTTP Negotiate requires an origin challenge or a successful authenticated response");
    }
    if (tokens_sent_ == 0 && success) return fail("Server returned success before HTTP Negotiate authentication");
    if (origin_status == 401 && context_complete_) {
        return fail("SAP rejected the completed Kerberos authentication");
    }
    if (origin_status == 401 && tokens_sent_ >= 4) {
        return fail("HTTP Negotiate exceeded its handshake limit");
    }

    const auto challenge = ParseNegotiateChallenge(origin_headers);
    if (challenge.IsErr()) {
        context_.reset();
        auto error = challenge.Error();
        error.http_status = origin_status;
        return ExchangeResult::Err(std::move(error));
    }
    const auto& offered = challenge.Value();
    if (context_complete_) {
        if (offered && offered->token) return fail("Server sent an unexpected token after Kerberos completion");
        context_.reset();
        NegotiateAction action;
        action.authenticated = true;
        action.mutual_authenticated = mutual_authenticated_;
        return ExchangeResult::Ok(std::move(action));
    }
    if (origin_status == 401 && tokens_sent_ != 0 && (!offered || !offered->token)) {
        return fail("SAP rejected Kerberos credentials; check the SPN, service keytab and user mapping");
    }
    if (!offered || (tokens_sent_ != 0 && !offered->token)) {
        return fail("Server did not provide the required HTTP Negotiate challenge or final token");
    }
    if (tokens_sent_ == 0 && offered->token) {
        return fail("Initial HTTP Negotiate challenge must not contain a server token");
    }
    std::optional<std::string> input;
    if (offered->token) {
        input = DecodeToken(*offered->token);
        if (input->empty()) return fail("Cannot decode HTTP Negotiate server token");
    }
    const auto step = context_->Step(input ? std::optional<std::string_view>(*input) : std::nullopt);
    if (step.IsErr()) {
        context_.reset();
        auto error = step.Error();
        error.http_status = origin_status;
        return ExchangeResult::Err(std::move(error));
    }
    const auto& security = step.Value();
    if (security.mechanism == SecurityMechanism::Other) {
        return fail("HTTP Negotiate selected a non-Kerberos mechanism");
    }
    if (security.delegated) return fail("Delegated credentials are not permitted for HTTP Negotiate");
    context_complete_ = security.state == SecurityContextState::Complete;
    if (mode_ == KerberosContextMode::TlsAuthenticatedKerberos) {
        if (!context_complete_ || security.mechanism != SecurityMechanism::Kerberos ||
            security.mutual_authenticated || input || tokens_sent_ != 0) {
            return fail("Explicit TLS authentication requires completed one-token Kerberos without mutual proof");
        }
    } else {
        if (context_complete_ && !input) {
            return fail("Kerberos provider claimed mutual authentication before receiving server proof");
        }
        if (context_complete_ && (security.mechanism != SecurityMechanism::Kerberos ||
                                  !security.mutual_authenticated)) {
            return fail("HTTP Negotiate did not establish mutual Kerberos authentication");
        }
    }
    mutual_authenticated_ = context_complete_ && security.mutual_authenticated;
    if (success) {
        if (!context_complete_ || !security.output_token.empty()) {
            return fail("Server returned success before the mutual Kerberos exchange completed");
        }
        context_.reset();
        NegotiateAction action;
        action.authenticated = true;
        action.mutual_authenticated = mutual_authenticated_;
        return ExchangeResult::Ok(std::move(action));
    }
    constexpr std::size_t max_output_bytes = 49152;
    if (security.output_token.empty() || security.output_token.size() > max_output_bytes) {
        return fail("Kerberos provider produced an empty or oversized authentication token");
    }
    const auto encoded = EncodeToken(security.output_token);
    if (encoded.empty()) return fail("Cannot encode Kerberos authentication token");
    // Apply the same framing/NTLM guard to provider output. Wrapped NTLM must
    // additionally be disabled inside the provider before any token exchange.
    const std::string authorization = "Negotiate " + encoded;
    if (ParseNegotiateChallenge({{"WWW-Authenticate", authorization}}).IsErr()) {
        return fail("Kerberos provider produced an invalid authentication token");
    }
    ++tokens_sent_;
    terminal_ = false;
    NegotiateAction action;
    action.authorization = authorization;
    return ExchangeResult::Ok(std::move(action));
}
} // namespace erpl_adt::detail

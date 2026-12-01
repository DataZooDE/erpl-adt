#pragma once

#include <erpl_adt/core/result.hpp>
#include <erpl_adt/core/negotiate_policy.hpp>
#include <string_view>

namespace erpl_adt {

enum class AuthenticationMode { Basic, X509, Snc, Negotiate };

[[nodiscard]] Result<AuthenticationMode, Error> ParseAuthenticationMode(std::string_view value);
[[nodiscard]] std::string_view AuthenticationModeName(AuthenticationMode mode);
[[nodiscard]] Result<NegotiateServerAuth, Error> ParseNegotiateServerAuth(std::string_view value);
[[nodiscard]] std::string_view NegotiateServerAuthName(NegotiateServerAuth policy);

} // namespace erpl_adt

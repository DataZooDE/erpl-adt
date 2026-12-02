#pragma once

#include <erpl_adt/core/result.hpp>
#include <string>
#include <string_view>

namespace erpl_adt::detail {
// RFC 5929 certificate digest (binary bytes, without a binding-type prefix).
// This does NOT validate trust, hostname, validity or possession of the key.
// The transport must supply the leaf DER from its verified TLS connection.
[[nodiscard]] Result<std::string, Error> DeriveTlsServerEndPoint(
    std::string_view leaf_certificate_der);
} // namespace erpl_adt::detail

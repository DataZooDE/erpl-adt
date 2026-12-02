#pragma once
#include "gss_negotiate_context.hpp"
#if defined(_WIN32)
namespace erpl_adt::detail {
[[nodiscard]] Result<void, Error> CheckWindowsNegotiateSupport();
// Called by the common factory after principal, digest and mode validation.
[[nodiscard]] Result<std::unique_ptr<INegotiateSecurityContext>, Error>
CreateWindowsNegotiateContext(const std::string& principal, const std::string& digest,
                              KerberosContextMode mode);
}
#endif

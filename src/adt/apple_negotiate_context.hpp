#pragma once
#include "gss_negotiate_context.hpp"

#if defined(__APPLE__)
namespace erpl_adt::detail {
[[nodiscard]] Result<void, Error> CheckAppleNegotiateSupport();
[[nodiscard]] Result<std::unique_ptr<INegotiateSecurityContext>, Error>
CreateAppleNegotiateContext(const std::string& principal, const std::string& digest,
                            KerberosContextMode mode);
}
#endif

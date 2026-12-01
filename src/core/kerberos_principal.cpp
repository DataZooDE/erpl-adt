#include <erpl_adt/core/kerberos_principal.hpp>

namespace erpl_adt {
Result<KerberosServicePrincipal, std::string> KerberosServicePrincipal::Create(std::string_view value) {
    const auto at = value.find('@');
    constexpr std::string_view allowed = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-_";
    if (value.size() > 512 || value.substr(0, 5) != "HTTP/" ||
        at == std::string_view::npos || at <= 5 || at + 1 == value.size() ||
        value.find('@', at + 1) != std::string_view::npos ||
        value.find_first_not_of(allowed, 5) != at ||
        value.substr(at + 1).find_first_not_of(allowed) != std::string_view::npos) {
        return Result<KerberosServicePrincipal, std::string>::Err(
            "Kerberos requires an explicit HTTP/hostname@REALM principal without whitespace, escapes or extra components");
    }
    return Result<KerberosServicePrincipal, std::string>::Ok(KerberosServicePrincipal(std::string(value)));
}
} // namespace erpl_adt

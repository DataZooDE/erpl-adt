#pragma once
#include <erpl_adt/core/result.hpp>
#include <string>
#include <string_view>
#include <utility>

namespace erpl_adt {
// An explicit HTTP service principal, preserving spelling and realm. This is
// deliberately not a host-based name subject to DNS canonicalization.
class KerberosServicePrincipal final {
public:
    [[nodiscard]] static Result<KerberosServicePrincipal, std::string> Create(std::string_view value);
    [[nodiscard]] const std::string& Value() const { return value_; }
private:
    explicit KerberosServicePrincipal(std::string value) : value_(std::move(value)) {}
    std::string value_;
};
} // namespace erpl_adt

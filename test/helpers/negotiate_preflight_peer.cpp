// Standalone native-provider gate: no credentials, KDC or SAP endpoint required.
#include "../../src/adt/gss_negotiate_context.hpp"
#include <iostream>

int main() {
    const auto supported = erpl_adt::detail::CheckGssNegotiateSupport();
    if (supported.IsErr()) {
        std::cerr << supported.Error().message << '\n';
        return 1;
    }
    std::cout << "Native Negotiate provider is available\n";
    return 0;
}

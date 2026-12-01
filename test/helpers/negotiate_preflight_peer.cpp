// Standalone native-provider gate: no credentials, KDC or SAP endpoint required.
#include "../../src/adt/gss_negotiate_context.hpp"
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc == 2 && std::string(argv[1]) == "--no-credentials") {
        // The workflow selects a nonexistent FILE cache. An available provider
        // must fail for missing cached credentials, not return an unsupported
        // platform error or silently acquire credentials from a client keytab.
        const auto context = erpl_adt::detail::CreateGssNegotiateContext(
            "HTTP/unused.invalid@ERPL118.TEST", std::string(32, 'x'));
        if (context.IsOk()) {
            std::cerr << "Unexpected credentials from an empty ticket cache\n";
            return 1;
        }
        const auto& error = context.Error();
        if (error.category != erpl_adt::ErrorCategory::Authentication ||
            error.message.find("cached Kerberos credentials are unavailable") == std::string::npos) {
            std::cerr << error.message << '\n';
            return 1;
        }
        std::cout << "Missing cached credentials rejected without fallback\n";
        return 0;
    }
    if (argc != 1) return 2;
    const auto supported = erpl_adt::detail::CheckGssNegotiateSupport();
    if (supported.IsErr()) {
        std::cerr << supported.Error().message << '\n';
        return 1;
    }
    std::cout << "Native Negotiate provider is available\n";
    return 0;
}

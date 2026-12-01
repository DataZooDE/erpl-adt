// Standalone native-provider gate: no credentials, KDC or SAP endpoint required.
#include "../../src/adt/gss_negotiate_context.hpp"
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc == 2 && std::string(argv[1]) == "--windows-no-ticket") {
        for (const auto mode : {erpl_adt::detail::KerberosContextMode::MutualSpnego,
                                erpl_adt::detail::KerberosContextMode::TlsAuthenticatedKerberos}) {
            auto context = erpl_adt::detail::CreateGssNegotiateContext(
                "HTTP/unused.invalid@ERPL118.TEST", std::string(32, 'x'), mode);
            erpl_adt::Error failure;
            if (context.IsErr()) {
                failure = context.Error();
            } else {
                const auto first = context.Value()->Step(std::nullopt);
                if (first.IsOk()) {
                    std::cerr << "Unexpected Kerberos token from the local test logon\n";
                    return 1;
                }
                failure = first.Error();
            }
            if (failure.category != erpl_adt::ErrorCategory::Authentication ||
                failure.message.find("SSPI status=") == std::string::npos) {
                std::cerr << failure.message << '\n';
                return 1;
            }
        }
        std::cout << "Local Windows logon rejected without an authentication token\n";
        return 0;
    }
    if (argc == 2 && std::string(argv[1]) == "--no-credentials") {
        // A fresh runner has no user tickets. This distinguishes an available
        // provider from an unsupported platform; it does not prove selection
        // among multiple caches or refusal of a usable client keytab.
        for (const auto mode : {erpl_adt::detail::KerberosContextMode::MutualSpnego,
                                erpl_adt::detail::KerberosContextMode::TlsAuthenticatedKerberos}) {
            const auto context = erpl_adt::detail::CreateGssNegotiateContext(
                "HTTP/unused.invalid@ERPL118.TEST", std::string(32, 'x'), mode);
            if (context.IsOk()) {
                std::cerr << "Unexpected credentials from an empty ticket cache\n";
                return 1;
            }
            const auto& error = context.Error();
            if (error.category != erpl_adt::ErrorCategory::Authentication ||
                error.message.find("Kerberos credentials are unavailable") == std::string::npos) {
                std::cerr << error.message << '\n';
                return 1;
            }
        }
        std::cout << "Missing cached credentials rejected in both policies\n";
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

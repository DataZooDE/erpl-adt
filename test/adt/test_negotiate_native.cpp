#include <catch2/catch_test_macros.hpp>
#include "../../src/adt/gss_negotiate_context.hpp"

#if defined(__APPLE__)
TEST_CASE("macOS provides native Negotiate support without acquiring credentials",
          "[negotiate][native-provider][macos]") {
    // Native GSS is part of macOS. This preflight must not require a ticket,
    // contact a KDC or SAP, or trigger an interactive credential prompt.
    const auto supported = erpl_adt::detail::CheckGssNegotiateSupport();
    const auto diagnostic = supported.IsErr() ? supported.Error().message : std::string{};
    INFO(diagnostic);
    REQUIRE(supported.IsOk());
}
#endif

#if defined(_WIN32)
TEST_CASE("Windows provides native Negotiate support without acquiring credentials",
          "[negotiate][native-provider][windows]") {
    const auto supported = erpl_adt::detail::CheckGssNegotiateSupport();
    const auto diagnostic = supported.IsErr() ? supported.Error().message : std::string{};
    INFO(diagnostic);
    REQUIRE(supported.IsOk());
}
#endif

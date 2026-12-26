#pragma once

#include <cctype>
#include <optional>
#include <string>
#include <string_view>

namespace erpl_adt {

// A message server is not authenticated, so after logon the system the
// connection reached must be the one the user named. Returns the reason for
// refusing the connection, or nothing when it may be used. An empty
// `expected` means no system ID was configured (direct application server).
inline std::optional<std::string> CheckRfcSystemId(std::string_view expected, std::string_view reported) {
    if (expected.empty()) return std::nullopt;
    const auto trim = [](std::string_view text) {
        while (!text.empty() && text.back() == ' ') text.remove_suffix(1);
        while (!text.empty() && text.front() == ' ') text.remove_prefix(1);
        return text;
    };
    const auto upper = [](std::string_view text) {
        std::string result(text);
        for (auto& c : result) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        return result;
    };
    const auto want = upper(trim(expected));
    const auto got = upper(trim(reported));
    if (got.empty()) return "RFC server did not report its system ID, expected " + want;
    if (got != want) return "Message server selected system " + got + ", expected " + want;
    return std::nullopt;
}

}  // namespace erpl_adt

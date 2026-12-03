#include "negotiate_challenge.hpp"

#include <string_view>

namespace erpl_adt::detail {
namespace {
using ChallengeResult = Result<std::optional<NegotiateChallenge>, Error>;

ChallengeResult InvalidChallenge() {
    Error error;
    error.category = ErrorCategory::Authentication;
    error.operation = "Negotiate";
    error.message = "Invalid or ambiguous HTTP Negotiate challenge";
    error.hint = "The SAP endpoint must offer a valid Kerberos Negotiate challenge; Basic and NTLM fallback are disabled.";
    return ChallengeResult::Err(std::move(error));
}

char AsciiLower(char value) {
    return value >= 'A' && value <= 'Z' ? static_cast<char>(value + ('a' - 'A')) : value;
}

bool EqualsIgnoreCase(std::string_view left, std::string_view right) {
    if (left.size() != right.size()) return false;
    for (std::size_t i = 0; i < left.size(); ++i) {
        if (AsciiLower(left[i]) != AsciiLower(right[i])) return false;
    }
    return true;
}

std::string_view Trim(std::string_view value) {
    const auto first = value.find_first_not_of(" \t");
    if (first == std::string_view::npos) return {};
    const auto last = value.find_last_not_of(" \t");
    return value.substr(first, last - first + 1);
}

bool IsAuthenticationParameter(std::string_view part) {
    const auto equals = part.find('=');
    if (equals == std::string_view::npos) return false;
    const auto name = Trim(part.substr(0, equals));
    if (name.empty()) return false;
    constexpr std::string_view punctuation = "!#$%&'*+-.^_`|~";
    for (const char character : name) {
        if ((character >= 'a' && character <= 'z') ||
            (character >= 'A' && character <= 'Z') ||
            (character >= '0' && character <= '9') ||
            punctuation.find(character) != std::string_view::npos) continue;
        return false;
    }
    return true;
}

int Base64Value(char value) {
    constexpr std::string_view alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    const auto found = alphabet.find(value);
    return found == std::string_view::npos ? -1 : static_cast<int>(found);
}

bool ValidKerberosToken(std::string_view token) {
    constexpr std::size_t max_token_size = 65536;
    if (token.empty() || token.size() > max_token_size || token.size() % 4 != 0) return false;
    const std::size_t padding = token.back() == '=' ? (token[token.size() - 2] == '=' ? 2 : 1) : 0;
    const auto payload_size = token.size() - padding;
    for (std::size_t i = 0; i < payload_size; ++i) {
        if (Base64Value(token[i]) < 0) return false;
    }
    if (padding == 1 && (Base64Value(token[payload_size - 1]) & 3) != 0) return false;
    if (padding == 2 && (Base64Value(token[payload_size - 1]) & 15) != 0) return false;

    // Detect an NTLM token before passing anything to a platform negotiator.
    // The provider must additionally verify the negotiated mechanism.
    std::string prefix;
    unsigned int accumulator = 0;
    unsigned int bits = 0;
    for (std::size_t i = 0; i < payload_size && prefix.size() < 8; ++i) {
        accumulator = (accumulator << 6) | static_cast<unsigned int>(Base64Value(token[i]));
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            prefix.push_back(static_cast<char>((accumulator >> bits) & 255U));
        }
    }
    return prefix != std::string("NTLMSSP\0", 8);
}
} // namespace

ChallengeResult ParseNegotiateChallenge(const TransportHeaders& headers) {
    std::optional<NegotiateChallenge> found;
    std::size_t total_size = 0;
    for (const auto& [name, value] : headers) {
        if (!EqualsIgnoreCase(name, "www-authenticate")) continue;
        constexpr std::size_t max_header_size = 131072;
        if (value.size() > max_header_size - total_size) return InvalidChallenge();
        total_size += value.size();
        bool has_challenge = false;
        bool preceding_negotiate = false;
        bool quoted = false;
        bool escaped = false;
        std::size_t start = 0;
        for (std::size_t i = 0; i <= value.size(); ++i) {
            if (i < value.size()) {
                const auto character = static_cast<unsigned char>(value[i]);
                if ((character < 32 && character != '\t') || character == 127) return InvalidChallenge();
                if (escaped) { escaped = false; continue; }
                if (quoted && value[i] == '\\') { escaped = true; continue; }
                if (value[i] == '"') { quoted = !quoted; continue; }
                if (value[i] != ',' || quoted) continue;
            }
            if (quoted || escaped) return InvalidChallenge();
            const auto part = Trim(std::string_view(value).substr(start, i - start));
            start = i + 1;
            if (part.empty()) continue;
            if (IsAuthenticationParameter(part)) {
                if (!has_challenge || preceding_negotiate) return InvalidChallenge();
                continue;
            }
            const auto space = part.find_first_of(" \t");
            has_challenge = true;
            preceding_negotiate = EqualsIgnoreCase(part.substr(0, space), "negotiate");
            if (!preceding_negotiate) continue;
            if (found) return InvalidChallenge();
            NegotiateChallenge challenge;
            if (space != std::string_view::npos) {
                const auto token = Trim(part.substr(space));
                if (!token.empty()) {
                    if (!ValidKerberosToken(token)) return InvalidChallenge();
                    challenge.token = std::string(token);
                }
            }
            found = std::move(challenge);
        }
    }
    return ChallengeResult::Ok(std::move(found));
}
} // namespace erpl_adt::detail

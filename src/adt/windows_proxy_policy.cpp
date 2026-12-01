#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#endif
#include "windows_proxy_policy.hpp"
#include <erpl_adt/core/http_proxy.hpp>
#include <algorithm>
#include <cctype>
#include <array>
#include <optional>
#include <utility>

namespace erpl_adt::detail {
namespace {
Result<std::string, std::string> CheckedRoute(std::string token) {
    using Outcome = Result<std::string, std::string>;
    if (token.empty() || token == "DIRECT") return Outcome::Err("Windows proxy settings contain an empty or unsupported HTTPS route");
    if (token.rfind("http://", 0) == 0) token.erase(0, 7);
    if (token.find(':') == std::string::npos || token.back() == ']') token += ":80";
    const auto parsed = ProxyEndpoint::Create("http://" + token);
    if (parsed.IsErr()) return Outcome::Err("Windows HTTPS route must name an HTTP CONNECT proxy with a valid host and port");
    return Outcome::Ok(parsed.Value().Url().substr(7));
}
}
Result<std::string, std::string> SelectWindowsHttpsProxy(std::string_view configured) {
    using Outcome = Result<std::string, std::string>;
    std::string generic;
    size_t position = 0;
    while (position < configured.size()) {
        const auto begin = configured.find_first_not_of(" ;\t", position);
        if (begin == std::string_view::npos) break;
        const auto end = configured.find_first_of(" ;\t", begin);
        const auto token = configured.substr(begin, end == std::string_view::npos ? end : end - begin);
        if (token.substr(0, 6) == "https=") return CheckedRoute(std::string(token.substr(6)));
        if (token.find('=') == std::string_view::npos && generic.empty()) generic = std::string(token);
        if (end == std::string_view::npos) break;
        position = end;
    }
    if (!generic.empty()) return CheckedRoute(generic);
    return Outcome::Err("Windows proxy settings contain no HTTPS route");
}

namespace {
std::string NormalizedHost(std::string host) {
    std::transform(host.begin(), host.end(), host.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    while (!host.empty() && host.back() == '.') host.pop_back();
    if (host.size() > 1 && host.front() == '[' && host.back() == ']') host = host.substr(1, host.size() - 2);
    return host;
}
bool WildcardMatches(std::string_view pattern, std::string_view host) {
    size_t p = 0, h = 0;
    std::optional<size_t> star;
    size_t retry = 0;
    while (h < host.size()) {
        if (p < pattern.size() && pattern[p] == host[h]) { ++p; ++h; }
        else if (p < pattern.size() && pattern[p] == '*') { star = p++; retry = h; }
        else if (star) { p = *star + 1; h = ++retry; }
        else return false;
    }
    while (p < pattern.size() && pattern[p] == '*') ++p;
    return p == pattern.size();
}
}
bool WindowsProxyTargetIsLoopback(std::string host) {
    host = NormalizedHost(std::move(host));
    if (host == "localhost" || host == "loopback" ||
        (host.size() > 10 && host.compare(host.size() - 10, 10, ".localhost") == 0)) return true;
    if (std::any_of(host.begin(), host.end(), [](unsigned char value) { return value > 127; })) return true;
    size_t label = 0;
    while (label < host.size() && host.find(':') == std::string::npos) {
        const auto end = host.find('.', label);
        const auto part = host.substr(label, end == std::string::npos ? end : end - label);
        if (part.size() > 1 && part.front() == '0' && part.find_first_not_of("0123456789") == std::string::npos) return true;
        if (end == std::string::npos) break;
        label = end + 1;
    }
    // Parse literals only: never resolve a DNS name outside the selected proxy.
    std::array<unsigned char, 16> address{};
#ifdef _WIN32
    const auto ipv6 = InetPtonA(AF_INET6, host.c_str(), address.data());
#else
    const auto ipv6 = inet_pton(AF_INET6, host.c_str(), address.data());
#endif
    if (ipv6 == 1) {
        const auto zero_prefix = std::all_of(address.begin(), address.begin() + 15, [](unsigned char value) { return value == 0; });
        if (zero_prefix && address[15] <= 1) return true;
        const auto mapped = std::all_of(address.begin(), address.begin() + 10, [](unsigned char value) { return value == 0; }) &&
            address[10] == 0xff && address[11] == 0xff;
        const auto compatible = std::all_of(address.begin(), address.begin() + 12, [](unsigned char value) { return value == 0; });
        return (mapped || compatible) && (address[12] == 127 || std::all_of(address.begin() + 12, address.end(), [](unsigned char value) { return value == 0; }));
    }
    // Invalid/scoped IPv6 and noncanonical numeric IPv4 must not be normalized
    // by WinHTTP into an unanticipated loopback bypass.
    if (host.find(':') != std::string::npos) return true;
#ifdef _WIN32
    const auto ipv4 = InetPtonA(AF_INET, host.c_str(), address.data());
#else
    const auto ipv4 = inet_pton(AF_INET, host.c_str(), address.data());
#endif
    if (ipv4 == 1) return address[0] == 127 || address[0] == 0;
    if (!host.empty() && std::isdigit(static_cast<unsigned char>(host.front())) &&
        host.find_first_not_of("0123456789abcdefx.") == std::string::npos) return true;
    return false;
}
bool WindowsSystemProxyBypasses(std::string host, std::string_view configured) {
    host = NormalizedHost(std::move(host));
    size_t position = 0;
    while (position < configured.size()) {
        const auto begin = configured.find_first_not_of(" ;\t", position);
        if (begin == std::string::npos) break;
        const auto end = configured.find_first_of(" ;\t", begin);
        const auto pattern = NormalizedHost(std::string(configured.substr(begin, end == std::string::npos ? end : end - begin)));
        if (pattern == "<local>" ? host.find_first_of(".:") == std::string::npos : WildcardMatches(pattern, host)) return true;
        if (end == std::string::npos) break;
        position = end;
    }
    return false;
}

WindowsProxySource SelectWindowsProxySource(bool pac_configured, bool manual_configured, bool autodetect) {
    if (pac_configured) return WindowsProxySource::Pac;
    if (manual_configured) return WindowsProxySource::Manual;
    return autodetect ? WindowsProxySource::AutoDetect : WindowsProxySource::Direct;
}
std::string WindowsPacEvaluationUrl(std::string host, uint16_t port) {
    if (host.find(':') != std::string::npos && host.front() != '[') host = "[" + host + "]";
    return "https://" + host + (port == 443 ? "" : ":" + std::to_string(port)) + "/";
}
}

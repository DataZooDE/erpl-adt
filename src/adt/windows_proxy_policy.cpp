#include "windows_proxy_policy.hpp"
#include <erpl_adt/core/http_proxy.hpp>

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

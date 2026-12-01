#include <erpl_adt/core/http_proxy.hpp>
#include <openssl/x509v3.h>
#include <algorithm>
#include <cctype>

namespace erpl_adt {
namespace {
std::string Normalized(std::string_view value) {
    std::string result(value);
    if (result.size() > 1 && result.front() == '[' && result.back() == ']') result = result.substr(1, result.size() - 2);
    if (!result.empty() && result.back() == '.') result.pop_back();
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}
bool ValidHost(std::string_view value) {
    if (value.empty()) return false;
    const std::string host(value);
    if (host.find(':') != std::string::npos) {
        auto* address = a2i_IPADDRESS(host.c_str());
        if (!address) return false;
        ASN1_OCTET_STRING_free(address);
        return true;
    }
    if (host.size() > 253) return false;
    size_t start = 0;
    while (start < host.size()) {
        const auto end = host.find('.', start);
        const auto count = (end == std::string::npos ? host.size() : end) - start;
        if (count == 0 || count > 63 || host[start] == '-' || host[start + count - 1] == '-') return false;
        for (size_t i = start; i < start + count; ++i) {
            const auto c = static_cast<unsigned char>(host[i]);
            if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-')) return false;
        }
        if (end == std::string::npos) return true;
        start = end + 1;
    }
    return false;
}
bool ValidPacUrl(const std::string& url) {
    const auto offset = url.rfind("http://", 0) == 0 ? 7U : url.rfind("https://", 0) == 0 ? 8U : 0U;
    if (offset == 0 || url.find_first_of("@#\\ \t\r\n") != std::string::npos || url.find('\0') != std::string::npos) return false;
    const auto end = url.find_first_of("/?", offset);
    const auto authority = url.substr(offset, end == std::string::npos ? end : end - offset);
    if (authority.empty()) return false;
    const auto bracket = authority.front() == '[' ? authority.find(']') : std::string::npos;
    const bool has_port = bracket != std::string::npos ? bracket + 1 < authority.size() : authority.find(':') != std::string::npos;
    return ProxyEndpoint::Create("http://" + authority + (has_port ? "" : ":80")).IsOk();
}
}
Result<ProxyEndpoint, std::string> ProxyEndpoint::Create(std::string_view url) {
    using Outcome = Result<ProxyEndpoint, std::string>;
    const auto invalid = [] { return Outcome::Err("proxy_url must be http://host:port without credentials, path, query or fragment"); };
    if (url.substr(0, 7) != "http://" || url.find_first_of("@/?#\\ \t\r\n", 7) != std::string_view::npos || url.find('\0') != std::string_view::npos) return invalid();
    auto authority = url.substr(7);
    const auto delimiter = authority.rfind(':');
    if (delimiter == std::string_view::npos) return invalid();
    auto host = authority.substr(0, delimiter);
    if (host.size() >= 2 && host.front() == '[' && host.back() == ']') {
        host = host.substr(1, host.size() - 2);
        if (host.find(':') == std::string_view::npos) return invalid();
    }
    else if (host.find(':') != std::string_view::npos) return invalid();
    if (!ValidHost(host)) return invalid();
    const auto digits = authority.substr(delimiter + 1);
    if (digits.empty() || digits.size() > 5) return invalid();
    unsigned int port = 0;
    for (const char digit : digits) {
        if (digit < '0' || digit > '9') return invalid();
        port = port * 10 + static_cast<unsigned int>(digit - '0');
    }
    if (port == 0 || port > 65535) return invalid();
    return Outcome::Ok(ProxyEndpoint(std::string(host), static_cast<uint16_t>(port)));
}
std::string ProxyEndpoint::Url() const {
    return "http://" + (host_.find(':') == std::string::npos ? host_ : "[" + host_ + "]") + ":" + std::to_string(port_);
}
Result<void, std::string> ValidateHttpProxyOptions(const HttpProxyOptions& options) {
    using Outcome = Result<void, std::string>;
    if ((options.mode == HttpProxyMode::Explicit) != options.endpoint.has_value()) return Outcome::Err("proxy_url is required only for explicit proxy mode");
    if ((options.mode == HttpProxyMode::Pac) != options.pac_url.has_value()) return Outcome::Err("proxy_pac_url is required only for pac proxy mode");
    if (options.pac_url && !ValidPacUrl(*options.pac_url)) return Outcome::Err("proxy_pac_url must be an HTTP(S) URL without credentials or fragment");
    if (options.username.has_value() != options.password_env.has_value()) return Outcome::Err("proxy_user and proxy_password_env must be supplied together");
    if (options.username) {
        if (options.mode != HttpProxyMode::Explicit) return Outcome::Err("Proxy credentials require explicit proxy mode");
        if (options.username->empty() || options.username->find_first_of(":\r\n") != std::string::npos || options.username->find('\0') != std::string::npos) return Outcome::Err("Invalid proxy_user");
        const auto& name = *options.password_env;
        constexpr std::string_view suffix = "_PROXY_PASSWORD";
        if (name != "PROXY_PASSWORD" && (name.size() <= suffix.size() ||
            name.compare(name.size() - suffix.size(), suffix.size(), suffix) != 0)) {
            return Outcome::Err("proxy_password_env must be PROXY_PASSWORD or end in _PROXY_PASSWORD; use a dedicated proxy secret");
        }
        if (name.empty() || !((name.front() >= 'A' && name.front() <= 'Z') || (name.front() >= 'a' && name.front() <= 'z') || name.front() == '_') ||
            name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_") != std::string::npos) return Outcome::Err("proxy_password_env must name an environment variable");
    }
    if (options.mode == HttpProxyMode::Direct && !options.bypass.empty()) return Outcome::Err("proxy_bypass requires a proxy mode");
    for (const auto& entry : options.bypass) {
        if (entry == "<local>") continue;
        const auto suffix = !entry.empty() && entry.front() == '.';
        const auto host = Normalized(suffix ? std::string_view(entry).substr(1) : std::string_view(entry));
        if (!ValidHost(host) || (suffix && host.find(':') != std::string::npos)) return Outcome::Err("proxy_bypass accepts exact hosts, .domain suffixes, IP literals or <local> (no wildcards, ports or CIDR)");
    }
    return Outcome::Ok();
}
bool ProxyBypasses(const HttpProxyOptions& options, std::string_view host) {
    const auto target = Normalized(host);
    for (const auto& entry : options.bypass) {
        if (entry == "<local>") {
            if (!target.empty() && target.find_first_of(".:") == std::string::npos) return true;
            continue;
        }
        const bool suffix = !entry.empty() && entry.front() == '.';
        const auto value = Normalized(suffix ? std::string_view(entry).substr(1) : std::string_view(entry));
        if (target == value) return true;
        if (suffix && target.size() > value.size() && target.compare(target.size() - value.size(), value.size(), value) == 0 && target[target.size() - value.size() - 1] == '.') return true;
    }
    return false;
}
}

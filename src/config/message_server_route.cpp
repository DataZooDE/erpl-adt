#include <erpl_adt/config/message_server_route.hpp>
#include <algorithm>
#include <charconv>
#include <memory>
#include <openssl/x509v3.h>
#include <utility>

namespace erpl_adt {
namespace {
bool ValidHost(std::string_view host) {
    if (host.empty() || host.size() > 253 ||
        !std::all_of(host.begin(), host.end(), [](unsigned char c) {
            return c >= 0x21 && c <= 0x7e;
        })) return false;
    if (host.front() == '[' && host.back() == ']') {
        const std::string address(host.substr(1, host.size() - 2));
        const std::unique_ptr<ASN1_OCTET_STRING, decltype(&ASN1_OCTET_STRING_free)>
            parsed(a2i_IPADDRESS(address.c_str()), &ASN1_OCTET_STRING_free);
        return parsed && ASN1_STRING_length(parsed.get()) == 16;
    }
    if (host.back() == '.') host.remove_suffix(1);
    while (!host.empty()) {
        const auto end = host.find('.');
        const auto label = host.substr(0, end);
        if (label.empty() || label.size() > 63 || label.front() == '-' || label.back() == '-') return false;
        if (!std::all_of(label.begin(), label.end(), [](unsigned char c) {
                return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                       (c >= '0' && c <= '9') || c == '-';
            })) return false;
        if (end == std::string_view::npos) return true;
        host.remove_prefix(end + 1);
    }
    return false;
}
}  // namespace

MessageServerRoute::MessageServerRoute(std::string host, uint16_t port,
        std::string system_id, std::string logon_group)
    : host_(std::move(host)), port_(port), system_id_(std::move(system_id)),
      logon_group_(std::move(logon_group)) {}

Result<MessageServerRoute, std::string> MessageServerRoute::Create(
    std::string_view host, std::string_view service,
    std::string_view system_id, std::string_view logon_group) {
    using Route = Result<MessageServerRoute, std::string>;
    if (!ValidHost(host)) {
        return Route::Err("Message-server host must be a hostname or address without a URL or SAProuter route.");
    }
    if (service.empty()) {
        return Route::Err("Message-server service must be an explicit TCP port from 1 to 65535.");
    }
    unsigned int port = 0;
    const auto parsed = std::from_chars(service.data(), service.data() + service.size(), port);
    if (parsed.ec != std::errc{} || parsed.ptr != service.data() + service.size() ||
        port == 0 || port > 65535) {
        return Route::Err("Message-server service must be an explicit TCP port from 1 to 65535.");
    }
    std::string sid(system_id);
    for (auto& c : sid) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    const auto letter = [](unsigned char c) { return c >= 'A' && c <= 'Z'; };
    if (sid.size() != 3 || !letter(static_cast<unsigned char>(sid[0])) ||
        !std::all_of(sid.begin(), sid.end(), [&](unsigned char c) {
            return letter(c) || (c >= '0' && c <= '9');
        })) {
        return Route::Err("SAP system ID must contain three ASCII letters or digits and start with a letter.");
    }
    if (logon_group.empty() || logon_group.size() > 10 ||
        !std::all_of(logon_group.begin(), logon_group.end(), [](unsigned char c) {
            return c >= 0x20 && c <= 0x7e;
        }) || logon_group.front() == ' ' || logon_group.back() == ' ') {
        return Route::Err("Logon group must contain 1 to 10 printable ASCII characters without surrounding spaces.");
    }
    return Route::Ok(MessageServerRoute(std::string(host), static_cast<uint16_t>(port),
                                        std::move(sid), std::string(logon_group)));
}
}  // namespace erpl_adt

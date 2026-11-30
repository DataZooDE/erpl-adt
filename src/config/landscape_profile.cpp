#include <erpl_adt/config/landscape.hpp>

#include <algorithm>
#include <charconv>
#include <cctype>

namespace erpl_adt {
Result<ConnectionConfig, std::string> BuildLandscapeConnection(
    const LandscapeDestination& destination, const LandscapeImportOptions& options) {
    using Config = Result<ConnectionConfig, std::string>;
    const bool grouped = destination.route == LandscapeRoute::MessageServer;
    if (!grouped && destination.route != LandscapeRoute::Direct) return Config::Err("Unsupported SAP GUI destination mode.");
    if (destination.routed) return Config::Err("SAProuter destinations are not supported; the route cannot be discarded.");
    if (destination.snc_without_sso) return Config::Err("Secure-without-SSO destinations cannot be imported as SNC SSO.");
    ConnectionConfig connection;
    connection.client = options.client ? options.client : destination.client;
    if (!connection.client) return Config::Err("Supply --client because the landscape destination has no SAP client.");
    connection.user = options.user.value_or(destination.user);
    connection.language = options.language ? options.language : destination.language;
    std::string port;
    if (grouped) {
        if (destination.message_server_error) return Config::Err(*destination.message_server_error);
        if (!destination.message_server) return Config::Err("Missing message-server route.");
        connection.message_server = destination.message_server;
    } else {
        const auto colon = destination.server.rfind(':');
        if (colon == std::string::npos || colon == 0) return Config::Err("A direct destination must specify host:port.");
        connection.host = destination.server.substr(0, colon);
        if (connection.host.front() == '[' && connection.host.back() == ']') {
            connection.host = connection.host.substr(1, connection.host.size() - 2);
        } else if (connection.host.find(':') != std::string::npos) {
            return Config::Err("IPv6 landscape addresses must use [host]:port notation.");
        }
        if (connection.host.empty() || connection.host.find_first_of("/\\@?# \t\r\n") != std::string::npos) {
            return Config::Err("Unsupported host or embedded route in the GUI destination.");
        }
        port = destination.server.substr(colon + 1);
        unsigned int gui_port = 0;
        const auto parsed_port = std::from_chars(port.data(), port.data() + port.size(), gui_port);
        if (parsed_port.ec != std::errc{} || parsed_port.ptr != port.data() + port.size() || gui_port == 0 || gui_port > 65535) {
            return Config::Err("Invalid GUI port in the landscape destination.");
        }
    }
    const bool basic = destination.snc_qop == "0" ||
                       (destination.snc_qop == "-1" && destination.snc_partner.empty()) ||
                       (destination.snc_qop.empty() && destination.snc_partner.empty());
    if (basic) {
        if (grouped) return Config::Err("Message-server destinations require SNC SSO; an HTTP port cannot replace the selected logon group.");
        if (!options.http_port) return Config::Err("Supply --http-port; a SAP GUI port is not an ADT HTTP port.");
        if (connection.user.empty()) return Config::Err("Supply --user because the landscape destination has no user.");
        const auto& variable = options.password_env;
        const auto letter = [](unsigned char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_'; };
        if (variable.empty() || !letter(static_cast<unsigned char>(variable.front())) ||
            !std::all_of(variable.begin(), variable.end(), [&](unsigned char c) { return letter(c) || (c >= '0' && c <= '9'); })) {
            return Config::Err("Supply a valid environment variable name with --password-env.");
        }
        connection.auth = AuthenticationMode::Basic;
        connection.port = *options.http_port;
        connection.use_https = options.use_https;
        connection.password_env = variable;
    } else {
        if (destination.snc_partner.empty() ||
            (destination.snc_qop != "1" && destination.snc_qop != "2" &&
             destination.snc_qop != "3" && destination.snc_qop != "9")) {
            return Config::Err("This destination does not specify supported SNC SSO settings.");
        }
        if (options.http_port || options.use_https) return Config::Err("HTTP options cannot replace an SNC destination.");
        if (options.snc_library.empty()) return Config::Err("Supply --snc-library with the local SNC provider path.");
        if (!grouped && (port.size() != 4 || port.substr(0, 2) != "32")) {
            return Config::Err("The GUI port does not identify a standard system number; explicit routing support is required.");
        }
        connection.auth = AuthenticationMode::Snc;
        if (!grouped) connection.sysnr = port.substr(2);
        connection.snc_partner = destination.snc_partner;
        connection.snc_qop = destination.snc_qop;
        connection.snc_library = options.snc_library;
    }
    return Config::Ok(std::move(connection));
}
} // namespace erpl_adt

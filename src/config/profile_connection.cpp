#include <erpl_adt/config/proxy_config.hpp>
#include <erpl_adt/config/profile_connection.hpp>
#include <erpl_adt/config/config_loader.hpp>
#include <erpl_adt/core/text_validation.hpp>
#include <filesystem>

namespace erpl_adt {
Result<nlohmann::ordered_json, std::string> ExportProfileConnection(const ConnectionConfig& connection) {
    using Export = Result<nlohmann::ordered_json, std::string>;
    if (connection.proxy || connection.auth == AuthenticationMode::Negotiate || connection.kerberos_principal || connection.negotiate_server_auth) {
        const auto valid = ValidateAuthentication(connection);
        if (valid.IsErr()) return Export::Err(valid.Error().message);
    }
    if (!connection.password.empty())
        return Export::Err("A plaintext password requires explicit credential migration before profile storage.");
    if (connection.host.empty() && !connection.message_server) return Export::Err("A profile requires an explicit SAP host or message-server route.");
    for (const auto* path : {&connection.client_certificate, &connection.client_key,
                            &connection.ca_certificate, &connection.snc_library}) {
        if (*path && (ValidateUtf8Text(**path, false) || !std::filesystem::u8path(**path).is_absolute()))
            return Export::Err("Use absolute UTF-8 certificate, key, CA and SNC library paths; named profiles work across directories.");
    }
    const auto auth = connection.auth.value_or(AuthenticationMode::Basic);
    if (connection.message_server && (auth != AuthenticationMode::Snc || !connection.host.empty() || connection.sysnr))
        return Export::Err("A message-server profile requires SNC and cannot contain a direct host or system number.");
    if (auth != AuthenticationMode::Basic && connection.password_env)
        return Export::Err("SSO profiles cannot contain Basic password references.");
    nlohmann::ordered_json result = {
        {"host", connection.host}, {"port", connection.port}, {"https", connection.use_https},
        {"auth", std::string(AuthenticationModeName(auth))}};
    if (connection.message_server) {
        const auto& route = *connection.message_server;
        result.erase("host");
        result.erase("port");
        result.erase("https");
        result["message_server_host"] = route.Host();
        result["message_server_service"] = std::to_string(route.Port());
        result["system_id"] = route.SystemId();
        result["logon_group"] = route.LogonGroup();
    }
    if (connection.client) result["client"] = connection.client->Value();
    if (!connection.user.empty()) result["user"] = connection.user;
    if (connection.language) result["language"] = connection.language->Value();
    const auto put = [&](const char* name, const std::optional<std::string>& value) {
        if (value) result[name] = *value;
    };
    if (connection.kerberos_principal) result["kerberos_principal"] = connection.kerberos_principal->Value();
    if (connection.negotiate_server_auth) result["negotiate_server_auth"] = std::string(NegotiateServerAuthName(*connection.negotiate_server_auth));
    put("password_env", connection.password_env);
    put("client_certificate", connection.client_certificate);
    put("client_key", connection.client_key);
    put("ca_certificate", connection.ca_certificate);
    put("client_certificate_thumbprint", connection.client_certificate_thumbprint);
    put("snc_library", connection.snc_library);
    put("snc_partner", connection.snc_partner);
    put("snc_name", connection.snc_name);
    put("sysnr", connection.sysnr);
    put("snc_qop", connection.snc_qop);
    if (connection.proxy) result.update(ExportProxyConfiguration(*connection.proxy));
    return Export::Ok(std::move(result));
}
}

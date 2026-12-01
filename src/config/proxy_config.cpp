#include <erpl_adt/config/proxy_config.hpp>
#include <sstream>

namespace erpl_adt {
Result<std::optional<HttpProxyOptions>, std::string> ParseProxyConfiguration(const nlohmann::ordered_json& fields) {
    using Parsed = Result<std::optional<HttpProxyOptions>, std::string>;
    bool supplied = false;
    for (const auto* field : {"proxy_mode", "proxy_url", "proxy_bypass", "proxy_pac_url", "proxy_user", "proxy_password_env"}) {
        if (!fields.contains(field)) continue;
        supplied = true;
        if (!fields[field].is_string() || fields[field].get_ref<const std::string&>().empty())
            return Parsed::Err("Proxy settings require nonempty string values.");
    }
    if (!supplied) return Parsed::Ok(std::nullopt);
    if (!fields.contains("proxy_mode")) return Parsed::Err("Proxy settings require proxy_mode (direct, explicit, system or pac).");
    HttpProxyOptions options;
    const auto mode = fields["proxy_mode"].get<std::string>();
    if (mode == "direct") options.mode = HttpProxyMode::Direct;
    else if (mode == "explicit") options.mode = HttpProxyMode::Explicit;
    else if (mode == "system") options.mode = HttpProxyMode::System;
    else if (mode == "pac") options.mode = HttpProxyMode::Pac;
    else return Parsed::Err("proxy_mode must be direct, explicit, system or pac.");
    if (fields.contains("proxy_url")) {
        auto endpoint = ProxyEndpoint::Create(fields["proxy_url"].get<std::string>());
        if (endpoint.IsErr()) return Parsed::Err(endpoint.Error());
        options.endpoint = std::move(endpoint).Value();
    }
    if (fields.contains("proxy_bypass")) {
        const auto entries = fields["proxy_bypass"].get<std::string>();
        if (entries.back() == ',') return Parsed::Err("proxy_bypass cannot contain empty entries.");
        std::istringstream items(entries);
        std::string item;
        while (std::getline(items, item, ',')) {
            const auto start = item.find_first_not_of(" \t");
            if (start == std::string::npos) return Parsed::Err("proxy_bypass cannot contain empty entries.");
            const auto end = item.find_last_not_of(" \t");
            options.bypass.push_back(item.substr(start, end - start + 1));
        }
    }
    if (fields.contains("proxy_pac_url")) options.pac_url = fields["proxy_pac_url"].get<std::string>();
    if (fields.contains("proxy_user")) options.username = fields["proxy_user"].get<std::string>();
    if (fields.contains("proxy_password_env")) options.password_env = fields["proxy_password_env"].get<std::string>();
    const auto valid = ValidateHttpProxyOptions(options);
    if (valid.IsErr()) return Parsed::Err(valid.Error());
    return Parsed::Ok(std::move(options));
}
nlohmann::ordered_json ExportProxyConfiguration(const HttpProxyOptions& options) {
    const auto* mode = options.mode == HttpProxyMode::Explicit ? "explicit" :
        options.mode == HttpProxyMode::System ? "system" : options.mode == HttpProxyMode::Pac ? "pac" : "direct";
    nlohmann::ordered_json result = {{"proxy_mode", mode}};
    if (options.endpoint) result["proxy_url"] = options.endpoint->Url();
    if (options.pac_url) result["proxy_pac_url"] = *options.pac_url;
    if (options.username) result["proxy_user"] = *options.username;
    if (options.password_env) result["proxy_password_env"] = *options.password_env;
    if (!options.bypass.empty()) {
        std::string joined;
        for (const auto& item : options.bypass) { if (!joined.empty()) joined += ','; joined += item; }
        result["proxy_bypass"] = std::move(joined);
    }
    return result;
}
}

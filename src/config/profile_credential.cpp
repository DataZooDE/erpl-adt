#include <erpl_adt/config/profile_credential.hpp>
#include <erpl_adt/core/text_validation.hpp>
#include <nlohmann/json.hpp>
#include <set>
#include <vector>

namespace erpl_adt {
namespace {
using Json = nlohmann::json;
using Credential = Result<std::string, std::string>;
// Keep the complete record small enough for every supported native store.
constexpr std::size_t kMaximumPayloadBytes = 2048;
bool ValidText(std::string_view value) {
    return !value.empty() && value.size() <= kMaximumPayloadBytes &&
           !ValidateUtf8Text(value, false);
}
bool ValidIdentity(const ConnectionConfig& connection) {
    return connection.auth.value_or(AuthenticationMode::Basic) == AuthenticationMode::Basic &&
           ValidText(connection.host) && ValidText(connection.user) && connection.port != 0 &&
           (!connection.ca_certificate || ValidText(*connection.ca_certificate));
}
Json Identity(const ConnectionConfig& connection) {
    return {{"host", connection.host}, {"port", connection.port},
            {"https", connection.use_https}, {"user", connection.user},
            {"client", connection.client ? connection.client->Value() : "001"},
            {"auth", "basic"},
            {"ca_certificate", connection.ca_certificate ? Json(*connection.ca_certificate) : Json(nullptr)}};
}
Credential InvalidPayload() {
    return Credential::Err("Native credential record is invalid; enroll the credential again.");
}
}

Credential EncodeProfileCredential(const ProfileId& id, const ConnectionConfig& connection,
                                   std::string_view password) {
    if (!ValidIdentity(connection) || !ValidText(password))
        return Credential::Err("Native credential enrollment requires a valid Basic destination, user and nonempty UTF-8 password.");
    const Json record = {{"schema_version", 1}, {"id", id.Value()},
                         {"identity", Identity(connection)}, {"password", password}};
    auto payload = record.dump();
    if (payload.size() > kMaximumPayloadBytes)
        return Credential::Err("Native credential record exceeds the supported size limit.");
    return Credential::Ok(std::move(payload));
}

Credential DecodeProfileCredential(const ProfileId& id, const ConnectionConfig& connection,
                                   bool disable_tls_verify, std::string_view payload) {
    if (payload.empty() || payload.size() > kMaximumPayloadBytes) return InvalidPayload();
    bool duplicate = false;
    std::vector<std::set<std::string>> keys;
    const auto check_keys = [&](int, Json::parse_event_t event, Json& value) {
        if (event == Json::parse_event_t::object_start) keys.emplace_back();
        else if (event == Json::parse_event_t::object_end) keys.pop_back();
        else if (event == Json::parse_event_t::key &&
                 !keys.back().insert(value.get<std::string>()).second) duplicate = true;
        return true;
    };
    const auto record = Json::parse(payload, check_keys, false);
    if (record.is_discarded() || duplicate || !record.is_object() || record.size() != 4 ||
        !record.contains("schema_version") || !record["schema_version"].is_number_unsigned() ||
        record["schema_version"] != 1 || !record.contains("id") || !record["id"].is_string() ||
        !record.contains("identity") || !record["identity"].is_object() ||
        !record["identity"].contains("port") || !record["identity"]["port"].is_number_unsigned() ||
        !record.contains("password") || !record["password"].is_string() ||
        !ValidText(record["password"].get_ref<const std::string&>())) return InvalidPayload();
    if (disable_tls_verify || !ValidIdentity(connection) || record["id"] != id.Value() ||
        record["identity"] != Identity(connection))
        return Credential::Err("Native credentials cannot be reused after changing the destination or identity; enroll matching credentials.");
    return Credential::Ok(record["password"].get<std::string>());
}
}

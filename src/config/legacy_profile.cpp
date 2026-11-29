#include <erpl_adt/config/legacy_profile.hpp>
#include <erpl_adt/config/profile_connection.hpp>
#include <erpl_adt/config/profile_credential.hpp>
#include <erpl_adt/core/text_validation.hpp>
#include <fstream>
#include <nlohmann/json.hpp>
#include <set>
#include <vector>

namespace erpl_adt {
Result<LegacyProfileSnapshot, std::string> ReadLegacyBasicProfile(const std::filesystem::path& path) {
    using Read = Result<LegacyProfileSnapshot, std::string>;
    using Json = nlohmann::json;
    std::error_code error;
    const auto state = std::filesystem::symlink_status(path, error);
    if (error || !std::filesystem::is_regular_file(state))
        return Read::Err("Legacy credentials must be a readable regular file, not a symbolic link.");
    const auto links = std::filesystem::hard_link_count(path, error);
    if (error || links != 1)
        return Read::Err("Legacy credentials must have exactly one hard link; migration cannot remove other plaintext links.");
    std::ifstream file(path, std::ios::binary);
    if (!file) return Read::Err("Cannot read legacy credentials.");
    constexpr std::size_t limit = 4 * 1024 * 1024;
    std::string contents(limit + 1, '\0');
    file.read(contents.data(), static_cast<std::streamsize>(contents.size()));
    contents.resize(static_cast<std::size_t>(file.gcount()));
    if (file.bad() || contents.size() > limit) return Read::Err("Legacy credentials exceed the readable size limit.");
    bool duplicate = false;
    std::vector<std::set<std::string>> keys;
    const auto check = [&](int, Json::parse_event_t event, Json& value) {
        if (event == Json::parse_event_t::object_start) keys.emplace_back();
        else if (event == Json::parse_event_t::object_end) keys.pop_back();
        else if (event == Json::parse_event_t::key && !keys.back().insert(value.get<std::string>()).second)
            duplicate = true;
        return true;
    };
    const auto document = Json::parse(contents, check, false);
    if (document.is_discarded() || duplicate || !document.is_object())
        return Read::Err("Invalid legacy credential JSON; no data was changed.");
    const std::set<std::string> allowed = {"host", "port", "use_https", "user", "password", "client",
        "auth", "insecure", "ca_certificate", "language"};
    for (auto item = document.begin(); item != document.end(); ++item) {
        if (!allowed.count(item.key())) return Read::Err("Legacy migration requires Basic credentials with supported connection fields.");
        if (item.value().is_string() && ValidateUtf8Text(item.value().get_ref<const std::string&>(), false))
            return Read::Err("Legacy credentials contain invalid text.");
    }
    for (const auto* field : {"host", "user", "password", "client"})
        if (!document.contains(field) || !document[field].is_string() || document[field].get_ref<const std::string&>().empty())
            return Read::Err("Legacy credentials require explicit host, user, password and client fields.");
    if (!document.contains("port") || !document["port"].is_number_integer() ||
        document["port"] < 1 || document["port"] > 65535 ||
        !document.contains("use_https") || !document["use_https"].is_boolean())
        return Read::Err("Legacy credentials require a valid port and use_https boolean.");
    if (document.contains("auth") && document["auth"] != "basic")
        return Read::Err("This migration accepts Basic credentials; import SSO connection settings separately.");
    if (document.contains("insecure") && (!document["insecure"].is_boolean() || document["insecure"] != false))
        return Read::Err("Native credential migration requires TLS verification to remain enabled.");
    const auto client = SapClient::Create(document["client"].get<std::string>());
    if (client.IsErr()) return Read::Err("Legacy credentials contain an invalid client.");
    LegacyProfileSnapshot snapshot;
    auto& connection = snapshot.connection;
    connection.host = document["host"].get<std::string>();
    connection.user = document["user"].get<std::string>();
    connection.password = document["password"].get<std::string>();
    connection.port = document["port"].get<uint16_t>();
    connection.use_https = document["use_https"].get<bool>();
    connection.client = client.Value();
    connection.auth = AuthenticationMode::Basic;
    if (document.contains("language")) {
        if (!document["language"].is_string()) return Read::Err("Invalid legacy language.");
        const auto language = SapLanguage::Create(document["language"].get<std::string>());
        if (language.IsErr()) return Read::Err("Invalid legacy language.");
        connection.language = language.Value();
    }
    if (document.contains("ca_certificate")) {
        if (!document["ca_certificate"].is_string()) return Read::Err("Invalid legacy CA certificate path.");
        auto certificate = std::filesystem::u8path(document["ca_certificate"].get<std::string>());
        if (certificate.empty()) return Read::Err("Invalid legacy CA certificate path.");
        if (certificate.is_relative()) certificate = std::filesystem::absolute(path.parent_path() / certificate, error);
        if (error) return Read::Err("Cannot resolve legacy CA certificate path.");
        connection.ca_certificate = certificate.lexically_normal().u8string();
    }
    const auto id = ProfileId::Create("00000000000000000000000000000000").Value();
    const auto payload = EncodeProfileCredential(id, connection, connection.password);
    if (payload.IsErr()) return Read::Err("Legacy credentials cannot be stored in the native credential store.");
    snapshot.contents = std::move(contents);
    return Read::Ok(std::move(snapshot));
}
}

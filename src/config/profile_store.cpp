#include <erpl_adt/config/proxy_config.hpp>
#include <erpl_adt/config/legacy_profile.hpp>
#include <erpl_adt/config/message_server_route.hpp>
#include <erpl_adt/config/profile_store.hpp>
#include <erpl_adt/config/atomic_private_file.hpp>
#include <erpl_adt/config/file_write_lock.hpp>
#include <erpl_adt/config/profile_id.hpp>
#include <erpl_adt/config/profile_credential.hpp>
#include <erpl_adt/core/text_validation.hpp>
#include <erpl_adt/core/kerberos_principal.hpp>
#include <openssl/rand.h>
#include <array>
#include <cstdio>
#include <fstream>
#include <memory>
#include <set>
#include <vector>
#include <cerrno>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <io.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace erpl_adt {
namespace {
namespace fs = std::filesystem;
using Json = nlohmann::ordered_json;
using Status = Result<void, std::string>;
using Document = Result<Json, std::string>;
constexpr std::size_t kMaximumStoreBytes = 4 * 1024 * 1024;
Result<std::string, std::string> Identifier() {
    std::array<unsigned char, 16> bytes{};
    if (RAND_bytes(bytes.data(), static_cast<int>(bytes.size())) != 1)
        return Result<std::string, std::string>::Err("Cannot generate a profile identifier.");
    constexpr char digits[] = "0123456789abcdef";
    std::string result;
    for (const auto byte : bytes) { result += digits[byte >> 4]; result += digits[byte & 15]; }
    return Result<std::string, std::string>::Ok(std::move(result));
}
bool ValidConnection(const Json& connection) {
    if (!connection.is_object()) return false;
    const std::set<std::string> string_fields = {
        "host", "auth", "client", "user", "language", "password_env", "kerberos_principal", "negotiate_server_auth",
        "client_certificate", "client_key", "ca_certificate",
        "client_certificate_thumbprint", "snc_library", "snc_partner",
        "snc_name", "sysnr", "snc_qop", "message_server_host",
        "message_server_service", "system_id", "logon_group", "proxy_mode", "proxy_url", "proxy_bypass", "proxy_pac_url", "proxy_user", "proxy_password_env"};
    for (auto field = connection.begin(); field != connection.end(); ++field) {
        if (field.key() == "port") {
            if (!field.value().is_number_integer() || field.value() < 1 || field.value() > 65535) return false;
        } else if (field.key() == "https") {
            if (!field.value().is_boolean()) return false;
        } else if (string_fields.count(field.key()) == 0 || !field.value().is_string()) {
            return false;
        } else if (ValidateUtf8Text(field.value().get_ref<const std::string&>(), false)) {
            return false;
        }
    }
    if (ParseProxyConfiguration(connection).IsErr()) return false;
    if (!connection.contains("auth")) return false;
    for (const auto* path : {"client_certificate", "client_key", "ca_certificate", "snc_library"})
        if (connection.contains(path) && !fs::u8path(connection[path].get_ref<const std::string&>()).is_absolute()) return false;
    const bool grouped = connection.contains("message_server_host") || connection.contains("message_server_service") ||
                         connection.contains("system_id") || connection.contains("logon_group");
    if (grouped) {
        for (const auto* field : {"message_server_host", "message_server_service", "system_id", "logon_group"})
            if (!connection.contains(field)) return false;
        if (connection.contains("host") || connection.contains("sysnr") || connection["auth"] != "snc") return false;
        if (MessageServerRoute::Create(connection["message_server_host"].get<std::string>(),
            connection["message_server_service"].get<std::string>(), connection["system_id"].get<std::string>(),
            connection["logon_group"].get<std::string>()).IsErr()) return false;
    } else if (!connection.contains("host") || connection["host"].get_ref<const std::string&>().empty() ||
               !connection.contains("port") || !connection.contains("https")) return false;
    const auto auth = ParseAuthenticationMode(connection["auth"].get_ref<const std::string&>());
    if (auth.IsErr()) return false;
    if (connection.contains("negotiate_server_auth")) {
        const auto policy = ParseNegotiateServerAuth(connection["negotiate_server_auth"].get_ref<const std::string&>());
        if (auth.Value() != AuthenticationMode::Negotiate || policy.IsErr()) return false;
        if (policy.Value() == NegotiateServerAuth::Tls &&
            (!connection.contains("ca_certificate") || connection["ca_certificate"].get_ref<const std::string&>().empty() ||
             !connection.contains("user") || connection["user"].get_ref<const std::string&>().empty() || !connection.contains("client"))) return false;
    }
    if (connection.contains("kerberos_principal")) {
        if (auth.Value() != AuthenticationMode::Negotiate ||
            KerberosServicePrincipal::Create(connection["kerberos_principal"].get_ref<const std::string&>()).IsErr()) return false;
    }
    if (auth.Value() == AuthenticationMode::Negotiate &&
        (!connection.contains("kerberos_principal") || !connection.value("https", false))) return false;
    if (connection.contains("password_env") && auth.Value() != AuthenticationMode::Basic) return false;
    if (connection.contains("client") && SapClient::Create(connection["client"].get_ref<const std::string&>()).IsErr()) return false;
    if (connection.contains("language") && SapLanguage::Create(connection["language"].get_ref<const std::string&>()).IsErr()) return false;
    return true;
}
bool ValidDocument(const Json& document) {
    if (!document.is_object() || !document.contains("schema_version") || document["schema_version"] != 1 ||
        !document.contains("profiles") || !document["profiles"].is_object()) return false;
    for (auto field = document.begin(); field != document.end(); ++field)
        if (field.key() != "schema_version" && field.key() != "profiles" && field.key() != "selected") return false;
    std::set<std::string> identifiers;
    for (auto item = document["profiles"].begin(); item != document["profiles"].end(); ++item) {
        if (ProfileName::Create(item.key()).IsErr()) return false;
        const auto& profile = item.value();
        if (!profile.is_object() || profile.size() != (profile.contains("credential") ? 3u : 2u) || !profile.contains("id") || !profile["id"].is_string() ||
            !profile.contains("connection") || !profile["connection"].is_object()) return false;
        const auto id = profile["id"].get<std::string>();
        if (ProfileId::Create(id).IsErr() || !identifiers.insert(id).second) return false;
        if (!ValidConnection(profile["connection"])) return false;
        if (profile.contains("credential") &&
            (profile["credential"] != "native" || profile["connection"]["auth"] != "basic" ||
             profile["connection"].contains("password_env"))) return false;
    }
    if (document.contains("selected")) {
        if (!document["selected"].is_string() || !document["profiles"].contains(document["selected"].get<std::string>())) return false;
    }
    return true;
}

}
Document ProfileStore::Read() const {
    std::error_code error;
    const auto status = fs::symlink_status(path_, error);
    if (error == std::errc::no_such_file_or_directory || (!error && !fs::exists(status)))
        return Document::Ok(Json{{"schema_version", 1}, {"profiles", Json::object()}});
    if (error || !fs::is_regular_file(status)) return Document::Err("Profile storage must be a readable regular file, not a symbolic link.");
    std::ifstream file(path_, std::ios::binary);
    if (!file) return Document::Err("Cannot read profile storage.");
    std::string contents(kMaximumStoreBytes + 1, '\0');
    file.read(contents.data(), static_cast<std::streamsize>(contents.size()));
    if (file.bad()) return Document::Err("Cannot read complete profile storage.");
    contents.resize(static_cast<std::size_t>(file.gcount()));
    if (contents.size() > kMaximumStoreBytes) return Document::Err("Profile storage exceeds 4 MiB.");
    bool duplicate_key = false;
    std::vector<std::set<std::string>> object_keys;
    const auto check_keys = [&](int, Json::parse_event_t event, Json& value) {
        if (event == Json::parse_event_t::object_start) object_keys.emplace_back();
        else if (event == Json::parse_event_t::object_end) object_keys.pop_back();
        else if (event == Json::parse_event_t::key &&
                 !object_keys.back().insert(value.get<std::string>()).second) duplicate_key = true;
        // Keep parsing so malformed input follows the normal non-throwing path.
        return true;
    };
    auto document = Json::parse(contents, check_keys, false);
    if (document.is_discarded() || duplicate_key || !ValidDocument(document))
        return Document::Err("Invalid profile storage; existing data was not changed.");
    return Document::Ok(std::move(document));
}
Result<void, PrivateFileWriteError> ProfileStore::WriteFile(const fs::path& path, std::string_view contents) const {
    if (writer_) return writer_->get().Write(path, contents);
    return AtomicWritePrivateFile(path, contents);
}
Status ProfileStore::Write(const Json& document) const {
    bool replaced = false;
    return Write(document, replaced);
}
Status ProfileStore::Write(const Json& document, bool& replaced) const {
    replaced = false;
    if (!ValidDocument(document)) return Status::Err("Refusing invalid profile storage.");
    const auto contents = document.dump(2) + "\n";
    if (contents.size() > kMaximumStoreBytes) return Status::Err("Profile storage exceeds 4 MiB; existing data was not changed.");
    const auto written = WriteFile(path_, contents);
    replaced = written.IsOk() || written.Error().replacement != FileReplacement::Unchanged;
    return written.IsOk() ? Status::Ok() : Status::Err(written.Error().message);
}

Status ProfileStore::Import(const ProfileName& name, const ConnectionConfig& connection) {
    const auto exported = ExportProfileConnection(connection);
    if (exported.IsErr()) return Status::Err(exported.Error());
    const auto lock = AcquireFileWriteLock(path_);
    if (lock.IsErr()) return Status::Err(lock.Error());
    auto loaded = Read();
    if (loaded.IsErr()) return Status::Err(loaded.Error());
    auto document = std::move(loaded).Value();
    auto& profiles = document["profiles"];
    if (profiles.contains(name.Value())) return Status::Err("A profile with that name already exists; no destination was changed.");
    const auto id = Identifier();
    if (id.IsErr()) return Status::Err(id.Error());
    profiles[name.Value()] = Json{{"id", id.Value()}, {"connection", exported.Value()}};
    return Write(document);
}
Status ProfileStore::EnrollBasic(const ProfileName& name, const ConnectionConfig& connection,
                                bool disable_tls_verify) {
    return EnrollBasicTransaction(name, connection, disable_tls_verify, std::nullopt, {});
}
Status ProfileStore::MigrateBasic(const ProfileName& name, const fs::path& legacy_path,
                                std::string_view expected_source) {
    std::error_code error;
    const auto source_location = fs::weakly_canonical(legacy_path, error);
    if (error) return Status::Err("Cannot resolve legacy credential source.");
    const auto store_location = fs::weakly_canonical(path_, error);
    if (error) return Status::Err("Cannot resolve profile storage.");
    if (source_location == store_location)
        return Status::Err("Legacy source and profile storage must be different files.");
    const bool store_exists = fs::exists(path_, error);
    if (error) return Status::Err("Cannot inspect profile storage.");
    if (store_exists) {
        const bool equivalent = fs::equivalent(legacy_path, path_, error);
        if (error) return Status::Err("Cannot compare legacy source and profile storage.");
        if (equivalent) return Status::Err("Legacy source and profile storage must be different files.");
    }
    const auto source_lock = AcquireFileWriteLock(legacy_path);
    if (source_lock.IsErr()) return Status::Err(source_lock.Error());
    const auto snapshot = ReadLegacyBasicProfile(legacy_path);
    if (snapshot.IsErr()) return Status::Err(snapshot.Error());
    if (snapshot.Value().contents != expected_source)
        return Status::Err("Legacy credential source changed; no migration was performed.");
    return EnrollBasicTransaction(name, snapshot.Value().connection, false, legacy_path, expected_source);
}
Status ProfileStore::EnrollBasicTransaction(const ProfileName& name, const ConnectionConfig& connection,
                                           bool disable_tls_verify, const std::optional<fs::path>& legacy_path,
                                           std::string_view expected_source) {
    const auto source_unchanged = [&] {
        if (!legacy_path) return true;
        std::error_code error;
        const auto state = fs::symlink_status(*legacy_path, error);
        if (error || !fs::is_regular_file(state) || expected_source.size() > kMaximumStoreBytes) return false;
        const auto links = fs::hard_link_count(*legacy_path, error);
        if (error || links != 1) return false;
        std::ifstream file(*legacy_path, std::ios::binary);
        if (!file) return false;
        std::string contents(expected_source.size() + 1, '\0');
        file.read(contents.data(), static_cast<std::streamsize>(contents.size()));
        contents.resize(static_cast<std::size_t>(file.gcount()));
        return !file.bad() && contents == expected_source;
    };
    if (!source_unchanged()) return Status::Err("Legacy credential source changed or is not a readable regular file; no migration was performed.");
    if (!credentials_) return Status::Err("Native credential storage is not configured.");
    if (disable_tls_verify || connection.password_env)
        return Status::Err("Native enrollment disallows TLS verification overrides and password environment references.");
    auto public_connection = connection;
    public_connection.password.clear();
    const auto exported = ExportProfileConnection(public_connection);
    if (exported.IsErr()) return Status::Err(exported.Error());
    const auto lock = AcquireFileWriteLock(path_);
    if (lock.IsErr()) return Status::Err(lock.Error());
    auto loaded = Read();
    if (loaded.IsErr()) return Status::Err(loaded.Error());
    auto document = std::move(loaded).Value();
    const auto original_document = document;
    if (document["profiles"].contains(name.Value()))
        return Status::Err("A profile with that name already exists; no destination was changed.");
    const auto generated = Identifier();
    if (generated.IsErr()) return Status::Err(generated.Error());
    const auto id = ProfileId::Create(generated.Value()).Value();
    const auto payload = EncodeProfileCredential(id, connection, connection.password);
    if (payload.IsErr()) return Status::Err(payload.Error());
    document["profiles"][name.Value()] = Json{{"id", id.Value()},
        {"connection", exported.Value()}, {"credential", "native"}};
    if (!ValidDocument(document)) return Status::Err("Refusing invalid profile storage.");
    auto& credentials = credentials_->get();
    const auto rollback = [&](const std::string& reason) {
        const auto removed = credentials.Remove(id);
        const bool cleanup_failed = removed.IsErr() && removed.Error() != CredentialStoreError::Missing;
        return Status::Err(reason + (cleanup_failed ? " Native credential cleanup failed; entry ID: " + id.Value() : ""));
    };
    const auto created = credentials.Create(id, payload.Value());
    if (created.IsErr()) {
        const std::string reason = "Cannot create native credential; no profile was installed.";
        // Conflict is the only outcome that assigns ownership to someone else.
        // Other errors may be a timeout after the native write completed.
        if (created.Error() == CredentialStoreError::Conflict) return Status::Err(reason);
        return rollback(reason);
    }
    const auto readback = credentials.Read(id);
    if (readback.IsErr() || readback.Value() != payload.Value())
        return rollback("Native credential readback failed; no profile was installed.");
    bool replaced = false;
    const auto written = Write(document, replaced);
    // After replacement the credential is referenced, even if directory sync
    // fails. Retain it so a durability error never breaks an installed profile.
    if (written.IsErr() && !replaced) return rollback(written.Error());
    if (written.IsErr()) return Status::Err(written.Error() + " Native credential retained; entry ID: " + id.Value());
    if (!legacy_path) return written;
    const auto rollback_profile = [&](const std::string& reason) {
        bool restored = false;
        const auto reverted = Write(original_document, restored);
        if (reverted.IsErr()) return Status::Err(reason +
            " Profile rollback could not be confirmed. Native credential retained; entry ID: " + id.Value());
        return rollback(reason);
    };
    if (!source_unchanged()) return rollback_profile("Legacy credential source changed during migration; it was not overwritten.");
    const Json reference = {{"schema_version", 1}, {"profile_reference", {{"name", name.Value()}, {"id", id.Value()}}}};
    const auto committed = WriteFile(*legacy_path, reference.dump(2) + "\n");
    if (committed.IsErr() && committed.Error().replacement == FileReplacement::Unchanged)
        return rollback_profile(committed.Error().message);
    // Once the reference may be durable, both profile and secret must remain.
    if (committed.IsErr()) return Status::Err("Legacy reference may have been installed but durability could not be confirmed. "
        "Native credential retained; entry ID: " + id.Value());
    return Status::Ok();
}
Status ProfileStore::Select(const ProfileName& name) {
    const auto lock = AcquireFileWriteLock(path_);
    if (lock.IsErr()) return Status::Err(lock.Error());
    auto loaded = Read();
    if (loaded.IsErr()) return Status::Err(loaded.Error());
    auto document = std::move(loaded).Value();
    if (!document["profiles"].contains(name.Value())) return Status::Err("The requested profile does not exist; selection was not changed.");
    document["selected"] = name.Value();
    return Write(document);
}
Status ProfileStore::Deselect() {
    const auto lock = AcquireFileWriteLock(path_);
    if (lock.IsErr()) return Status::Err(lock.Error());
    auto loaded = Read();
    if (loaded.IsErr()) return Status::Err(loaded.Error());
    auto document = std::move(loaded).Value();
    if (document.erase("selected") == 0) return Status::Ok();
    return Write(document);
}
Status ProfileStore::Remove(const ProfileName& name) {
    const auto lock = AcquireFileWriteLock(path_);
    if (lock.IsErr()) return Status::Err(lock.Error());
    auto loaded = Read();
    if (loaded.IsErr()) return Status::Err(loaded.Error());
    auto document = std::move(loaded).Value();
    if (document.contains("selected") && document["selected"] == name.Value())
        return Status::Err("Run profile deselect or select another destination before removing the selected profile.");
    if (!document["profiles"].contains(name.Value())) return Status::Err("The requested profile does not exist.");
    const auto& profile = document["profiles"][name.Value()];
    std::optional<ProfileId> credential;
    if (profile.contains("credential")) {
        if (!credentials_) return Status::Err("Native credential storage is required to remove this profile.");
        credential = ProfileId::Create(profile["id"].get<std::string>()).Value();
        const auto accessible = credentials_->get().Read(*credential);
        if (accessible.IsErr() && accessible.Error() != CredentialStoreError::Missing &&
            accessible.Error() != CredentialStoreError::Invalid)
            return Status::Err("Cannot access native credential storage; unlock it or check permissions before removing the profile. No profile was removed.");
    }
    document["profiles"].erase(name.Value());
    bool replaced = false;
    const auto written = Write(document, replaced);
    // A failed or uncertain profile write must not destroy a still-referenced
    // secret. Remove the OS entry only after the profile deletion is durable.
    if (written.IsErr()) {
        if (replaced && credential)
            return Status::Err(written.Error() + " Native credential retained; entry ID: " + credential->Value());
        return written;
    }
    if (!credential) return written;
    const auto removed = credentials_->get().Remove(*credential);
    if (removed.IsErr() && removed.Error() != CredentialStoreError::Missing)
        return Status::Err("Profile removed, but native credential cleanup failed; entry ID: " + credential->Value());
    return Status::Ok();
}
}

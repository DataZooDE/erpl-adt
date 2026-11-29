#include <erpl_adt/config/profile_store.hpp>
#include <erpl_adt/config/profile_id.hpp>
#include <erpl_adt/config/profile_credential.hpp>
#include <erpl_adt/core/text_validation.hpp>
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
fs::path Parent(const fs::path& path) {
    return path.parent_path().empty() ? fs::path(".") : path.parent_path();
}
Status PrepareDirectory(const fs::path& path) {
    std::error_code error;
    const auto parent = Parent(path);
    const bool created = fs::create_directories(parent, error);
    if (error) return Status::Err("Cannot create the profile directory.");
#ifndef _WIN32
    if (created) fs::permissions(parent, fs::perms::owner_all, error);
    if (error) return Status::Err("Cannot protect the profile directory.");
#else
    static_cast<void>(created);
#endif
    return Status::Ok();
}
// A separate, persistent lock inode protects the complete read/modify/replace
// transaction. Never remove it: unlinking allows two writers to lock different
// inodes for the same store. Closing the handle releases a crashed writer's lock.
class WriteLock {
public:
    WriteLock() = default;
    WriteLock(const WriteLock&) = delete;
    WriteLock& operator=(const WriteLock&) = delete;
    ~WriteLock() {
        if (handle_) {
#ifdef _WIN32
            CloseHandle(*handle_);
#else
            close(*handle_);
#endif
        }
    }
    static Result<std::unique_ptr<WriteLock>, std::string> Acquire(const fs::path& path) {
        using Lock = Result<std::unique_ptr<WriteLock>, std::string>;
        const auto prepared = PrepareDirectory(path);
        if (prepared.IsErr()) return Lock::Err(prepared.Error());
        auto lock_path = path;
        lock_path += ".lock";
        auto lock = std::make_unique<WriteLock>();
#ifdef _WIN32
        const auto handle = CreateFileW(lock_path.c_str(), GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        if (handle == INVALID_HANDLE_VALUE) return Lock::Err("Cannot open profile storage lock.");
        lock->handle_ = handle;
        BY_HANDLE_FILE_INFORMATION information{};
        if (!GetFileInformationByHandle(handle, &information) ||
            (information.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)))
            return Lock::Err("Profile storage lock must be a regular file.");
        OVERLAPPED overlap{};
        if (!LockFileEx(handle, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 1, 0, &overlap))
            return Lock::Err("Profile storage is busy or cannot be locked; retry the command.");
#else
        int descriptor;
        do { descriptor = open(lock_path.c_str(), O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600); }
        while (descriptor < 0 && errno == EINTR);
        if (descriptor < 0) return Lock::Err("Cannot open profile storage lock.");
        lock->handle_ = descriptor;
        struct stat information{};
        if (fstat(descriptor, &information) != 0 || !S_ISREG(information.st_mode))
            return Lock::Err("Profile storage lock must be a regular file.");
        int locked;
        do { locked = flock(descriptor, LOCK_EX | LOCK_NB); } while (locked != 0 && errno == EINTR);
        if (locked != 0) return Lock::Err("Profile storage is busy or cannot be locked; retry the command.");
#endif
        return Lock::Ok(std::move(lock));
    }
private:
#ifdef _WIN32
    std::optional<HANDLE> handle_;
#else
    std::optional<int> handle_;
#endif
};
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
        "host", "auth", "client", "user", "language", "password_env",
        "client_certificate", "client_key", "ca_certificate",
        "client_certificate_thumbprint", "snc_library", "snc_partner",
        "snc_name", "sysnr", "snc_qop"};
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
    for (const auto* required : {"host", "port", "https", "auth"})
        if (!connection.contains(required)) return false;
    for (const auto* path : {"client_certificate", "client_key", "ca_certificate", "snc_library"})
        if (connection.contains(path) && !fs::u8path(connection[path].get_ref<const std::string&>()).is_absolute()) return false;
    if (connection["host"].get_ref<const std::string&>().empty()) return false;
    const auto auth = ParseAuthenticationMode(connection["auth"].get_ref<const std::string&>());
    if (auth.IsErr()) return false;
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
struct CloseFile { void operator()(FILE* file) const { std::fclose(file); } };
class TemporaryFile {
public:
    explicit TemporaryFile(fs::path path) : path_(std::move(path)) {}
    ~TemporaryFile() { if (owned_) { std::error_code ignored; fs::remove(path_, ignored); } }
    void Claim() { owned_ = true; }
    void Release() { owned_ = false; }
    const fs::path& Path() const { return path_; }
private:
    fs::path path_;
    bool owned_ = false;
};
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
Status ProfileStore::Write(const Json& document) const {
    bool replaced = false;
    return Write(document, replaced);
}
Status ProfileStore::Write(const Json& document, bool& replaced) const {
    replaced = false;
    if (!ValidDocument(document)) return Status::Err("Refusing invalid profile storage.");
    const auto contents = document.dump(2) + "\n";
    if (contents.size() > kMaximumStoreBytes) return Status::Err("Profile storage exceeds 4 MiB; existing data was not changed.");
    const auto id = Identifier();
    if (id.IsErr()) return Status::Err(id.Error());
    std::error_code error;
    const auto parent = Parent(path_);
    TemporaryFile temporary(parent / (".profiles-" + id.Value() + ".tmp"));
#ifdef _WIN32
    std::unique_ptr<FILE, CloseFile> file(_wfopen(temporary.Path().c_str(), L"wbx"));
#else
    int descriptor;
    do { descriptor = open(temporary.Path().c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW, 0600); }
    while (descriptor < 0 && errno == EINTR);
    if (descriptor < 0) return Status::Err("Cannot create private temporary profile storage.");
    temporary.Claim();
    std::unique_ptr<FILE, CloseFile> file(fdopen(descriptor, "wb"));
    if (!file) { close(descriptor); return Status::Err("Cannot open temporary profile stream."); }
#endif
    if (!file) return Status::Err("Cannot create temporary profile storage.");
    temporary.Claim();
    if (std::fwrite(contents.data(), 1, contents.size(), file.get()) != contents.size() || std::fflush(file.get()) != 0)
        return Status::Err("Cannot write complete profile storage.");
    int synced;
#ifdef _WIN32
    do { synced = _commit(_fileno(file.get())); } while (synced != 0 && errno == EINTR);
#else
    do { synced = fsync(fileno(file.get())); } while (synced != 0 && errno == EINTR);
#endif
    if (synced != 0) return Status::Err("Cannot synchronize profile storage; existing data was not changed.");
    if (std::fclose(file.release()) != 0) return Status::Err("Cannot close profile storage.");
#ifdef _WIN32
    if (!MoveFileExW(temporary.Path().c_str(), path_.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return Status::Err("Cannot install profile storage atomically.");
#else
    fs::rename(temporary.Path(), path_, error);
    if (error) return Status::Err("Cannot install profile storage atomically.");
#endif
    replaced = true;
    temporary.Release();
#ifndef _WIN32
    int directory;
    do { directory = open(parent.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC); }
    while (directory < 0 && errno == EINTR);
    if (directory < 0) return Status::Err("Profile storage replaced, but directory synchronization failed; reread before retrying.");
    do { synced = fsync(directory); } while (synced != 0 && errno == EINTR);
    const auto closed = close(directory);
    if (synced != 0 || closed != 0)
        return Status::Err("Profile storage replaced, but directory synchronization failed; reread before retrying.");
#endif
    return Status::Ok();
}
Status ProfileStore::Import(const ProfileName& name, const ConnectionConfig& connection) {
    const auto exported = ExportProfileConnection(connection);
    if (exported.IsErr()) return Status::Err(exported.Error());
    const auto lock = WriteLock::Acquire(path_);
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
    if (!credentials_) return Status::Err("Native credential storage is not configured.");
    if (disable_tls_verify || connection.password_env)
        return Status::Err("Native enrollment disallows TLS verification overrides and password environment references.");
    auto public_connection = connection;
    public_connection.password.clear();
    const auto exported = ExportProfileConnection(public_connection);
    if (exported.IsErr()) return Status::Err(exported.Error());
    const auto lock = WriteLock::Acquire(path_);
    if (lock.IsErr()) return Status::Err(lock.Error());
    auto loaded = Read();
    if (loaded.IsErr()) return Status::Err(loaded.Error());
    auto document = std::move(loaded).Value();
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
    return written;
}
Status ProfileStore::Select(const ProfileName& name) {
    const auto lock = WriteLock::Acquire(path_);
    if (lock.IsErr()) return Status::Err(lock.Error());
    auto loaded = Read();
    if (loaded.IsErr()) return Status::Err(loaded.Error());
    auto document = std::move(loaded).Value();
    if (!document["profiles"].contains(name.Value())) return Status::Err("The requested profile does not exist; selection was not changed.");
    document["selected"] = name.Value();
    return Write(document);
}
Status ProfileStore::Deselect() {
    const auto lock = WriteLock::Acquire(path_);
    if (lock.IsErr()) return Status::Err(lock.Error());
    auto loaded = Read();
    if (loaded.IsErr()) return Status::Err(loaded.Error());
    auto document = std::move(loaded).Value();
    if (document.erase("selected") == 0) return Status::Ok();
    return Write(document);
}
Status ProfileStore::Remove(const ProfileName& name) {
    const auto lock = WriteLock::Acquire(path_);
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

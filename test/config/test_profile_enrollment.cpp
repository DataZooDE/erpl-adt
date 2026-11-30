#include <catch2/catch_test_macros.hpp>
#include <erpl_adt/config/profile_store.hpp>
#include <erpl_adt/config/file_write_lock.hpp>
#include <erpl_adt/config/profile_credential.hpp>
#include <erpl_adt/config/profile_credential_store.hpp>
#include <chrono>
#include <filesystem>
#include <functional>
#include <fstream>
#include <map>

using namespace erpl_adt;
namespace {
class SecretStore final : public IProfileCredentialStore {
public:
    Result<std::string, CredentialStoreError> Read(const ProfileId& id) override {
        if (read_error) return Result<std::string, CredentialStoreError>::Err(*read_error);
        const auto found = entries.find(id.Value());
        if (found == entries.end()) return Result<std::string, CredentialStoreError>::Err(CredentialStoreError::Missing);
        return Result<std::string, CredentialStoreError>::Ok(found->second);
    }
    Result<void, CredentialStoreError> Create(const ProfileId& id, std::string_view payload) override {
        ++creates;
        if (partial_create) entries.emplace(id.Value(), payload);
        if (create_error) return Result<void, CredentialStoreError>::Err(*create_error);
        entries.emplace(id.Value(), payload);
        if (after_create) after_create();
        return Result<void, CredentialStoreError>::Ok();
    }
    Result<void, CredentialStoreError> Remove(const ProfileId& id) override {
        ++removes;
        if (remove_error) return Result<void, CredentialStoreError>::Err(*remove_error);
        entries.erase(id.Value());
        return Result<void, CredentialStoreError>::Ok();
    }
    std::map<std::string, std::string> entries;
    std::optional<CredentialStoreError> create_error;
    std::optional<CredentialStoreError> read_error;
    std::optional<CredentialStoreError> remove_error;
    std::function<void()> after_create;
    bool partial_create = false;
    int creates = 0;
    int removes = 0;
};
class Fixture {
public:
    Fixture() : directory(std::filesystem::temp_directory_path() /
        ("erpl-enrollment-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))),
        path(directory / "profiles.json"), store(path, secrets) {}
    ~Fixture() { std::error_code ignored; std::filesystem::remove_all(directory, ignored); }
    ConnectionConfig Connection() const {
        ConnectionConfig connection;
        connection.host = "sap.example.test";
        connection.port = 443;
        connection.use_https = true;
        connection.user = "DEVELOPER";
        connection.client = SapClient::Create("001").Value();
        connection.password = "PLANTED_ENROLLMENT_114";
        return connection;
    }
    ProfileName Name() const { return ProfileName::Create("DEV").Value(); }
    std::filesystem::path directory;
    std::filesystem::path path;
    SecretStore secrets;
    ProfileStore store;
};
}

TEST_CASE("Native enrollment separates secrets from persistent profile settings", "[config][profiles][enrollment]") {
    Fixture fixture;
    const auto connection = fixture.Connection();
    REQUIRE(fixture.store.EnrollBasic(fixture.Name(), connection, false).IsOk());
    const auto stored = ProfileStore(fixture.path).Read();
    REQUIRE(stored.IsOk());
    CHECK(stored.Value().dump().find(connection.password) == std::string::npos);
    CHECK_FALSE(stored.Value().contains("selected"));
    const auto& profile = stored.Value()["profiles"]["DEV"];
    CHECK(profile["credential"] == "native");
    const auto id = ProfileId::Create(profile["id"].get<std::string>()).Value();
    REQUIRE(fixture.secrets.entries.size() == 1);
    const auto recovered = DecodeProfileCredential(id, connection, false, fixture.secrets.entries.at(id.Value()));
    REQUIRE(recovered.IsOk());
    CHECK(recovered.Value() == connection.password);
    CHECK(connection.password == "PLANTED_ENROLLMENT_114");
}

TEST_CASE("Failed native enrollment preserves existing destinations and cleans only its own entry", "[config][profiles][enrollment]") {
    Fixture fixture;
    fixture.secrets.entries["unrelated"] = "other-application-credential";
    SECTION("store unavailable") { fixture.secrets.create_error = CredentialStoreError::Unavailable; }
    SECTION("readback denied") { fixture.secrets.read_error = CredentialStoreError::Denied; }
    SECTION("profile cannot be installed") {
        fixture.secrets.after_create = [&] { std::filesystem::create_directory(fixture.path); };
    }
    const auto result = fixture.store.EnrollBasic(fixture.Name(), fixture.Connection(), false);
    REQUIRE(result.IsErr());
    CHECK(result.Error().find("PLANTED") == std::string::npos);
    REQUIRE(fixture.secrets.entries.size() == 1);
    CHECK(fixture.secrets.entries.at("unrelated") == "other-application-credential");
    CHECK_FALSE(std::filesystem::is_regular_file(fixture.path));
}

TEST_CASE("An existing destination or insecure enrollment cannot allocate a native credential", "[config][profiles][enrollment]") {
    Fixture fixture;
    bool insecure = false;
    SECTION("existing name") {
        auto reference = fixture.Connection();
        reference.password.clear();
        reference.password_env = "EXISTING_PASSWORD";
        REQUIRE(fixture.store.Import(fixture.Name(), reference).IsOk());
    }
    SECTION("TLS verification disabled") { insecure = true; }
    const auto result = fixture.store.EnrollBasic(fixture.Name(), fixture.Connection(), insecure);
    REQUIRE(result.IsErr());
    CHECK(fixture.secrets.creates == 0);
    CHECK(fixture.secrets.entries.empty());
}

TEST_CASE("Enrollment cleanup failure is explicit and never publishes an unusable profile", "[config][profiles][enrollment]") {
    Fixture fixture;
    fixture.secrets.read_error = CredentialStoreError::Denied;
    fixture.secrets.remove_error = CredentialStoreError::Denied;
    const auto result = fixture.store.EnrollBasic(fixture.Name(), fixture.Connection(), false);
    REQUIRE(result.IsErr());
    CHECK(result.Error().find("cleanup") != std::string::npos);
    CHECK(result.Error().find("PLANTED") == std::string::npos);
    CHECK_FALSE(std::filesystem::exists(fixture.path));
}

TEST_CASE("Removing native profiles cleans only the enrolled credential", "[config][profiles][enrollment]") {
    Fixture fixture;
    fixture.secrets.entries["unrelated"] = "preserved";
    REQUIRE(fixture.store.EnrollBasic(fixture.Name(), fixture.Connection(), false).IsOk());
    REQUIRE(fixture.store.Remove(fixture.Name()).IsOk());
    CHECK(fixture.secrets.entries.size() == 1);
    CHECK(fixture.secrets.entries.at("unrelated") == "preserved");
    const auto stored = fixture.store.Read();
    REQUIRE(stored.IsOk());
    CHECK(stored.Value()["profiles"].empty());
}

TEST_CASE("Native profile removal refuses absent storage and reports cleanup failure", "[config][profiles][enrollment]") {
    Fixture fixture;
    REQUIRE(fixture.store.EnrollBasic(fixture.Name(), fixture.Connection(), false).IsOk());
    SECTION("no native adapter") {
        REQUIRE(ProfileStore(fixture.path).Remove(fixture.Name()).IsErr());
        REQUIRE(fixture.store.Read().Value()["profiles"].contains("DEV"));
    }
    SECTION("native removal fails after profile removal") {
        fixture.secrets.remove_error = CredentialStoreError::Denied;
        const auto removed = fixture.store.Remove(fixture.Name());
        REQUIRE(removed.IsErr());
        CHECK(removed.Error().find("cleanup") != std::string::npos);
        CHECK(fixture.store.Read().Value()["profiles"].empty());
        CHECK(fixture.secrets.entries.size() == 1);
    }
}

TEST_CASE("Uncertain credential creation is cleaned without removing conflicting entries", "[config][profiles][enrollment]") {
    Fixture fixture;
    fixture.secrets.create_error = CredentialStoreError::Unavailable;
    fixture.secrets.partial_create = true;
    REQUIRE(fixture.store.EnrollBasic(fixture.Name(), fixture.Connection(), false).IsErr());
    CHECK(fixture.secrets.entries.empty());
    CHECK(fixture.secrets.removes == 1);
    CHECK_FALSE(std::filesystem::exists(fixture.path));
}

TEST_CASE("A creation conflict never removes an existing native entry", "[config][profiles][enrollment]") {
    Fixture fixture;
    fixture.secrets.create_error = CredentialStoreError::Conflict;
    REQUIRE(fixture.store.EnrollBasic(fixture.Name(), fixture.Connection(), false).IsErr());
    CHECK(fixture.secrets.removes == 0);
}

TEST_CASE("Already missing native entries need no further cleanup", "[config][profiles][enrollment]") {
    Fixture fixture;
    fixture.secrets.read_error = CredentialStoreError::Missing;
    fixture.secrets.remove_error = CredentialStoreError::Missing;
    const auto result = fixture.store.EnrollBasic(fixture.Name(), fixture.Connection(), false);
    REQUIRE(result.IsErr());
    CHECK(result.Error().find("cleanup failed") == std::string::npos);
}

TEST_CASE("A locked or denied native store preserves the profile during removal", "[config][profiles][enrollment]") {
    Fixture fixture;
    REQUIRE(fixture.store.EnrollBasic(fixture.Name(), fixture.Connection(), false).IsOk());
    SECTION("locked") { fixture.secrets.read_error = CredentialStoreError::Locked; }
    SECTION("denied") { fixture.secrets.read_error = CredentialStoreError::Denied; }
    SECTION("unavailable") { fixture.secrets.read_error = CredentialStoreError::Unavailable; }
    const auto removed = fixture.store.Remove(fixture.Name());
    REQUIRE(removed.IsErr());
    CHECK(fixture.store.Read().Value()["profiles"].contains("DEV"));
    CHECK(fixture.secrets.entries.size() == 1);
    CHECK(fixture.secrets.removes == 0);
}

TEST_CASE("An invalid native payload can be removed with its owning profile", "[config][profiles][enrollment]") {
    Fixture fixture;
    REQUIRE(fixture.store.EnrollBasic(fixture.Name(), fixture.Connection(), false).IsOk());
    fixture.secrets.read_error = CredentialStoreError::Invalid;
    REQUIRE(fixture.store.Remove(fixture.Name()).IsOk());
    CHECK_FALSE(fixture.store.Read().Value()["profiles"].contains("DEV"));
    CHECK(fixture.secrets.entries.empty());
    CHECK(fixture.secrets.removes == 1);
}

TEST_CASE("Legacy migration commits a stable reference only after native verification", "[config][profiles][migration]") {
    Fixture fixture;
    std::filesystem::create_directories(fixture.directory);
    const auto legacy = fixture.directory / ".adt.creds";
    const std::string original = R"({"host":"sap.example.test","port":443,"use_https":true,"user":"DEVELOPER","client":"001","password":"PLANTED_ENROLLMENT_114"})";
    { std::ofstream file(legacy); file << original; }
    SECTION("success") {
        const auto migrated = fixture.store.MigrateBasic(fixture.Name(), legacy, original);
        REQUIRE(migrated.IsOk());
        std::ifstream file(legacy);
        const auto reference = nlohmann::json::parse(file);
        const auto stored = fixture.store.Read();
        REQUIRE(stored.IsOk());
        CHECK(reference["profile_reference"]["id"].get<std::string>() == stored.Value()["profiles"]["DEV"]["id"].get<std::string>());
        CHECK(reference["profile_reference"]["name"] == "DEV");
        CHECK(reference.dump().find("PLANTED") == std::string::npos);
        CHECK_FALSE(stored.Value().contains("selected"));
        CHECK(fixture.secrets.entries.size() == 1);
    }
    SECTION("readback failure leaves plaintext source intact") {
        fixture.secrets.read_error = CredentialStoreError::Denied;
        CHECK(fixture.store.MigrateBasic(fixture.Name(), legacy, original).IsErr());
        std::ifstream file(legacy);
        CHECK(std::string(std::istreambuf_iterator<char>(file), {}) == original);
        CHECK(fixture.secrets.entries.empty());
        CHECK(fixture.store.Read().Value()["profiles"].empty());
    }
    SECTION("changed source never enrolls a credential") {
        CHECK(fixture.store.MigrateBasic(fixture.Name(), legacy, "stale snapshot").IsErr());
        CHECK(fixture.secrets.creates == 0);
    }
    SECTION("noncooperating source edit rolls back newly installed profile") {
        fixture.secrets.after_create = [&] { std::ofstream file(legacy); file << "changed by another writer"; };
        CHECK(fixture.store.MigrateBasic(fixture.Name(), legacy, original).IsErr());
        CHECK(fixture.store.Read().Value()["profiles"].empty());
        CHECK(fixture.secrets.entries.empty());
        std::ifstream file(legacy);
        CHECK(std::string(std::istreambuf_iterator<char>(file), {}) == "changed by another writer");
    }
    SECTION("a hard link added during enrollment prevents source replacement") {
        const auto alias = fixture.directory / "credentials-alias";
        fixture.secrets.after_create = [&] { std::filesystem::create_hard_link(legacy, alias); };
        CHECK(fixture.store.MigrateBasic(fixture.Name(), legacy, original).IsErr());
        CHECK(fixture.store.Read().Value()["profiles"].empty());
        CHECK(fixture.secrets.entries.empty());
        std::ifstream file(legacy);
        CHECK(std::string(std::istreambuf_iterator<char>(file), {}) == original);
    }
}

TEST_CASE("Migration validates source content rather than trusting a separate connection", "[config][profiles][migration]") {
    Fixture fixture;
    std::filesystem::create_directories(fixture.directory);
    const auto legacy = fixture.directory / ".adt.creds";
    const std::string malformed = "{}";
    { std::ofstream file(legacy); file << malformed; }
    const auto result = fixture.store.MigrateBasic(fixture.Name(), legacy, malformed);
    CHECK(result.IsErr());
    CHECK(fixture.secrets.creates == 0);
    std::ifstream file(legacy);
    CHECK(std::string(std::istreambuf_iterator<char>(file), {}) == malformed);
}

TEST_CASE("Migration keeps credentials whenever file replacement may have committed", "[config][profiles][migration]") {
    class Writer final : public IPrivateFileWriter {
    public:
        Result<void, PrivateFileWriteError> Write(const std::filesystem::path& path, std::string_view contents) override {
            ++calls;
            if (calls == 3 && fail_rollback)
                return Result<void, PrivateFileWriteError>::Err({"Injected rollback failure", FileReplacement::Unchanged});
            if (calls == fail_at) {
                if (installed) {
                    const auto saved = AtomicWritePrivateFile(path, contents);
                    REQUIRE(saved.IsOk());
                }
                return Result<void, PrivateFileWriteError>::Err({"Injected write failure", outcome});
            }
            return AtomicWritePrivateFile(path, contents);
        }
        int calls = 0;
        int fail_at = 1;
        bool installed = true;
        bool fail_rollback = false;
        FileReplacement outcome = FileReplacement::Uncertain;
    } writer;
    Fixture fixture;
    std::filesystem::create_directories(fixture.directory);
    const auto legacy = fixture.directory / ".adt.creds";
    const std::string original = R"({"host":"sap.example.test","port":443,"use_https":true,"user":"DEVELOPER","client":"001","password":"PLANTED_ENROLLMENT_114"})";
    { std::ofstream file(legacy); file << original; }
    bool retain = true;
    SECTION("profile replacement uncertain") { writer.fail_at = 1; }
    SECTION("legacy reference replacement uncertain") { writer.fail_at = 2; }
    SECTION("legacy directory sync failed") { writer.fail_at = 2; writer.outcome = FileReplacement::Replaced; }
    SECTION("legacy write rejected before replacement") {
        writer.fail_at = 2; writer.outcome = FileReplacement::Unchanged; writer.installed = false; retain = false;
    }
    SECTION("rollback write fails after legacy rejection") {
        writer.fail_at = 2; writer.outcome = FileReplacement::Unchanged; writer.installed = false; writer.fail_rollback = true;
    }
    ProfileStore store(fixture.path, fixture.secrets, writer);
    const auto result = store.MigrateBasic(fixture.Name(), legacy, original);
    REQUIRE(result.IsErr());
    CHECK(fixture.secrets.entries.size() == (retain ? 1u : 0u));
    CHECK(fixture.secrets.removes == (retain ? 0 : 1));
    if (!writer.installed) {
        std::ifstream file(legacy);
        CHECK(std::string(std::istreambuf_iterator<char>(file), {}) == original);
        if (!retain) CHECK(store.Read().Value()["profiles"].empty());
    }
    CHECK(result.Error().find("PLANTED") == std::string::npos);
    CHECK((result.Error().find("entry ID:") != std::string::npos) == retain);
}

TEST_CASE("Migration refuses contention and existing destinations before creating secrets", "[config][profiles][migration]") {
    Fixture fixture;
    std::filesystem::create_directories(fixture.directory);
    const auto legacy = fixture.directory / ".adt.creds";
    const std::string original = R"({"host":"sap.example.test","port":443,"use_https":true,"user":"DEVELOPER","client":"001","password":"PLANTED_ENROLLMENT_114"})";
    { std::ofstream file(legacy); file << original; }
    std::unique_ptr<FileWriteLock> held;
    SECTION("legacy writer already holds the source lock") {
        auto lease = AcquireFileWriteLock(legacy);
        REQUIRE(lease.IsOk());
        held = std::move(lease).Value();
    }
    SECTION("profile writer already holds the destination lock") {
        auto lease = AcquireFileWriteLock(fixture.path);
        REQUIRE(lease.IsOk());
        held = std::move(lease).Value();
    }
    SECTION("destination name already exists") {
        auto public_connection = fixture.Connection();
        public_connection.password.clear();
        REQUIRE(fixture.store.Import(fixture.Name(), public_connection).IsOk());
    }
    const auto migrated = fixture.store.MigrateBasic(fixture.Name(), legacy, original);
    REQUIRE(migrated.IsErr());
    CHECK(fixture.secrets.creates == 0);
    CHECK(fixture.secrets.removes == 0);
    std::ifstream file(legacy);
    CHECK(std::string(std::istreambuf_iterator<char>(file), {}) == original);
}

TEST_CASE("Migration rejects equivalent source and profile files", "[config][profiles][migration]") {
    Fixture fixture;
    std::filesystem::create_directories(fixture.directory);
    const auto legacy = fixture.directory / ".adt.creds";
    const std::string original = R"({"host":"sap.example.test","port":443,"use_https":true,"user":"DEVELOPER","client":"001","password":"PLANTED_ENROLLMENT_114"})";
    { std::ofstream file(legacy); file << original; }
    auto target = legacy;
    SECTION("same path") {}
    SECTION("hard-link alias") {
        std::filesystem::create_hard_link(legacy, fixture.path);
        target = fixture.path;
    }
    const auto migrated = ProfileStore(target, fixture.secrets).MigrateBasic(fixture.Name(), legacy, original);
    REQUIRE(migrated.IsErr());
    CHECK(migrated.Error().find("different files") != std::string::npos);
    CHECK(fixture.secrets.creates == 0);
    std::ifstream file(legacy);
    CHECK(std::string(std::istreambuf_iterator<char>(file), {}) == original);
}

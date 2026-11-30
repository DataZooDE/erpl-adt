#pragma once
#include <erpl_adt/config/atomic_private_file.hpp>
#include <erpl_adt/config/profile_connection.hpp>
#include <erpl_adt/config/profile_name.hpp>
#include <filesystem>
#include <functional>
#include <erpl_adt/config/profile_credential_store.hpp>

namespace erpl_adt {
class ProfileStore {
public:
    explicit ProfileStore(std::filesystem::path path) : path_(std::move(path)) {}
    ProfileStore(std::filesystem::path path, IProfileCredentialStore& credentials)
        : path_(std::move(path)), credentials_(credentials) {}
    ProfileStore(std::filesystem::path path, IProfileCredentialStore& credentials, IPrivateFileWriter& writer)
        : path_(std::move(path)), credentials_(credentials), writer_(writer) {}
    [[nodiscard]] Result<void, std::string> EnrollBasic(
        const ProfileName& name, const ConnectionConfig& connection, bool disable_tls_verify);
    [[nodiscard]] Result<void, std::string> MigrateBasic(
        const ProfileName& name, const std::filesystem::path& legacy_path, std::string_view expected_source);
    [[nodiscard]] Result<nlohmann::ordered_json, std::string> Read() const;
    [[nodiscard]] Result<void, std::string> Import(const ProfileName& name, const ConnectionConfig& connection);
    [[nodiscard]] Result<void, std::string> Select(const ProfileName& name);
    [[nodiscard]] Result<void, std::string> Deselect();
    [[nodiscard]] Result<void, std::string> Remove(const ProfileName& name);
private:
    [[nodiscard]] Result<void, PrivateFileWriteError> WriteFile(
        const std::filesystem::path& path, std::string_view contents) const;
    [[nodiscard]] Result<void, std::string> EnrollBasicTransaction(
        const ProfileName& name, const ConnectionConfig& connection, bool disable_tls_verify,
        const std::optional<std::filesystem::path>& legacy_path, std::string_view expected_source);
    [[nodiscard]] Result<void, std::string> Write(const nlohmann::ordered_json& document) const;
    [[nodiscard]] Result<void, std::string> Write(const nlohmann::ordered_json& document, bool& replaced) const;
    std::filesystem::path path_;
    std::optional<std::reference_wrapper<IProfileCredentialStore>> credentials_;
    std::optional<std::reference_wrapper<IPrivateFileWriter>> writer_;
};
}

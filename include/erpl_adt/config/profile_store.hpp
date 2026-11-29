#pragma once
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
    [[nodiscard]] Result<void, std::string> EnrollBasic(
        const ProfileName& name, const ConnectionConfig& connection, bool disable_tls_verify);
    [[nodiscard]] Result<nlohmann::ordered_json, std::string> Read() const;
    [[nodiscard]] Result<void, std::string> Import(const ProfileName& name, const ConnectionConfig& connection);
    [[nodiscard]] Result<void, std::string> Select(const ProfileName& name);
    [[nodiscard]] Result<void, std::string> Deselect();
    [[nodiscard]] Result<void, std::string> Remove(const ProfileName& name);
private:
    [[nodiscard]] Result<void, std::string> Write(const nlohmann::ordered_json& document) const;
    [[nodiscard]] Result<void, std::string> Write(const nlohmann::ordered_json& document, bool& replaced) const;
    std::filesystem::path path_;
    std::optional<std::reference_wrapper<IProfileCredentialStore>> credentials_;
};
}

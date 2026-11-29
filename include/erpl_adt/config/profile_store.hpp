#pragma once
#include <erpl_adt/config/profile_connection.hpp>
#include <erpl_adt/config/profile_name.hpp>
#include <filesystem>

namespace erpl_adt {
class ProfileStore {
public:
    explicit ProfileStore(std::filesystem::path path) : path_(std::move(path)) {}
    [[nodiscard]] Result<nlohmann::ordered_json, std::string> Read() const;
    [[nodiscard]] Result<void, std::string> Import(const ProfileName& name, const ConnectionConfig& connection);
    [[nodiscard]] Result<void, std::string> Select(const ProfileName& name);
    [[nodiscard]] Result<void, std::string> Remove(const ProfileName& name);
private:
    [[nodiscard]] Result<void, std::string> Write(const nlohmann::ordered_json& document) const;
    std::filesystem::path path_;
};
}

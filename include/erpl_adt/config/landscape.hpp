#pragma once

#include <erpl_adt/core/result.hpp>
#include <erpl_adt/config/app_config.hpp>
#include <erpl_adt/config/message_server_route.hpp>
#include <erpl_adt/core/types.hpp>

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace erpl_adt {

class LandscapeId {
public:
    static Result<LandscapeId, std::string> Create(std::string_view value);
    const std::string& Value() const { return value_; }
private:
    explicit LandscapeId(std::string value) : value_(std::move(value)) {}
    std::string value_;
};

enum class LandscapeRoute { Direct, MessageServer, Unsupported };

struct LandscapeDestination {
    explicit LandscapeDestination(LandscapeId value) : id(std::move(value)) {}
    LandscapeId id;
    std::string name;
    LandscapeRoute route = LandscapeRoute::Unsupported;
    std::string server;
    std::optional<MessageServerRoute> message_server;
    std::optional<std::string> message_server_error;
    std::optional<SapClient> client;
    std::string user;
    std::optional<SapLanguage> language;
    std::string snc_partner;
    std::string snc_qop;
    bool snc_without_sso = false;
    bool routed = false;
};

struct LandscapeImportOptions {
    std::optional<uint16_t> http_port;
    bool use_https = false;
    std::string snc_library;
    std::string password_env = "SAP_PASSWORD";
    std::optional<SapClient> client;
    std::optional<SapLanguage> language;
    std::optional<std::string> user;
};

Result<ConnectionConfig, std::string> BuildLandscapeConnection(
    const LandscapeDestination& destination, const LandscapeImportOptions& options);

Result<std::vector<LandscapeDestination>, std::string> LoadLandscape(
    const std::filesystem::path& path,
    const std::optional<std::filesystem::path>& include_root = std::nullopt);

} // namespace erpl_adt

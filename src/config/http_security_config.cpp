#include <erpl_adt/config/http_security_config.hpp>

#include <yaml-cpp/yaml.h>

#include <algorithm>
#include <fstream>
#include <iterator>

namespace erpl_adt {

namespace {

Error MakeConfigError(const std::string& message) {
    return Error{"ConfigLoader", "", std::nullopt, message, std::nullopt};
}

// One key, in either spelling. A sequence is joined with commas so callers
// see exactly what the equivalent flag value would have been; a scalar is
// passed through untouched, commas and all.
std::optional<std::string> ReadListOrString(const YAML::Node& node) {
    if (!node) {
        return std::nullopt;
    }
    if (node.IsSequence()) {
        std::string joined;
        for (const auto& entry : node) {
            if (!joined.empty()) {
                joined += ",";
            }
            joined += entry.as<std::string>();
        }
        return joined.empty() ? std::nullopt : std::optional<std::string>(joined);
    }
    auto value = node.as<std::string>("");
    return value.empty() ? std::nullopt : std::optional<std::string>(value);
}

// The top level of a config file. A block whose name is misspelt ("htpp:")
// would otherwise be passed over, and the server would start with what it was
// meant to set silently missing.
constexpr const char* kTopLevelKeys[] = {"connection", "repos", "log_file", "json_output",
                                         "verbose",    "quiet", "timeout",  "tracing",
                                         "http",       "mcp"};

bool IsList(const YAML::Node& node) {
    if (!node.IsSequence()) return node.IsScalar();
    for (const auto& entry : node) {
        if (!entry.IsScalar()) return false;
    }
    return true;
}

bool IsHttpKey(const std::string& key) {
    return key == "auth_token" || key == "auth_token_env" || key == "allowed_hosts" ||
           key == "cors_origin";
}

// An HTTP security setting indented under another block, or a misspelt key of
// mcp:, would be passed over and leave the server without it.
std::string CheckBlocks(const YAML::Node& root) {
    for (const std::string block : {"mcp", "connection"}) {
        const auto node = root[block];
        if (!node || node.IsNull()) continue;
        if (!node.IsMap()) {
            if (block == "mcp") return "mcp: must be a mapping";
            continue;  // the connection loader reports it
        }
        for (const auto& item : node) {
            const auto key = item.first.as<std::string>("");
            const bool http_key = IsHttpKey(key);
            if (!http_key && (block != "mcp" || key == "abapgit_root")) continue;
            return "unknown key '" + block + "." + key + "'" +
                   (http_key ? " (it belongs under http:)" : " (known: abapgit_root)");
        }
    }
    return {};
}

// Empty when `root` is usable, else what is wrong with it.
std::string CheckKeys(const YAML::Node& root) {
    if (root.IsNull()) return {};
    if (!root.IsMap()) return "the file must be a mapping of settings";
    for (const auto& item : root) {
        const auto key = item.first.as<std::string>("");
        if (std::find(std::begin(kTopLevelKeys), std::end(kTopLevelKeys), key) ==
            std::end(kTopLevelKeys)) {
            return "unknown key '" + key + "'" +
                   (IsHttpKey(key) ? " (it belongs under http:)" : "");
        }
    }
    if (auto wrong = CheckBlocks(root); !wrong.empty()) return wrong;
    const auto http = root["http"];
    if (!http || http.IsNull()) return {};
    if (!http.IsMap()) return "http: must be a mapping";
    for (const auto& item : http) {
        const auto key = item.first.as<std::string>("");
        if (key == "allowed_hosts" || key == "cors_origin") {
            if (!IsList(item.second)) return "http." + key + " must be a list or a string";
        } else if (key == "auth_token_env") {
            if (!item.second.IsScalar() || item.second.as<std::string>("").empty()) {
                return "http.auth_token_env must be the name of an environment variable";
            }
        } else if (key == "auth_token") {
            return "http.auth_token is not supported: a token does not belong in a file. Put "
                   "it in an environment variable and name that with http.auth_token_env";
        } else {
            return "unknown key 'http." + key +
                   "' (known: allowed_hosts, cors_origin, auth_token_env)";
        }
    }
    return {};
}

}  // namespace

Result<HttpSecurityFileSettings, Error> LoadHttpSecuritySettings(
    const std::string& path) {
    std::ifstream probe(path);
    if (!probe.good()) {
        return Result<HttpSecurityFileSettings, Error>::Err(
            MakeConfigError("Config file not found: " + path));
    }
    probe.close();

    YAML::Node root;
    try {
        root = YAML::LoadFile(path);
    } catch (const YAML::Exception& e) {
        return Result<HttpSecurityFileSettings, Error>::Err(
            MakeConfigError("Failed to parse YAML: " + std::string(e.what())));
    }

    if (const auto wrong = CheckKeys(root); !wrong.empty()) {
        return Result<HttpSecurityFileSettings, Error>::Err(
            MakeConfigError(path + ": " + wrong));
    }

    HttpSecurityFileSettings settings;
    const auto http = root.IsMap() ? root["http"] : YAML::Node(YAML::NodeType::Undefined);
    if (!http) {
        // Not an error: every config written before this block existed.
        return Result<HttpSecurityFileSettings, Error>::Ok(std::move(settings));
    }

    settings.allowed_hosts = ReadListOrString(http["allowed_hosts"]);
    settings.cors_origin = ReadListOrString(http["cors_origin"]);
    settings.auth_token_env = ReadListOrString(http["auth_token_env"]);
    return Result<HttpSecurityFileSettings, Error>::Ok(std::move(settings));
}

}  // namespace erpl_adt

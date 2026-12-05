#include <erpl_adt/config/mcp_client_config.hpp>

#include <sstream>

namespace erpl_adt {
namespace {
std::string TomlString(const std::string& value) {
    std::string quoted = "\"";
    for (const char c : value) {
        switch (c) {
            case '"': quoted += "\\\""; break;
            case '\\': quoted += "\\\\"; break;
            case '\n': quoted += "\\n"; break;
            case '\r': quoted += "\\r"; break;
            case '\t': quoted += "\\t"; break;
            default: quoted += c;
        }
    }
    return quoted + "\"";
}
std::string TomlArray(const std::vector<std::string>& values) {
    std::string array = "[";
    for (std::size_t i = 0; i < values.size(); ++i) array += (i ? ", " : "") + TomlString(values[i]);
    return array + "]";
}
bool IsBareKey(const std::string& name) {
    if (name.empty()) return false;
    for (const char c : name) {
        const bool allowed = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                             c == '-' || c == '_';
        if (!allowed) return false;
    }
    return true;
}
std::string Trim(const std::string& line) {
    const auto first = line.find_first_not_of(" \t\r");
    if (first == std::string::npos) return "";
    const auto last = line.find_last_not_of(" \t\r");
    return line.substr(first, last - first + 1);
}
} // namespace

bool IsSupportedMcpClient(const std::string& client) {
    return client == "claude-code" || client == "claude-desktop" || client == "agy" || client == "codex";
}

bool UsesTomlConfig(const std::string& client) { return client == "codex"; }

Result<nlohmann::ordered_json, std::string> MergeMcpClientConfig(
    const nlohmann::ordered_json& existing, const McpClientLaunch& launch, bool replace_server) {
    using Json = nlohmann::ordered_json;
    using Merged = Result<Json, std::string>;
    if (!IsSupportedMcpClient(launch.client) || UsesTomlConfig(launch.client)) {
        return Merged::Err("Unsupported client; use claude-code, claude-desktop, agy or codex.");
    }
    if (!existing.is_object()) return Merged::Err("Client configuration must be a JSON object.");
    auto document = existing;
    if (document.contains("mcpServers") && !document["mcpServers"].is_object()) {
        return Merged::Err("Client configuration mcpServers must be an object.");
    }
    if (!document.contains("mcpServers")) document["mcpServers"] = Json::object();
    Json entry = {{"command", launch.executable}, {"args", launch.arguments}};
    if (launch.client == "claude-code") entry["type"] = "stdio";
    auto& servers = document["mcpServers"];
    bool matches = false;
    if (servers.contains(launch.name) && servers[launch.name].is_object()) {
        const auto& previous = servers[launch.name];
        matches = previous.contains("command") && previous["command"] == entry["command"] &&
                  previous.contains("args") && previous["args"] == entry["args"] &&
                  (entry.contains("type") ? (previous.contains("type") && previous["type"] == entry["type"])
                                          : !previous.contains("type"));
    }
    if (servers.contains(launch.name) && !matches && !replace_server) {
        return Merged::Err("Server name already exists; select another --name or explicitly use --replace-server.");
    }
    if (servers.contains(launch.name) && servers[launch.name].is_object()) {
        auto preserved = servers[launch.name];
        preserved.erase("url");
        preserved.erase("headers");
        preserved["command"] = entry["command"];
        preserved["args"] = entry["args"];
        if (entry.contains("type")) preserved["type"] = entry["type"];
        else preserved.erase("type");
        servers[launch.name] = std::move(preserved);
    } else {
        servers[launch.name] = std::move(entry);
    }
    return Merged::Ok(std::move(document));
}

Result<std::string, std::string> CodexServerToml(const McpClientLaunch& launch) {
    using Toml = Result<std::string, std::string>;
    if (!IsBareKey(launch.name)) {
        return Toml::Err("For codex, --name may contain only letters, digits, '-' and '_'.");
    }
    std::ostringstream table;
    table << "[mcp_servers." << launch.name << "]\n"
          << "command = " << TomlString(launch.executable) << "\n"
          << "args = " << TomlArray(launch.arguments) << "\n";
    if (!launch.forwarded_variables.empty()) {
        table << "env_vars = " << TomlArray(launch.forwarded_variables) << "\n";
    }
    return Toml::Ok(table.str());
}

Result<std::string, std::string> AppendCodexServer(const std::string& existing, const McpClientLaunch& launch) {
    using Toml = Result<std::string, std::string>;
    auto table = CodexServerToml(launch);
    if (table.IsErr()) return table;
    const std::string header = "[mcp_servers." + launch.name;
    const std::string quoted = "[mcp_servers.\"" + launch.name + "\"";
    std::istringstream lines(existing);
    std::string line;
    while (std::getline(lines, line)) {
        const auto trimmed = Trim(line);
        const auto opens = [&trimmed](const std::string& prefix) {
            if (trimmed.compare(0, prefix.size(), prefix) != 0) return false;
            const char next = trimmed.size() > prefix.size() ? trimmed[prefix.size()] : '\0';
            return next == ']' || next == '.';
        };
        if (opens(header) || opens(quoted)) {
            return Toml::Err("Codex already has an MCP server named '" + launch.name +
                             "'; remove it (codex mcp remove " + launch.name + ") or select another --name.");
        }
        if (trimmed == "[mcp_servers]" || trimmed.rfind("mcp_servers", 0) == 0) {
            return Toml::Err("The Codex configuration defines mcp_servers in a form this command does not "
                             "edit; add the printed table by hand.");
        }
    }
    std::string content = existing;
    if (!content.empty() && content.back() != '\n') content += '\n';
    if (!content.empty()) content += '\n';
    return Toml::Ok(content + table.Value());
}
} // namespace erpl_adt

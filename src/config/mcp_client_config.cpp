#include <erpl_adt/config/mcp_client_config.hpp>

#include <sstream>
#include <vector>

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

namespace {
// The key path of a TOML key: `a . "b" . 'c'` gives {a, b, c}. Escapes in
// basic strings are kept as written, which only matters for names this
// command never generates (it accepts bare keys only).
std::vector<std::string> KeyPath(const std::string& text) {
    std::vector<std::string> parts;
    std::string current;
    bool any = false;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == '"' || c == '\'') {
            const auto close = text.find(c, i + 1);
            if (close == std::string::npos) return {};
            current += text.substr(i + 1, close - i - 1);
            any = true;
            i = close;
        } else if (c == '.') {
            parts.push_back(Trim(current));
            current.clear();
            any = false;
        } else if (c != ' ' && c != '\t') {
            current += c;
            any = true;
        }
    }
    if (any || !current.empty()) parts.push_back(Trim(current));
    return parts;
}

// The key path a line defines: a table header, or the key of `key = value`
// at the top level. Empty for anything else.
std::vector<std::string> DefinedPath(const std::string& line, bool& header) {
    const auto trimmed = Trim(line);
    header = false;
    if (trimmed.empty() || trimmed[0] == '#') return {};
    if (trimmed[0] == '[') {
        const bool array = trimmed.size() > 1 && trimmed[1] == '[';
        const auto close = trimmed.find(array ? "]]" : "]");
        if (close == std::string::npos) return {};
        header = true;
        const auto begin = array ? 2u : 1u;
        return KeyPath(trimmed.substr(begin, close - begin));
    }
    const auto equals = trimmed.find('=');
    if (equals == std::string::npos) return {};
    return KeyPath(trimmed.substr(0, equals));
}

// Counts the definitions of mcp_servers.<name>, and finds mcp_servers defined
// in a form (top-level dotted key, inline table, [mcp_servers]) not edited here.
struct ServerDefinitions {
    int tables = 0;
    bool other_form = false;
};
ServerDefinitions FindServer(const std::string& text, const std::string& name) {
    ServerDefinitions found;
    std::istringstream lines(text);
    std::string line;
    bool top_level = true;
    while (std::getline(lines, line)) {
        bool header = false;
        const auto path = DefinedPath(line, header);
        if (path.empty()) continue;
        if (header) {
            top_level = false;
            if (path[0] != "mcp_servers") continue;
            if (path.size() == 1) found.other_form = true;
            else if (path[1] == name && path.size() == 2) ++found.tables;
            else if (path[1] == name) found.other_form = true;  // e.g. [mcp_servers.NAME.tools.X]
        } else if (top_level && path[0] == "mcp_servers") {
            found.other_form = true;
        }
    }
    return found;
}
} // namespace

Result<std::string, std::string> AppendCodexServer(const std::string& existing, const McpClientLaunch& launch) {
    using Toml = Result<std::string, std::string>;
    auto table = CodexServerToml(launch);
    if (table.IsErr()) return table;
    const auto before = FindServer(existing, launch.name);
    if (before.tables > 0) {
        return Toml::Err("Codex already has an MCP server named '" + launch.name +
                         "'; remove it (codex mcp remove " + launch.name + ") or select another --name.");
    }
    if (before.other_form) {
        return Toml::Err("The Codex configuration defines mcp_servers in a form this command does not "
                         "edit; add the printed table by hand.");
    }
    std::string content = existing;
    if (!content.empty() && content.back() != '\n') content += '\n';
    if (!content.empty()) content += '\n';
    content += table.Value();
    // Never write a file Codex would refuse: exactly one table of this name.
    if (FindServer(content, launch.name).tables != 1) {
        return Toml::Err("Cannot add the server to the Codex configuration safely; add the printed table by hand.");
    }
    return Toml::Ok(std::move(content));
}

} // namespace erpl_adt

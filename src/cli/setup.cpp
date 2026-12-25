#include <erpl_adt/cli/setup.hpp>
#include <erpl_adt/cli/command_router.hpp>
#include <erpl_adt/config/mcp_client_config.hpp>
#include <erpl_adt/config/config_loader.hpp>
#include <erpl_adt/config/session_factory.hpp>
#include <erpl_adt/mcp/mcp_probe_process.hpp>
#include <erpl_adt/core/text_validation.hpp>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <charconv>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
extern char** environ;
#endif

namespace erpl_adt {
namespace {
namespace fs = std::filesystem;
using Json = nlohmann::ordered_json;

std::string Flag(const CommandArgs& args, const std::string& key) {
    const auto found = args.flags.find(key);
    return found == args.flags.end() ? "" : found->second;
}
int Failure(const std::string& message) {
    std::cerr << "Error: " << message << '\n';
    return 1;
}
Result<fs::path, std::string> ExistingFile(const std::string& value, const std::string& label, bool executable = false) {
    using Path = Result<fs::path, std::string>;
    std::error_code error;
    const auto path = fs::canonical(fs::u8path(value), error);
    if (error || !fs::is_regular_file(path, error) || error) {
        return Path::Err("The " + label + " must name an existing regular file.");
    }
    if (const auto invalid = ValidateUtf8Text(path.u8string(), false)) return Path::Err(*invalid);
#ifndef _WIN32
    if (executable && ::access(path.c_str(), X_OK) != 0) {
        return Path::Err("The executable is not executable by the current user.");
    }
#else
    static_cast<void>(executable);
#endif
    const auto stable = fs::absolute(fs::u8path(value), error);
    if (error) return Path::Err("Cannot resolve the " + label + " path.");
    return Path::Ok(stable);
}
// The catalog may not exist yet (a client can be set up before the first
// sync): a path to nothing is made absolute and left alone.
Result<fs::path, std::string> CatalogFile(const std::string& value) {
    using Path = Result<fs::path, std::string>;
    std::error_code error;
    if (value.empty() || fs::exists(fs::u8path(value), error)) {
        return ExistingFile(value, "catalog-db");
    }
    const auto path = fs::absolute(fs::u8path(value), error);
    if (error) return Path::Err("Cannot resolve the catalog-db path.");
    if (const auto invalid = ValidateUtf8Text(path.u8string(), false)) return Path::Err(*invalid);
    return Path::Ok(path);
}
Result<Json, std::string> ReadConfig(const fs::path& path) {
    using Config = Result<Json, std::string>;
    std::ifstream file(path, std::ios::binary);
    if (!file) return Config::Err("Cannot read existing client configuration.");
    constexpr std::size_t limit = 4 * 1024 * 1024;
    std::string contents(limit + 1, '\0');
    file.read(contents.data(), static_cast<std::streamsize>(contents.size()));
    if (file.bad()) return Config::Err("Cannot read complete client configuration.");
    contents.resize(static_cast<std::size_t>(file.gcount()));
    if (contents.size() > limit) return Config::Err("Client configuration exceeds 4 MiB.");
    auto document = Json::parse(contents, nullptr, false);
    if (document.is_discarded()) return Config::Err("Client configuration is not valid JSON.");
    return Config::Ok(std::move(document));
}
struct CloseFile { void operator()(FILE* file) const { std::fclose(file); } };
class TemporaryFile {
public:
    explicit TemporaryFile(fs::path path) : path_(std::move(path)) {}
    ~TemporaryFile() { if (owned_) { std::error_code ignored; fs::remove(path_, ignored); } }
    void Claim() { owned_ = true; }
    const fs::path& Path() const { return path_; }
private:
    fs::path path_;
    bool owned_ = false;
};
std::optional<std::string> WriteConfig(const fs::path& path, const std::string& content, bool existed) {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    TemporaryFile temporary(path.parent_path() / fs::u8path(".erpl-mcp-" + std::to_string(stamp) + ".tmp"));
#ifdef _WIN32
    std::unique_ptr<FILE, CloseFile> file(_wfopen(temporary.Path().c_str(), L"wx"));
#else
    std::unique_ptr<FILE, CloseFile> file(std::fopen(temporary.Path().c_str(), "wx"));
#endif
    if (!file) return "Cannot create a temporary client configuration in the destination directory.";
    temporary.Claim();
#ifndef _WIN32
    std::error_code error;
    const auto permissions = existed ? fs::status(path, error).permissions() : fs::perms::owner_read | fs::perms::owner_write;
    if (error) return "Cannot inspect existing client configuration permissions.";
    fs::permissions(temporary.Path(), permissions, error);
    if (error) return "Cannot preserve client configuration permissions.";
#endif
    if (std::fwrite(content.data(), 1, content.size(), file.get()) != content.size() || std::fflush(file.get()) != 0) {
        return "Cannot write complete client configuration.";
    }
    if (std::fclose(file.release()) != 0) return "Cannot close complete client configuration.";
#ifdef _WIN32
    const bool moved = existed ? ReplaceFileW(path.c_str(), temporary.Path().c_str(), nullptr, 0, nullptr, nullptr) != 0
                               : MoveFileExW(temporary.Path().c_str(), path.c_str(), MOVEFILE_WRITE_THROUGH) != 0;
    if (!moved) return "Cannot atomically install client configuration.";
#else
    fs::rename(temporary.Path(), path, error);
    if (error) return "Cannot atomically install client configuration.";
#endif
    return std::nullopt;
}
std::optional<std::string> ValidateProfilePaths(const fs::path& profile) {
    const auto config = LoadFromYaml(profile.u8string());
    if (config.IsErr()) return "Cannot parse the connection profile; check its YAML and connection settings.";
    const auto& connection = config.Value().connection;
    const std::pair<const char*, const std::optional<std::string>*> paths[] = {
        {"client_certificate", &connection.client_certificate},
        {"client_key", &connection.client_key},
        {"ca_certificate", &connection.ca_certificate},
        {"snc_library", &connection.snc_library},
        {"log_file", &config.Value().log_file}};
    for (const auto& path : paths) {
        if (*path.second && !fs::u8path(**path.second).is_absolute()) {
            return std::string("Use an absolute ") + path.first +
                           " path in the profile; MCP clients may start from another directory.";
        }
    }
    return std::nullopt;
}
// How the server is started: from a YAML file or from a named profile.
struct ServerRoute {
    std::vector<std::string> arguments;
    std::optional<std::string> password_variable;  // YAML connection.password_env
    bool native_credential = false;                 // named profile with a stored password
    std::vector<std::string> warnings;              // printed to stderr, never contain values
};
Result<ServerRoute, std::string> ResolveRoute(const CommandArgs& args) {
    using Route = Result<ServerRoute, std::string>;
    const bool yaml = !Flag(args, "profile").empty() && Flag(args, "profile") != "true";
    const bool named = !Flag(args, "named-profile").empty() && Flag(args, "named-profile") != "true";
    if (yaml == named) {
        return Route::Err("Supply either --profile <yaml> or --named-profile <name> (a profile with a stored password).");
    }
    ServerRoute route;
    if (yaml) {
        const auto value = Flag(args, "profile");
        const auto profile = ExistingFile(value, "profile");
        if (profile.IsErr()) {
            // The global CLI and the generated entry use --profile NAME for a
            // named profile; here --profile is a YAML file.
            if (value.find_first_of("/\\.") == std::string::npos)
                return Route::Err(profile.Error() + " For the named profile " + value + ", use --named-profile " + value + ".");
            return Route::Err(profile.Error());
        }
        if (const auto error = ValidateProfilePaths(profile.Value())) return Route::Err(*error);
        const auto config = LoadFromYaml(profile.Value().u8string());
        if (config.IsOk()) route.password_variable = config.Value().connection.password_env;
        route.arguments = {"--config", profile.Value().u8string(), "mcp"};
        return Route::Ok(std::move(route));
    }
    const auto name = Flag(args, "named-profile");
    // Resolving reads the stored password, so a locked or missing credential is
    // found now and not first in the client. It is never printed.
    const auto resolved = ResolveSessionConfiguration({{"profile", name}});
    if (resolved.IsErr()) return Route::Err("Named profile " + name + ": " + resolved.Error().message);
    const auto ends_with = [](const std::string& text, const std::string& suffix) {
        return text.size() >= suffix.size() && text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0;
    };
    const auto source = resolved.Value().sources.find("password");
    const std::string password_source = source == resolved.Value().sources.end() ? "" : source->second;
    if (password_source.rfind("environment:", 0) == 0) {
        // SAP_PASSWORD / ERPL_ADT_PASSWORD would hide how the profile itself
        // gets its password, and that is what the client will use.
        return Route::Err("The variable " + password_source.substr(12) + " overrides the password of profile " +
                          name + " in this terminal; unset it so that setup checks the profile itself.");
    }
    route.native_credential = ends_with(password_source, ":native");
    if (ends_with(password_source, ":password_env") && resolved.Value().connection.password_env) {
        // An imported (not enrolled) profile still reads its password from a variable.
        route.password_variable = resolved.Value().connection.password_env;
        route.warnings.push_back("Profile " + name + " reads its password from the variable " +
            *route.password_variable + ", which desktop apps and Codex do not pass on. "
            "erpl-adt profile enroll stores the password in the OS credential store instead.");
    }
    for (const auto& [field, origin] : resolved.Value().sources) {
        if (origin.rfind("environment:", 0) == 0)
            route.warnings.push_back("The check used " + origin.substr(12) + " (" + field +
                ") from this terminal; an MCP client may not have it.");
    }
    route.arguments = {"--profile", name, "mcp"};
    return Route::Ok(std::move(route));
}

// The catalog tools over a catalog file: no SAP connection, so no profile.
Result<ServerRoute, std::string> CatalogRoute(const CommandArgs& args) {
    using Route = Result<ServerRoute, std::string>;
    if (args.flags.count("profile") || args.flags.count("named-profile")) {
        return Route::Err("--catalog-db writes a catalog-only entry, which needs no SAP profile; "
                          "leave --profile and --named-profile out.");
    }
    const auto file = CatalogFile(Flag(args, "catalog-db"));
    if (file.IsErr()) return Route::Err(file.Error());
    ServerRoute route;
    route.arguments = {"mcp", "--catalog-db", file.Value().u8string(), "--tools", "catalog"};
    return Route::Ok(std::move(route));
}

std::optional<std::string> Variable(const char* name) {
    const char* value = std::getenv(name);
    if (!value || !*value) return std::nullopt;
    return std::string(value);
}

// Variables Codex must pass on: it starts MCP servers with only HOME, LANG,
// LOGNAME, PATH, SHELL, TERM and USER (measured with Codex 0.174).
std::vector<std::string> ForwardedVariables(const ServerRoute& route) {
    std::vector<std::string> names;
    if (route.password_variable) names.push_back(*route.password_variable);
    if (route.native_credential) {
#if defined(_WIN32)
        names.push_back("LOCALAPPDATA");
#elif !defined(__APPLE__)
        names.push_back("DBUS_SESSION_BUS_ADDRESS");  // Secret Service
#endif
    }
    if (!route.arguments.empty() && route.arguments[0] == "--profile") {
        // Where the profile store is: Codex would otherwise look in the default place.
        if (Variable("ERPL_ADT_PROFILE_STORE")) names.push_back("ERPL_ADT_PROFILE_STORE");
#if !defined(_WIN32) && !defined(__APPLE__)
        if (Variable("XDG_CONFIG_HOME")) names.push_back("XDG_CONFIG_HOME");
#endif
    }
    return names;
}

std::optional<fs::path> HomeDirectory() {
#ifdef _WIN32
    if (const auto profile = Variable("USERPROFILE")) return fs::u8path(*profile);
#endif
    if (const auto home = Variable("HOME")) return fs::u8path(*home);
    return std::nullopt;
}

// Where each client keeps its MCP servers. Claude Code has several scopes, so
// it has no default here: use --output or `claude mcp add`.
std::optional<fs::path> DefaultConfigPath(const std::string& client) {
    if (client == "claude-desktop") {
#if defined(_WIN32)
        if (const auto appdata = Variable("APPDATA")) return fs::u8path(*appdata) / "Claude" / "claude_desktop_config.json";
#elif defined(__APPLE__)
        if (const auto home = HomeDirectory())
            return *home / "Library" / "Application Support" / "Claude" / "claude_desktop_config.json";
#endif
        return std::nullopt;
    }
    if (client == "agy") {
        if (const auto home = HomeDirectory()) return *home / ".gemini" / "config" / "mcp_config.json";
        return std::nullopt;
    }
    if (client == "codex") {
        if (const auto codex_home = Variable("CODEX_HOME")) return fs::u8path(*codex_home) / "config.toml";
        if (const auto home = HomeDirectory()) return *home / ".codex" / "config.toml";
    }
    return std::nullopt;
}

std::string ClientName(const std::string& client) {
    if (client == "claude-desktop") return "Claude Desktop";
    if (client == "claude-code") return "Claude Code";
    if (client == "codex") return "Codex";
    return "agy";
}

#ifdef _WIN32
std::string Utf8(const wchar_t* text, int length) {
    const int size = WideCharToMultiByte(CP_UTF8, 0, text, length, nullptr, 0, nullptr, nullptr);
    std::string converted(static_cast<std::size_t>(size > 0 ? size : 0), '\0');
    if (size > 0) WideCharToMultiByte(CP_UTF8, 0, text, length, converted.data(), size, nullptr, nullptr);
    return converted;
}
#endif
// NAME=VALUE pairs of this process.
std::vector<std::string> CurrentEnvironment() {
    std::vector<std::string> entries;
#ifdef _WIN32
    wchar_t* block = GetEnvironmentStringsW();
    if (!block) return entries;
    for (const wchar_t* entry = block; *entry; entry += wcslen(entry) + 1) {
        if (*entry != L'=') entries.push_back(Utf8(entry, static_cast<int>(wcslen(entry))));
    }
    FreeEnvironmentStringsW(block);
#else
    for (char** entry = environ; entry && *entry; ++entry) entries.emplace_back(*entry);
#endif
    return entries;
}

std::string EntryName(const std::string& entry) { return entry.substr(0, entry.find('=')); }

std::vector<std::string> SplitNames(const std::string& value) {
    std::vector<std::string> names;
    std::string current;
    for (const char c : value + ",") {
        if (c == ',') {
            if (!current.empty()) names.push_back(current);
            current.clear();
        } else if (c != ' ') {
            current += c;
        }
    }
    return names;
}

// The variables a desktop app or Codex passes to an MCP server, and nothing
// from this terminal's SAP settings. Names are compared case-insensitively on
// Windows, where the environment is case-insensitive.
bool KeptInCleanEnvironment(const std::string& name, const std::vector<std::string>& passed) {
    // The base set, plus what a desktop session has and setup forwards for
    // Codex (session bus, runtime directory, profile store); never a password.
    static const char* const kKept[] = {"HOME", "LANG", "LOGNAME", "PATH", "SHELL", "TERM", "USER", "TMPDIR",
        "DBUS_SESSION_BUS_ADDRESS", "XDG_RUNTIME_DIR", "XDG_CONFIG_HOME", "ERPL_ADT_PROFILE_STORE",
#ifdef _WIN32
        "SYSTEMROOT", "WINDIR", "SYSTEMDRIVE", "COMSPEC", "PATHEXT", "TEMP", "TMP", "USERPROFILE",
        "USERNAME", "APPDATA", "LOCALAPPDATA", "PROGRAMDATA", "PROGRAMFILES",
#endif
    };
    const auto same = [](std::string a, std::string b) {
#ifdef _WIN32
        for (auto& c : a) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        for (auto& c : b) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
#endif
        return a == b;
    };
    for (const auto* kept : kKept) if (same(name, kept)) return true;
    for (const auto& kept : passed) if (same(name, kept)) return true;
    return false;
}

int VerifyMcpCommand(const CommandArgs& args) {
    if (!args.positional.empty()) return Failure("Use setup verify-mcp with named options.");
    for (const auto& flag : args.flags) {
        if (const auto error = ValidateUtf8Text(flag.second, false)) return Failure(*error);
    }
    const auto executable = ExistingFile(Flag(args, "executable"), "executable", true);
    if (executable.IsErr()) return Failure(executable.Error());
    const bool clean = Flag(args, "clean-env") == "true";
    if (args.flags.count("pass-env") && !clean) return Failure("--pass-env applies only with --clean-env.");
    const auto route = ResolveRoute(args);
    if (route.IsErr()) return Failure(route.Error());
    for (const auto& warning : route.Value().warnings) std::cerr << "Warning: " << warning << '\n';
    int seconds = 30;
    if (args.flags.count("timeout")) {
        const auto value = Flag(args, "timeout");
        const auto parsed = std::from_chars(value.data(), value.data() + value.size(), seconds);
        if (parsed.ec != std::errc() || parsed.ptr != value.data() + value.size() || seconds < 1 || seconds > 300)
            return Failure("Use --timeout with a whole number from 1 to 300 seconds.");
    }
    const auto uri = ObjectUri::Create(Flag(args, "object").empty()
        ? "/sap/bc/adt/oo/classes/cl_abap_random" : Flag(args, "object"));
    if (uri.IsErr()) return Failure("Supply a valid --object URI for a readable SAP object.");

    // Variables of this terminal that a desktop app or Codex would not pass on.
    const auto passed = SplitNames(Flag(args, "pass-env") == "true" ? "" : Flag(args, "pass-env"));
    std::vector<std::string> environment;
    std::vector<std::string> terminal_only;
    for (const auto& entry : CurrentEnvironment()) {
        const auto name = EntryName(entry);
        const bool setting = name.rfind("SAP_", 0) == 0 || name.rfind("ERPL_ADT_", 0) == 0 ||
                             (route.Value().password_variable && name == *route.Value().password_variable);
        if (clean) {
            if (KeptInCleanEnvironment(name, passed)) environment.push_back(entry);
        } else if (setting) {
            terminal_only.push_back(name);
        }
    }
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
    auto child = StartMcpProbe(executable.Value(), route.Value().arguments, deadline,
                               clean ? std::optional<std::vector<std::string>>(environment) : std::nullopt);
    McpProbeReport report;
    if (child.IsErr()) {
        McpProbeCheck check;
        check.failure = child.Error();
        check.message = "Cannot start MCP server; check the executable and its dependencies.";
        report.checks.push_back(std::move(check));
    } else {
        report = VerifyMcp(*child.Value(), uri.Value(), deadline);
    }
    Json checks = Json::array();
    for (const auto& check : report.checks) {
        const char* stage = check.stage == McpProbeStage::Initialize ? "initialize"
            : check.stage == McpProbeStage::Discovery ? "discovery" : "object_read";
        Json failure = nullptr;
        if (check.failure) {
            switch (*check.failure) {
                case McpProbeFailure::Timeout: failure = "timeout"; break;
                case McpProbeFailure::Closed: failure = "closed"; break;
                case McpProbeFailure::Protocol: failure = "protocol"; break;
                case McpProbeFailure::Sap: failure = "sap"; break;
                case McpProbeFailure::Credential: failure = "credential"; break;
            }
        }
        checks.push_back({{"stage", stage}, {"passed", check.passed}, {"failure", failure}, {"message", check.message}});
    }
    std::sort(terminal_only.begin(), terminal_only.end());
    const std::string note = terminal_only.empty() ? std::string() :
        "This check used variables of this terminal that an MCP client started from a desktop menu, or Codex, "
        "does not pass on. Run again with --clean-env to check without them.";
    if (Flag(args, "json") == "true") {
        Json document{{"schema_version", 1}, {"success", report.Success()}, {"checks", checks},
                      {"clean_environment", clean}, {"terminal_variables", terminal_only}};
        if (!note.empty()) document["warning"] = note;
        std::cout << document.dump(2) << '\n';
    } else {
        for (const auto& check : checks)
            std::cout << (check["passed"] == true ? "PASS " : "FAIL ") << check["stage"].get<std::string>()
                      << ": " << check["message"].get<std::string>() << '\n';
        if (!note.empty()) {
            std::cout << "NOTE " << note << " Variables:";
            for (const auto& name : terminal_only) std::cout << ' ' << name;
            std::cout << '\n';
        }
    }
    std::cout.flush();
    return report.Success() && std::cout ? 0 : 1;
}

Result<std::string, std::string> ReadText(const fs::path& path) {
    using Text = Result<std::string, std::string>;
    std::ifstream file(path, std::ios::binary);
    if (!file) return Text::Err("Cannot read existing client configuration.");
    constexpr std::size_t limit = 4 * 1024 * 1024;
    std::string contents(limit + 1, '\0');
    file.read(contents.data(), static_cast<std::streamsize>(contents.size()));
    if (file.bad()) return Text::Err("Cannot read complete client configuration.");
    contents.resize(static_cast<std::size_t>(file.gcount()));
    if (contents.size() > limit) return Text::Err("Client configuration exceeds 4 MiB.");
    return Text::Ok(std::move(contents));
}

int SetupMcp(const CommandArgs& args) {
    if (!args.positional.empty()) return Failure("Use setup mcp with named options.");
    for (const auto& flag : args.flags) {
        if (const auto error = ValidateUtf8Text(flag.second, false)) return Failure(*error);
    }
    for (const auto* required : {"client", "executable"}) {
        if (Flag(args, required).empty() || Flag(args, required) == "true") {
            return Failure(std::string("Supply --") + required + " with a value.");
        }
    }
    for (const auto* optional : {"name", "output"}) {
        if (args.flags.count(optional) && (Flag(args, optional).empty() || Flag(args, optional) == "true")) {
            return Failure(std::string("Supply --") + optional + " with a value.");
        }
    }
    const auto client = Flag(args, "client");
    if (!IsSupportedMcpClient(client)) return Failure("Unsupported client; use claude-code, claude-desktop, agy or codex.");
    const auto executable = ExistingFile(Flag(args, "executable"), "executable", true);
    if (executable.IsErr()) return Failure(executable.Error());
    const auto route = args.flags.count("catalog-db") ? CatalogRoute(args) : ResolveRoute(args);
    if (route.IsErr()) return Failure(route.Error());
    for (const auto& warning : route.Value().warnings) std::cerr << "Warning: " << warning << '\n';
    const bool write = Flag(args, "write") == "true";
    const bool toml = UsesTomlConfig(client);
    if (toml && Flag(args, "replace-server") == "true")
        return Failure("--replace-server is not supported for codex; remove the server with codex mcp remove first.");

    std::optional<fs::path> output;
    if (!Flag(args, "output").empty()) {
        std::error_code error;
        output = fs::absolute(fs::u8path(Flag(args, "output")), error);
        if (error) return Failure("Cannot resolve client configuration output path.");
    } else {
        output = DefaultConfigPath(client);
        if (write && !output) {
            return Failure(client == "claude-code"
                ? "Supply --output (a .mcp.json), or add the printed entry with claude mcp add-json."
                : "Supply --output: there is no default configuration file for " + ClientName(client) + " here.");
        }
        if (write && output && !fs::is_directory(output->parent_path()))
            return Failure("Directory " + output->parent_path().u8string() + " does not exist; is " +
                           ClientName(client) + " installed for this user? Supply --output otherwise.");
    }
    bool existed = false;
    std::string existing_text;
    Json existing = Json::object();
    if (output) {
        std::error_code error;
        const auto status = fs::symlink_status(*output, error);
        if (error && error != std::errc::no_such_file_or_directory) return Failure("Cannot inspect client configuration output.");
        if (fs::is_symlink(status)) return Failure("Client configuration output cannot be a symbolic link.");
        existed = fs::exists(status);
        if (existed) {
            if (!fs::is_regular_file(status)) return Failure("Client configuration output must be a regular file.");
            if (toml) {
                auto read = ReadText(*output);
                if (read.IsErr()) return Failure(read.Error());
                existing_text = std::move(read).Value();
            } else {
                auto read = ReadConfig(*output);
                if (read.IsErr()) return Failure(read.Error());
                existing = std::move(read).Value();
            }
        }
    }
    McpClientLaunch launch;
    launch.client = client;
    launch.name = Flag(args, "name").empty() ? "erpl-adt" : Flag(args, "name");
    launch.executable = executable.Value().u8string();
    launch.arguments = route.Value().arguments;
    if (toml) launch.forwarded_variables = ForwardedVariables(route.Value());

    std::string content;
    std::string preview;
    if (toml) {
        auto table = CodexServerToml(launch);
        if (table.IsErr()) return Failure(table.Error());
        preview = table.Value();
        // A conflict fails the preview too, as for the JSON clients.
        auto appended = AppendCodexServer(existing_text, launch);
        if (appended.IsErr()) return Failure(appended.Error());
        content = appended.Value();
    } else {
        auto merged = MergeMcpClientConfig(existing, launch, Flag(args, "replace-server") == "true");
        if (merged.IsErr()) return Failure(merged.Error());
        content = merged.Value().dump(2) + "\n";
        // Preview only generated launch settings. Existing client entries may hold
        // credentials, including extra fields retained on the selected server.
        const auto generated = MergeMcpClientConfig(Json::object(), launch, false);
        if (generated.IsErr()) return Failure(generated.Error());
        preview = generated.Value().dump(2) + "\n";
    }
    if (write) {
        if (const auto error = WriteConfig(*output, content, existed)) return Failure(*error);
        std::cerr << "Updated " << output->u8string() << ". Restart " << ClientName(client)
                  << " so that it starts the server with this entry.\n";
    } else if (output) {
        std::cerr << "Preview only; add --write to update " << output->u8string() << ".\n";
    }
    std::cout << preview;
    return std::cout ? 0 : 1;
}
} // namespace
void RegisterSetupCommands(CommandRouter& router) {
    CommandHelp help;
    help.usage = "erpl-adt setup mcp --client <client> --executable <file> (--named-profile <name> | --profile <yaml> | --catalog-db <file>) [options]";
    help.long_description = "Preview client-compatible MCP configuration; --write installs it. A named profile with a "
        "stored password needs no variable in the client's environment, which desktop apps and Codex do not pass on.";
    help.flags = {{"client", "<client>", "claude-code, claude-desktop, agy or codex", true},
                  {"executable", "<file>", "Installed erpl-adt executable", true},
                  {"named-profile", "<name>", "Named profile (erpl-adt profile enroll); the entry runs --profile <name> mcp"},
                  {"profile", "<yaml>", "SAP connection profile file; the entry runs --config <yaml> mcp"},
                  {"catalog-db", "<file>", "Catalog file, without SAP; the entry runs mcp --catalog-db <file> --tools catalog"},
                  {"name", "<name>", "Server name (default erpl-adt)"},
                  {"output", "<file>", "Client configuration (default: the client's own file, where known)"},
                  {"write", "", "Atomically write the merged configuration"},
                  {"replace-server", "", "Explicitly replace a conflicting server entry (JSON clients; codex: remove it first)"}};
    router.Register("setup", "mcp", "Generate MCP client configuration", SetupMcp, help);
    CommandHelp verify;
    verify.usage = "erpl-adt setup verify-mcp --executable <file> (--named-profile <name> | --profile <yaml>) [options]";
    verify.long_description = "Launch a child MCP server, initialize it, then discover SAP and read an object.";
    verify.flags = {{"executable", "<file>", "Installed erpl-adt executable", true},
                    {"named-profile", "<name>", "Named profile (erpl-adt profile enroll)"},
                    {"profile", "<yaml>", "SAP connection profile file"},
                    {"clean-env", "", "Start the server with only HOME, PATH, USER, LANG, TERM, SHELL, the session bus and profile store (as a desktop app or Codex would)"},
                    {"pass-env", "<names>", "With --clean-env: also pass these variables, e.g. the password variable (comma-separated)"},
                    {"timeout", "<seconds>", "Protocol deadline; cleanup allows up to 1.2s more (default 30, maximum 300)"},
                    {"object", "<uri>", "Readable object URI (default CL_ABAP_RANDOM)"},
                    {"json", "", "Print a structured verification report"}};
    router.Register("setup", "verify-mcp", "Verify MCP startup and SAP access", VerifyMcpCommand, verify);
    router.SetGroupDescription("setup", "Configure and verify client integration");
}
} // namespace erpl_adt

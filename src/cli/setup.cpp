#include <erpl_adt/cli/setup.hpp>
#include <erpl_adt/cli/command_router.hpp>
#include <erpl_adt/config/mcp_client_config.hpp>
#include <erpl_adt/config/config_loader.hpp>
#include <erpl_adt/core/text_validation.hpp>

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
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
int SetupMcp(const CommandArgs& args) {
    if (!args.positional.empty()) return Failure("Use setup mcp with named options.");
    for (const auto& flag : args.flags) {
        if (const auto error = ValidateUtf8Text(flag.second, false)) return Failure(*error);
    }
    for (const auto* required : {"client", "executable", "profile"}) {
        if (Flag(args, required).empty() || Flag(args, required) == "true") {
            return Failure(std::string("Supply --") + required + " with a value.");
        }
    }
    for (const auto* optional : {"name", "output"}) {
        if (args.flags.count(optional) && (Flag(args, optional).empty() || Flag(args, optional) == "true")) {
            return Failure(std::string("Supply --") + optional + " with a value.");
        }
    }
    const auto executable = ExistingFile(Flag(args, "executable"), "executable", true);
    if (executable.IsErr()) return Failure(executable.Error());
    const auto profile = ExistingFile(Flag(args, "profile"), "profile");
    if (profile.IsErr()) return Failure(profile.Error());
    const auto config = LoadFromYaml(profile.Value().u8string());
    if (config.IsErr()) return Failure("Cannot parse the connection profile; check its YAML and connection settings.");
    const auto& connection = config.Value().connection;
    const std::pair<const char*, const std::optional<std::string>*> paths[] = {
        {"client_certificate", &connection.client_certificate},
        {"client_key", &connection.client_key},
        {"ca_certificate", &connection.ca_certificate},
        {"snc_library", &connection.snc_library},
        {"log_file", &config.Value().log_file}};
    for (const auto& path : paths) {
        if (*path.second && !fs::u8path(**path.second).is_absolute()) {
            return Failure(std::string("Use an absolute ") + path.first +
                           " path in the profile; MCP clients may start from another directory.");
        }
    }
    std::optional<fs::path> output;
    bool existed = false;
    Json existing = Json::object();
    if (!Flag(args, "output").empty()) {
        std::error_code error;
        output = fs::absolute(fs::u8path(Flag(args, "output")), error);
        if (error) return Failure("Cannot resolve client configuration output path.");
        const auto status = fs::symlink_status(*output, error);
        if (error && error != std::errc::no_such_file_or_directory) return Failure("Cannot inspect client configuration output.");
        if (fs::is_symlink(status)) return Failure("Client configuration output cannot be a symbolic link.");
        existed = fs::exists(status);
        if (existed) {
            if (!fs::is_regular_file(status)) return Failure("Client configuration output must be a regular file.");
            auto read = ReadConfig(*output);
            if (read.IsErr()) return Failure(read.Error());
            existing = std::move(read).Value();
        }
    }
    if (Flag(args, "write") == "true" && !output) return Failure("Supply --output when using --write.");
    McpClientLaunch launch;
    launch.client = Flag(args, "client");
    launch.name = Flag(args, "name").empty() ? "erpl-adt" : Flag(args, "name");
    launch.executable = executable.Value().u8string();
    launch.profile = profile.Value().u8string();
    auto merged = MergeMcpClientConfig(existing, launch, Flag(args, "replace-server") == "true");
    if (merged.IsErr()) return Failure(merged.Error());
    const auto content = merged.Value().dump(2) + "\n";
    if (Flag(args, "write") == "true") {
        if (const auto error = WriteConfig(*output, content, existed)) return Failure(*error);
    }
    // Preview only generated launch settings. Existing client entries may hold
    // credentials, including extra fields retained on the selected server.
    const auto preview = MergeMcpClientConfig(Json::object(), launch, false);
    if (preview.IsErr()) return Failure(preview.Error());
    std::cout << preview.Value().dump(2) << '\n';
    return std::cout ? 0 : 1;
}
} // namespace
void RegisterSetupCommands(CommandRouter& router) {
    CommandHelp help;
    help.usage = "erpl-adt setup mcp --client <client> --executable <file> --profile <yaml> [options]";
    help.long_description = "Preview client-compatible MCP configuration. Use --output and --write to install it.";
    help.flags = {{"client", "<client>", "claude-code or claude-desktop", true},
                  {"executable", "<file>", "Installed erpl-adt executable", true},
                  {"profile", "<yaml>", "SAP connection profile", true},
                  {"name", "<name>", "Server name (default erpl-adt)"},
                  {"output", "<file>", "Client configuration to preview or update"},
                  {"write", "", "Atomically write the merged configuration"},
                  {"replace-server", "", "Explicitly replace a conflicting server entry"}};
    router.Register("setup", "mcp", "Generate MCP client configuration", SetupMcp, help);
    router.SetGroupDescription("setup", "Configure and verify client integration");
}
} // namespace erpl_adt

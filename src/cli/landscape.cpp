#include <erpl_adt/cli/landscape.hpp>
#include <erpl_adt/cli/command_router.hpp>
#include <erpl_adt/config/landscape.hpp>
#include <erpl_adt/core/text_validation.hpp>

#include <nlohmann/json.hpp>
#include <yaml-cpp/yaml.h>

#include <algorithm>
#include <cstdio>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>

namespace erpl_adt {
namespace {
using Json = nlohmann::json;

struct CloseFile {
    void operator()(FILE* file) const { std::fclose(file); }
};

std::string Flag(const CommandArgs& args, const std::string& name) {
    const auto it = args.flags.find(name);
    return it == args.flags.end() ? "" : it->second;
}

int Failure(const CommandArgs& args, const std::string& message) {
    if (Flag(args, "json") == "true") {
        std::cout << Json{{"schema_version", 1}, {"ok", false}, {"error", message}}.dump() << '\n';
    } else {
        std::cerr << "Error: " << message << '\n';
    }
    return 1;
}

const char* RouteName(const LandscapeDestination& destination) {
    if (destination.routed) return "saprouter";
    if (destination.snc_without_sso) return "unsupported";
    switch (destination.route) {
        case LandscapeRoute::Direct: return "direct";
        case LandscapeRoute::MessageServer: return "message_server";
        case LandscapeRoute::Unsupported: return "unsupported";
    }
    return "unsupported";
}

Result<std::vector<LandscapeDestination>, std::string> Read(const CommandArgs& args) {
    using ReadResult = Result<std::vector<LandscapeDestination>, std::string>;
    for (const auto& value : args.positional) {
        if (const auto error = ValidateUtf8Text(value, false)) return ReadResult::Err(*error);
    }
    for (const auto& flag : args.flags) {
        if (const auto error = ValidateUtf8Text(flag.second, false)) return ReadResult::Err(*error);
    }
    for (const auto* name : {"snc-library", "user", "password-env", "client", "language", "http-port",
                             "include-root", "destination", "output"}) {
        if (args.flags.count(name) && (Flag(args, name).empty() || Flag(args, name) == "true")) {
            return ReadResult::Err(std::string("Supply --") + name + " with a value.");
        }
    }
    if (args.positional.size() != 1) return ReadResult::Err("Supply one SAPUILandscape.xml file.");
    const auto include_root = Flag(args, "include-root");
    std::optional<std::filesystem::path> root;
    if (!include_root.empty()) root = std::filesystem::u8path(include_root);
    return LoadLandscape(std::filesystem::u8path(args.positional.front()), root);
}

int List(const CommandArgs& args) {
    const auto parsed = Read(args);
    if (parsed.IsErr()) return Failure(args, parsed.Error());
    Json destinations = Json::array();
    for (const auto& destination : parsed.Value()) {
        destinations.push_back({{"id", destination.id.Value()}, {"name", destination.name},
                                {"route", RouteName(destination)}});
    }
    if (Flag(args, "json") == "true") {
        std::cout << Json{{"schema_version", 1}, {"destinations", destinations}}.dump() << '\n';
    } else {
        for (const auto& destination : parsed.Value()) {
            std::cout << destination.id.Value() << "  " << destination.name
                      << "  " << RouteName(destination) << '\n';
        }
    }
    return 0;
}

Result<Json, std::string> Connection(const LandscapeDestination& destination,
                                     const CommandArgs& args) {
    using Config = Result<Json, std::string>;
    LandscapeImportOptions options;
    options.snc_library = Flag(args, "snc-library");
    if (options.snc_library == "true") return Config::Err("Supply --snc-library with a path.");
    options.use_https = Flag(args, "https") == "true";
    if (args.flags.count("password-env")) options.password_env = Flag(args, "password-env");
    if (args.flags.count("user")) options.user = Flag(args, "user");
    if (args.flags.count("client")) {
        auto client = SapClient::Create(Flag(args, "client"));
        if (client.IsErr()) return Config::Err("Invalid --client.");
        options.client = std::move(client).Value();
    }
    if (args.flags.count("language")) {
        auto language = SapLanguage::Create(Flag(args, "language"));
        if (language.IsErr()) return Config::Err("Invalid --language; use a two-letter ISO language.");
        options.language = std::move(language).Value();
    }
    if (args.flags.count("http-port")) {
        const auto port = Flag(args, "http-port");
        unsigned int number = 0;
        const auto parsed = std::from_chars(port.data(), port.data() + port.size(), number);
        if (parsed.ec != std::errc{} || parsed.ptr != port.data() + port.size() || number == 0 || number > 65535) {
            return Config::Err("Invalid --http-port; use a port from 1 to 65535.");
        }
        options.http_port = static_cast<uint16_t>(number);
    }
    const auto built = BuildLandscapeConnection(destination, options);
    if (built.IsErr()) return Config::Err(built.Error());
    const auto& profile = built.Value();
    Json connection = {{"client", profile.client->Value()},
                       {"auth", AuthenticationModeName(*profile.auth)}};
    if (profile.message_server) {
        const auto& route = *profile.message_server;
        connection["message_server_host"] = route.Host();
        connection["message_server_service"] = std::to_string(route.Port());
        connection["system_id"] = route.SystemId();
        connection["logon_group"] = route.LogonGroup();
    } else connection["host"] = profile.host;
    if (!profile.user.empty()) connection["user"] = profile.user;
    if (profile.language) connection["language"] = profile.language->Value();
    if (*profile.auth == AuthenticationMode::Snc) {
        if (profile.sysnr) connection["sysnr"] = *profile.sysnr;
        connection["snc_library"] = *profile.snc_library;
        connection["snc_partner"] = *profile.snc_partner;
        connection["snc_qop"] = *profile.snc_qop;
    } else {
        connection["port"] = profile.port;
        connection["https"] = profile.use_https;
        connection["password_env"] = *profile.password_env;
    }
    return Config::Ok(std::move(connection));
}

int Import(const CommandArgs& args) {
    const auto parsed = Read(args);
    if (parsed.IsErr()) return Failure(args, parsed.Error());
    const auto selector = Flag(args, "destination");
    if (selector.empty()) return Failure(args, "Select a destination by UUID or unique name with --destination.");
    const LandscapeDestination* selected = nullptr;
    std::string matches;
    std::size_t count = 0;
    const auto normalized = LandscapeId::Create(selector);
    for (const auto& destination : parsed.Value()) {
        if ((normalized.IsOk() && destination.id.Value() == normalized.Value().Value()) ||
            (normalized.IsErr() && destination.name == selector)) {
            selected = &destination;
            ++count;
            matches += " " + destination.id.Value();
        }
    }
    if (count == 0) return Failure(args, "No destination matches the selected UUID or name.");
    if (count > 1) return Failure(args, "Ambiguous destination name; select a UUID:" + matches);
    const auto connection = Connection(*selected, args);
    if (connection.IsErr()) return Failure(args, connection.Error());
    const auto output = Flag(args, "output");
    if (output.empty() || output == "true") return Failure(args, "Supply an explicit --output YAML path.");
    YAML::Node document;
    for (auto it = connection.Value().begin(); it != connection.Value().end(); ++it) {
        if (it.value().is_boolean()) document["connection"][it.key()] = it.value().get<bool>();
        else if (it.value().is_number()) document["connection"][it.key()] = it.value().get<int>();
        else document["connection"][it.key()] = it.value().get<std::string>();
    }
    YAML::Emitter emitter;
    emitter << YAML::DoubleQuoted << document;
    if (!emitter.good()) return Failure(args, "Could not serialize the connection profile.");
    const auto path = std::filesystem::u8path(output);
#ifdef _WIN32
    std::unique_ptr<FILE, CloseFile> file(_wfopen(path.c_str(), L"wx"));
#else
    std::unique_ptr<FILE, CloseFile> file(std::fopen(path.c_str(), "wx"));
#endif
    if (!file) return Failure(args, "Cannot create output; it must be a new writable file.");
    const std::string yaml = std::string(emitter.c_str()) + "\n";
    if (std::fwrite(yaml.data(), 1, yaml.size(), file.get()) != yaml.size() || std::fflush(file.get()) != 0) {
        file.reset();
        std::error_code ignored;
        std::filesystem::remove(path, ignored);
        return Failure(args, "Failed to write the complete profile.");
    }
    file.reset();
    if (Flag(args, "json") == "true") {
        std::cout << Json{{"schema_version", 1}, {"destination_id", selected->id.Value()},
                          {"connection", connection.Value()}, {"output", output}}.dump() << '\n';
    } else {
        std::cout << "Wrote profile for " << selected->name << ". Verify with: erpl-adt doctor --config "
                  << output << '\n';
    }
    return 0;
}
} // namespace

void RegisterLandscapeCommands(CommandRouter& router) {
    CommandHelp list;
    list.usage = "erpl-adt landscape list <SAPUILandscape.xml> [--json]";
    list.long_description = "List local SAP GUI destinations with stable UUIDs; no SAP connection is opened.";
    list.flags = {{"include-root", "<directory>", "Allow local includes within this directory"},
                  {"json", "", "Emit structured output"}};
    router.Register("landscape", "list", "List local SAP GUI destinations", List, list);
    CommandHelp import_help;
    import_help.usage = "erpl-adt landscape import <SAPUILandscape.xml> --destination <uuid-or-name> --output <file> [options]";
    import_help.long_description = "Generate a new YAML profile from a supported SAP GUI destination. For SNC supply --snc-library; for Basic supply --http-port and optionally --https. Existing files are never overwritten.";
    import_help.flags = {{"destination", "<uuid-or-name>", "Destination UUID or unique name", true},
                    {"output", "<file>", "New YAML profile path", true},
                    {"snc-library", "<path>", "Local SNC provider library"},
                    {"include-root", "<directory>", "Allow local includes within this directory"},
                    {"http-port", "<port>", "Explicit ADT HTTP port for a non-SNC destination"},
                    {"https", "", "Use HTTPS with the explicit HTTP port"},
                    {"password-env", "<variable>", "Basic password environment variable (default SAP_PASSWORD)"},
                    {"client", "<client>", "Explicit SAP client override"},
                    {"user", "<user>", "Explicit user override"},
                    {"language", "<iso>", "Explicit two-letter logon language override"},
                    {"json", "", "Emit structured output"}};
    router.Register("landscape", "import", "Import a SAP GUI destination into YAML", Import, import_help);
    router.SetGroupDescription("landscape", "Import local SAP GUI connection settings");
}
} // namespace erpl_adt

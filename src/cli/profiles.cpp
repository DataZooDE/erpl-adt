#include <erpl_adt/cli/profiles.hpp>
#include <erpl_adt/cli/command_router.hpp>
#include <erpl_adt/config/config_loader.hpp>
#include <erpl_adt/config/profile_location.hpp>
#include <erpl_adt/config/profile_store.hpp>
#include <erpl_adt/config/session_factory.hpp>
#include <erpl_adt/core/text_validation.hpp>
#include <cstdlib>
#include <iostream>

namespace erpl_adt {
namespace {
using Json = nlohmann::ordered_json;
bool JsonOutput(const CommandArgs& args) { return args.flags.count("json") != 0; }
int Failure(const CommandArgs& args, const std::string& error) {
    if (JsonOutput(args)) std::cout << Json{{"schema_version", 1}, {"ok", false}, {"error", error}}.dump() << '\n';
    else std::cerr << "Error: " << error << '\n';
    return 1;
}
std::optional<std::string> Environment(const char* name) {
    const auto* value = std::getenv(name);
    return value ? std::optional<std::string>(value) : std::nullopt;
}
Json Entry(const Json& document, const std::string& name) {
    auto entry = document["profiles"][name];
    entry["name"] = name;
    entry["selected"] = document.contains("selected") && document["selected"] == name;
    return entry;
}
int Effective(const CommandArgs& args) {
    if (!args.positional.empty()) return Failure(args, "Use profile effective with --profile or --config, not a positional name.");
    const auto resolved = ResolveSessionConfiguration(args.flags, ".adt.creds",
        std::chrono::seconds(kDefaultReadTimeoutSeconds), CredentialResolution::ReferencesOnly);
    if (resolved.IsErr()) return Failure(args, "Cannot resolve effective configuration; check selectors, field values and profile storage.");
    const auto& settings = resolved.Value();
    const auto& connection = settings.connection;
    Json values = {{"host", connection.host}, {"port", connection.port}, {"https", connection.use_https},
        {"auth", std::string(AuthenticationModeName(connection.auth.value_or(AuthenticationMode::Basic)))},
        {"user", connection.user}, {"insecure", settings.options.disable_tls_verify},
        {"timeout", settings.options.read_timeout.count()}};
    if (connection.client) values["client"] = connection.client->Value();
    values["language"] = connection.language ? connection.language->Value() : "EN";
    const auto put = [&](const char* name, const std::optional<std::string>& value) {
        if (value) values[name] = *value;
    };
    put("password_env", connection.password_env);
    put("client_certificate", connection.client_certificate);
    put("client_key", connection.client_key);
    put("ca_certificate", connection.ca_certificate);
    put("client_certificate_thumbprint", connection.client_certificate_thumbprint);
    put("snc_library", connection.snc_library);
    put("snc_partner", connection.snc_partner);
    put("snc_name", connection.snc_name);
    put("sysnr", connection.sysnr);
    put("snc_qop", connection.snc_qop);
    if (connection.auth == AuthenticationMode::Snc) {
        values["sysnr"] = connection.sysnr.value_or("00");
        values["snc_qop"] = connection.snc_qop.value_or("9");
    }
    const auto& password_source = settings.sources.at("password");
    values["password"] = (!settings.credential_reuse_allowed || password_source == "unset" || password_source == "not_applicable")
        ? Json(nullptr) : Json("[redacted]");
    for (const auto& value : values) {
        if (value.is_string() && ValidateUtf8Text(value.get_ref<const std::string&>(), false))
            return Failure(args, "Effective configuration contains invalid UTF-8 or control characters.");
    }
    Json selection = nullptr;
    if (settings.selected_profile) {
        const auto& selected = *settings.selected_profile;
        const auto* source = selected.source == ProfileSelectionSource::CommandLine ? "command_line" :
            selected.source == ProfileSelectionSource::Environment ? "environment" : "selected_default";
        selection = {{"name", selected.name.Value()}, {"source", source}};
    }
    Json sources = settings.sources;
    sources["https"] = sources["use_https"];
    sources.erase("use_https");
    const Json report = {{"schema_version", 1}, {"profile", selection}, {"connection", values},
                         {"sources", sources}, {"credential_reuse_allowed", settings.credential_reuse_allowed}};
    std::cout << report.dump(JsonOutput(args) ? -1 : 2) << '\n';
    return 0;
}
int Execute(const CommandArgs& args) {
    if (args.action == "effective") return Effective(args);
    const auto location = ResolveProfileStorePath(Environment);
    if (location.IsErr()) return Failure(args, location.Error());
    ProfileStore store(location.Value());
    if (args.action == "import") {
        const auto name_flag = args.flags.find("name");
        if (args.positional.size() != 1 || name_flag == args.flags.end() || name_flag->second == "true")
            return Failure(args, "Supply one YAML file and --name <destination>.");
        const auto name = ProfileName::Create(name_flag->second);
        if (name.IsErr()) return Failure(args, name.Error());
        const auto config = LoadFromYaml(args.positional.front());
        // YAML diagnostics can include input values; never echo them on this
        // credential-adjacent path.
        if (config.IsErr()) return Failure(args, "Cannot read the connection YAML; check its path and syntax.");
        const auto imported = store.Import(name.Value(), config.Value().connection);
        if (imported.IsErr()) return Failure(args, imported.Error());
        if (JsonOutput(args)) std::cout << Json{{"schema_version", 1}, {"ok", true}, {"name", name.Value().Value()}}.dump() << '\n';
        else std::cout << "Imported " << name.Value().Value() << ". Use profile select to make it the default.\n";
        return 0;
    }
    if (args.action == "list") {
        if (!args.positional.empty()) return Failure(args, "profile list takes no destination argument.");
        const auto document = store.Read();
        if (document.IsErr()) return Failure(args, document.Error());
        auto entries = Json::array();
        for (auto profile = document.Value()["profiles"].begin(); profile != document.Value()["profiles"].end(); ++profile)
            entries.push_back(Entry(document.Value(), profile.key()));
        if (JsonOutput(args)) std::cout << Json{{"schema_version", 1}, {"profiles", entries}}.dump() << '\n';
        else for (const auto& entry : entries)
            std::cout << (entry["selected"].get<bool>() ? "* " : "  ") << entry["name"].get<std::string>()
                      << "  " << entry["connection"]["host"].get<std::string>() << '\n';
        return 0;
    }
    if (args.positional.size() != 1) return Failure(args, "Supply exactly one destination name.");
    const auto name = ProfileName::Create(args.positional.front());
    if (name.IsErr()) return Failure(args, name.Error());
    if (args.action == "show") {
        const auto document = store.Read();
        if (document.IsErr()) return Failure(args, document.Error());
        if (!document.Value()["profiles"].contains(name.Value().Value())) return Failure(args, "The requested profile does not exist.");
        auto entry = Entry(document.Value(), name.Value().Value());
        entry["schema_version"] = 1;
        std::cout << entry.dump(JsonOutput(args) ? -1 : 2) << '\n';
        return 0;
    }
    const auto changed = args.action == "select" ? store.Select(name.Value()) : store.Remove(name.Value());
    if (changed.IsErr()) return Failure(args, changed.Error());
    if (JsonOutput(args)) std::cout << Json{{"schema_version", 1}, {"ok", true}, {"name", name.Value().Value()}}.dump() << '\n';
    else std::cout << (args.action == "select" ? "Selected " : "Removed ") << name.Value().Value() << ".\n";
    return 0;
}
}
void RegisterProfileCommands(CommandRouter& router) {
    router.SetGroupDescription("profile", "Manage named SAP connection destinations");
    for (const auto* action : {"import", "list", "show", "select", "remove", "effective"}) {
        CommandHelp help;
        help.usage = std::string("erpl-adt profile ") + action;
        if (std::string_view(action) == "import") help.usage += " <connection.yaml> --name <destination>";
        else if (std::string_view(action) != "list" && std::string_view(action) != "effective") help.usage += " <destination>";
        help.long_description = "Manage connection settings without reading password environment variables. Imported destinations are not selected automatically. Plaintext passwords require explicit credential migration.";
        help.flags = {{"json", "", "Emit structured output"}};
        if (std::string_view(action) == "effective") {
            help.long_description = "Show resolved connection values and per-field sources without contacting SAP or resolving secret references. Password values are redacted; credential_reuse_allowed=false explains an identity override requiring explicit credentials.";
            help.flags.push_back({"profile", "<name>", "Inspect a named destination"});
            help.flags.push_back({"config", "<file>", "Inspect an explicit YAML configuration"});
        }
        if (std::string_view(action) == "import") help.flags.push_back({"name", "<destination>", "Name for the new destination", true});
        router.Register("profile", action, std::string(action) + " named destination", Execute, help);
    }
}
}

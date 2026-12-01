#include <erpl_adt/config/proxy_config.hpp>
#include <erpl_adt/config/legacy_profile.hpp>
#include <erpl_adt/cli/profiles.hpp>
#include <erpl_adt/cli/command_router.hpp>
#include <erpl_adt/config/config_loader.hpp>
#include <erpl_adt/config/profile_location.hpp>
#include <erpl_adt/config/profile_store.hpp>
#include <erpl_adt/config/session_factory.hpp>
#include <erpl_adt/core/text_validation.hpp>
#include <cstdlib>
#include <iostream>
#include <set>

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
    if (connection.kerberos_principal) values["kerberos_principal"] = connection.kerberos_principal->Value();
    if (connection.auth == AuthenticationMode::Negotiate)
        values["negotiate_server_auth"] = std::string(NegotiateServerAuthName(
            connection.negotiate_server_auth.value_or(NegotiateServerAuth::KerberosMutual)));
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
    if (connection.message_server) {
        const auto& route = *connection.message_server;
        values.erase("host");
        values.erase("port");
        values.erase("https");
        values["message_server_host"] = route.Host();
        values["message_server_service"] = std::to_string(route.Port());
        values["system_id"] = route.SystemId();
        values["logon_group"] = route.LogonGroup();
    }
    if (connection.auth == AuthenticationMode::Snc) {
        if (!connection.message_server) values["sysnr"] = connection.sysnr.value_or("00");
        values["snc_qop"] = connection.snc_qop.value_or("9");
    }
    values.update(ExportProxyConfiguration(connection.proxy.value_or(HttpProxyOptions{})));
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
            selected.source == ProfileSelectionSource::Environment ? "environment" :
            selected.source == ProfileSelectionSource::LegacyReference ? "legacy_reference" : "selected_default";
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
int Enroll(const CommandArgs& args, const std::filesystem::path& location) {
    const auto name_flag = args.flags.find("name");
    const auto password_env = args.flags.find("password-env");
    if (args.positional.size() != 1 || name_flag == args.flags.end() || name_flag->second == "true" ||
        password_env == args.flags.end() || password_env->second.empty() || password_env->second == "true")
        return Failure(args, "Supply one YAML file, --name <destination> and --password-env <variable>.");
    if (args.flags.count("password") || args.flags.count("profile") || args.flags.count("config"))
        return Failure(args, "Use the positional YAML file and --password-env for enrollment; do not combine destination selectors or password flags.");
    const auto name = ProfileName::Create(name_flag->second);
    if (name.IsErr()) return Failure(args, name.Error());
    auto flags = args.flags;
    flags["config"] = args.positional.front();
    auto configuration = ResolveSessionConfiguration(flags);
    if (configuration.IsErr()) return Failure(args, "Cannot resolve enrollment settings; check the YAML, connection flags and password environment variable.");
    for (const auto* field : {"host", "port", "use_https", "user", "client"}) {
        if (configuration.Value().sources.at(field) == "default") {
            const auto label = std::string_view(field) == "use_https" ? "https" : field;
            return Failure(args, std::string("Native enrollment requires an explicit ") + label +
                " setting in the YAML, flags or environment; no destination was stored.");
        }
    }
    auto connection = configuration.Value().connection;
    if (connection.auth.value_or(AuthenticationMode::Basic) != AuthenticationMode::Basic)
        return Failure(args, "Native password enrollment requires Basic authentication; import SSO settings instead.");
    connection.password_env.reset();
    auto native = CreateNativeProfileCredentialStore();
    if (native.IsErr()) return Failure(args, "Native credential storage is unavailable; check the OS credential service.");
    ProfileStore store(location, *native.Value());
    const auto enrolled = store.EnrollBasic(name.Value(), connection, configuration.Value().options.disable_tls_verify);
    if (enrolled.IsErr()) return Failure(args, enrolled.Error());
    if (JsonOutput(args)) std::cout << Json{{"schema_version", 1}, {"ok", true}, {"name", name.Value().Value()}}.dump() << '\n';
    else std::cout << "Enrolled " << name.Value().Value() << ". Use profile select to make it the default.\n";
    return 0;
}
int Migrate(const CommandArgs& args, const std::filesystem::path& location) {
    const std::set<std::string> allowed = {"name", "apply", "json", "color", "no-color",
        "no-telemetry", "quiet", "no-banner", "help"};
    for (const auto& flag : args.flags) {
        if (!allowed.count(flag.first))
            return Failure(args, "Migration reads connection settings only from the legacy file; remove connection and selector flags.");
    }
    const auto named = args.flags.find("name");
    if (args.positional.size() != 1 || named == args.flags.end() || named->second == "true")
        return Failure(args, "Supply one legacy credential file and --name <destination>; preview is the default.");
    const auto name = ProfileName::Create(named->second);
    if (name.IsErr()) return Failure(args, name.Error());
    auto source = ReadLegacyBasicProfile(std::filesystem::u8path(args.positional.front()));
    if (source.IsErr()) return Failure(args, source.Error());
    const auto existing = ProfileStore(location).Read();
    if (existing.IsErr()) return Failure(args, existing.Error());
    if (existing.Value()["profiles"].contains(name.Value().Value()))
        return Failure(args, "A profile with that name already exists; no migration was performed.");
    auto public_connection = source.Value().connection;
    public_connection.password.clear();
    const auto exported = ExportProfileConnection(public_connection);
    if (exported.IsErr()) return Failure(args, "Legacy connection cannot be represented as a named profile.");
    const auto apply_flag = args.flags.find("apply");
    const auto parsed_apply = ParseConnectionBoolean("apply", apply_flag == args.flags.end() ? "false" : apply_flag->second);
    if (parsed_apply.IsErr()) return Failure(args, "--apply requires a boolean value.");
    const bool apply = parsed_apply.Value();
    if (apply) {
        auto native = CreateNativeProfileCredentialStore();
        if (native.IsErr()) return Failure(args, "Native credential storage is unavailable; legacy credentials were not changed.");
        const auto migrated = ProfileStore(location, *native.Value()).MigrateBasic(name.Value(),
            std::filesystem::u8path(args.positional.front()), source.Value().contents);
        if (migrated.IsErr()) return Failure(args, migrated.Error());
    }
    const Json report = {{"schema_version", 1}, {"ok", true}, {"applied", apply},
        {"name", name.Value().Value()}, {"connection", exported.Value()}, {"credential", "native"}};
    if (JsonOutput(args)) std::cout << report.dump() << '\n';
    else {
        std::cout << report.dump(2) << '\n';
        if (!apply) std::cout << "Preview only. Add --apply to move the password to native storage and replace the source with a stable reference.\n";
    }
    return 0;
}
int Execute(const CommandArgs& args) {
    if (args.action == "effective") return Effective(args);
    const auto location = ResolveProfileStorePath(Environment);
    if (location.IsErr()) return Failure(args, location.Error());
    if (args.action == "enroll") return Enroll(args, location.Value());
    if (args.action == "migrate") return Migrate(args, location.Value());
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
        else for (const auto& entry : entries) {
            const auto& connection = entry["connection"];
            const auto destination = connection.contains("message_server_host")
                ? connection["message_server_host"].get<std::string>() + " / " + connection["logon_group"].get<std::string>()
                : connection["host"].get<std::string>();
            std::cout << (entry["selected"].get<bool>() ? "* " : "  ") << entry["name"].get<std::string>()
                      << "  " << destination << '\n';
        }
        return 0;
    }
    if (args.action == "deselect") {
        if (!args.positional.empty()) return Failure(args, "profile deselect takes no destination argument.");
        const auto cleared = store.Deselect();
        if (cleared.IsErr()) return Failure(args, cleared.Error());
        if (JsonOutput(args)) std::cout << Json{{"schema_version", 1}, {"ok", true}, {"selected", nullptr}}.dump() << '\n';
        else std::cout << "Cleared the default profile selection.\n";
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
    const auto change = [&]() -> Result<void, std::string> {
        if (args.action == "select") return store.Select(name.Value());
        const auto document = store.Read();
        if (document.IsErr()) return Result<void, std::string>::Err(document.Error());
        const auto& profiles = document.Value()["profiles"];
        if (!profiles.contains(name.Value().Value()) || !profiles[name.Value().Value()].contains("credential"))
            return store.Remove(name.Value());
        auto native = CreateNativeProfileCredentialStore();
        if (native.IsErr()) return Result<void, std::string>::Err("Native credential storage is unavailable; the profile was not removed.");
        return ProfileStore(location.Value(), *native.Value()).Remove(name.Value());
    };
    const auto changed = change();
    if (changed.IsErr()) return Failure(args, changed.Error());
    if (JsonOutput(args)) std::cout << Json{{"schema_version", 1}, {"ok", true}, {"name", name.Value().Value()}}.dump() << '\n';
    else std::cout << (args.action == "select" ? "Selected " : "Removed ") << name.Value().Value() << ".\n";
    return 0;
}
}
void RegisterProfileCommands(CommandRouter& router) {
    router.SetGroupDescription("profile", "Manage named SAP connection destinations");
    for (const auto* action : {"import", "enroll", "migrate", "list", "show", "select", "deselect", "remove", "effective"}) {
        CommandHelp help;
        help.usage = std::string("erpl-adt profile ") + action;
        if (std::string_view(action) == "import" || std::string_view(action) == "enroll") help.usage += " <connection.yaml> --name <destination>";
        else if (std::string_view(action) != "list" && std::string_view(action) != "effective" && std::string_view(action) != "deselect") help.usage += " <destination>";
        help.long_description = "Manage connection settings without reading password environment variables. Imported destinations are not selected automatically. Plaintext passwords require explicit credential migration.";
        help.flags = {{"json", "", "Emit structured output"}};
        if (std::string_view(action) == "effective") {
            help.long_description = "Show resolved connection values and per-field sources without contacting SAP or resolving secret references. Password values are redacted; credential_reuse_allowed=false explains an identity override requiring explicit credentials.";
            help.flags.push_back({"profile", "<name>", "Inspect a named destination"});
            help.flags.push_back({"config", "<file>", "Inspect an explicit YAML configuration"});
        }
        if (std::string_view(action) == "deselect")
            help.long_description = "Clear the saved default selection without deleting profiles or credentials. Explicit --profile and ERPL_ADT_PROFILE selectors remain effective. No SAP or native credential-store access is needed.";
        if (std::string_view(action) == "remove")
            help.long_description = "Remove a named destination and its native credential, if present. A selected default must first be cleared with profile deselect or replaced with profile select. Native storage must be accessible. A cleanup failure can occur after the profile is removed; the error reports the retained entry ID.";
        if (std::string_view(action) == "enroll") {
            help.usage += " --password-env <variable>";
            help.long_description = "Enroll a Basic password from an explicit environment variable in the OS credential store. Connection settings use normal flags/environment/YAML precedence. No SAP request is made; the source YAML and default selection are unchanged. Native storage must already be available and unlocked; no plaintext fallback is used.";
            help.flags.push_back({"password-env", "<variable>", "Environment variable containing the password", true});
        }
        if (std::string_view(action) == "import" || std::string_view(action) == "enroll") help.flags.push_back({"name", "<destination>", "Name for the new destination", true});
        if (std::string_view(action) == "migrate") {
            help.usage = "erpl-adt profile migrate <legacy-file> --name <destination> [--apply]";
            help.long_description = "Preview migration of Basic credentials without resolving environment settings or accessing native storage. --apply verifies native storage, writes a named profile and replaces the source with a stable profile reference. The default selection is unchanged. No SAP request is made.";
            help.flags.push_back({"name", "<destination>", "Name for the new destination", true});
            help.flags.push_back({"apply", "", "Apply the previewed migration"});
        }
        router.Register("profile", action, std::string(action) + " named destination", Execute, help);
        if (std::string_view(action) == "enroll" || std::string_view(action) == "migrate" || std::string_view(action) == "remove" || std::string_view(action) == "deselect")
            router.SetStrictFlags("profile", action);
    }
}
}

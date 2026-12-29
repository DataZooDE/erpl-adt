#include <erpl_adt/config/proxy_config.hpp>
#include <erpl_adt/config/config_loader.hpp>

#include <erpl_adt/core/version.hpp>

#include <argparse/argparse.hpp>
#include <yaml-cpp/yaml.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <queue>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace erpl_adt {

namespace {

Error MakeConfigError(const std::string& message) {
    return Error{"ConfigLoader", "", std::nullopt, message, std::nullopt};
}

Result<TracingConfig, Error> ParseTracing(const YAML::Node& root) {
    TracingConfig config;
    if (root.IsNull()) return Result<TracingConfig, Error>::Ok(std::move(config));
    if (!root.IsMap()) {
        return Result<TracingConfig, Error>::Err(MakeConfigError("YAML configuration must be a mapping"));
    }
    const auto tracing = root["tracing"];
    if (tracing.IsDefined()) {
        if (!tracing.IsMap()) {
            return Result<TracingConfig, Error>::Err(MakeConfigError("tracing must be a mapping"));
        }
        std::unordered_set<std::string> seen;
        for (const auto& entry : tracing) {
            if (!entry.first.IsScalar()) {
                return Result<TracingConfig, Error>::Err(MakeConfigError("tracing keys must be names"));
            }
            const auto key = entry.first.Scalar();
            std::optional<bool>* destination = nullptr;
            if (key == "rfc_wire") destination = &config.rfc_wire;
            else if (key == "rfc_invoke") destination = &config.rfc_invoke;
            else if (key == "rfc_abi") destination = &config.rfc_abi;
            else if (key == "rfc_stubs") destination = &config.rfc_stubs;
            else return Result<TracingConfig, Error>::Err(MakeConfigError("Unknown tracing key: " + key));
            if (!seen.insert(key).second) {
                return Result<TracingConfig, Error>::Err(MakeConfigError("Duplicate tracing key: " + key));
            }
            const auto value = entry.second;
            if (!value.IsScalar() ||
                (value.Tag() != "?" && value.Tag() != "tag:yaml.org,2002:bool") ||
                (value.Scalar() != "true" && value.Scalar() != "false")) {
                return Result<TracingConfig, Error>::Err(
                    MakeConfigError("tracing." + key + " must be a boolean true or false"));
            }
            *destination = value.Scalar() == "true";
        }
    }

    return Result<TracingConfig, Error>::Ok(std::move(config));
}

// Build a RepoConfig from parsed YAML node.
Result<RepoConfig, Error> ParseYamlRepo(const YAML::Node& node) {
    if (!node["name"]) {
        return Result<RepoConfig, Error>::Err(
            MakeConfigError("Repo entry missing 'name' field"));
    }
    if (!node["url"]) {
        return Result<RepoConfig, Error>::Err(
            MakeConfigError("Repo entry missing 'url' field"));
    }
    if (!node["package"]) {
        return Result<RepoConfig, Error>::Err(
            MakeConfigError("Repo entry missing 'package' field"));
    }

    auto url_str = node["url"].as<std::string>();
    auto url_result = RepoUrl::Create(url_str);
    if (url_result.IsErr()) {
        return Result<RepoConfig, Error>::Err(
            MakeConfigError("Invalid repo URL: " + url_result.Error()));
    }

    auto pkg_str = node["package"].as<std::string>();
    auto pkg_result = PackageName::Create(pkg_str);
    if (pkg_result.IsErr()) {
        return Result<RepoConfig, Error>::Err(
            MakeConfigError("Invalid package name: " + pkg_result.Error()));
    }

    std::optional<BranchRef> branch;
    if (node["branch"]) {
        auto branch_str = node["branch"].as<std::string>();
        auto branch_result = BranchRef::Create(branch_str);
        if (branch_result.IsErr()) {
            return Result<RepoConfig, Error>::Err(
                MakeConfigError("Invalid branch ref: " + branch_result.Error()));
        }
        branch = std::move(branch_result).Value();
    }

    bool activate = true;
    if (node["activate"]) {
        activate = node["activate"].as<bool>();
    }

    std::vector<std::string> depends_on;
    if (node["depends_on"]) {
        for (const auto& dep : node["depends_on"]) {
            depends_on.push_back(dep.as<std::string>());
        }
    }

    return Result<RepoConfig, Error>::Ok(RepoConfig{
        node["name"].as<std::string>(),
        std::move(url_result).Value(),
        std::move(branch),
        std::move(pkg_result).Value(),
        activate,
        std::move(depends_on),
    });
}

} // anonymous namespace

// ---------------------------------------------------------------------------
// LoadFromYaml
// ---------------------------------------------------------------------------
Result<TracingConfig, Error> LoadTracingFromYaml(std::string_view file_path) {
    try {
        return ParseTracing(YAML::LoadFile(std::string(file_path)));
    } catch (const YAML::Exception& error) {
        return Result<TracingConfig, Error>::Err(
            MakeConfigError("Failed to parse tracing YAML: " + std::string(error.what())));
    }
}

Result<AppConfig, Error> LoadFromYaml(std::string_view file_path) {
    YAML::Node root;
    try {
        root = YAML::LoadFile(std::string(file_path));
    } catch (const YAML::Exception& e) {
        return Result<AppConfig, Error>::Err(
            MakeConfigError("Failed to parse YAML file: " + std::string(e.what())));
    }

    try {
        AppConfig config;

        const auto tracing = ParseTracing(root);
        if (tracing.IsErr()) return Result<AppConfig, Error>::Err(tracing.Error());
        config.tracing = tracing.Value();

        // -- Connection --
        if (root["connection"]) {
            const auto& conn = root["connection"];
            if (conn["host"]) {
                config.connection.host = conn["host"].as<std::string>();
            }
            if (conn["port"]) {
                config.connection.port = conn["port"].as<uint16_t>();
            }
            if (conn["https"]) {
                config.connection.use_https = conn["https"].as<bool>();
            }
            if (conn["client"]) {
                auto client_str = conn["client"].as<std::string>();
                auto client_result = SapClient::Create(client_str);
                if (client_result.IsErr()) {
                    return Result<AppConfig, Error>::Err(
                        MakeConfigError("Invalid SAP client: " + client_result.Error()));
                }
                config.connection.client = std::move(client_result).Value();
            }
            if (conn["language"]) {
                auto lang_str = conn["language"].as<std::string>();
                auto lang_result = SapLanguage::Create(lang_str);
                if (lang_result.IsErr()) {
                    return Result<AppConfig, Error>::Err(
                        MakeConfigError("Invalid SAP language: " + lang_result.Error()));
                }
                config.connection.language = std::move(lang_result).Value();
            }
            if (conn["user"]) {
                config.connection.user = conn["user"].as<std::string>();
            }
            if (conn["password"]) {
                config.connection.password = conn["password"].as<std::string>();
            }
            if (conn["client_certificate_thumbprint"]) config.connection.client_certificate_thumbprint = NormalizeCertificateThumbprint(conn["client_certificate_thumbprint"].as<std::string>());
            if (conn["snc_library"]) config.connection.snc_library = conn["snc_library"].as<std::string>();
            if (conn["snc_partner"]) config.connection.snc_partner = conn["snc_partner"].as<std::string>();
            if (conn["snc_name"]) config.connection.snc_name = conn["snc_name"].as<std::string>();
            if (conn["sysnr"]) config.connection.sysnr = conn["sysnr"].as<std::string>();
            if (conn["snc_qop"]) config.connection.snc_qop = conn["snc_qop"].as<std::string>();
            if (conn["message_server_host"] || conn["message_server_service"] ||
                conn["system_id"] || conn["logon_group"]) {
                const auto field = [&](const char* key) {
                    return conn[key] ? conn[key].as<std::string>() : std::string{};
                };
                auto route = MessageServerRoute::Create(field("message_server_host"),
                    field("message_server_service"), field("system_id"), field("logon_group"));
                if (route.IsErr()) return Result<AppConfig, Error>::Err(MakeConfigError(route.Error()));
                config.connection.message_server = std::move(route).Value();
            }
            nlohmann::ordered_json proxy_fields = nlohmann::ordered_json::object();
            for (const auto* field : {"proxy_mode", "proxy_url", "proxy_bypass", "proxy_pac_url", "proxy_user", "proxy_password_env"})
                if (conn[field]) proxy_fields[field] = conn[field].as<std::string>();
            auto proxy = ParseProxyConfiguration(proxy_fields);
            if (proxy.IsErr()) return Result<AppConfig, Error>::Err(MakeConfigError(proxy.Error()));
            config.connection.proxy = std::move(proxy).Value();
            if (conn["auth"]) {
                auto mode = ParseAuthenticationMode(conn["auth"].as<std::string>());
                if (mode.IsErr()) return Result<AppConfig, Error>::Err(mode.Error());
                config.connection.auth = mode.Value();
            }
            if (conn["negotiate_server_auth"]) {
                auto policy = ParseNegotiateServerAuth(conn["negotiate_server_auth"].as<std::string>());
                if (policy.IsErr()) return Result<AppConfig, Error>::Err(policy.Error());
                config.connection.negotiate_server_auth = policy.Value();
            }
            if (conn["kerberos_principal"]) {
                auto principal = KerberosServicePrincipal::Create(conn["kerberos_principal"].as<std::string>());
                if (principal.IsErr()) return Result<AppConfig, Error>::Err(MakeConfigError(principal.Error()));
                config.connection.kerberos_principal = std::move(principal).Value();
            }
            if (conn["client_certificate"]) config.connection.client_certificate = conn["client_certificate"].as<std::string>();
            if (conn["client_key"]) config.connection.client_key = conn["client_key"].as<std::string>();
            if (conn["ca_certificate"]) config.connection.ca_certificate = conn["ca_certificate"].as<std::string>();
            if (conn["password_env"]) {
                config.connection.password_env = conn["password_env"].as<std::string>();
            }
        }

        // -- Repos --
        if (root["repos"]) {
            for (const auto& repo_node : root["repos"]) {
                auto repo_result = ParseYamlRepo(repo_node);
                if (repo_result.IsErr()) {
                    return Result<AppConfig, Error>::Err(std::move(repo_result).Error());
                }
                config.repos.push_back(std::move(repo_result).Value());
            }
        }

        // -- Options --
        if (root["log_file"]) {
            config.log_file = root["log_file"].as<std::string>();
        }
        if (root["json_output"]) {
            config.json_output = root["json_output"].as<bool>();
        }
        if (root["verbose"]) {
            config.verbose = root["verbose"].as<bool>();
        }
        if (root["quiet"]) {
            config.quiet = root["quiet"].as<bool>();
        }
        if (root["timeout"]) {
            config.timeout_seconds = root["timeout"].as<int>();
        }

        return Result<AppConfig, Error>::Ok(std::move(config));
    } catch (const YAML::Exception& error) {
        return Result<AppConfig, Error>::Err(
            MakeConfigError("Invalid YAML configuration: " + std::string(error.what())));
    }
}

// ---------------------------------------------------------------------------
// LoadFromCli
// ---------------------------------------------------------------------------
Result<AppConfig, Error> LoadFromCli(int argc, const char* const* argv) {
    argparse::ArgumentParser program("erpl-adt", kVersion);

    // Connection flags
    program.add_argument("--host")
        .help("SAP system hostname");
    program.add_argument("--port")
        .help("SAP system port")
        .scan<'i', int>();
    program.add_argument("--https")
        .help("Use HTTPS")
        .default_value(false)
        .implicit_value(true);
    program.add_argument("--client")
        .help("SAP client (3 digits)");
    program.add_argument("--language")
        .help("SAP logon language (2-letter ISO code, e.g. EN, DE; default EN)");
    program.add_argument("--user")
        .help("SAP username");
    program.add_argument("--password")
        .help("SAP password");
    program.add_argument("--password-env")
        .help("Environment variable containing SAP password");

    program.add_argument("--client-certificate-thumbprint").help("SSO connection setting: client_certificate_thumbprint");
    program.add_argument("--snc-library").help("SSO connection setting: snc_library");
    program.add_argument("--snc-partner").help("SSO connection setting: snc_partner");
    program.add_argument("--snc-name").help("SSO connection setting: snc_name");
    program.add_argument("--sysnr").help("SSO connection setting: sysnr");
    program.add_argument("--message-server-host").help("SAP message-server host for SNC logon-group selection");
    program.add_argument("--message-server-service").help("SAP message-server TCP port");
    program.add_argument("--message-server-sid").help("Expected three-character SAP system ID");
    program.add_argument("--logon-group").help("SAP logon group");
    for (const auto* flag : {"--proxy-mode", "--proxy-url", "--proxy-bypass", "--proxy-pac-url", "--proxy-user"})
        program.add_argument(flag).help("HTTP proxy configuration");
    program.add_argument("--proxy-password-env").help("Proxy password variable: PROXY_PASSWORD or *_PROXY_PASSWORD");
    program.add_argument("--snc-qop").help("SSO connection setting: snc_qop");
    program.add_argument("--auth").help("Authentication: basic, x509, snc or negotiate (in development)");
    program.add_argument("--negotiate-server-auth").help("Negotiate server authentication: kerberos-mutual (default) or explicit tls");
    program.add_argument("--kerberos-principal").help("Exact HTTP/hostname@REALM principal for Negotiate (in development)");
    program.add_argument("--client-certificate").help("PEM client certificate chain for X.509 authentication");
    program.add_argument("--client-key").help("PEM client private key");
    program.add_argument("--ca-certificate").help("PEM server trust bundle");

    // Repository flags (single-repo mode)
    program.add_argument("--repo")
        .help("Git repository URL");
    program.add_argument("--branch")
        .help("Git branch");
    program.add_argument("--package")
        .help("ABAP package name");

    // Options
    program.add_argument("-c", "--config")
        .help("Path to YAML config file");
    program.add_argument("--no-activate")
        .help("Skip activation step")
        .default_value(false)
        .implicit_value(true);
    program.add_argument("--timeout")
        .help("Per-request read timeout in seconds (default: 600)")
        .scan<'i', int>();
    program.add_argument("--json")
        .help("JSON output")
        .default_value(false)
        .implicit_value(true);
    program.add_argument("--log-file")
        .help("Log file path");
    program.add_argument("-v", "--verbose")
        .help("Verbose output")
        .default_value(false)
        .implicit_value(true);
    program.add_argument("-q", "--quiet")
        .help("Quiet output")
        .default_value(false)
        .implicit_value(true);

    try {
        program.parse_args(argc, argv);
    } catch (const std::runtime_error& e) {
        return Result<AppConfig, Error>::Err(
            MakeConfigError("CLI parse error: " + std::string(e.what())));
    }

    AppConfig config;

    // Connection
    if (auto val = program.present("--host")) {
        config.connection.host = *val;
    }
    if (auto val = program.present<int>("--port")) {
        config.connection.port = static_cast<uint16_t>(*val);
    }
    if (program.get<bool>("--https")) {
        config.connection.use_https = true;
    }
    if (auto val = program.present("--client")) {
        auto client_result = SapClient::Create(*val);
        if (client_result.IsErr()) {
            return Result<AppConfig, Error>::Err(
                MakeConfigError("Invalid --client: " + client_result.Error()));
        }
        config.connection.client = std::move(client_result).Value();
    }
    if (auto val = program.present("--language")) {
        auto lang_result = SapLanguage::Create(*val);
        if (lang_result.IsErr()) {
            return Result<AppConfig, Error>::Err(
                MakeConfigError("Invalid --language: " + lang_result.Error()));
        }
        config.connection.language = std::move(lang_result).Value();
    }
    if (auto val = program.present("--user")) {
        config.connection.user = *val;
    }
    if (auto val = program.present("--password")) {
        config.connection.password = *val;
    }
    if (auto val = program.present("--password-env")) {
        config.connection.password_env = *val;
    }

    if (auto val = program.present("--auth")) {
        auto mode = ParseAuthenticationMode(*val);
        if (mode.IsErr()) return Result<AppConfig, Error>::Err(mode.Error());
        config.connection.auth = mode.Value();
    }
    if (auto val = program.present("--negotiate-server-auth")) {
        auto policy = ParseNegotiateServerAuth(*val);
        if (policy.IsErr()) return Result<AppConfig, Error>::Err(policy.Error());
        config.connection.negotiate_server_auth = policy.Value();
    }
    if (auto val = program.present("--kerberos-principal")) {
        auto principal = KerberosServicePrincipal::Create(*val);
        if (principal.IsErr()) return Result<AppConfig, Error>::Err(MakeConfigError(principal.Error()));
        config.connection.kerberos_principal = std::move(principal).Value();
    }
    if (auto val = program.present("--client-certificate")) config.connection.client_certificate = *val;
    if (auto val = program.present("--client-key")) config.connection.client_key = *val;
    if (auto val = program.present("--ca-certificate")) config.connection.ca_certificate = *val;

    if (auto val = program.present("--client-certificate-thumbprint")) config.connection.client_certificate_thumbprint = NormalizeCertificateThumbprint(*val);

    if (auto val = program.present("--snc-library")) config.connection.snc_library = *val;

    if (auto val = program.present("--snc-partner")) config.connection.snc_partner = *val;

    if (auto val = program.present("--snc-name")) config.connection.snc_name = *val;

    if (auto val = program.present("--sysnr")) config.connection.sysnr = *val;
    const auto message_host = program.present("--message-server-host");
    const auto message_service = program.present("--message-server-service");
    const auto system_id = program.present("--message-server-sid");
    const auto logon_group = program.present("--logon-group");
    if (message_host || message_service || system_id || logon_group) {
        auto route = MessageServerRoute::Create(message_host.value_or(""), message_service.value_or(""),
            system_id.value_or(""), logon_group.value_or(""));
        if (route.IsErr()) return Result<AppConfig, Error>::Err(MakeConfigError(route.Error()));
        config.connection.message_server = std::move(route).Value();
    }

    nlohmann::ordered_json proxy_fields = nlohmann::ordered_json::object();
    for (const auto* field : {"mode", "url", "bypass", "pac-url", "user", "password-env"}) {
        const auto flag = std::string("--proxy-") + field;
        if (auto value = program.present(flag)) {
            auto name = std::string("proxy-") + field;
            std::replace(name.begin(), name.end(), '-', '_');
            proxy_fields[name] = *value;
        }
    }
    auto proxy = ParseProxyConfiguration(proxy_fields);
    if (proxy.IsErr()) return Result<AppConfig, Error>::Err(MakeConfigError(proxy.Error()));
    config.connection.proxy = std::move(proxy).Value();
    if (auto val = program.present("--snc-qop")) config.connection.snc_qop = *val;

    // Single-repo mode
    if (auto repo_url = program.present("--repo")) {
        auto url_result = RepoUrl::Create(*repo_url);
        if (url_result.IsErr()) {
            return Result<AppConfig, Error>::Err(
                MakeConfigError("Invalid --repo URL: " + url_result.Error()));
        }

        std::optional<BranchRef> branch;
        if (auto branch_val = program.present("--branch")) {
            auto branch_result = BranchRef::Create(*branch_val);
            if (branch_result.IsErr()) {
                return Result<AppConfig, Error>::Err(
                    MakeConfigError("Invalid --branch: " + branch_result.Error()));
            }
            branch = std::move(branch_result).Value();
        }

        PackageName package = PackageName::Create("$TMP").Value(); // default
        if (auto pkg_val = program.present("--package")) {
            auto pkg_result = PackageName::Create(*pkg_val);
            if (pkg_result.IsErr()) {
                return Result<AppConfig, Error>::Err(
                    MakeConfigError("Invalid --package: " + pkg_result.Error()));
            }
            package = std::move(pkg_result).Value();
        }

        bool activate = !program.get<bool>("--no-activate");

        config.repos.push_back(RepoConfig{
            "cli-repo",
            std::move(url_result).Value(),
            std::move(branch),
            std::move(package),
            activate,
            {},
        });
    }

    // Options
    if (auto val = program.present<int>("--timeout")) {
        config.timeout_seconds = *val;
    }
    if (program.get<bool>("--json")) {
        config.json_output = true;
    }
    if (auto val = program.present("--log-file")) {
        config.log_file = *val;
    }
    if (program.get<bool>("--verbose")) {
        config.verbose = true;
    }
    if (program.get<bool>("--quiet")) {
        config.quiet = true;
    }

    return Result<AppConfig, Error>::Ok(std::move(config));
}

// ---------------------------------------------------------------------------
// MergeConfigs
// ---------------------------------------------------------------------------
AppConfig MergeConfigs(const AppConfig& yaml_base, const AppConfig& cli_overrides) {
    AppConfig merged = yaml_base;

    // Keep tri-state semantics for programmatic AppConfig callers too: explicit
    // false overrides true, while an omitted value preserves the base setting.
    if (cli_overrides.tracing.rfc_wire.has_value()) merged.tracing.rfc_wire = cli_overrides.tracing.rfc_wire;
    if (cli_overrides.tracing.rfc_invoke.has_value()) merged.tracing.rfc_invoke = cli_overrides.tracing.rfc_invoke;
    if (cli_overrides.tracing.rfc_abi.has_value()) merged.tracing.rfc_abi = cli_overrides.tracing.rfc_abi;
    if (cli_overrides.tracing.rfc_stubs.has_value()) merged.tracing.rfc_stubs = cli_overrides.tracing.rfc_stubs;

    // Connection overrides
    if (!cli_overrides.connection.host.empty()) {
        merged.connection.host = cli_overrides.connection.host;
    }
    if (cli_overrides.connection.port != 50000) {
        merged.connection.port = cli_overrides.connection.port;
    }
    if (cli_overrides.connection.use_https != false) {
        merged.connection.use_https = cli_overrides.connection.use_https;
    }
    if (!cli_overrides.connection.user.empty()) {
        merged.connection.user = cli_overrides.connection.user;
    }
    if (!cli_overrides.connection.password.empty()) {
        merged.connection.password = cli_overrides.connection.password;
    }
    if (cli_overrides.connection.password_env.has_value()) {
        merged.connection.password_env = cli_overrides.connection.password_env;
    }
    if (cli_overrides.connection.client.has_value()) {
        merged.connection.client = cli_overrides.connection.client;
    }

    if (cli_overrides.connection.auth) merged.connection.auth = cli_overrides.connection.auth;
    if (cli_overrides.connection.client_certificate) merged.connection.client_certificate = cli_overrides.connection.client_certificate;
    if (cli_overrides.connection.client_key) merged.connection.client_key = cli_overrides.connection.client_key;
    if (cli_overrides.connection.ca_certificate) merged.connection.ca_certificate = cli_overrides.connection.ca_certificate;

    if (cli_overrides.connection.client_certificate_thumbprint) merged.connection.client_certificate_thumbprint = cli_overrides.connection.client_certificate_thumbprint;

    if (cli_overrides.connection.snc_library) merged.connection.snc_library = cli_overrides.connection.snc_library;

    if (cli_overrides.connection.snc_partner) merged.connection.snc_partner = cli_overrides.connection.snc_partner;

    if (cli_overrides.connection.snc_name) merged.connection.snc_name = cli_overrides.connection.snc_name;

    if (cli_overrides.connection.message_server) {
        merged.connection.message_server = cli_overrides.connection.message_server;
        if (cli_overrides.connection.host.empty()) merged.connection.host.clear();
        if (!cli_overrides.connection.sysnr) merged.connection.sysnr.reset();
    } else if (!cli_overrides.connection.host.empty()) {
        merged.connection.message_server.reset();
    }
    if (cli_overrides.connection.sysnr) merged.connection.sysnr = cli_overrides.connection.sysnr;

    // A changed destination must never inherit the old Kerberos identity.
    if (!cli_overrides.connection.kerberos_principal &&
        (!cli_overrides.connection.host.empty() || cli_overrides.connection.port != 50000 ||
         cli_overrides.connection.use_https)) {
        merged.connection.kerberos_principal.reset();
    }
    if (cli_overrides.connection.kerberos_principal) merged.connection.kerberos_principal = cli_overrides.connection.kerberos_principal;
    if (cli_overrides.connection.negotiate_server_auth)
        merged.connection.negotiate_server_auth = cli_overrides.connection.negotiate_server_auth;
    if ((yaml_base.connection.negotiate_server_auth == NegotiateServerAuth::Tls ||
         merged.connection.negotiate_server_auth == NegotiateServerAuth::Tls) &&
        (!cli_overrides.connection.host.empty() || cli_overrides.connection.port != 50000 || cli_overrides.connection.use_https)) {
        if (!cli_overrides.connection.negotiate_server_auth) {
            merged.connection.negotiate_server_auth.reset();
            merged.connection.kerberos_principal.reset();
        }
        if (cli_overrides.connection.user.empty()) merged.connection.user.clear();
        if (!cli_overrides.connection.ca_certificate) merged.connection.ca_certificate.reset();
        if (!cli_overrides.connection.client) merged.connection.client.reset();
    }
    if (cli_overrides.connection.proxy) merged.connection.proxy = cli_overrides.connection.proxy;
    if (cli_overrides.connection.snc_qop) merged.connection.snc_qop = cli_overrides.connection.snc_qop;

    // CLI repos override YAML repos if present
    if (!cli_overrides.repos.empty()) {
        merged.repos = cli_overrides.repos;
    }

    // Options
    if (cli_overrides.json_output) {
        merged.json_output = true;
    }
    if (cli_overrides.verbose) {
        merged.verbose = true;
    }
    if (cli_overrides.quiet) {
        merged.quiet = true;
    }
    if (cli_overrides.timeout_seconds != kDefaultReadTimeoutSeconds) {
        merged.timeout_seconds = cli_overrides.timeout_seconds;
    }
    if (cli_overrides.log_file.has_value()) {
        merged.log_file = cli_overrides.log_file;
    }

    return merged;
}

// ---------------------------------------------------------------------------
// ResolvePasswordEnv
// ---------------------------------------------------------------------------
Result<AppConfig, Error> ResolvePasswordEnv(AppConfig config) {
    if (config.connection.auth.value_or(AuthenticationMode::Basic) != AuthenticationMode::Basic) {
        config.connection.password.clear();
        config.connection.password_env.reset();
        return Result<AppConfig, Error>::Ok(std::move(config));
    }
    if (config.connection.password.empty() &&
        config.connection.password_env.has_value()) {
        const auto& env_var = *config.connection.password_env;
        const char* env_val = std::getenv(env_var.c_str());
        if (env_val == nullptr) {
            return Result<AppConfig, Error>::Err(
                MakeConfigError("Environment variable '" + env_var +
                                "' not set (specified by password_env)"));
        }
        config.connection.password = env_val;
    }
    return Result<AppConfig, Error>::Ok(std::move(config));
}

// ---------------------------------------------------------------------------
// ValidateConfig
// ---------------------------------------------------------------------------
std::string NormalizeCertificateThumbprint(std::string_view thumbprint) {
    std::string result;
    for (std::size_t i = 0; i < thumbprint.size();) {
        if (thumbprint[i] == ' ') { ++i; }
        else if (thumbprint.substr(i, 3) == "\xE2\x80\x8E") { i += 3; }
        else { result += thumbprint[i++]; }
    }
    return result;
}

Result<bool, Error> ParseConnectionBoolean(std::string_view name, std::string_view value) {
    try { return Result<bool, Error>::Ok(YAML::Node(std::string(value)).as<bool>()); }
    catch (const YAML::Exception&) {
        return Result<bool, Error>::Err(MakeConfigError("Invalid boolean for " + std::string(name) + ": " + std::string(value)));
    }
}

Result<void, Error> ValidateAuthentication(const ConnectionConfig& c, bool disable_tls_verify,
                                           const std::map<std::string, std::string>& sources) {
    const auto auth = c.auth.value_or(AuthenticationMode::Basic);
    if (auth == AuthenticationMode::Negotiate) {
        if (!c.use_https || disable_tls_verify)
            return Result<void, Error>::Err(MakeConfigError("HTTP Negotiate requires verified HTTPS; configure CA trust instead of --insecure."));
        if (!c.kerberos_principal)
            return Result<void, Error>::Err(MakeConfigError("HTTP Negotiate requires an explicit --kerberos-principal HTTP/hostname@REALM."));
        if (c.negotiate_server_auth == NegotiateServerAuth::Tls) {
            if (!c.ca_certificate || c.ca_certificate->empty())
                return Result<void, Error>::Err(MakeConfigError("TLS-authenticated Negotiate requires an explicit CA certificate bundle."));
            if (c.user.empty() || !c.client)
                return Result<void, Error>::Err(MakeConfigError("TLS-authenticated Negotiate requires an explicit expected SAP user and client."));
        }
    } else if (c.kerberos_principal || c.negotiate_server_auth) {
        return Result<void, Error>::Err(MakeConfigError("Kerberos principal settings require --auth negotiate."));
    }
    if (c.proxy) {
        const auto valid = ValidateHttpProxyOptions(*c.proxy);
        if (valid.IsErr()) return Result<void, Error>::Err(MakeConfigError(valid.Error()));
        if (c.proxy->mode != HttpProxyMode::Direct) {
            if (disable_tls_verify && !ProxyBypasses(*c.proxy, c.host))
                return Result<void, Error>::Err(MakeConfigError("Active HTTP proxy routing requires TLS verification; configure the SAP CA certificate or Windows trust store instead of --insecure."));
            if (auth == AuthenticationMode::Snc)
                return Result<void, Error>::Err(MakeConfigError("HTTP proxy settings cannot be used with RFC/SNC."));
            if (!c.use_https && !ProxyBypasses(*c.proxy, c.host))
                return Result<void, Error>::Err(MakeConfigError("HTTP proxy routing requires HTTPS; use a bypass entry for direct HTTP destinations."));
            if (c.proxy->mode == HttpProxyMode::System || c.proxy->mode == HttpProxyMode::Pac) {
#ifndef _WIN32
                return Result<void, Error>::Err(MakeConfigError("System/PAC proxy selection requires Windows native certificate transport; use an explicit proxy URL on this platform."));
#else
                if (auth != AuthenticationMode::X509 || !c.client_certificate_thumbprint)
                    return Result<void, Error>::Err(MakeConfigError("System/PAC proxy selection requires Windows native certificate transport."));
#endif
            }
        }
    }
    if (auth != AuthenticationMode::Snc) {
        std::string found;
        const auto check = [&](bool present, const std::string& setting) {
            if (!present) return;
            found += (found.empty() ? "" : ", ") + setting;
            const auto source = sources.find(setting);
            if (source != sources.end()) found += " (" + source->second + ")";
        };
        check(c.snc_library.has_value(), "snc_library");
        check(c.snc_partner.has_value(), "snc_partner");
        check(c.snc_name.has_value(), "snc_name");
        check(c.snc_qop.has_value(), "snc_qop");
        check(c.sysnr.has_value(), "sysnr");
        check(c.message_server.has_value(), "message_server_host");
        if (!found.empty())
            return Result<void, Error>::Err(MakeConfigError("SNC settings require --auth snc: " + found));
    }
    if (auth == AuthenticationMode::Snc) {
        if (c.message_server && (!c.host.empty() || c.sysnr)) {
            return Result<void, Error>::Err(MakeConfigError("Message-server routing cannot be combined with a direct host or system number."));
        }
        if (c.use_https || disable_tls_verify || c.ca_certificate) {
            return Result<void, Error>::Err(MakeConfigError("HTTPS settings cannot be used with RFC/SNC"));
        }
        const auto number = c.sysnr.value_or("00");
        const auto qop = c.snc_qop.value_or("9");
        if (number.size() != 2 || number.find_first_not_of("0123456789") != std::string::npos ||
            !c.snc_library || c.snc_library->empty() || !c.snc_partner || c.snc_partner->empty() ||
            (qop != "1" && qop != "2" && qop != "3" && qop != "9")) {
            return Result<void, Error>::Err(MakeConfigError("SNC requires --snc-library, --snc-partner and --snc-qop 1, 2, 3 or 9; direct routes use a two-digit --sysnr (default 00)"));
        }
        if (c.client_certificate || c.client_key || c.client_certificate_thumbprint) {
            return Result<void, Error>::Err(MakeConfigError("X.509 credentials cannot be used with RFC/SNC"));
        }
    }
    if (c.ca_certificate && !c.use_https) {
        return Result<void, Error>::Err(MakeConfigError("CA certificate settings require HTTPS"));
    }
    if (auth == AuthenticationMode::X509) {
        const bool pem = c.client_certificate && !c.client_certificate->empty() && c.client_key && !c.client_key->empty();
        const bool native = c.client_certificate_thumbprint && !c.client_certificate_thumbprint->empty();
        if (!c.use_https || pem == native || (native && (c.client_certificate || c.client_key || c.ca_certificate))) {
            return Result<void, Error>::Err(MakeConfigError("X.509 requires HTTPS and either PEM certificate/key or Windows certificate thumbprint (OS trust)"));
        }
        if (native && (c.client_certificate_thumbprint->size() != 40 ||
            c.client_certificate_thumbprint->find_first_not_of("0123456789abcdefABCDEF") != std::string::npos)) {
            return Result<void, Error>::Err(MakeConfigError("Windows certificate thumbprint must contain exactly 40 hexadecimal characters"));
        }
    } else if (c.client_certificate || c.client_key || c.client_certificate_thumbprint) {
        return Result<void, Error>::Err(MakeConfigError("Client certificate/key requires --auth x509"));
    }
    return Result<void, Error>::Ok();
}

Result<void, Error> ValidateConfig(const AppConfig& config) {
    if (config.connection.host.empty() && !config.connection.message_server) {
        return Result<void, Error>::Err(MakeConfigError("Missing required field: host"));
    }
    if (config.connection.port == 0) {
        return Result<void, Error>::Err(MakeConfigError("Invalid port: 0"));
    }
    if (!config.connection.client.has_value()) {
        return Result<void, Error>::Err(MakeConfigError("Missing required field: client"));
    }
    const auto auth = config.connection.auth.value_or(AuthenticationMode::Basic);
    if (auth == AuthenticationMode::Basic && config.connection.user.empty()) {
        return Result<void, Error>::Err(MakeConfigError("Missing required field: user"));
    }
    if (auth == AuthenticationMode::Basic && config.connection.password.empty() &&
        !config.connection.password_env.has_value()) {
        return Result<void, Error>::Err(MakeConfigError("Missing required field: password or password_env"));
    }
    const auto authentication = ValidateAuthentication(config.connection);
    if (authentication.IsErr()) return authentication;
    if (config.repos.empty()) {
        return Result<void, Error>::Err(
            MakeConfigError("At least one repository must be configured"));
    }
    if (config.timeout_seconds <= 0) {
        return Result<void, Error>::Err(
            MakeConfigError("Timeout must be positive, got " +
                            std::to_string(config.timeout_seconds)));
    }
    if (config.verbose && config.quiet) {
        return Result<void, Error>::Err(
            MakeConfigError("Cannot use both --verbose and --quiet"));
    }
    return Result<void, Error>::Ok();
}

// ---------------------------------------------------------------------------
// SortReposByDependency — Kahn's algorithm (topological sort)
// ---------------------------------------------------------------------------
Result<std::vector<RepoConfig>, Error> SortReposByDependency(
    const std::vector<RepoConfig>& repos) {
    // Build name -> index map
    std::unordered_map<std::string, size_t> name_to_idx;
    for (size_t i = 0; i < repos.size(); ++i) {
        if (name_to_idx.count(repos[i].name)) {
            return Result<std::vector<RepoConfig>, Error>::Err(
                MakeConfigError("Duplicate repo name: " + repos[i].name));
        }
        name_to_idx[repos[i].name] = i;
    }

    // Build in-degree and adjacency
    std::vector<int> in_degree(repos.size(), 0);
    std::vector<std::vector<size_t>> dependents(repos.size());

    for (size_t i = 0; i < repos.size(); ++i) {
        for (const auto& dep_name : repos[i].depends_on) {
            auto it = name_to_idx.find(dep_name);
            if (it == name_to_idx.end()) {
                return Result<std::vector<RepoConfig>, Error>::Err(
                    MakeConfigError("Repo '" + repos[i].name +
                                    "' depends on unknown repo '" + dep_name + "'"));
            }
            dependents[it->second].push_back(i);
            in_degree[i]++;
        }
    }

    // Kahn's algorithm
    std::queue<size_t> ready;
    for (size_t i = 0; i < repos.size(); ++i) {
        if (in_degree[i] == 0) {
            ready.push(i);
        }
    }

    std::vector<RepoConfig> sorted;
    sorted.reserve(repos.size());

    while (!ready.empty()) {
        auto idx = ready.front();
        ready.pop();
        sorted.push_back(repos[idx]);
        for (auto dep_idx : dependents[idx]) {
            in_degree[dep_idx]--;
            if (in_degree[dep_idx] == 0) {
                ready.push(dep_idx);
            }
        }
    }

    if (sorted.size() != repos.size()) {
        // Find cycle participants for error message
        std::string cycle_repos;
        for (size_t i = 0; i < repos.size(); ++i) {
            if (in_degree[i] > 0) {
                if (!cycle_repos.empty()) {
                    cycle_repos += ", ";
                }
                cycle_repos += repos[i].name;
            }
        }
        return Result<std::vector<RepoConfig>, Error>::Err(
            MakeConfigError("Dependency cycle detected among repos: " + cycle_repos));
    }

    return Result<std::vector<RepoConfig>, Error>::Ok(std::move(sorted));
}

} // namespace erpl_adt

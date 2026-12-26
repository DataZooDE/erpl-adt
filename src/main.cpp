#include <erpl_adt/catalog/bics_runner.hpp>
#include <erpl_adt/config/connection_destination.hpp>
#include <erpl_adt/cli/mcp_arguments.hpp>
#include <erpl_adt/cli/native_credential_startup.hpp>
#include <erpl_adt/config/profile_credential_store.hpp>
#include <erpl_adt/config/session_factory.hpp>
#include <erpl_adt/config/deferred_credential_session.hpp>
#include <erpl_adt/adt/adt_session.hpp>
#include <erpl_adt/adt/xml_codec.hpp>
#include <erpl_adt/cli/command_executor.hpp>
#include <erpl_adt/cli/command_router.hpp>
#include <erpl_adt/cli/startup_tracing.hpp>
#include <erpl_adt/cli/doctor.hpp>
#include <erpl_adt/config/config_loader.hpp>
#include <erpl_adt/config/tracing.hpp>
#include <erpl_adt/config/mcp_server_config.hpp>
#include <erpl_adt/mcp/abapgit_tool_handlers.hpp>
#include <erpl_adt/core/connection_env.hpp>
#include <erpl_adt/core/log.hpp>
#include <erpl_adt/core/telemetry.hpp>
#include <erpl_adt/core/terminal.hpp>
#include <erpl_adt/core/version.hpp>
#include <erpl_adt/mcp/mcp_server.hpp>
#include <erpl_adt/mcp/catalog_server.hpp>
#include <erpl_adt/mcp/catalog_tool_handlers.hpp>
#include <erpl_adt/mcp/http_security.hpp>
#include <erpl_adt/mcp/http_security_sources.hpp>
#include <erpl_adt/mcp/mcp_http_server.hpp>
#include <erpl_adt/mcp/mcp_tool_handlers.hpp>
#include <erpl_adt/storage/duckdb_catalog_store.hpp>
#include <erpl_adt/workflow/deploy_workflow.hpp>

#include <nlohmann/json.hpp>

#include <cerrno>
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <csignal>
#include <vector>
#include "datazoo_banner.hpp"

namespace {

// Drain telemetry on SIGTERM/SIGINT so a killed `mcp` server doesn't lose the
// session's tail (the library's at-exit handler discards by design). Flush is
// best-effort and bounded; we then terminate promptly.
void McpTelemetrySignalHandler(int sig) {
    erpl_adt::Telemetry::Flush();
    std::signal(sig, SIG_DFL);
    std::raise(sig);
}

// Exit codes per spec section 7.
constexpr int kExitSuccess    = 0;
constexpr int kExitConnection = 1;
constexpr int kExitPackage    = 2;
constexpr int kExitClone      = 3;
constexpr int kExitPull       = 4;
constexpr int kExitActivation = 5;
constexpr int kExitTimeout    = 10;
constexpr int kExitInternal   = 99;

bool ParseIntInRange(std::string_view raw,
                     int min_value,
                     int max_value,
                     const char* field_name,
                     int* out,
                     std::string* error) {
    if (raw.empty()) {
        if (error) {
            *error = std::string("Missing ") + field_name;
        }
        return false;
    }
    std::string s(raw);
    char* end = nullptr;
    errno = 0;
    long value = std::strtol(s.c_str(), &end, 10);
    if (end == s.c_str() || *end != '\0' || errno == ERANGE ||
        value < min_value || value > max_value) {
        if (error) {
            *error = std::string("Invalid ") + field_name + ": " + s;
        }
        return false;
    }
    if (out) {
        *out = static_cast<int>(value);
    }
    return true;
}

bool ParsePort(std::string_view raw, uint16_t* out, std::string* error) {
    int value = 0;
    if (!ParseIntInRange(raw, 1, 65535, "--port", &value, error)) {
        return false;
    }
    if (out) {
        *out = static_cast<uint16_t>(value);
    }
    return true;
}

void PrintMcpHelp(std::ostream& out) {
    out << "erpl-adt mcp - Start MCP server (JSON-RPC over stdio)\n\n";
    out << "USAGE\n";
    out << "  erpl-adt mcp [global-flags]\n\n";
    out << "GLOBAL FLAGS\n";
    out << "  --host <host>        SAP hostname (default: localhost)\n";
    out << "  --port <port>        SAP port (default: 50000)\n";
    out << "  --user <user>        SAP username (default: DEVELOPER)\n";
    out << "  --password <pass>    SAP password\n";
    out << "  --password-env <var> Read password from env var (default: SAP_PASSWORD)\n";
    out << "  --client <num>       SAP client (default: 001)\n";
    out << "  --language <iso>     SAP logon language (2-letter ISO, e.g. EN, DE; default: EN)\n";
    out << "  --https              Use HTTPS\n";
    out << "  --insecure           Skip TLS verification (with --https)\n";
    out << "  --timeout <sec>      Per-request read timeout in seconds (default: 600)\n";
    out << "  -v                   Verbose logging (INFO level)\n";
    out << "  -vv                  Debug logging (DEBUG level)\n\n";
    out << "TRANSPORT\n";
    out << "  --http               Serve JSON-RPC over HTTP at POST /mcp instead of stdio\n";
    out << "  --mcp-host <addr>    Address to bind with --http (default: 127.0.0.1)\n";
    out << "  --mcp-port <n>       Port to bind with --http (default: 8383)\n";
    out << "  --catalog-db <path>  Also expose the catalog_* tools over a catalog file. Until\n";
    out << "                       it exists (before the first sync) they report that.\n";
    out << "                       While 'catalog webui' or the desktop app holds it, the\n";
    out << "                       calls go through that server. With --tools catalog no\n";
    out << "                       SAP connection is set up.\n";
    out << "  --rfc-host <host>, --rfc-sysnr <nn>\n"
        << "                       Where bw_run_query connects by RFC (default: --host, 00).\n";
    out << "  --tools <families>   Expose only these tool families (adt, bw, catalog,\n";
    out << "                       abapgit; comma-separated). Default: all registered families\n";
    out << "  --abapgit-root <dir> Folder the abapgit_* tools may read and write; paths\n";
    out << "                       outside it (.., absolute, symlinks) are refused.\n";
    out << "                       Default: the working directory. YAML: mcp.abapgit_root\n";
    out << "  -c, --config <file>  YAML file (mcp: and http: blocks)\n\n";
    out << "HTTP ACCESS CONTROL (--http only)\n";
    out << "  --cors-origin <list> Comma-separated extra origins allowed to call /mcp.\n";
    out << "                       Same-origin, loopback and non-browser (no Origin\n";
    out << "                       header) requests are always allowed; anything else is\n";
    out << "                       refused with 403. '*' allows every origin.\n";
    out << "  --allowed-hosts <l>  Comma-separated Host header values this server answers\n";
    out << "                       to, beyond loopback, IP literals and the bound address,\n";
    out << "                       which are always allowed. A browser request for any\n";
    out << "                       other Host is refused with 403 — that is what DNS\n";
    out << "                       rebinding looks like. Non-browser clients (no Origin,\n";
    out << "                       no Sec-Fetch-*) are unaffected. '*' allows every Host.\n";
    out << "                       Also settable as ERPL_ADT_ALLOWED_HOSTS, or as\n";
    out << "                       http.allowed_hosts in a -c/--config YAML file.\n";
    out << "  --auth-token <tok>   Require 'Authorization: Bearer <tok>' on /mcp\n";
    out << "  --auth-token-env <v> Read that token from an environment variable\n";
}

// Map an Error to an exit code based on the operation field.
int ExitCodeFromError(const erpl_adt::Error& error) {
    const auto& op = error.operation;
    if (op == "ConfigLoader") {
        return kExitInternal;
    }
    if (op.find("Connect") != std::string::npos ||
        op.find("Session") != std::string::npos ||
        op.find("Discovery") != std::string::npos ||
        op.find("CSRF") != std::string::npos) {
        return kExitConnection;
    }
    if (op.find("Package") != std::string::npos) {
        return kExitPackage;
    }
    if (op.find("Clone") != std::string::npos) {
        return kExitClone;
    }
    if (op.find("Pull") != std::string::npos) {
        return kExitPull;
    }
    if (op.find("Activat") != std::string::npos) {
        return kExitActivation;
    }
    if (op.find("Timeout") != std::string::npos ||
        op.find("Poll") != std::string::npos) {
        return kExitTimeout;
    }
    return kExitInternal;
}

static std::string_view GetFirstPositionalArg(int argc, const char* const* argv) {
    for (int i = 1; i < argc; ++i) {
        std::string_view arg{argv[i]};
        if (arg == "-v" || arg == "-vv") continue;
        if (arg.substr(0, 2) == "--") {
            auto eq = arg.find('=');
            if (eq == std::string_view::npos && !erpl_adt::CommandRouter::IsBooleanFlag(arg) && i + 1 < argc &&
                std::string_view{argv[i + 1]}.substr(0, 2) != "--") {
                ++i;
            }
            continue;
        }
        return arg;
    }
    return {};
}

// Parse the subcommand from argv. Returns the subcommand and the index of the
// first non-subcommand argument (so the rest can be passed to LoadFromCli).
struct SubcommandParse {
    erpl_adt::Subcommand cmd;
    bool found_subcommand;
};

SubcommandParse ParseSubcommand(int argc, const char* const* argv) {
    if (argc < 2) {
        return {erpl_adt::Subcommand::Deploy, false};
    }
    std::string_view arg1{argv[1]};
    if (arg1 == "deploy") {
        return {erpl_adt::Subcommand::Deploy, true};
    }
    if (arg1 == "status") {
        return {erpl_adt::Subcommand::Status, true};
    }
    if (arg1 == "pull") {
        return {erpl_adt::Subcommand::Pull, true};
    }
    if (arg1 == "activate") {
        return {erpl_adt::Subcommand::Activate, true};
    }
    if (arg1 == "discover") {
        return {erpl_adt::Subcommand::Discover, true};
    }
    // Not a subcommand — treat as flag/arg for the default "deploy" command.
    return {erpl_adt::Subcommand::Deploy, false};
}

// Resolve color mode for help output (stdout-based, before logger init).
bool ResolveColorForHelp(int argc, const char* const* argv) {
    bool force_color = false;
    bool force_no_color = false;
    for (int i = 1; i < argc; ++i) {
        auto arg = std::string_view{argv[i]};
        if (arg == "--color" || arg == "--color=true") force_color = true;
        if (arg == "--no-color" || arg == "--color=false") force_no_color = true;
    }
    if (erpl_adt::NoColorEnvSet()) force_no_color = true;
    return !force_no_color && (force_color || erpl_adt::IsStdoutTty());
}

// Check for --version before the first positional (group) argument.
// Stops scanning at the first non-flag arg to avoid collisions with
// subcommand flags like `source read --version inactive`.
bool HandleVersionFlag(int argc, const char* const* argv) {
    for (int i = 1; i < argc; ++i) {
        auto arg = std::string_view{argv[i]};
        if (arg == "--version") {
            std::cout << "erpl-adt " << erpl_adt::kVersion << "\n";
            return true;
        }
        // Stop at first positional (non-flag) argument.
        if (!arg.empty() && arg[0] != '-') break;
    }
    return false;
}

// Check for --help/-h before the first positional (group) argument.
// Returns true if help was printed (caller should exit 0).
// If a new-style group is detected, returns false (let the router handle it).
bool HandleHelpFlag(int argc, const char* const* argv) {
    bool found_help = false;
    for (int i = 1; i < argc; ++i) {
        auto arg = std::string_view{argv[i]};
        if (arg == "--help" || arg == "-h") {
            found_help = true;
            continue;
        }
        // Skip short verbosity flags.
        if (arg == "-v" || arg == "-vv") continue;
        // Skip boolean flags that don't consume a value.
        if (arg == "--color" || arg == "--no-color" ||
            arg == "--json" || arg == "--https" || arg == "--insecure") continue;
        // Skip other flags.
        if (arg.substr(0, 2) == "--") {
            auto eq = arg.find('=');
            if (eq == std::string_view::npos && i + 1 < argc &&
                std::string_view{argv[i + 1]}.substr(0, 2) != "--") {
                ++i; // skip flag value
            }
            continue;
        }
        // First positional arg — if it's a new-style group, let router handle help.
        if (erpl_adt::IsNewStyleCommand(argc, argv)) {
            return false;
        }
        break;
    }
    if (found_help) {
        erpl_adt::CommandRouter router;
        erpl_adt::RegisterAllCommands(router);
        erpl_adt::PrintTopLevelHelp(router, std::cout, ResolveColorForHelp(argc, argv));
        return true;
    }
    return false;
}

// Build argv without the subcommand token, so LoadFromCli sees plain flags.
std::vector<const char*> StripSubcommand(int argc, const char* const* argv,
                                         bool has_subcommand) {
    std::vector<const char*> stripped;
    stripped.push_back(argv[0]);
    for (int i = 1; i < argc; ++i) {
        if (has_subcommand && i == 1) {
            continue; // skip the subcommand token
        }
        stripped.push_back(argv[i]);
    }
    return stripped;
}

// Identity for the feedback banner and the issue-link footer on failures.
static constexpr datazoo::BannerInfo kBanner {"erpl-adt", erpl_adt::kVersion,
                                              "https://github.com/DataZooDE/erpl-adt"};

void PrintError(const erpl_adt::Error& error, bool json_output) {
    if (json_output) {
        // JSON output is parsed by other programs; appending prose to it would
        // break them. Machine consumers get the error unchanged.
        std::cerr << error.ToJson() << "\n";
    } else {
        std::cerr << "Error: " << error.ToString() << "\n";
        // Every human-readable failure names the tracker. This is the single
        // choke point all error exits funnel through, which is why the hint
        // lives here rather than at each of the ~20 return sites.
        std::cerr << datazoo::IssueHint(kBanner).substr(1) << "\n";
    }
}

void PrintResult(const erpl_adt::DeployResult& result, bool json_output,
                 bool quiet) {
    if (json_output) {
        std::cout << R"({"success":)" << (result.success ? "true" : "false");
        std::cout << R"(,"repos":[)";
        for (size_t i = 0; i < result.repo_results.size(); ++i) {
            if (i > 0) {
                std::cout << ",";
            }
            const auto& r = result.repo_results[i];
            std::cout << R"({"name":")" << r.repo_name
                      << R"(","success":)" << (r.success ? "true" : "false")
                      << R"(,"message":")" << r.message
                      << R"(","elapsed_ms":)" << r.elapsed.count()
                      << "}";
        }
        std::cout << R"(],"summary":")" << result.summary << R"("})" << "\n";
    } else if (!quiet) {
        for (const auto& r : result.repo_results) {
            const char* status = r.success ? "OK" : "FAILED";
            std::cout << "[" << status << "] " << r.repo_name
                      << " - " << r.message
                      << " (" << r.elapsed.count() << "ms)\n";
        }
        std::cout << "\n" << result.summary << "\n";
    }
}

// Find "login" or "logout" as the first positional arg, skipping flags.
std::string FindLoginLogout(int argc, const char* const* argv) {
    for (int i = 1; i < argc; ++i) {
        auto arg = std::string_view{argv[i]};
        if (arg == "-v" || arg == "-vv") {
            continue;
        }
        // Skip boolean flags that don't consume a value.
        if (arg == "--color" || arg == "--no-color" ||
            arg == "--json" || arg == "--https" || arg == "--insecure") {
            continue;
        }
        if (arg.substr(0, 2) == "--") {
            auto eq = arg.find('=');
            if (eq == std::string_view::npos && i + 1 < argc &&
                std::string_view{argv[i + 1]}.substr(0, 2) != "--") {
                ++i; // skip flag value
            }
            continue;
        }
        if (arg == "login" || arg == "logout") {
            return std::string(arg);
        }
        break; // first positional isn't login/logout
    }
    return "";
}

// Find "mcp" as the first positional arg, skipping flags.
bool FindMcpCommand(int argc, const char* const* argv) {
    for (int i = 1; i < argc; ++i) {
        auto arg = std::string_view{argv[i]};
        if (arg == "-v" || arg == "-vv") {
            continue;
        }
        // Skip boolean flags that don't consume a value.
        if (arg == "--color" || arg == "--no-color" ||
            arg == "--json" || arg == "--https" || arg == "--insecure") {
            continue;
        }
        if (arg.substr(0, 2) == "--") {
            auto eq = arg.find('=');
            if (eq == std::string_view::npos && i + 1 < argc &&
                std::string_view{argv[i + 1]}.substr(0, 2) != "--") {
                ++i; // skip flag value
            }
            continue;
        }
        return arg == "mcp";
    }
    return false;
}

// The catalog_* tools of `db`, on this process or through the one that serves
// it. A server that holds the file opens it once, for the process lifetime
// (NFR-1).
//
// Opened read-write, not read-only: catalog_annotate shares the connection, and
// DuckDB lets one process write a file. A `catalog webui` that holds it is used
// through its /mcp instead (mcp/catalog_server.hpp).
//
// `http`: whether this process is to serve over HTTP. It may only serve a
// catalog it holds itself: a second server would take over the discovery file
// and hand out the first one's token access under its own, maybe weaker, rules.
//
// A file that is not there yet (a client configured before the first sync) does
// not stop the server: each call looks for it and says how to create it.
//
// `published_db` is set to `db` when this process holds the file for as long as
// it serves, and so has to say so in the discovery file.
int AttachCatalog(erpl_adt::ToolRegistry& registry, const std::string& db, bool http,
                  std::string& published_db) {
    using namespace erpl_adt;
    const auto served_elsewhere = [db](const CatalogServerInfo& info) {
        Error error{"mcp", db, std::nullopt,
                    "The catalog is already served by process " + std::to_string(info.pid) +
                        " on " + info.Url() + "; 'mcp --http' cannot serve it a second time.",
                    std::nullopt, ErrorCategory::LockConflict};
        error.hint = "Use that server, stop it first, or run mcp without --http.";
        return error;
    };
    std::error_code ec;
    if (!std::filesystem::exists(db, ec) && !ec) {
        std::cerr << "Warning: --catalog-db: " << NoCatalogError(db).ToString() << "\n";
        // Over HTTP too the file is held only for a call (McpHttpServer runs
        // one at a time), so nothing is published.
        RegisterOnDemandCatalogTools(
            registry,
            [db, http, served_elsewhere](bool read_only) {
                auto access = OpenCatalogAccess(db, read_only);
                if (http && access.IsOk() && access.Value().remote) {
                    return Result<CatalogAccess, Error>::Err(
                        served_elsewhere(access.Value().remote->info()));
                }
                return access;
            },
            "mcp");
        return kExitSuccess;
    }
    auto access = OpenCatalogAccess(db, /*read_only=*/false);
    if (access.IsErr()) {
        std::cerr << "Error: --catalog-db: " << access.Error().ToString() << "\n";
        return access.Error().ExitCode();
    }
    if (access.Value().remote) {
        const auto& info = access.Value().remote->info();
        if (http) {
            const auto error = served_elsewhere(info);
            std::cerr << "Error: " << error.ToString() << "\n";
            return error.ExitCode();
        }
        std::cerr << "The catalog is served by process " << info.pid << " on " << info.Url()
                  << "; the catalog tools go through it.\n";
    }
    if (http) {
        // Served from here: held for as long as the server runs.
        RegisterCatalogStoreTools(registry, access.Value().store, nullptr, "mcp");
        published_db = db;
    } else {
        // Closed again at once: a stdio server holds the file only for a call.
        std::move(access).Value().store.reset();
        RegisterOnDemandCatalogTools(
            registry, [db](bool read_only) { return OpenCatalogAccess(db, read_only); }, "mcp");
    }
    return kExitSuccess;
}

std::vector<std::string> SplitFamilies(const std::string& list) {
    std::vector<std::string> families;
    std::string current;
    for (char c : list + ",") {
        if (c != ',' && c != ' ') {
            current.push_back(c);
        } else if (!current.empty()) {
            families.push_back(current);
            current.clear();
        }
    }
    return families;
}

// Applies --tools and serves the registry until the client goes away.
// `held_db`: the catalog file this process holds, empty for none.
int ServeMcp(const std::map<std::string, std::string>& flags,
             erpl_adt::ToolRegistry registry, const std::string& held_db) {
    using namespace erpl_adt;
    const auto get = [&](const std::string& key, const std::string& def = "") {
        auto it = flags.find(key);
        return (it != flags.end()) ? it->second : def;
    };

    // --tools: expose only the named families. 77 tools is a large slice of an
    // agent's prompt and most sessions use one family; an ABAP developer
    // rarely needs the 40+ bw_* tools. The set is fixed for the process, the
    // same for every connection to it, which is what MCP requires.
    if (!get("tools").empty()) {
        static const std::vector<std::string> kKnownFamilies = {"adt", "bw",
                                                                 "catalog", "abapgit"};
        const auto families = SplitFamilies(get("tools"));

        for (const auto& family : families) {
            if (std::find(kKnownFamilies.begin(), kKnownFamilies.end(), family) ==
                kKnownFamilies.end()) {
                std::cerr << "Error: --tools: unknown family '" << family
                          << "'. Known families: adt, bw, catalog, abapgit.\n";
                return kExitInternal;
            }
        }
        const auto removed = registry.RetainFamilies(families);
        std::cerr << "Exposing " << registry.Tools().size() << " tools ("
                  << removed << " hidden by --tools)\n";
    }

    const bool http_transport = get("http") == "true";

    // Flush on SIGTERM/SIGINT — a long-lived server must explicitly drain.
    std::signal(SIGTERM, McpTelemetrySignalHandler);
    std::signal(SIGINT, McpTelemetrySignalHandler);

    if (http_transport) {
        uint16_t mcp_port = 8383;
        if (!get("mcp-port").empty()) {
            std::string port_parse_error;
            if (!ParsePort(get("mcp-port"), &mcp_port, &port_parse_error)) {
                std::cerr << "Error: --mcp-port: " << port_parse_error << "\n";
                return kExitInternal;
            }
        }
        auto mcp_host = get("mcp-host", "127.0.0.1");

        HttpSecurityFlagValues security_flags;
        security_flags.cors_origin = get("cors-origin");
        security_flags.allowed_hosts = get("allowed-hosts");
        security_flags.auth_token = get("auth-token");
        security_flags.auth_token_env = get("auth-token-env");
        security_flags.has_auth_token = flags.count("auth-token") != 0;
        security_flags.has_auth_token_env = flags.count("auth-token-env") != 0;
        security_flags.config_path = get("config");
        security_flags.bind_host = mcp_host;
        auto security = ResolveHttpSecurityFromCli(security_flags, std::cerr);
        if (!security.has_value()) {
            return kExitInternal;
        }

        // server_started { transport, tool_count }: same tool contract as
        // stdio (BRD.md FR-MCP-2) — a thin HTTP shim, not a second registry.
        Telemetry::ServerStarted("http", static_cast<int>(registry.Tools().size()));

        // The discovery file says who holds the catalog. With the catalog
        // tools hidden by --tools, nothing keeps it open here.
        const std::string published_db =
            registry.HasTool("catalog_search") ? held_db : std::string();
        McpHttpServer server(std::move(registry), /*serve_webui=*/false, *security);
        const auto served = ServeCatalog(
            server, mcp_host, mcp_port, published_db, security->auth_token,
            [&] {
                std::cerr << "erpl-adt MCP HTTP server listening on http://" << mcp_host << ":"
                          << mcp_port << "/mcp\n";
                PrintHttpSecurityPosture(*security, std::cerr);
            });
        if (served.IsErr()) {
            std::cerr << "Error: " << served.Error().ToString() << "\n";
            Telemetry::Flush();
            return served.Error().ExitCode();
        }
    } else {
        // server_started { transport, tool_count }: counts/kinds only. The MCP
        // server speaks JSON-RPC over stdio. One $session_id spans this whole uptime.
        Telemetry::ServerStarted("stdio", static_cast<int>(registry.Tools().size()));

        // Create and run the MCP server (blocks until EOF on stdin).
        McpServer server(std::move(registry));
        server.Run();
    }

    // Clean shutdown: drain buffered events before exit.
    Telemetry::Flush();
    return 0;
}

// MCP startup and execution share one connection-flag parser.
int HandleMcpServer(int argc, const char* const* argv) {
    using namespace erpl_adt;

    const auto flags = ParseMcpFlags(argc, argv);
    if (flags.count("help")) {
        PrintMcpHelp(std::cout);
        return 0;
    }

    auto get = [&](const std::string& key,
                    const std::string& def = "") -> std::string {
        auto it = flags.find(key);
        return (it != flags.end()) ? it->second : def;
    };

    // A misspelt flag must not start a server that lacks what it was meant to say.
    {
        std::set<std::string> known = {"http", "mcp-host", "mcp-port", "catalog-db", "tools",
                                       "abapgit-root", "cors-origin", "allowed-hosts",
                                       "auth-token", "auth-token-env",
                                       "rfc-host", "rfc-sysnr"};
        for (const auto& name : CommandRouter::GlobalFlagNames()) known.insert(name);
        for (const auto& [flag, value] : flags) {
            if (known.count(flag) == 0) {
                std::cerr << "Error: Unknown flag --" << flag
                          << " for 'mcp'. Nothing was done; see 'erpl-adt mcp --help'.\n";
                return 2;
            }
        }
    }

    // A catalog and only its tools: nothing here talks to SAP, so none is asked
    // for. This is the entry `setup mcp --catalog-db` writes.
    if (flags.count("catalog-db") != 0 && flags.count("tools") != 0 &&
        SplitFamilies(flags.at("tools")) == std::vector<std::string>{"catalog"} &&
        flags.count("host") == 0 && flags.count("profile") == 0) {
        ToolRegistry registry;
        std::string held_db;
        const int rc =
            AttachCatalog(registry, flags.at("catalog-db"), get("http") == "true", held_db);
        if (rc != kExitSuccess) return rc;
        return ServeMcp(flags, std::move(registry), held_db);
    }

    // A credential that can change while the server runs (a password variable
    // the client did not pass on, a locked or unreachable OS credential store)
    // does not stop the server: a GUI client shows an exit at startup only as
    // "server failed". The server starts without it, and each SAP tool call
    // reports it and tries again (#134). Every other error still stops it.
    auto configuration = ResolveSessionConfiguration(flags);
    std::unique_ptr<IAdtSession> session;
    const bool credential_deferred =
        configuration.IsErr() && ClassifyCredentialGap(configuration.Error()) != CredentialGap::None;
    std::function<Result<std::unique_ptr<IAdtSession>, Error>()> create_deferred;
    if (configuration.IsErr() && !credential_deferred) {
        std::cerr << "Error: " << configuration.Error().ToString() << "\n";
        return kExitInternal;
    }
    if (credential_deferred) {
        auto references = ResolveSessionConfiguration(flags, ".adt.creds",
            std::chrono::seconds(kDefaultReadTimeoutSeconds), CredentialResolution::ReferencesOnly);
        if (references.IsErr()) {
            std::cerr << "Error: " << configuration.Error().ToString() << "\n";
            return kExitInternal;
        }
        std::cerr << "Warning: " << MissingCredentialError(configuration.Error()).ToString() << "\n";
        configuration = std::move(references);
        // The destination is pinned to the one the server started with: the
        // tools were registered for it, and a profile edited meanwhile must not
        // send the first real session somewhere else.
        create_deferred = PinnedSessionFactory(configuration.Value().connection,
            [flags]() { return ResolveSessionConfiguration(flags); },
            [](const SessionConfiguration& resolved) { return CreateAdtSession(resolved); });
        session = std::make_unique<DeferredCredentialSession>(create_deferred, configuration.Value().connection.user);
    } else {
        auto created = CreateAdtSession(configuration.Value());
        if (created.IsErr()) {
            std::cerr << "Error: " << created.Error().ToString() << "\n";
            return created.Error().ExitCode();
        }
        session = std::move(created).Value();
    }

    const auto& connection = configuration.Value().connection;
    const auto sap_client = *connection.client;
    std::string parse_error;

    // Create tool registry and register all ADT tools.
    ToolRegistry registry([&session] { session->RecoverForNextOperation(); });
    RegisterAdtTools(registry, *session);
    RegisterBwRunQueryTool(registry, MakeBicsQueryRunner(RfcParametersFromFlags(flags)));

    // abapgit_* tools, confined to one folder: --abapgit-root > YAML
    // mcp.abapgit_root > the working directory.
    {
        std::string abapgit_root = get("abapgit-root");
        if (abapgit_root.empty() && !get("config").empty()) {
            auto settings = LoadMcpServerSettings(get("config"));
            if (settings.IsErr()) {
                std::cerr << "Error: --config: " << settings.Error().message << "\n";
                return kExitInternal;
            }
            abapgit_root = settings.Value().abapgit_root.value_or("");
        }
        std::error_code ec;
        AbapGitToolOptions abapgit;
        abapgit.root = abapgit_root.empty() ? std::filesystem::current_path(ec)
                                            : std::filesystem::path(abapgit_root);
        if (!std::filesystem::is_directory(abapgit.root, ec)) {
            std::cerr << "Error: --abapgit-root: not a folder: " << abapgit.root.string()
                      << "\n";
            return kExitInternal;
        }
        abapgit.make_classrun_session = [=]() -> Result<std::unique_ptr<IAdtSession>, Error> {
            if (!credential_deferred) return CreateAdtSession(configuration.Value());
            return create_deferred();
        };
        abapgit.system = ConnectionDestinationKey(configuration.Value().connection, sap_client);
        RegisterAbapGitTools(registry, *session, std::move(abapgit));
    }

    std::string held_db;
    if (!get("catalog-db").empty()) {
        const int rc =
            AttachCatalog(registry, get("catalog-db"), get("http") == "true", held_db);
        if (rc != kExitSuccess) return rc;
    }

    return ServeMcp(flags, std::move(registry), held_db);
}

} // anonymous namespace

int main(int argc, const char* argv[]) {
    using namespace erpl_adt;

    // No arguments: print top-level help.
    if (argc == 1) {
        CommandRouter router;
        RegisterAllCommands(router);
        PrintTopLevelHelp(router, std::cout, ResolveColorForHelp(argc, argv));
        return kExitSuccess;
    }

    // --version: print and exit before any parsing.
    if (HandleVersionFlag(argc, argv)) {
        return kExitSuccess;
    }

    // --help/-h: print top-level help if no new-style group is present.
    if (HandleHelpFlag(argc, argv)) {
        return kExitSuccess;
    }

    // RFC wire tracing is cached on first use. Configure explicit YAML switches
    // once, before any connection, background worker, or library initialization.
    const auto startup_tracing = LoadStartupTracing(argc, argv);
    const auto startup_arguments = CommandRouter::Parse(argc, argv);
    const bool startup_json = startup_arguments.IsOk() &&
                              startup_arguments.Value().flags.count("json") != 0 &&
                              startup_arguments.Value().flags.at("json") == "true";
    if (startup_tracing.IsErr()) {
        if (startup_arguments.IsOk() && startup_arguments.Value().group == "doctor") {
            return PrintDoctorConfigurationFailure(startup_json);
        }
        PrintError(startup_tracing.Error(), startup_json);
        return startup_tracing.Error().ExitCode();
    }
    const auto tracing_applied = ApplyStartupTracing(startup_tracing.Value());
    if (tracing_applied.IsErr()) {
        if (startup_arguments.IsOk() && startup_arguments.Value().group == "doctor") {
            return PrintDoctorConfigurationFailure(startup_json);
        }
        PrintError(tracing_applied.Error(), startup_json);
        return tracing_applied.Error().ExitCode();
    }

    // Parse verbosity and color flags.
    auto log_level = LogLevel::Warn;
    bool force_color = false;
    bool force_no_color = false;
    for (int i = 1; i < argc; ++i) {
        auto arg = std::string_view{argv[i]};
        if (arg == "-vv") { log_level = LogLevel::Debug; }
        else if (arg == "-v")  { log_level = LogLevel::Info; }
        else if (arg == "--color" || arg == "--color=true") { force_color = true; }
        else if (arg == "--no-color" || arg == "--color=false") { force_no_color = true; }
    }
    // NO_COLOR env var (https://no-color.org/).
    if (NoColorEnvSet()) { force_no_color = true; }
    bool use_color = !force_no_color && (force_color || IsStderrTty());
    const bool doctor = startup_arguments.IsOk() && startup_arguments.Value().group == "doctor";
    if (doctor && log_level < LogLevel::Warn) return PrintDoctorTracingFailure(startup_json);
    // The doctor's controlled report is its only diagnostic output. Retain the
    // default no-op logger so transport/logoff errors cannot leak raw details.
    if (!doctor) InitGlobalLogger(std::make_unique<ColorConsoleSink>(use_color), log_level);

#ifdef __APPLE__
    // Set the process Keychain policy only for native-credential consumers,
    // before background threads or any SNC provider is loaded. The factory
    // checks the live policy and reports unavailable if setup did not succeed.
    if (startup_arguments.IsOk()) {
        auto native_arguments = startup_arguments.Value();
        if (FindMcpCommand(argc, argv)) native_arguments.flags = ParseMcpFlags(argc, argv);
        if (NeedsNativeCredentialStartup(native_arguments)) {
            const auto native_runtime = ConfigureNativeCredentialRuntime();
            static_cast<void>(native_runtime);
        }
    }
#endif

    // Telemetry: initialize once, respecting --no-telemetry flag and env vars.
    // install_kind is "server" for the long-lived `mcp` subcommand, "cli"
    // otherwise. A single Flush() at exit is registered as the safety net (the
    // library's own at-exit handler discards buffered events by design).
    {
        bool no_telemetry = false;
        for (int i = 1; i < argc; ++i) {
            if (std::string_view{argv[i]} == "--no-telemetry") {
                no_telemetry = true;
                break;
            }
        }
        auto kind = FindMcpCommand(argc, argv) ? InstallKind::Server
                                               : InstallKind::Cli;
        Telemetry::Initialize(no_telemetry, kVersion, kind);
        std::atexit([] { Telemetry::Flush(); });
    }

    // Once-a-day feedback nudge. Silent unless both streams are terminals and
    // the ~/.duckdb stamp is over a day old, so piped and scripted invocations
    // -- the overwhelming majority for a CLI -- see nothing. Machine-readable
    // and quiet runs suppress it outright.
    {
        bool machine_readable = false;
        for (int i = 1; i < argc; ++i) {
            auto arg = std::string_view{argv[i]};
            if (arg == "--json" || arg == "--quiet" || arg == "-q" || arg == "--no-banner") {
                machine_readable = true;
                break;
            }
        }
        datazoo::ShowBannerStandalone(kBanner, machine_readable);
    }

    // login/logout: special top-level commands.
    auto login_cmd = FindLoginLogout(argc, argv);
    if (login_cmd == "login") {
        // Check for --help in login args.
        for (int i = 1; i < argc; ++i) {
            auto arg = std::string_view{argv[i]};
            if (arg == "--help" || arg == "-h") {
                PrintLoginHelp(std::cout, ResolveColorForHelp(argc, argv));
                return kExitSuccess;
            }
        }
        return HandleLogin(argc, argv);
    }
    if (login_cmd == "logout") {
        // Check for --help in logout args.
        for (int i = 1; i < argc; ++i) {
            auto arg = std::string_view{argv[i]};
            if (arg == "--help" || arg == "-h") {
                PrintLogoutHelp(std::cout, ResolveColorForHelp(argc, argv));
                return kExitSuccess;
            }
        }
        return HandleLogout();
    }

    // MCP server mode.
    if (FindMcpCommand(argc, argv)) {
        return HandleMcpServer(argc, argv);
    }

    // New-style commands (search, object, source, etc.) via CommandRouter.
    if (IsNewStyleCommand(argc, argv)) {
        CommandRouter router;
        RegisterAllCommands(router);
        // BW group: intercept help requests for the detailed, categorized help.
        if (IsBwHelpRequest(argc, argv)) {
            PrintBwGroupHelp(router, std::cout, ResolveColorForHelp(argc, argv));
            return kExitSuccess;
        }
        // cli_started { command, args_shape }: command is the group; args_shape
        // records WHICH flags were present, never their values. Per-capability
        // feature_used events are emitted inside the handlers themselves.
        auto parse_result = CommandRouter::Parse(argc, argv);
        std::string tel_group;
        if (parse_result.IsOk() && Telemetry::IsEnabled()) {
            const auto& cmd = parse_result.Value();
            tel_group = cmd.group;
            std::string args_shape;
            for (const auto& kv : cmd.flags) {  // std::map → keys already sorted
                if (!args_shape.empty()) args_shape += ",";
                args_shape += kv.first;
            }
            Telemetry::CliStarted(cmd.group, args_shape);
        }
        int exit_code = router.Dispatch(argc, argv);
        // Central $exception: map the enumerated exit code to an error_class so
        // every failure is captured once without touching each handler. No
        // message or identifier is ever included — only the enum.
        if (Telemetry::IsEnabled()) {
            auto ec = ErrorClassForExitCode(exit_code);
            if (!ec.empty()) Telemetry::Error(ec, /*feature=*/"");
        }
        Telemetry::Flush();
        return exit_code;
    }

    // Catch unknown command groups before falling through to the legacy deploy path.
    // e.g. "erpl-adt read-adso FOO" should error, not silently try to deploy.
    {
        auto first = GetFirstPositionalArg(argc, argv);
        static const std::set<std::string_view> kLegacySubcommands = {
            "deploy", "status", "pull", "activate", "discover"};
        if (!first.empty() && !kLegacySubcommands.count(first)) {
            const std::string message = "Unknown command '" + std::string(first) +
                "'. Run 'erpl-adt --help' to see all available command groups.";
            bool json = false;
            for (int i = 1; i < argc; ++i) json = json || std::string_view{argv[i]} == "--json";
            if (json) {
                std::cerr << nlohmann::json{{"error", {{"message", message},
                                                       {"category", "validation"},
                                                       {"exit_code", 2}}}}.dump() << "\n";
            } else {
                std::cerr << "Error: " << message << "\n";
            }
            return 2;
        }
    }

    // === Legacy deploy workflow path ===

    // Detect subcommand.
    auto [subcommand, has_subcommand] = ParseSubcommand(argc, argv);

    // Strip subcommand from argv so LoadFromCli sees only flags.
    auto stripped = StripSubcommand(argc, argv, has_subcommand);
    auto stripped_argc = static_cast<int>(stripped.size());
    auto stripped_argv = stripped.data();

    // Step 1-2: Parse CLI args (handles --help internally via argparse).
    auto cli_result = LoadFromCli(stripped_argc, stripped_argv);
    if (cli_result.IsErr()) {
        PrintError(cli_result.Error(), false);
        return kExitInternal;
    }
    auto cli_config = std::move(cli_result).Value();

    // Step 3: Load YAML config if -c/--config provided, merge with CLI.
    AppConfig config;
    // Check if config file was specified by looking for -c/--config in args.
    // LoadFromCli doesn't extract the config path into AppConfig, so we
    // scan argv directly.
    std::string config_path;
    for (int i = 0; i < stripped_argc; ++i) {
        std::string_view arg{stripped_argv[i]};
        if ((arg == "-c" || arg == "--config") && i + 1 < stripped_argc) {
            config_path = stripped_argv[i + 1];
            break;
        }
        // Handle --config=path form.
        if (arg.substr(0, 9) == "--config=") {
            config_path = std::string(arg.substr(9));
            break;
        }
    }

    if (!config_path.empty()) {
        auto yaml_result = LoadFromYaml(config_path);
        if (yaml_result.IsErr()) {
            PrintError(yaml_result.Error(), cli_config.json_output);
            return kExitInternal;
        }
        config = MergeConfigs(std::move(yaml_result).Value(), cli_config);
    } else {
        config = std::move(cli_config);
    }

    // Step 4: Resolve password_env.
    auto resolved = ResolvePasswordEnv(std::move(config));
    if (resolved.IsErr()) {
        PrintError(resolved.Error(), config.json_output);
        return kExitInternal;
    }
    config = std::move(resolved).Value();

    // Step 5: Validate config.
    // For "discover" subcommand, repos are not required — relax validation.
    if (subcommand != Subcommand::Discover) {
        auto valid = ValidateConfig(config);
        if (valid.IsErr()) {
            PrintError(valid.Error(), config.json_output);
            return kExitInternal;
        }
    } else {
        // Discover omits repository validation, not authentication policy.
        const auto valid_authentication = ValidateAuthentication(config.connection);
        if (valid_authentication.IsErr()) {
            PrintError(valid_authentication.Error(), config.json_output);
            return valid_authentication.Error().ExitCode();
        }
        // Discover only needs connection info.
        if (config.connection.host.empty() && !config.connection.message_server) {
            PrintError(Error{"ConfigLoader", "", std::nullopt,
                             "Missing required field: host for discover", std::nullopt},
                       config.json_output);
            return kExitInternal;
        }
    }

    // Step 6: Sort repos by dependency order.
    if (!config.repos.empty()) {
        auto sorted = SortReposByDependency(config.repos);
        if (sorted.IsErr()) {
            PrintError(sorted.Error(), config.json_output);
            return kExitInternal;
        }
        config.repos = std::move(sorted).Value();
    }

    // Step 7: Use the same transport factory as CLI/MCP and helper sessions.
    SessionConfiguration session_configuration;
    session_configuration.connection = config.connection;
    if (!session_configuration.connection.client) {
        session_configuration.connection.client = SapClient::Create("001").Value();
    }
    session_configuration.options.read_timeout = std::chrono::seconds(config.timeout_seconds);
    auto created = CreateAdtSession(session_configuration);
    if (created.IsErr()) {
        PrintError(created.Error(), config.json_output);
        return created.Error().ExitCode();
    }
    auto session = std::move(created).Value();

    // Step 8: Create XmlCodec.
    auto codec = std::make_unique<XmlCodec>();

    // Step 9: Create DeployWorkflow and execute.
    // deploy_run { outcome, object_count_bucket, duration_ms } — bounded counts
    // only; the repo count is bucketed, never repo names/URLs.
    Telemetry::CliStarted(std::string(GetFirstPositionalArg(argc, argv)), /*args_shape=*/"");
    const auto deploy_start = std::chrono::steady_clock::now();
    auto DeployTelemetry = [&](bool ok) {
        if (!Telemetry::IsEnabled()) return;
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::steady_clock::now() - deploy_start).count();
        Telemetry::Feature(feature::kDeployRun,
            {TelemetryProp::Str("outcome", ok ? "ok" : "error"),
             TelemetryProp::Str("object_count_bucket",
                                BucketCount(static_cast<long long>(config.repos.size()))),
             TelemetryProp::Num("duration_ms", static_cast<long long>(ms))});
    };

    DeployWorkflow workflow(*session, *codec, config);
    auto result = workflow.Execute(subcommand);

    // Step 10-11: Output results and return exit code.
    if (result.IsErr()) {
        const auto& error = result.Error();
        DeployTelemetry(/*ok=*/false);
        PrintError(error, config.json_output);
        return ExitCodeFromError(error);
    }

    auto deploy_result = std::move(result).Value();
    DeployTelemetry(deploy_result.success);
    PrintResult(deploy_result, config.json_output, config.quiet);

    return deploy_result.success ? kExitSuccess : kExitInternal;
}

#include <erpl_adt/catalog/bics_runner.hpp>
#include <erpl_adt/config/connection_destination.hpp>
#include <erpl_adt/config/atomic_private_file.hpp>
#include <erpl_adt/config/file_write_lock.hpp>
#include <erpl_adt/config/session_factory.hpp>
#include <erpl_adt/config/config_loader.hpp>
#include <erpl_adt/config/authentication.hpp>
#include <erpl_adt/cli/command_executor.hpp>
#include <erpl_adt/cli/doctor.hpp>
#include <erpl_adt/cli/landscape.hpp>
#include <erpl_adt/cli/setup.hpp>
#include <erpl_adt/cli/profiles.hpp>

#include <erpl_adt/core/connection_env.hpp>
#include <erpl_adt/cli/login_wizard.hpp>
#include <erpl_adt/cli/log_commands.hpp>
#include <erpl_adt/cli/output_formatter.hpp>
#include <erpl_adt/core/ansi.hpp>
#include <erpl_adt/core/log.hpp>
#include <erpl_adt/core/telemetry.hpp>
#include <erpl_adt/core/terminal.hpp>

#include <erpl_adt/adt/activation.hpp>
#include <erpl_adt/adt/adt_session.hpp>
#include <erpl_adt/adt/bw_hcpr.hpp>
#include <erpl_adt/adt/bw_iobj.hpp>
#include <erpl_adt/adt/bw_json.hpp>
#include <erpl_adt/adt/bw_activation.hpp>
#include <erpl_adt/adt/bw_discovery.hpp>
#include <erpl_adt/adt/bw_endpoint_resolver.hpp>
#include <erpl_adt/adt/bw_jobs.hpp>
#include <erpl_adt/adt/bw_lineage.hpp>
#include <erpl_adt/adt/bw_lineage_graph.hpp>
#include <erpl_adt/adt/bw_lineage_planner.hpp>
#include <erpl_adt/adt/bw_object.hpp>
#include <erpl_adt/adt/bw_object_path.hpp>
#include <erpl_adt/adt/bw_locks.hpp>
#include <erpl_adt/adt/bw_repo_utils.hpp>
#include <erpl_adt/adt/bw_reporting.hpp>
#include <erpl_adt/adt/bw_dataflow.hpp>
#include <erpl_adt/adt/bw_query.hpp>
#include <erpl_adt/adt/bw_rsds.hpp>
#include <erpl_adt/adt/bw_search.hpp>
#include <erpl_adt/adt/bw_system.hpp>
#include <erpl_adt/adt/bw_nodes.hpp>
#include <erpl_adt/adt/bw_transport.hpp>
#include <erpl_adt/adt/bw_transport_collect.hpp>
#include <erpl_adt/adt/bw_export.hpp>
#include <erpl_adt/adt/bw_validation.hpp>
#include <erpl_adt/adt/bw_valuehelp.hpp>
#include <erpl_adt/adt/bw_xref.hpp>
#include <erpl_adt/adt/classrun.hpp>
#include <erpl_adt/adt/checks.hpp>
#include <erpl_adt/adt/catalog_build.hpp>
#include <erpl_adt/adt/catalog_export.hpp>
#include <erpl_adt/adt/catalog_overlay.hpp>
#include <erpl_adt/adt/catalog_store_export.hpp>
#include <erpl_adt/mcp/catalog_field_lineage.hpp>
#include <erpl_adt/mcp/catalog_server.hpp>
#include <erpl_adt/adt/catalog_sync.hpp>
#include <erpl_adt/mcp/catalog_tool_handlers.hpp>
#include <erpl_adt/mcp/http_security.hpp>
#include <erpl_adt/mcp/http_security_sources.hpp>
#include <erpl_adt/mcp/mcp_http_server.hpp>
#include <erpl_adt/mcp/tool_registry.hpp>
#include <erpl_adt/adt/ddic.hpp>
#include <erpl_adt/adt/preview_target.hpp>
#include <erpl_adt/mcp/data_preview_tool.hpp>
#include <erpl_adt/core/gemini_embedding_provider.hpp>
#include <erpl_adt/storage/duckdb_catalog_store.hpp>
#include <erpl_adt/adt/discovery.hpp>
#include <erpl_adt/adt/locking.hpp>
#include <erpl_adt/adt/object.hpp>
#include <erpl_adt/adt/packages.hpp>
#include <erpl_adt/adt/search.hpp>
#include <erpl_adt/adt/source.hpp>
#include <erpl_adt/adt/screen.hpp>
#include <erpl_adt/adt/service_binding.hpp>
#include <erpl_adt/adt/testing.hpp>
#include <erpl_adt/adt/transport.hpp>
#include <erpl_adt/adt/dumps.hpp>
#include <erpl_adt/adt/xml_codec.hpp>
#include <erpl_adt/workflow/lock_workflow.hpp>
#include <erpl_adt/workflow/screen_workflow.hpp>
#include <erpl_adt/workflow/abapgit_deploy.hpp>
#include <erpl_adt/app/abapgit_command.hpp>
#include <erpl_adt/workflow/classrun_helper.hpp>
#include <erpl_adt/adt/abapgit_repo.hpp>
#include <erpl_adt/adt/abapgit_xml.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <atomic>
#include <csignal>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif
#include <charconv>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <limits>
#include <set>
#include <sstream>
#include <string>
#include <thread>

#ifndef _WIN32
#include <sys/stat.h>
#include <sys/wait.h>
#endif

namespace erpl_adt {

namespace {

// ---------------------------------------------------------------------------
// Telemetry: scoped feature_used emitter.
//
// Constructed at the top of a handler; on scope exit it emits exactly one
// feature_used event carrying the elapsed duration_ms plus any bounded props
// the handler set (object_type, op, outcome, kind, buckets). Values are ALWAYS
// from a fixed enumeration (via ClassifyObjectType / BucketCount / literals) —
// never an object/package/source/transport identifier. Fires once per handler
// invocation regardless of the return path.
// ---------------------------------------------------------------------------
class FeatureTimer {
public:
    explicit FeatureTimer(const char* feature)
        : feature_(feature), start_(std::chrono::steady_clock::now()) {}

    FeatureTimer(const FeatureTimer&) = delete;
    FeatureTimer& operator=(const FeatureTimer&) = delete;

    void SetStr(const std::string& key, const std::string& val) {
        props_.push_back(TelemetryProp::Str(key, val));
    }
    void SetBool(const std::string& key, bool val) {
        props_.push_back(TelemetryProp::Bool(key, val));
    }

    ~FeatureTimer() {
        if (!Telemetry::IsEnabled()) return;
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::steady_clock::now() - start_)
                            .count();
        props_.push_back(TelemetryProp::Num("duration_ms", static_cast<long long>(ms)));
        Telemetry::Feature(feature_, std::move(props_));
    }

private:
    std::string   feature_;
    std::chrono::steady_clock::time_point start_;
    TelemetryProps props_;
};

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// Map a --section value to the ADT URI path segment used by SAP.
//
// SAP's ADT exposes the local-include source files (CCDEF/CCIMP/CCAU) at
// `/oo/classes/<n>/includes/{definitions,implementations,testclasses}`,
// NOT at `/source/<name>`. Hitting `/source/testclasses` on a class returns
// HTTP 200 with the MAIN class body — making the failure mode invisible to
// callers ("section command returned content, must be working").
//
// We keep "main" mapped to `source/main` because that *is* the correct URI
// for the main class body.
inline std::string SectionUriSegment(const std::string& section) {
    if (section == "localdefinitions")    return "includes/definitions";
    if (section == "localimplementations") return "includes/implementations";
    if (section == "testclasses")          return "includes/testclasses";
    // "main" (and any future section) keep the source/ prefix.
    return "source/" + section;
}

const std::set<std::string> kNewStyleGroups = {
    "doctor", "landscape", "setup", "profile", "activate", "bw", "search", "object", "source", "test", "check",
    "transport", "ddic", "package", "discover", "catalog", "screen", "abapgit", "dump",
    "log", "service", "data"};

constexpr const char* kCredsFile = ".adt.creds";

struct SavedCredentials {
    std::optional<KerberosServicePrincipal> kerberos_principal;
    std::optional<MessageServerRoute> message_server;
    std::string client_certificate_thumbprint;
    std::string sysnr;
    std::string snc_partner;
    std::string snc_name;
    std::string snc_qop;

    std::string auth = "basic";
    std::string client_certificate;
    std::string client_key;
    std::string ca_certificate;
    std::string host;
    uint16_t port = 50000;
    std::string user;
    std::string password;
    std::string client;
    bool use_https = false;
    bool insecure = false;
    std::string language;  // SAP logon language (ISO, e.g. "EN"); empty = default
};

bool CanWriteLegacyCredentials() {
    std::error_code error;
    const bool exists = std::filesystem::exists(kCredsFile, error);
    if (error) return false;
    if (!exists) return true;
    std::ifstream file(kCredsFile);
    if (!file) return false;
    const auto document = nlohmann::json::parse(file, nullptr, false);
    if (document.is_object()) {
        for (const auto* field : {"proxy_mode", "proxy_url", "proxy_bypass", "proxy_pac_url", "proxy_user", "proxy_password_env"})
            if (document.contains(field)) return false;
    }
    return document.is_object() && !document.contains("schema_version") &&
           !document.contains("profile_reference");
}

Result<void, std::string> SaveCredentials(const SavedCredentials& creds) {
    using Saved = Result<void, std::string>;
    const auto lock = AcquireFileWriteLock(kCredsFile);
    if (lock.IsErr()) return Saved::Err(lock.Error());
    if (!CanWriteLegacyCredentials()) return Saved::Err(
        ".adt.creds contains a migrated reference, proxy settings, or cannot be read; login did not overwrite it. "
        "Use profile commands or logout to remove the local reference first.");
    nlohmann::json j;
    j["host"] = creds.host;
    if (creds.message_server) {
        j.erase("host");
        j["message_server_host"] = creds.message_server->Host();
        j["message_server_service"] = std::to_string(creds.message_server->Port());
        j["system_id"] = creds.message_server->SystemId();
        j["logon_group"] = creds.message_server->LogonGroup();
    }
    j["port"] = creds.port;
    j["user"] = creds.user;
    if (creds.auth == "basic") j["password"] = creds.password;
    j["auth"] = creds.auth;
    if (creds.kerberos_principal) j["kerberos_principal"] = creds.kerberos_principal->Value();
    if (!creds.client_certificate_thumbprint.empty()) j["client_certificate_thumbprint"] = creds.client_certificate_thumbprint;
    if (!creds.sysnr.empty()) j["sysnr"] = creds.sysnr;
    if (!creds.snc_partner.empty()) j["snc_partner"] = creds.snc_partner;
    if (!creds.snc_name.empty()) j["snc_name"] = creds.snc_name;
    if (!creds.snc_qop.empty()) j["snc_qop"] = creds.snc_qop;

    if (!creds.client_certificate.empty()) j["client_certificate"] = creds.client_certificate;
    if (!creds.client_key.empty()) j["client_key"] = creds.client_key;
    if (!creds.ca_certificate.empty()) j["ca_certificate"] = creds.ca_certificate;
    j["client"] = creds.client;
    j["use_https"] = creds.use_https;
    j["insecure"] = creds.insecure;
    if (!creds.language.empty()) {
        j["language"] = creds.language;
    }

    const auto written = AtomicWritePrivateFile(kCredsFile, j.dump(2) + "\n");
    return written.IsOk() ? Saved::Ok() : Saved::Err(written.Error().message);
}

std::optional<SavedCredentials> LoadCredentials() {
    if (CredentialsFileHasLooseMode(kCredsFile)) {
        std::cerr << "Warning: " << kCredsFile
                  << " is readable by group or other; run "
                  << "'chmod 600 " << kCredsFile << "' to secure it.\n";
    }
    std::ifstream ifs(kCredsFile);
    if (!ifs) {
        return std::nullopt;
    }
    try {
        auto j = nlohmann::json::parse(ifs);
        SavedCredentials creds;
        creds.auth = j.value("auth", "basic");
        if (j.contains("kerberos_principal")) {
            auto principal = KerberosServicePrincipal::Create(j["kerberos_principal"].get<std::string>());
            if (principal.IsErr()) return std::nullopt;
            creds.kerberos_principal = std::move(principal).Value();
        }
        if (j.contains("message_server_host") || j.contains("message_server_service") ||
            j.contains("system_id") || j.contains("logon_group")) {
            auto route = MessageServerRoute::Create(j.value("message_server_host", ""),
                j.value("message_server_service", ""), j.value("system_id", ""), j.value("logon_group", ""));
            if (route.IsErr()) return std::nullopt;
            creds.message_server = std::move(route).Value();
        }
        creds.client_certificate_thumbprint = j.value("client_certificate_thumbprint", "");
        creds.sysnr = j.value("sysnr", "");
        creds.snc_partner = j.value("snc_partner", "");
        creds.snc_name = j.value("snc_name", "");
        creds.snc_qop = j.value("snc_qop", "");

        creds.client_certificate = j.value("client_certificate", "");
        creds.client_key = j.value("client_key", "");
        creds.ca_certificate = j.value("ca_certificate", "");
        creds.host = j.value("host", "");
        creds.port = j.value("port", static_cast<uint16_t>(50000));
        creds.user = j.value("user", "");
        creds.password = j.value("password", "");
        creds.client = j.value("client", "001");
        creds.use_https = j.value("use_https", false);
        creds.insecure = j.value("insecure", false);
        creds.language = j.value("language", "");
        return creds;
    } catch (const nlohmann::json::exception&) {
        return std::nullopt;
    }
}

bool DeleteCredentials() {
    return std::remove(kCredsFile) == 0;
}

}  // close anonymous namespace temporarily to define the exported helper.

bool CredentialsFileHasLooseMode(const std::string& path) {
#ifdef _WIN32
    (void)path;
    return false;
#else
    struct stat st;
    if (::stat(path.c_str(), &st) != 0) {
        return false;  // file doesn't exist (or unreadable) — caller decides.
    }
    // Loose if any group/other read or write bit is set. Owner-only writes
    // imply chmod 600/700 family which is fine.
    const mode_t loose_bits = S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH;
    return (st.st_mode & loose_bits) != 0;
#endif
}

namespace {  // re-open anonymous namespace for the rest of the file.

std::string GetFlag(const CommandArgs& args, const std::string& key,
                    const std::string& default_val = "") {
    auto it = args.flags.find(key);
    return (it != args.flags.end()) ? it->second : default_val;
}

bool HasFlag(const CommandArgs& args, const std::string& key) {
    return args.flags.count(key) > 0;
}

bool JsonMode(const CommandArgs& args) {
    return GetFlag(args, "json") == "true";
}

bool ColorMode(const CommandArgs& args) {
    if (JsonMode(args)) return false;
    if (GetFlag(args, "no-color") == "true") return false;
    if (NoColorEnvSet()) return false;
    if (GetFlag(args, "color") == "true") return true;
    return IsStdoutTty();
}

Error MakeValidationError(const std::string& message) {
    return Error{"Validation", "", std::nullopt, message, std::nullopt,
                 ErrorCategory::Validation};
}

Result<int, Error> ParseIntInRange(std::string_view raw,
                                   int min_value,
                                   int max_value,
                                   const std::string& field_name) {
    if (raw.empty()) {
        return Result<int, Error>::Err(
            MakeValidationError("Missing " + field_name));
    }

    std::string s(raw);
    char* end = nullptr;
    errno = 0;
    long value = std::strtol(s.c_str(), &end, 10);
    if (end == s.c_str() || *end != '\0' || errno == ERANGE ||
        value < min_value || value > max_value) {
        return Result<int, Error>::Err(
            MakeValidationError("Invalid " + field_name + ": " + s));
    }

    return Result<int, Error>::Ok(static_cast<int>(value));
}

Result<uint16_t, Error> ParsePort(std::string_view raw) {
    auto result = ParseIntInRange(raw, 1, 65535, "--port");
    if (result.IsErr()) {
        return Result<uint16_t, Error>::Err(std::move(result).Error());
    }
    return Result<uint16_t, Error>::Ok(
        static_cast<uint16_t>(std::move(result).Value()));
}

// Every command and helper session uses the same connection resolver/factory.
Result<std::unique_ptr<IAdtSession>, Error> CreateSession(
    const CommandArgs& args, const SessionConfiguration& configuration) {
    auto created = CreateAdtSession(configuration);
    if (created.IsErr()) return created;
    auto session = std::move(created).Value();
    const auto session_file = GetFlag(args, "session-file");
    if (!session_file.empty()) {
        std::ifstream probe(session_file);
        if (probe.good()) {
            auto loaded = session->LoadSession(session_file);
            if (loaded.IsErr()) return Result<std::unique_ptr<IAdtSession>, Error>::Err(loaded.Error());
        }
    }
    return Result<std::unique_ptr<IAdtSession>, Error>::Ok(std::move(session));
}

Result<std::unique_ptr<IAdtSession>, Error> CreateSession(const CommandArgs& args) {
    auto configuration = ResolveSessionConfiguration(args.flags);
    if (configuration.IsErr()) return Result<std::unique_ptr<IAdtSession>, Error>::Err(configuration.Error());
    return CreateSession(args, configuration.Value());
}

Result<std::unique_ptr<IAdtSession>, Error> RequireSession(
    const CommandArgs& args, OutputFormatter& fmt) {
    auto session = CreateSession(args);
    if (session.IsErr()) {
        fmt.PrintError(session.Error());
    }
    return session;
}

Result<void, Error> MaybeSaveSession(const IAdtSession& session, const CommandArgs& args) {
    const auto path = GetFlag(args, "session-file");
    if (!path.empty()) {
        return session.SaveSession(path);
    }
    return Result<void, Error>::Ok();
}

// Delete session file (e.g., after unlock).
void MaybeDeleteSessionFile(const CommandArgs& args) {
    auto session_file = GetFlag(args, "session-file");
    if (!session_file.empty()) {
        std::remove(session_file.c_str());
    }
}

} // anonymous namespace

// ---------------------------------------------------------------------------
// ResolveObjectInfo — resolve an object name to its search hit.
//
// A URI is returned as it is, with only `uri` set. One name can belong to
// objects of several types; the command must then not pick one (#133). Not
// counted as another object, as long as one is left (all measured on A4H):
//   - objects ADT only links to SAP GUI for (/sap/bc/adt/vit/...: a transaction
//     next to its program, a search help next to its table),
//   - the CDS entity inside its own DDL source (STOB/DO, "<ddl source>/source/main#name=..."),
//   - URIs below a prefix in `not_meant`: what the command cannot work on.
// `type` limits the search (CLAS, TABL/DT, ...).
// ---------------------------------------------------------------------------
Result<SearchResult, Error> ResolveObjectInfo(
    IAdtSession& session, const std::string& name_or_uri,
    const std::string& type,
    const std::vector<std::string>& not_meant) {
    using R = Result<SearchResult, Error>;
    if (name_or_uri.find("/sap/bc/adt/") == 0) {
        SearchResult sr;
        sr.uri = name_or_uri;
        return R::Ok(std::move(sr));
    }

    SearchOptions opts;
    opts.query = name_or_uri;
    opts.max_results = 1000;
    if (!type.empty()) opts.object_type = type;
    auto result = SearchObjects(session, opts);
    if (result.IsErr()) {
        return R::Err(std::move(result).Error());
    }
    const auto& items = result.Value();

    const auto upper = [](std::string text) {
        std::transform(text.begin(), text.end(), text.begin(),
                       [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
        return text;
    };
    std::vector<SearchResult> matches;
    for (const auto& item : items) {
        const bool seen = std::any_of(matches.begin(), matches.end(),
                                      [&item](const auto& m) { return m.uri == item.uri; });
        if (upper(item.name) == upper(name_or_uri) && !seen) {
            matches.push_back(item);
        }
    }

    Error err;
    err.operation = "ResolveObject";
    if (items.size() >= static_cast<size_t>(opts.max_results)) {
        // SAP cuts before it sorts: an exact match, or a second one, can be missing.
        err.category = ErrorCategory::Validation;
        err.message = "Too many objects match '" + name_or_uri +
                      "' to tell which one is meant";
        err.hint = "Nothing was done. Give the URI of the object instead of the name "
                   "(source read, edit and write also take --type).";
        return R::Err(std::move(err));
    }
    if (matches.empty()) {
        err.category = ErrorCategory::NotFound;
        if (items.empty()) {
            err.message = "Object not found: " + name_or_uri;
            return R::Err(std::move(err));
        }
        std::string suggestions;
        for (size_t i = 0; i < items.size() && i < 5; ++i) {
            if (i > 0) suggestions += ", ";
            suggestions += items[i].name;
        }
        err.message = "No exact match for '" + name_or_uri + "'. Did you mean: " + suggestions;
        return R::Err(std::move(err));
    }

    const auto drop_below = [&matches](const std::vector<std::string>& prefixes) {
        std::vector<SearchResult> rest;
        for (const auto& m : matches) {
            if (std::none_of(prefixes.begin(), prefixes.end(),
                             [&m](const auto& prefix) { return m.uri.rfind(prefix, 0) == 0; })) {
                rest.push_back(m);
            }
        }
        if (!rest.empty()) matches = std::move(rest);
    };
    drop_below({"/sap/bc/adt/vit/"});
    drop_below(not_meant);
    const auto all = matches;
    matches.erase(std::remove_if(matches.begin(), matches.end(),
                                 [&all](const SearchResult& m) {
                                     if (m.uri.find('#') == std::string::npos) return false;
                                     const auto owner = DeriveObjectUriFromSourceUri(m.uri);
                                     return owner && std::any_of(all.begin(), all.end(),
                                                                 [&owner](const auto& other) {
                                                                     return other.uri == *owner;
                                                                 });
                                 }),
                  matches.end());

    if (matches.size() > 1) {
        err.category = ErrorCategory::Validation;
        err.message = "'" + name_or_uri + "' is the name of " + std::to_string(matches.size()) +
                      " objects:";
        for (const auto& m : matches) {
            err.message += "\n    " + m.type + " " + m.uri;
            err.candidates.push_back(m.uri);
        }
        err.hint = "Nothing was done. Give the URI of the object you mean instead of the name "
                   "(source read, edit and write also take --type).";
        return R::Err(std::move(err));
    }
    return R::Ok(std::move(matches.front()));
}

// ResolveObjectUri — the same, only the URI.
Result<std::string, Error> ResolveObjectUri(IAdtSession& session,
                                            const std::string& name_or_uri) {
    auto info = ResolveObjectInfo(session, name_or_uri);
    if (info.IsErr()) {
        return Result<std::string, Error>::Err(std::move(info).Error());
    }
    return Result<std::string, Error>::Ok(std::move(info).Value().uri);
}

namespace {

// Resolve a BW endpoint from discovery and expand its URI template.
// `rel` picks which of a type's templates to use ("self", "latest-version");
// an empty rel keeps the historical behaviour of taking the first match.
// No value: discovery did not answer or does not list the service, the caller
// uses the built-in path. An error: the system lists the service but not a
// parameter that was asked for.
Result<std::optional<std::string>, Error> ResolveBwEndpoint(
    IAdtSession& session,
    const std::string& scheme,
    const std::string& term,
    const BwTemplateParams& path_params,
    const BwTemplateParams& query_params,
    const std::string& rel = "") {
    using Endpoint = Result<std::optional<std::string>, Error>;
    const auto discovery = BwDiscover(session);
    if (discovery.IsErr()) return Endpoint::Ok(std::nullopt);
    const auto uri_template = rel.empty()
        ? BwResolveEndpoint(discovery.Value(), scheme, term)
        : BwResolveEndpointByRel(discovery.Value(), scheme, term, rel);
    if (uri_template.IsErr() || uri_template.Value().empty()) return Endpoint::Ok(std::nullopt);
    auto expanded = BwExpandUriTemplate(uri_template.Value(), path_params, query_params);
    if (expanded.IsErr()) return Endpoint::Err(std::move(expanded).Error());
    return Endpoint::Ok(std::move(expanded).Value());
}

std::string ToLowerCopy(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

// ---------------------------------------------------------------------------
// Syntax highlighting helpers
// ---------------------------------------------------------------------------

enum class SourceLanguage { Abap, Xml, Mermaid, Plain };

static std::string HighlightAbap(const std::string& src) {
    // Known ABAP keywords (uppercase for comparison).
    static const std::set<std::string> kKeywords = {
        "ABAP", "ABSTRACT", "ADD", "ALIAS", "AND", "APPEND", "AS", "ASSIGN",
        "AT", "AUTHORITY-CHECK", "BEGIN", "BREAK-POINT", "BY", "CALL",
        "CASE", "CATCH", "CHECK", "CLASS", "CLASS-DATA", "CLASS-EVENTS",
        "CLASS-METHODS", "CLEAR", "CLOSE", "COMMIT", "CONDENSE", "CONSTANTS",
        "CONTINUE", "CREATE", "DATA", "DEFAULT", "DELETE", "DESCRIBE",
        "DO", "ELSEIF", "ELSE", "ENDCASE", "ENDCLASS", "ENDDO",
        "ENDFORM", "ENDIF", "ENDINTERFACE", "ENDLOOP", "ENDMETHOD",
        "ENDMODULE", "ENDSELECT", "ENDTRY", "ENDWHILE", "ENUM",
        "EVENTS", "EXCEPTION", "EXCEPTIONS", "EXIT", "EXPORTING",
        "FIELD-SYMBOLS", "FINAL", "FIND", "FORM", "FORMAT", "FREE",
        "FROM", "FUNCTION", "GET", "GROUP", "IF", "IMPLEMENTATION",
        "IMPORTING", "IN", "INCLUDE", "INNER", "INSERT", "INTERFACE",
        "INTERFACES", "INTO", "IS", "JOIN", "LIKE", "LOCAL", "LOOP",
        "MESSAGE", "METHOD", "METHODS", "MODIFY", "MODULE", "MOVE",
        "NEW", "NOT", "OBJECT", "OF", "OFFSET", "ON", "OPTIONAL", "OR",
        "ORDER", "OTHERS", "OUTER", "PERFORM", "PRIVATE", "PROTECTED",
        "PUBLIC", "RAISE", "RAISING", "READ", "RECEIVING", "REF",
        "REFRESH", "RETURNING", "ROLLBACK", "SECTION", "SELECT",
        "SORT", "SPLIT", "STATIC", "SUPPLY", "TABLE", "TABLES", "TO",
        "TRY", "TYPE", "TYPES", "UP", "VALUE", "WHERE", "WHILE",
        "WITH", "WRITE",
    };

    using namespace erpl_adt::ansi;
    std::ostringstream out;
    std::istringstream in(src);
    std::string line;

    while (std::getline(in, line)) {
        // Full-line comment: first non-space character is '*'
        {
            size_t pos = 0;
            while (pos < line.size() && line[pos] == ' ') ++pos;
            if (pos < line.size() && line[pos] == '*') {
                out << kDim << line << kReset << '\n';
                continue;
            }
        }

        // Scan character by character.
        enum class State { Normal, InString, InComment };
        State state = State::Normal;
        std::string word;
        size_t i = 0;

        auto flush_word = [&]() {
            if (word.empty()) return;
            std::string upper = word;
            std::transform(upper.begin(), upper.end(), upper.begin(),
                           [](unsigned char c) { return std::toupper(c); });
            if (kKeywords.count(upper)) {
                out << kCyan << word << kReset;
            } else {
                out << word;
            }
            word.clear();
        };

        while (i < line.size()) {
            char c = line[i];
            if (state == State::InString) {
                out << c;
                if (c == '\'') {
                    // Check for escaped quote ('').
                    if (i + 1 < line.size() && line[i + 1] == '\'') {
                        out << '\'';
                        ++i;
                    } else {
                        out << kReset;
                        state = State::Normal;
                    }
                }
            } else if (state == State::InComment) {
                out << c;
            } else {
                // Normal state.
                if (c == '\'') {
                    flush_word();
                    out << kGreen << c;
                    state = State::InString;
                } else if (c == '"') {
                    flush_word();
                    out << kDim << c;
                    state = State::InComment;
                } else if (std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-') {
                    word += c;
                } else {
                    flush_word();
                    out << c;
                }
            }
            ++i;
        }

        if (state == State::InString) {
            flush_word();
            out << kReset;
        } else if (state == State::InComment) {
            out << kReset;
        } else {
            flush_word();
        }
        out << '\n';
    }
    return out.str();
}

static std::string HighlightXml(const std::string& src) {
    using namespace erpl_adt::ansi;
    std::ostringstream out;

    enum class State {
        Text, InComment, InTagName, InAttrName, AfterAttrName,
        InAttrValueDq, InAttrValueSq
    };
    State state = State::Text;
    size_t i = 0;

    while (i < src.size()) {
        char c = src[i];
        switch (state) {
        case State::Text:
            if (c == '<') {
                if (src.compare(i, 4, "<!--") == 0) {
                    out << kDim << "<!--";
                    i += 4;
                    state = State::InComment;
                    continue;
                }
                out << kCyan << c;
                state = State::InTagName;
            } else {
                out << c;
            }
            break;
        case State::InComment:
            out << c;
            if (c == '-' && src.compare(i, 3, "-->") == 0) {
                out << "->";
                i += 3;
                out << kReset;
                state = State::Text;
                continue;
            }
            break;
        case State::InTagName:
            if (c == '>') {
                out << c << kReset;
                state = State::Text;
            } else if (std::isspace(static_cast<unsigned char>(c))) {
                out << kReset << c;
                state = State::InAttrName;
            } else {
                out << c;
            }
            break;
        case State::InAttrName:
            if (c == '>') {
                out << kCyan << c << kReset;
                state = State::Text;
            } else if (c == '=') {
                out << kYellow << c << kReset;
                state = State::AfterAttrName;
            } else {
                out << kYellow << c;
            }
            break;
        case State::AfterAttrName:
            if (c == '"') {
                out << kGreen << c;
                state = State::InAttrValueDq;
            } else if (c == '\'') {
                out << kGreen << c;
                state = State::InAttrValueSq;
            } else if (c == '>') {
                out << kCyan << c << kReset;
                state = State::Text;
            } else {
                out << c;
            }
            break;
        case State::InAttrValueDq:
            out << c;
            if (c == '"') {
                out << kReset;
                state = State::InAttrName;
            }
            break;
        case State::InAttrValueSq:
            out << c;
            if (c == '\'') {
                out << kReset;
                state = State::InAttrName;
            }
            break;
        }
        ++i;
    }
    // Close any open escape sequence.
    if (state != State::Text) out << kReset;
    return out.str();
}

std::string HighlightSource(const std::string& src, SourceLanguage lang,
                             bool color_mode) {
    if (!color_mode) return src;
    switch (lang) {
    case SourceLanguage::Abap:    return HighlightAbap(src);
    case SourceLanguage::Xml:     return HighlightXml(src);
    case SourceLanguage::Mermaid: return src;  // No tokenizer for Mermaid — pass through.
    case SourceLanguage::Plain:   return src;
    }
    return src;
}

// ---------------------------------------------------------------------------
// --editor helpers
// ---------------------------------------------------------------------------

std::string MakeTempPath(const std::string& ext) {
    auto uid = std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count());
    return (std::filesystem::temp_directory_path()
            / ("erpl-adt-" + uid + ext)).string();
}

int LaunchEditor(const std::string& path) {
    const char* ed = std::getenv("VISUAL");
    if (!ed || !*ed) ed = std::getenv("EDITOR");
#ifdef _WIN32
    if (!ed || !*ed) ed = "notepad";
    auto cmd = "\"" + std::string(ed) + "\" \"" + path + "\"";
    int raw = std::system(cmd.c_str());
    return raw;
#else
    // Escape a path for use in a POSIX single-quoted shell argument.
    auto shell_single_quote = [](const std::string& s) {
        std::string out;
        out.reserve(s.size() + 8);
        out += '\'';
        for (char c : s) {
            if (c == '\'') out += "'\\''";
            else            out += c;
        }
        out += '\'';
        return out;
    };
    if (!ed || !*ed) ed = "vi";
    auto cmd = std::string(ed) + " " + shell_single_quote(path);
    int raw = std::system(cmd.c_str());
    if (raw == -1) return 1;           // fork/exec failure
    if (WIFEXITED(raw)) return WEXITSTATUS(raw);
    return 1;                          // killed by signal
#endif
}

BwTemplateParams BuildBwObjectPathParams(const BwReadOptions& opts) {
    BwTemplateParams params;
    params["version"] = opts.version;
    params["objectName"] = opts.object_name;
    params["objectType"] = opts.object_type;
    params["objname"] = opts.object_name;
    params["objvers"] = opts.version;
    params["objectname"] = opts.object_name;

    const auto lower = ToLowerCopy(opts.object_type);
    params["adsonm"] = opts.object_name;
    params["hcprnm"] = opts.object_name;
    params["infoobject"] = opts.object_name;
    params["trfnnm"] = opts.object_name;
    params["dtpanm"] = opts.object_name;
    params["sourcesystem"] = opts.object_name;
    params["compid"] = opts.object_name;
    params["fbpnm"] = opts.object_name;
    params["dmodnm"] = opts.object_name;
    params["segrnm"] = opts.object_name;
    params["destnm"] = opts.object_name;
    params["trcsnm"] = opts.object_name;
    params["rspcnm"] = opts.object_name;
    params["docanm"] = opts.object_name;
    params["dhdsnm"] = opts.object_name;
    params["infoprov"] = opts.object_name;
    params["datasource"] = opts.object_name;

    if (opts.source_system.has_value()) {
        params["logsys"] = *opts.source_system;
        params["logicalsystem"] = *opts.source_system;
    }

    if (lower == "rsds" && opts.source_system.has_value()) {
        params["datasource"] = opts.object_name;
    }
    return params;
}

BwContextHeaders ParseBwContextHeaders(const CommandArgs& args) {
    BwContextHeaders context;
    if (HasFlag(args, "transport-lock-holder")) {
        context.transport_lock_holder = GetFlag(args, "transport-lock-holder");
    }
    if (HasFlag(args, "foreign-objects")) {
        context.foreign_objects = GetFlag(args, "foreign-objects");
    }
    if (HasFlag(args, "foreign-object-locks")) {
        context.foreign_object_locks = GetFlag(args, "foreign-object-locks");
    }
    if (HasFlag(args, "foreign-correction-number")) {
        context.foreign_correction_number = GetFlag(args, "foreign-correction-number");
    }
    if (HasFlag(args, "foreign-package")) {
        context.foreign_package = GetFlag(args, "foreign-package");
    }
    return context;
}

// ---------------------------------------------------------------------------
// search query
// ---------------------------------------------------------------------------
int HandleSearchQuery(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kSearch);  // { object_type, duration_ms }
    ft.SetStr("object_type", ClassifyObjectType(GetFlag(args, "type")));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError("Missing search pattern. Usage: erpl-adt search <pattern> [--type=CLAS] [--max=N]"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();
    SearchOptions opts;
    opts.query = args.positional[0];
    if (HasFlag(args, "max")) {
        auto max_result = ParseIntInRange(
            GetFlag(args, "max"),
            1,
            std::numeric_limits<int>::max(),
            "--max");
        if (max_result.IsErr()) {
            fmt.PrintError(max_result.Error());
            return 2;
        }
        opts.max_results = max_result.Value();
    }
    if (HasFlag(args, "type")) {
        auto type_val = GetFlag(args, "type");
        if (type_val == "true" || type_val.empty()) {
            fmt.PrintError(MakeValidationError(
                "Missing value for --type. Usage: --type=CLAS (valid types: CLAS, PROG, INTF, TABL, FUGR, DTEL, DOMA, SHLP, MSAG, TTYP)"));
            return 2;
        }
        opts.object_type = type_val;
    }

    auto result = SearchObjects(*session, opts);
    if (result.IsErr()) {
        auto err = result.Error();
        if (err.http_status.has_value() && err.http_status.value() == 406) {
            err.hint = "Check --type value. Valid types: CLAS, PROG, INTF, TABL, FUGR, DTEL, DOMA, SHLP, MSAG, TTYP";
        }
        fmt.PrintError(err);
        return err.ExitCode();
    }

    auto items = std::move(result).Value();
    std::sort(items.begin(), items.end(), [](const auto& a, const auto& b) {
        return a.name < b.name;
    });

    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& r : items) {
            j.push_back({{"name", r.name},
                         {"type", r.type},
                         {"uri", r.uri},
                         {"description", r.description},
                         {"package", r.package_name}});
        }
        fmt.PrintJson(j.dump());
    } else {
        std::vector<std::string> headers = {"Name", "Type", "Package", "Description"};
        std::vector<std::vector<std::string>> rows;
        for (const auto& r : items) {
            rows.push_back({r.name, r.type, r.package_name, r.description});
        }
        fmt.PrintTable(headers, rows);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// object read
// ---------------------------------------------------------------------------
int HandleObjectRead(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kObjectRead);  // { object_type, duration_ms }

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError("Missing object name or URI. Usage: erpl-adt object read <name-or-uri>"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    // Accept object name or ADT URI.
    std::string resolved_uri;
    if (args.positional[0].find("/sap/bc/adt/") == 0) {
        resolved_uri = args.positional[0];
    } else {
        auto resolved = ResolveObjectUri(*session, args.positional[0]);
        if (resolved.IsErr()) {
            fmt.PrintError(resolved.Error());
            return resolved.Error().ExitCode();
        }
        resolved_uri = resolved.Value();
    }

    auto uri_result = ObjectUri::Create(resolved_uri);
    if (uri_result.IsErr()) {
        fmt.PrintError(MakeValidationError("Invalid URI: " + uri_result.Error()));
        return 2;
    }

    auto result = GetObjectStructure(*session, uri_result.Value());
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& obj = result.Value();
    ft.SetStr("object_type", ClassifyObjectType(obj.info.type));

    // Default source_uri for class types on ABAP Cloud where XML omits it
    auto source_uri = obj.info.source_uri;
    if (source_uri.empty() && obj.info.type.substr(0, 5) == "CLAS/") {
        source_uri = "source/main";
    }

    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["name"] = obj.info.name;
        j["type"] = obj.info.type;
        j["uri"] = obj.info.uri;
        j["description"] = obj.info.description;
        j["source_uri"] = source_uri;
        j["version"] = obj.info.version;
        j["responsible"] = obj.info.responsible;
        j["changed_by"] = obj.info.changed_by;
        nlohmann::json includes = nlohmann::json::array();
        for (const auto& inc : obj.includes) {
            includes.push_back({{"name", inc.name},
                                {"type", inc.type},
                                {"include_type", inc.include_type},
                                {"source_uri", inc.source_uri}});
        }
        j["includes"] = includes;
        fmt.PrintJson(j.dump());
    } else {
        std::cout << obj.info.name << " (" << obj.info.type << ")\n";
        std::cout << "  URI: " << obj.info.uri << "\n";
        std::cout << "  Description: " << obj.info.description << "\n";
        if (!source_uri.empty()) {
            std::cout << "  Source: " << source_uri << "\n";
        }
        if (!obj.includes.empty()) {
            std::cout << "  Includes:\n";
            for (const auto& inc : obj.includes) {
                std::cout << "    " << inc.include_type << ": " << inc.source_uri << "\n";
            }
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// object create
// ---------------------------------------------------------------------------
int HandleObjectCreate(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kObjectWrite);  // { object_type, op, duration_ms }
    ft.SetStr("op", "create");

    const auto obj_type = NormalizeCreateObjectType(GetFlag(args, "type"));
    ft.SetStr("object_type", ClassifyObjectType(obj_type));
    auto name = GetFlag(args, "name");
    auto package = GetFlag(args, "package");
    auto description = GetFlag(args, "description");

    if (obj_type.empty() || name.empty() || package.empty()) {
        fmt.PrintError(MakeValidationError(
            "Missing required flags. Usage: erpl-adt object create --type <type> --name <name> --package <pkg>"));
        return 2;
    }

    CreateObjectParams params;
    params.object_type = obj_type;
    params.name = name;
    params.package_name = package;
    params.description = description;
    if (HasFlag(args, "binding-type")) params.binding_type = GetFlag(args, "binding-type");
    if (HasFlag(args, "binding-version")) params.binding_version = GetFlag(args, "binding-version");
    if (HasFlag(args, "binding-category")) params.binding_category = GetFlag(args, "binding-category");
    if (HasFlag(args, "service-definition")) params.service_definition = GetFlag(args, "service-definition");
    if (HasFlag(args, "transport")) {
        params.transport_number = GetFlag(args, "transport");
    }
    if (HasFlag(args, "responsible")) {
        params.responsible = GetFlag(args, "responsible");
    }
    if (HasFlag(args, "software-component")) {
        params.software_component = GetFlag(args, "software-component");
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();
    if (!params.responsible && obj_type == "DEVC/K") params.responsible = session->LogonUserName();
    auto result = CreateObject(*session, params);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["uri"] = result.Value().Value();
        fmt.PrintJson(j.dump());
    } else {
        fmt.PrintSuccess("Created: " + result.Value().Value());
    }
    return 0;
}

// ---------------------------------------------------------------------------
// object delete
// ---------------------------------------------------------------------------
int HandleObjectDelete(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kObjectWrite);  // { object_type, op, duration_ms }
    ft.SetStr("op", "delete");

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError("Missing object URI. Usage: erpl-adt object delete <uri>"));
        return 2;
    }
    ft.SetStr("object_type", ClassifyObjectType(args.positional[0]));

    auto uri_result = ObjectUri::Create(args.positional[0]);
    if (uri_result.IsErr()) {
        fmt.PrintError(MakeValidationError("Invalid URI: " + uri_result.Error()));
        return 2;
    }

    std::optional<std::string> transport;
    if (HasFlag(args, "transport")) {
        transport = GetFlag(args, "transport");
    }

    auto handle_str = GetFlag(args, "handle");

    std::optional<LockHandle> explicit_handle;
    if (!handle_str.empty()) {
        auto handle_result = LockHandle::Create(handle_str);
        if (handle_result.IsErr()) {
            fmt.PrintError(MakeValidationError("Invalid handle: " + handle_result.Error()));
            return 2;
        }
        explicit_handle = std::move(handle_result).Value();
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    if (explicit_handle.has_value()) {
        // Explicit handle: use it directly (advanced / session-file mode).
        auto result = DeleteObject(*session, uri_result.Value(),
                                   *explicit_handle, transport);
        if (result.IsErr()) {
            fmt.PrintError(result.Error());
            return result.Error().ExitCode();
        }
    } else {
        // Auto-lock mode: lock → delete → unlock in a single session.
        auto del_result = DeleteObjectWithAutoLock(
            *session, uri_result.Value(), transport);
        if (del_result.IsErr()) {
            fmt.PrintError(del_result.Error());
            return del_result.Error().ExitCode();
        }
    }

    fmt.PrintSuccess("Deleted: " + args.positional[0]);
    return 0;
}

// ---------------------------------------------------------------------------
// screen create / read / delete
//
// ADT has no REST collection for classic Dynpro screens (confirmed against a
// live system's discovery document and a 404 probe — see adt/screen.hpp).
// The only genuine backend path is SAP's own repository function modules
// (RPY_DYNPRO_INSERT / RPY_DYNPRO_READ / RS_SCRP_DELETE), executed through a
// disposable IF_OO_ADT_CLASSRUN helper class that erpl-adt writes, activates
// and runs on demand, then deletes again. See workflow/screen_workflow.hpp.
// ---------------------------------------------------------------------------

namespace {

// Parses "--fields NAME:Text:line:col:len,NAME2:Text2:line:col:len" into
// ScreenFieldSpec entries. Returns an error string on malformed input.
Result<std::vector<ScreenFieldSpec>, std::string> ParseScreenFieldsFlag(
    const std::string& raw) {
    std::vector<ScreenFieldSpec> fields;
    if (raw.empty()) {
        return Result<std::vector<ScreenFieldSpec>, std::string>::Ok(fields);
    }

    std::stringstream entries(raw);
    std::string entry;
    while (std::getline(entries, entry, ',')) {
        std::vector<std::string> parts;
        std::stringstream field_stream(entry);
        std::string part;
        while (std::getline(field_stream, part, ':')) {
            parts.push_back(part);
        }
        if (parts.size() != 5) {
            return Result<std::vector<ScreenFieldSpec>, std::string>::Err(
                "Invalid --fields entry '" + entry +
                "'. Expected NAME:Text:line:col:len");
        }
        ScreenFieldSpec field;
        field.name = parts[0];
        field.text = parts[1];
        try {
            field.line = std::stoi(parts[2]);
            field.column = std::stoi(parts[3]);
            field.length = std::stoi(parts[4]);
        } catch (const std::exception&) {
            return Result<std::vector<ScreenFieldSpec>, std::string>::Err(
                "Invalid numeric value in --fields entry '" + entry + "'");
        }
        fields.push_back(std::move(field));
    }
    return Result<std::vector<ScreenFieldSpec>, std::string>::Ok(std::move(fields));
}

// Default helper class name derived from the target program, kept well
// within the 30-char ABAP object name limit.
std::string DefaultScreenHelperClass(const std::string& program) {
    std::string base = program;
    std::transform(base.begin(), base.end(), base.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    if (base.size() > 22) {
        base = base.substr(0, 22);
    }
    return base + "_SCRHLP";
}

Result<ScreenWorkflowTarget, std::string> ParseScreenTarget(const CommandArgs& args) {
    ScreenWorkflowTarget target;
    target.program = GetFlag(args, "program");
    target.screen = GetFlag(args, "screen");
    target.package = GetFlag(args, "package");
    if (target.program.empty() || target.screen.empty() || target.package.empty()) {
        return Result<ScreenWorkflowTarget, std::string>::Err(
            "Missing required flags: --program, --screen, --package");
    }
    target.helper_class = HasFlag(args, "helper-class")
                              ? GetFlag(args, "helper-class")
                              : DefaultScreenHelperClass(target.program);
    target.keep_helper = HasFlag(args, "keep-helper");
    return Result<ScreenWorkflowTarget, std::string>::Ok(std::move(target));
}

}  // namespace

int HandleScreenCreate(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    auto target_result = ParseScreenTarget(args);
    if (target_result.IsErr()) {
        fmt.PrintError(MakeValidationError(
            target_result.Error() +
            ". Usage: erpl-adt screen create --program <PROG> --screen <NNNN> "
            "--package <PKG> --fields NAME:Text:line:col:len[,...]"));
        return 2;
    }

    auto fields_result = ParseScreenFieldsFlag(GetFlag(args, "fields"));
    if (fields_result.IsErr()) {
        fmt.PrintError(MakeValidationError(fields_result.Error()));
        return 2;
    }
    if (fields_result.Value().empty()) {
        fmt.PrintError(MakeValidationError(
            "Missing --fields. Usage: --fields NAME:Text:line:col:len[,...]"));
        return 2;
    }

    ScreenCreateWorkflowParams params;
    params.target = target_result.Value();
    params.description = HasFlag(args, "description")
                             ? GetFlag(args, "description")
                             : "Disposable test screen (erpl-adt)";
    params.next_screen = GetFlag(args, "next-screen");
    params.lines = HasFlag(args, "lines") ? std::stoi(GetFlag(args, "lines")) : 24;
    params.columns = HasFlag(args, "columns") ? std::stoi(GetFlag(args, "columns")) : 83;
    params.fields = fields_result.Value();

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();
    // A separate, independently-authenticated session for the classrun step
    // — see workflow/screen_workflow.hpp for why reusing `session` there can
    // see a stale generated-program buffer.
    auto classrun_session_result = RequireSession(args, fmt);
    if (classrun_session_result.IsErr()) return classrun_session_result.Error().ExitCode();
    auto classrun_session = std::move(classrun_session_result).Value();

    auto result = RunScreenCreateWorkflow(*session, *classrun_session, params);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["program"] = params.target.program;
        j["screen"] = params.target.screen;
        fmt.PrintJson(j.dump());
    } else {
        fmt.PrintSuccess("Screen created: " + params.target.program + " " +
                         params.target.screen);
    }
    return 0;
}

int HandleScreenRead(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    auto target_result = ParseScreenTarget(args);
    if (target_result.IsErr()) {
        fmt.PrintError(MakeValidationError(
            target_result.Error() +
            ". Usage: erpl-adt screen read --program <PROG> --screen <NNNN> --package <PKG>"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();
    auto classrun_session_result = RequireSession(args, fmt);
    if (classrun_session_result.IsErr()) return classrun_session_result.Error().ExitCode();
    auto classrun_session = std::move(classrun_session_result).Value();

    auto result = RunScreenReadWorkflow(*session, *classrun_session, target_result.Value());
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& screen = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["program"] = screen.program;
        j["screen"] = screen.screen;
        j["lines"] = screen.lines;
        j["columns"] = screen.columns;
        nlohmann::json fields = nlohmann::json::array();
        for (const auto& field : screen.fields) {
            nlohmann::json f;
            f["name"] = field.name;
            f["line"] = field.line;
            f["column"] = field.column;
            f["length"] = field.length;
            f["input"] = field.input;
            f["output"] = field.output;
            fields.push_back(f);
        }
        j["fields"] = fields;
        fmt.PrintJson(j.dump());
    } else {
        std::ostringstream out;
        out << screen.program << " " << screen.screen << " (" << screen.lines
            << "x" << screen.columns << ")\n";
        for (const auto& field : screen.fields) {
            out << "  " << field.name << "  line=" << field.line
                << " col=" << field.column << " len=" << field.length
                << " input=" << (field.input ? "X" : "") << "\n";
        }
        fmt.PrintSuccess(out.str());
    }
    return 0;
}

int HandleScreenDelete(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    auto target_result = ParseScreenTarget(args);
    if (target_result.IsErr()) {
        fmt.PrintError(MakeValidationError(
            target_result.Error() +
            ". Usage: erpl-adt screen delete --program <PROG> --screen <NNNN> --package <PKG>"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();
    auto classrun_session_result = RequireSession(args, fmt);
    if (classrun_session_result.IsErr()) return classrun_session_result.Error().ExitCode();
    auto classrun_session = std::move(classrun_session_result).Value();

    auto result = RunScreenDeleteWorkflow(*session, *classrun_session, target_result.Value());
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    fmt.PrintSuccess("Screen deleted: " + target_result.Value().program + " " +
                     target_result.Value().screen);
    return 0;
}

// ---------------------------------------------------------------------------
// abapgit deploy / export / status / delete
//
// Classic GUI objects (dynpros, GUI status, transactions, domains, text
// pools, function modules) deployed from abapGit-serialized files. The
// logic lives in workflow/abapgit_deploy.hpp; these handlers only resolve
// the files, build the sessions and print the report.
// ---------------------------------------------------------------------------

namespace {

std::vector<std::string> SplitObjectSpecs(const std::string& csv) {
    std::vector<std::string> parts;
    std::stringstream ss(csv);
    std::string item;
    while (std::getline(ss, item, ',')) {
        auto first = item.find_first_not_of(" \t");
        if (first != std::string::npos) {
            auto last = item.find_last_not_of(" \t");
            parts.push_back(item.substr(first, last - first + 1));
        }
    }
    return parts;
}

ClassrunHelperOptions AbapGitHelperOptions(const CommandArgs& args) {
    ClassrunHelperOptions helper;
    helper.helper_class = MakeHelperClassName();
    helper.package = HasFlag(args, "helper-package") ? GetFlag(args, "helper-package") : "$TMP";
    helper.description = "Temporary erpl-adt abapgit helper (safe to delete)";
    helper.keep_helper = HasFlag(args, "keep-helper");
    return helper;
}

const char* kAbapGitUsagePath = "<path> is an abapGit repository folder (with .abapgit.xml) "
                                "or a single object file such as src/zfoo.prog.xml";

// The shared abapgit command (app/abapgit_command.hpp) behind a CLI front:
// flags -> request, two sessions, report -> stdout.
int RunAbapGitCli(AbapGitCommand command, const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    if (args.positional.empty()) {
        const std::string usage =
            command == AbapGitCommand::Export
                ? std::string("Missing <dir>. Usage: erpl-adt abapgit export <dir> --package <PKG> "
                              "[--object TYPE:NAME,...]")
                : "Missing <path>. Usage: erpl-adt abapgit " + ToString(command) +
                      " <path> --package <PKG>. " + kAbapGitUsagePath;
        fmt.PrintError(MakeValidationError(usage));
        return 2;
    }
    AbapGitRequest request;
    request.path = args.positional[0];
    request.package = GetFlag(args, "package");
    request.transport = GetFlag(args, "transport");
    request.dry_run = HasFlag(args, "dry-run");
    request.force = HasFlag(args, "force");
    request.strict = HasFlag(args, "strict");
    request.objects = SplitObjectSpecs(GetFlag(args, "object"));
    request.master_language = GetFlag(args, "master-language");
    auto prepared = PrepareAbapGitRun(command, request);
    if (prepared.IsErr()) {
        fmt.PrintError(prepared.Error());
        return prepared.Error().ExitCode();
    }
    auto run = std::move(prepared).Value();
    if (!JsonMode(args) && IsStderrTty()) {
        run.options.progress = [](const std::string& line) { std::cerr << line << std::endl; };
    }

    auto configuration = ResolveSessionConfiguration(args.flags);
    if (configuration.IsErr()) {
        fmt.PrintError(configuration.Error());
        return configuration.Error().ExitCode();
    }
    auto session = CreateSession(args, configuration.Value());
    if (session.IsErr()) {
        fmt.PrintError(session.Error());
        return session.Error().ExitCode();
    }
    // Separate session for classrun — see workflow/classrun_helper.hpp.
    auto classrun_session = CreateSession(args, configuration.Value());
    if (classrun_session.IsErr()) {
        fmt.PrintError(classrun_session.Error());
        return classrun_session.Error().ExitCode();
    }
    const auto& connection = configuration.Value().connection;
    const auto system = ConnectionDestinationKey(connection, *connection.client);
    const auto report = RunAbapGit(run, *session.Value(), *classrun_session.Value(),
                                   AbapGitHelperOptions(args), system,
                                   DeployRecordDirectory(run));
    if (fmt.IsJsonMode()) {
        fmt.PrintJson(AbapGitReportJson(run, report).dump());
    } else {
        std::cout << AbapGitReportText(run, report) << std::endl;
    }
    // The most severe object decides (see AbapGitRunReport::MostSevereError);
    // status reports refusals without failing unless --strict.
    return AbapGitExitCode(run, report);
}

}  // namespace

int HandleAbapGitDeploy(const CommandArgs& args) {
    return RunAbapGitCli(AbapGitCommand::Deploy, args);
}

int HandleAbapGitCleanup(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    int minutes = 60;
    if (HasFlag(args, "older-than")) {
        // The whole value must be a number of minutes: "10x" is a typo, not 10.
        const std::string value = GetFlag(args, "older-than");
        const auto parsed =
            std::from_chars(value.data(), value.data() + value.size(), minutes);
        if (value.empty() || parsed.ec != std::errc() ||
            parsed.ptr != value.data() + value.size() || minutes < 0) {
            fmt.PrintError(MakeValidationError("Invalid --older-than '" + value +
                                               "': expected minutes, e.g. 60"));
            return 2;
        }
    }
    auto created = CreateSession(args);
    if (created.IsErr()) {
        fmt.PrintError(created.Error());
        return created.Error().ExitCode();
    }
    auto session = std::move(created).Value();
    auto report = CleanupStaleHelpers(*session, session->LogonUserName(),
                                      std::chrono::minutes(minutes));
    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["deleted"] = report.deleted;
        j["kept"] = report.kept;
        j["failed"] = nlohmann::json::array();
        for (const auto& [name, reason] : report.failed) {
            j["failed"].push_back({{"name", name}, {"reason", reason}});
        }
        fmt.PrintJson(j.dump());
    } else {
        std::ostringstream out;
        for (const auto& n : report.deleted) {
            out << "deleted  " << n << "\n";
        }
        for (const auto& [name, reason] : report.failed) {
            out << "failed   " << name << "  " << reason << "\n";
        }
        out << report.deleted.size() << " deleted, " << report.kept.size()
            << " kept (younger than " << minutes << " min or not yours), " << report.failed.size()
            << " failed";
        std::cout << out.str() << std::endl;
    }
    return report.failed.empty() ? 0 : 6;
}

int HandleAbapGitStatus(const CommandArgs& args) {
    return RunAbapGitCli(AbapGitCommand::Status, args);
}

int HandleAbapGitDelete(const CommandArgs& args) {
    return RunAbapGitCli(AbapGitCommand::Delete, args);
}

int HandleAbapGitExport(const CommandArgs& args) {
    return RunAbapGitCli(AbapGitCommand::Export, args);
}


// ---------------------------------------------------------------------------
// object lock
// ---------------------------------------------------------------------------
int HandleObjectLock(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError("Missing object URI. Usage: erpl-adt object lock <uri>"));
        return 2;
    }
    if (GetFlag(args, "session-file").empty()) {
        auto error = MakeValidationError(
            "object lock needs --session-file: the lock ends with the session, which ends "
            "with this command, so the handle would be useless");
        error.hint = "Pass --session-file <path> and use the same file for the write and the "
                     "unlock. 'source write' and 'object delete' lock by themselves.";
        fmt.PrintError(error);
        return 2;
    }

    auto uri_result = ObjectUri::Create(args.positional[0]);
    if (uri_result.IsErr()) {
        fmt.PrintError(MakeValidationError("Invalid URI: " + uri_result.Error()));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();
    session->SetStateful(true);

    auto result = LockObject(*session, uri_result.Value());

    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto saved_session = MaybeSaveSession(*session, args);
    if (saved_session.IsErr()) {
        fmt.PrintError(saved_session.Error());
        return saved_session.Error().ExitCode();
    }

    const auto& lock = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["handle"] = lock.handle.Value();
        j["transport_number"] = lock.transport_number;
        j["transport_owner"] = lock.transport_owner;
        j["transport_text"] = lock.transport_text;
        fmt.PrintJson(j.dump());
    } else {
        std::cout << "Locked: " << args.positional[0] << "\n";
        std::cout << "  Handle: " << lock.handle.Value() << "\n";
        if (!lock.transport_number.empty()) {
            std::cout << "  Transport: " << lock.transport_number << "\n";
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// object unlock
// ---------------------------------------------------------------------------
int HandleObjectUnlock(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError("Missing object URI. Usage: erpl-adt object unlock <uri>"));
        return 2;
    }
    auto handle_str = GetFlag(args, "handle");
    if (handle_str.empty()) {
        fmt.PrintError(MakeValidationError("Missing --handle flag"));
        return 2;
    }

    auto uri_result = ObjectUri::Create(args.positional[0]);
    if (uri_result.IsErr()) {
        fmt.PrintError(MakeValidationError("Invalid URI: " + uri_result.Error()));
        return 2;
    }
    auto handle_result = LockHandle::Create(handle_str);
    if (handle_result.IsErr()) {
        fmt.PrintError(MakeValidationError("Invalid handle: " + handle_result.Error()));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();
    auto result = UnlockObject(*session, uri_result.Value(), handle_result.Value());
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    session->SetStateful(false);
    MaybeDeleteSessionFile(args);
    fmt.PrintSuccess("Unlocked: " + args.positional[0]);
    return 0;
}

// --section, if given. Without it a full source URI keeps its own section.
std::optional<std::string> SectionFlag(const CommandArgs& args) {
    if (!HasFlag(args, "section")) return std::nullopt;
    return GetFlag(args, "section", "main");
}

// ---------------------------------------------------------------------------
// source read
// ---------------------------------------------------------------------------
int HandleSourceRead(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kSourceRead);  // { object_type, duration_ms }

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError("Missing source URI or object name. Usage: erpl-adt source read <name-or-uri>"));
        return 2;
    }
    ft.SetStr("object_type", ClassifyObjectType(args.positional[0]));

    auto version     = GetFlag(args, "version", "active");
    auto section     = GetFlag(args, "section",  "main");

    static const std::vector<std::string> kValidSections = {
        "main", "localdefinitions", "localimplementations", "testclasses", "all"};
    if (std::find(kValidSections.begin(), kValidSections.end(), section) == kValidSections.end()) {
        fmt.PrintError(MakeValidationError(
            "Invalid --section value '" + section +
            "'. Valid values: main, localdefinitions, localimplementations, testclasses, all"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    auto target = ResolveSourceTarget(*session, args.positional[0], SectionFlag(args),
                                      GetFlag(args, "type"));
    if (target.IsErr()) {
        fmt.PrintError(target.Error());
        return target.Error().ExitCode();
    }
    const auto& base_uri = target.Value().object_uri;

    // --section all: read every section; a section that is not there is named
    // with the reason, in both output modes.
    static const std::vector<std::string> kAllSections = {
        "main", "localdefinitions", "localimplementations", "testclasses"};

    const bool color_mode = ColorMode(args);
    const bool editor_mode = HasFlag(args, "editor");

    if (section == "all") {
        auto main_result = ReadSource(*session, base_uri + "/source/main", version);
        if (main_result.IsErr()) {
            fmt.PrintError(main_result.Error());
            return main_result.Error().ExitCode();
        }
        const auto& main_source = main_result.Value();

        struct Section {
            std::string name;
            std::string source;
            std::string missing;  // why there is no source of its own; empty = there is
        };
        std::vector<Section> sections;
        for (const auto& sec : kAllSections) {
            if (sec == "main") continue;
            auto read = ReadSource(*session, base_uri + "/" + SectionUriSegment(sec), version);
            Section entry;
            entry.name = sec;
            if (read.IsErr()) {
                const auto& error = read.Error();
                if (error.category != ErrorCategory::NotFound) {
                    fmt.PrintError(error);
                    return error.ExitCode();
                }
                entry.missing = "SAP answered HTTP 404";
                if (error.sap_error && !error.sap_error->empty()) {
                    entry.missing += ": " + *error.sap_error;
                }
            } else if (read.Value().empty()) {
                entry.missing = "SAP returned it empty";
            } else if (read.Value() == main_source) {
                entry.missing = "SAP returned the source of main again";
            } else {
                entry.source = std::move(read).Value();
            }
            sections.push_back(std::move(entry));
        }

        if (fmt.IsJsonMode()) {
            nlohmann::json j;
            j["sections"]["main"] = main_source;
            j["unavailable"] = nlohmann::json::object();
            for (const auto& sec : sections) {
                if (sec.missing.empty()) {
                    j["sections"][sec.name] = sec.source;
                } else {
                    j["sections"][sec.name] = nullptr;
                    j["unavailable"][sec.name] = sec.missing;
                }
            }
            if (editor_mode) {
                auto tmp = MakeTempPath(".json");
                std::ofstream tf(tmp);
                tf << j.dump(2);
                tf.close();
                LaunchEditor(tmp);
                std::remove(tmp.c_str());
            } else {
                fmt.PrintJson(j.dump());
            }
        } else {
            // Collect all sections into a combined string for --editor mode.
            std::ostringstream combined;
            combined << "*--- source/main ---*\n";
            combined << main_source;
            if (!main_source.empty() && main_source.back() != '\n') combined << '\n';
            for (const auto& sec : sections) {
                combined << "\n*--- " << SectionUriSegment(sec.name) << " ---*\n";
                if (!sec.missing.empty()) {
                    std::cerr << "Note: " << SectionUriSegment(sec.name)
                              << " is not available: " << sec.missing << "\n";
                    combined << "[not available]\n";
                    continue;
                }
                combined << sec.source;
                if (sec.source.back() != '\n') combined << '\n';
            }
            if (editor_mode) {
                auto tmp = MakeTempPath(".abap");
                std::ofstream tf(tmp);
                tf << combined.str();
                tf.close();
                LaunchEditor(tmp);
                std::remove(tmp.c_str());
            } else {
                std::cout << HighlightSource(combined.str(), SourceLanguage::Abap, color_mode);
            }
        }
        return 0;
    }

    auto result = ReadSource(*session, target.Value().source_uri, version);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["source"] = result.Value();
        if (editor_mode) {
            auto tmp = MakeTempPath(".json");
            std::ofstream tf(tmp);
            tf << j.dump(2);
            tf.close();
            LaunchEditor(tmp);
            std::remove(tmp.c_str());
        } else {
            fmt.PrintJson(j.dump());
        }
    } else {
        const auto& src = result.Value();
        if (editor_mode) {
            auto tmp = MakeTempPath(".abap");
            std::ofstream tf(tmp);
            tf << src;
            tf.close();
            LaunchEditor(tmp);
            std::remove(tmp.c_str());
        } else {
            auto highlighted = HighlightSource(src, SourceLanguage::Abap, color_mode);
            std::cout << highlighted;
            if (!highlighted.empty() && highlighted.back() != '\n') {
                std::cout << '\n';
            }
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// ReportSourceWritten — the end of `source write` and `source edit`: report
// the write and, unless `activate_uri` is empty, activate that object.
// ---------------------------------------------------------------------------
int ReportSourceWritten(IAdtSession& session, const std::string& source_uri,
                        const std::string& activate_uri, OutputFormatter& fmt,
                        std::ostream& err) {
    const std::string written_message = "Source written: " + source_uri;

    // JSON mode emits one object for the whole command — the write and, with
    // --activate, its activation — so a caller parses one document from
    // stdout and finds activation errors in it rather than as text on stderr.
    nlohmann::json out;
    out["success"] = true;
    out["message"] = written_message;
    out["written"] = source_uri;

    if (!fmt.IsJsonMode()) {
        fmt.PrintSuccess(written_message);
    }
    if (activate_uri.empty()) {
        if (fmt.IsJsonMode()) fmt.PrintJson(out.dump());
        return 0;
    }

    auto act_result = ActivateObject(session, ActivationParamsFromObjectUri(activate_uri));
    if (act_result.IsErr()) {
        if (fmt.IsJsonMode()) {
            // The write happened; say so on stdout. The activation error
            // goes to stderr as structured JSON, like every error.
            out["success"] = false;
            fmt.PrintJson(out.dump());
        }
        fmt.PrintError(act_result.Error());
        return act_result.Error().ExitCode();
    }
    const auto& act = act_result.Value();
    if (fmt.IsJsonMode()) {
        out["activation"] = ActivationResultToJson(act);
        out["success"] = ActivationExitCode(act) == 0;
        fmt.PrintJson(out.dump());
        return ActivationExitCode(act);
    }
    return ReportActivationOutcome(act, fmt, activate_uri, err);
}

// ---------------------------------------------------------------------------
// source edit — CLI handler (name resolution + session creation)
// ---------------------------------------------------------------------------
int HandleSourceEdit(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Missing object name or URI. Usage: erpl-adt source edit <name-or-uri> [flags]"));
        return 2;
    }

    const auto section     = GetFlag(args, "section", "main");
    const bool activate    = HasFlag(args, "activate");
    const bool no_write    = HasFlag(args, "no-write");

    std::optional<std::string> transport;
    if (HasFlag(args, "transport")) {
        transport = GetFlag(args, "transport");
    }

    // Validate section.
    static const std::vector<std::string> kValidSections = {
        "main", "localdefinitions", "localimplementations", "testclasses"};
    if (std::find(kValidSections.begin(), kValidSections.end(), section) == kValidSections.end()) {
        fmt.PrintError(MakeValidationError(
            "Invalid --section value '" + section +
            "'. Valid values: main, localdefinitions, localimplementations, testclasses"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    auto target = ResolveSourceTarget(*session, args.positional[0], SectionFlag(args),
                                      GetFlag(args, "type"));
    if (target.IsErr()) {
        fmt.PrintError(target.Error());
        return target.Error().ExitCode();
    }

    return RunSourceEdit(*session, target.Value().source_uri, transport, activate, no_write,
                         LaunchEditor, std::cout, std::cerr, fmt.IsJsonMode());
}

// ---------------------------------------------------------------------------
// source write
// ---------------------------------------------------------------------------
int HandleSourceWrite(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kSourceWrite);  // { object_type, checked, duration_ms }
    // `checked` = a server-side activation/check was requested after the write.
    ft.SetBool("checked", HasFlag(args, "activate"));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError("Missing source URI or object name. Usage: erpl-adt source write <name-or-uri> --file <path>"));
        return 2;
    }
    ft.SetStr("object_type", ClassifyObjectType(args.positional[0]));
    auto file_path = GetFlag(args, "file");
    if (file_path.empty()) {
        fmt.PrintError(MakeValidationError("Missing --file flag"));
        return 2;
    }

    // --activate cannot work while the caller holds the lock: SAP refuses to
    // activate an object under an editing lock ("User X is currently editing
    // ..."). Rejected up front rather than after the write, which would leave
    // the source written, the object inactive and the lock still held.
    if (HasFlag(args, "activate") && !GetFlag(args, "handle").empty()) {
        fmt.PrintError(MakeValidationError(
            "--activate cannot be combined with --handle: SAP refuses to "
            "activate an object while your lock is held. Unlock first "
            "(erpl-adt object unlock <uri> --handle <handle>), then activate "
            "(erpl-adt activate <uri>). Omit --handle to let erpl-adt "
            "lock, write, unlock and activate in one step."));
        return 2;
    }

    auto section = GetFlag(args, "section", "main");
    static const std::vector<std::string> kValidWriteSections = {
        "main", "localdefinitions", "localimplementations", "testclasses"};
    if (std::find(kValidWriteSections.begin(), kValidWriteSections.end(), section) ==
        kValidWriteSections.end()) {
        fmt.PrintError(MakeValidationError(
            "Invalid --section value '" + section +
            "'. Valid values: main, localdefinitions, localimplementations, testclasses"));
        return 2;
    }

    // Read source from file.
    std::ifstream ifs(file_path);
    if (!ifs) {
        fmt.PrintError(MakeValidationError("Cannot open file: " + file_path));
        return 2;
    }
    std::string source((std::istreambuf_iterator<char>(ifs)),
                       std::istreambuf_iterator<char>());

    std::optional<std::string> transport;
    if (HasFlag(args, "transport")) {
        transport = GetFlag(args, "transport");
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    auto target = ResolveSourceTarget(*session, args.positional[0], SectionFlag(args),
                                      GetFlag(args, "type"));
    if (target.IsErr()) {
        fmt.PrintError(target.Error());
        return target.Error().ExitCode();
    }
    const auto& source_uri = target.Value().source_uri;

    // Without the object there is nothing to activate. Said before the write:
    // --optimistic needs no object URI and would skip the activation silently.
    if (HasFlag(args, "activate") && !DeriveObjectUriFromSourceUri(source_uri)) {
        fmt.PrintError(MakeValidationError(
            "--activate: cannot tell which object " + source_uri +
            " belongs to. Nothing was written. Pass the URI of the object or of its source "
            "(.../source/main), or leave out --activate."));
        return 2;
    }

    auto handle_str = GetFlag(args, "handle");

    // Derive object URI for --activate flag (needed in both paths).
    std::string obj_uri_for_activate;

    if (!handle_str.empty()) {
        // Explicit handle: use it directly (advanced / session-file mode).
        auto handle_result = LockHandle::Create(handle_str);
        if (handle_result.IsErr()) {
            fmt.PrintError(MakeValidationError("Invalid handle: " + handle_result.Error()));
            return 2;
        }
        auto result = WriteSource(*session, source_uri, source,
                                  handle_result.Value(), transport);
        if (result.IsErr()) {
            fmt.PrintError(result.Error());
            PrintTableAnnotationHintIfNeeded(result.Error(), source_uri, std::cerr);
            return result.Error().ExitCode();
        }
        const auto saved_session = MaybeSaveSession(*session, args);
        if (saved_session.IsErr()) {
            auto error = saved_session.Error();
            error.message = "Source was already written, but saving the session failed: " + error.message;
            error.hint = "Read back the source before retrying; session cleanup may have released the lock.";
            fmt.PrintError(error);
            return error.ExitCode();
        }

        // Try to derive object URI from source URI for activation.
        if (auto obj = DeriveObjectUriFromSourceUri(source_uri)) {
            obj_uri_for_activate = *obj;
        }
    } else if (HasFlag(args, "optimistic")) {
        // Optimistic mode: try lockless write first; fall back to auto-lock.
        // Intended for pre-7.51 SAP systems where stateful sessions may not
        // work, and for single-writer agent workflows where no lock is needed.
        auto opt_result = WriteSourceOptimistic(*session, source_uri, source, transport);
        if (opt_result.IsOk()) {
            if (auto obj = DeriveObjectUriFromSourceUri(source_uri)) {
                obj_uri_for_activate = *obj;
            }
        } else {
            // Lockless write rejected — fall back to full lock+write flow.
            auto write_result = WriteSourceWithAutoLock(*session, source_uri, source, transport);
            if (write_result.IsErr()) {
                fmt.PrintError(write_result.Error());
                PrintTableAnnotationHintIfNeeded(write_result.Error(), source_uri, std::cerr);
                return write_result.Error().ExitCode();
            }
            obj_uri_for_activate = std::move(write_result).Value();
        }
    } else {
        // Auto-lock mode: derive object URI, lock → write → unlock.
        auto write_result = WriteSourceWithAutoLock(
            *session, source_uri, source, transport);
        if (write_result.IsErr()) {
            fmt.PrintError(write_result.Error());
            PrintTableAnnotationHintIfNeeded(write_result.Error(), source_uri, std::cerr);
            return write_result.Error().ExitCode();
        }
        obj_uri_for_activate = std::move(write_result).Value();
    }

    return ReportSourceWritten(*session, source_uri,
                               HasFlag(args, "activate") ? obj_uri_for_activate : "", fmt,
                               std::cerr);
}

// ---------------------------------------------------------------------------
// source check
// ---------------------------------------------------------------------------
int HandleSourceCheck(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError("Missing source URI or object name. Usage: erpl-adt source check <name-or-uri>"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    // Resolve name or URI to a full source URI.
    const auto& arg = args.positional[0];
    std::string source_uri;
    if (arg.find("/sap/bc/adt/") == 0) {
        source_uri = arg;
    } else {
        auto resolved = ResolveSourceTarget(*session, arg, std::nullopt);
        if (resolved.IsErr()) {
            fmt.PrintError(resolved.Error());
            return resolved.Error().ExitCode();
        }
        source_uri = resolved.Value().source_uri;
    }

    auto result = CheckSyntax(*session, source_uri,
                              GetFlag(args, "version", "active"));
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& messages = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& m : messages) {
            j.push_back({{"type", m.type},
                         {"text", m.text},
                         {"uri", m.uri},
                         {"line", m.line},
                         {"offset", m.offset}});
        }
        fmt.PrintJson(j.dump());
    } else {
        if (messages.empty()) {
            fmt.PrintSuccess("No syntax errors");
        } else {
            std::vector<std::string> headers = {"Type", "Line", "Text"};
            std::vector<std::vector<std::string>> rows;
            for (const auto& m : messages) {
                rows.push_back({m.type, std::to_string(m.line), m.text});
            }
            fmt.PrintTable(headers, rows);
        }
    }
    return SyntaxCheckExitCode(messages);
}

} // namespace

Result<std::vector<ActivateObjectParams>, Error> ResolveActivationObjects(
    IAdtSession& session, const std::vector<std::string>& names_or_uris) {
    // Several objects go into one activation request: SAP activates some
    // only together (a function group's main program with its group), and
    // says so with a pre-audit list naming them (#82).
    std::vector<ActivateObjectParams> objects;
    for (const auto& arg : names_or_uris) {
        // A package is not activated, so its namesake is meant.
        auto info_result = ResolveObjectInfo(session, arg, "", {"/sap/bc/adt/packages/"});
        if (info_result.IsErr()) {
            return Result<std::vector<ActivateObjectParams>, Error>::Err(
                std::move(info_result).Error());
        }
        const auto& info = info_result.Value();
        // A URI resolves to the URI alone; derive type and name from it, as
        // `source write --activate` does - SAP needs them for an object
        // inside another (a function group's main program, #82).
        ActivateObjectParams params = info.type.empty()
                                          ? ActivationParamsFromObjectUri(info.uri)
                                          : ActivateObjectParams{};
        if (!info.type.empty()) {
            params.uri = info.uri;
            params.type = info.type;
            params.name = info.name;
        }
        objects.push_back(std::move(params));
    }
    return Result<std::vector<ActivateObjectParams>, Error>::Ok(std::move(objects));
}

Result<SourceTarget, Error> ResolveSourceTarget(
    IAdtSession& session, const std::string& name_or_uri,
    const std::optional<std::string>& section, const std::string& type) {
    using R = Result<SourceTarget, Error>;
    SourceTarget target;
    std::string uri = name_or_uri;
    const bool is_name = name_or_uri.find("/sap/bc/adt/") != 0;
    if (is_name) {
        // These have no source in ADT (HTTP 404 on A4H), so their namesake is meant.
        static const std::vector<std::string> kWithoutSource = {
            "/sap/bc/adt/packages/",
            "/sap/bc/adt/ddic/dataelements/",
            "/sap/bc/adt/ddic/domains/",
            "/sap/bc/adt/messageclass/",
            "/sap/bc/adt/businessservices/bindings/",
            "/sap/bc/adt/enhancements/enhsxs/",
            "/sap/bc/adt/aps/iam/auth/",
        };
        auto info = ResolveObjectInfo(session, name_or_uri, type, kWithoutSource);
        if (info.IsErr()) {
            return R::Err(std::move(info).Error());
        }
        uri = std::move(info).Value().uri;
    }
    const auto owner = DeriveObjectUriFromSourceUri(uri);
    target.object_uri = owner.value_or(uri);
    target.source_uri = owner && !is_name && !section
                            ? uri
                            : target.object_uri + "/" + SectionUriSegment(section.value_or("main"));
    return R::Ok(std::move(target));
}

namespace {

// ---------------------------------------------------------------------------
// activate run
// ---------------------------------------------------------------------------
int HandleActivateRun(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kActivate);  // { object_type, outcome, duration_ms }

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Missing object name or URI. Usage: erpl-adt activate <name-or-uri>"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    auto resolved = ResolveActivationObjects(*session, args.positional);
    if (resolved.IsErr()) {
        fmt.PrintError(resolved.Error());
        return resolved.Error().ExitCode();
    }
    const auto objects = std::move(resolved).Value();
    ft.SetStr("object_type", ClassifyObjectType(objects.front().type));

    auto result = ActivateObjects(*session, objects);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& act = result.Value();
    ft.SetStr("outcome", act.failed ? "errors" : "active");
    if (fmt.IsJsonMode()) {
        fmt.PrintJson(ActivationResultToJson(act).dump());
        return ActivationExitCode(act);
    }
    std::string label;
    for (const auto& arg : args.positional) {
        label += (label.empty() ? "" : ", ") + arg;
    }
    return ReportActivationOutcome(act, fmt, label, std::cerr);
}

// ---------------------------------------------------------------------------
// test run
// ---------------------------------------------------------------------------
int HandleTestRun(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kAbapunitRun);  // { outcome, duration_ms }

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Missing object name or URI. Usage: erpl-adt test [run] <name-or-uri>"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    auto uri_result = ResolveObjectUri(*session, args.positional[0]);
    if (uri_result.IsErr()) {
        fmt.PrintError(uri_result.Error());
        return uri_result.Error().ExitCode();
    }

    auto result = RunTests(*session, uri_result.Value());
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& tr = result.Value();
    ft.SetStr("outcome", tr.AllPassed() ? "pass" : "fail");
    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["total_methods"] = tr.TotalMethods();
        j["total_failed"] = tr.TotalFailed();
        j["total_skipped"] = tr.TotalSkipped();
        j["all_passed"] = tr.AllPassed();
        if (tr.TotalMethods() == 0 && tr.TotalSkipped() == 0 && tr.AllPassed()) {
            j["note"] = "No test methods found";
        }
        if (!tr.alerts.empty()) {
            j["alerts"] = nlohmann::json::array();
            for (const auto& a : tr.alerts) {
                j["alerts"].push_back({{"kind", a.kind},
                                       {"severity", a.severity},
                                       {"title", a.title},
                                       {"detail", a.detail}});
            }
        }
        nlohmann::json classes = nlohmann::json::array();
        for (const auto& c : tr.classes) {
            nlohmann::json class_alerts = nlohmann::json::array();
            for (const auto& a : c.alerts) {
                class_alerts.push_back({{"kind", a.kind},
                                        {"severity", a.severity},
                                        {"title", a.title},
                                        {"detail", a.detail}});
            }
            nlohmann::json methods = nlohmann::json::array();
            for (const auto& m : c.methods) {
                nlohmann::json alerts = nlohmann::json::array();
                for (const auto& a : m.alerts) {
                    alerts.push_back({{"kind", a.kind},
                                      {"severity", a.severity},
                                      {"title", a.title},
                                      {"detail", a.detail}});
                }
                methods.push_back({{"name", m.name},
                                   {"execution_time_ms", m.execution_time_ms},
                                   {"passed", m.Passed()},
                                   {"alerts", alerts}});
            }
            nlohmann::json cj = {{"name", c.name},
                                 {"uri", c.uri},
                                 {"skipped", c.Skipped()},
                                 {"methods", methods}};
            if (!class_alerts.empty()) {
                cj["alerts"] = class_alerts;
            }
            classes.push_back(cj);
        }
        j["classes"] = classes;
        fmt.PrintJson(j.dump());
    } else {
        PrintTestRun(tr, std::cout);
    }
    return TestRunExitCode(tr);
}

// ---------------------------------------------------------------------------
// object run
// ---------------------------------------------------------------------------
int HandleObjectRun(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Missing class name. Usage: erpl-adt object run <class-name-or-uri>"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    // A few seconds early: the client's clock and SAP's may differ a little.
    const auto started = DumpTime(std::chrono::system_clock::now() - std::chrono::seconds(10));
    auto result = RunClass(*session, args.positional[0]);
    if (result.IsErr()) {
        auto error = result.Error();
        // A short dump answers HTTP 500 "Application Server Error"; name the
        // dump instead of leaving the caller to guess (#89).
        if (error.http_status == 500) {
            AttachRunDump(*session, started, args.positional[0], error);
        }
        fmt.PrintError(error);
        return error.ExitCode();
    }

    const auto& cr = result.Value();
    return ReportClassRunOutcome(cr, fmt, std::cout);
}

// ---------------------------------------------------------------------------
// dump list / dump show (#89)
// ---------------------------------------------------------------------------
int HandleDumpList(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kDumpRead);
    ft.SetStr("op", "list");

    DumpListOptions options;
    options.max = 20;
    if (HasFlag(args, "max")) {
        auto max = ParseIntInRange(GetFlag(args, "max"), 1, 1000, "--max");
        if (max.IsErr()) {
            fmt.PrintError(max.Error());
            return max.Error().ExitCode();
        }
        options.max = max.Value();
    }
    // --user is the connection flag; the filter is --owner (any user without it).
    if (HasFlag(args, "owner")) options.owner = GetFlag(args, "owner");
    if (HasFlag(args, "since")) options.since = GetFlag(args, "since");

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();
    auto result = ListDumps(*session, options);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }
    const auto& dumps = result.Value();
    ft.SetStr("results", BucketCount(static_cast<long long>(dumps.size())));
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& d : dumps) j.push_back(DumpEntryToJson(d));
        fmt.PrintJson(j.dump());
        return 0;
    }
    if (dumps.empty()) {
        fmt.PrintSuccess("No runtime errors match.");
        return 0;
    }
    std::vector<std::vector<std::string>> rows;
    for (const auto& d : dumps) {
        rows.push_back({d.time, d.error, d.program, d.user, d.id});
    }
    fmt.PrintTable({"Time (UTC)", "Runtime error", "Program", "User", "Id"}, rows);
    return 0;
}

int HandleDumpShow(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kDumpRead);
    ft.SetStr("op", "show");

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Missing dump id. Usage: erpl-adt dump show <id> (ids: erpl-adt dump list)"));
        return 2;
    }
    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();
    auto result = GetDump(*session, args.positional[0], HasFlag(args, "full"));
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }
    const auto& d = result.Value();
    if (fmt.IsJsonMode()) {
        fmt.PrintJson(DumpDetailToJson(d).dump());
        return 0;
    }
    std::cout << "Runtime error  " << d.error;
    if (!d.short_text.empty()) std::cout << " - " << d.short_text;
    std::cout << "\n";
    if (!d.exception.empty()) std::cout << "Exception      " << d.exception << "\n";
    std::cout << "Program        " << d.program << "\n";
    if (!d.include.empty()) {
        std::cout << "Terminated in  " << (d.event.empty() ? "" : d.event + ", ") << "include "
                  << d.include;
        if (d.include_line) std::cout << " line " << *d.include_line;
        std::cout << "\n";
    }
    if (d.uri) {
        std::cout << "Source         " << *d.uri;
        if (d.line) std::cout << " line " << *d.line;
        std::cout << "\n";
    }
    std::cout << "User           " << d.user << "\n";
    std::cout << "Time (UTC)     " << d.time << "\n";
    if (!d.text.empty()) std::cout << "\n" << d.text << "\n";
    return 0;
}

// ---------------------------------------------------------------------------
// service publish / service unpublish (#104)
// ---------------------------------------------------------------------------
int RunServicePublishCommand(const CommandArgs& args, ServicePublishAction action) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    const char* verb = action == ServicePublishAction::Publish ? "publish" : "unpublish";

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            std::string("Missing service binding name. Usage: erpl-adt service ") + verb +
            " <binding> [--service-version 0001] [--odata v2|v4]"));
        return 2;
    }
    auto odata = ParseODataVersion(GetFlag(args, "odata", "v2"));
    if (odata.IsErr()) {
        fmt.PrintError(MakeValidationError("--odata: " + odata.Error().message));
        return 2;
    }
    const auto service_version = GetFlag(args, "service-version", "0001");
    if (service_version.empty()) {
        fmt.PrintError(MakeValidationError("--service-version must not be empty (e.g. 0001)"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();
    auto result = action == ServicePublishAction::Publish
        ? PublishServiceBinding(*session, args.positional[0], service_version, odata.Value())
        : UnpublishServiceBinding(*session, args.positional[0], service_version, odata.Value());
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }
    return ReportServicePublishOutcome(result.Value(), fmt, std::cout, std::cerr);
}

int HandleServicePublish(const CommandArgs& args) {
    return RunServicePublishCommand(args, ServicePublishAction::Publish);
}

int HandleServiceUnpublish(const CommandArgs& args) {
    return RunServicePublishCommand(args, ServicePublishAction::Unpublish);
}

// ---------------------------------------------------------------------------
// check run
// ---------------------------------------------------------------------------
int HandleCheckRun(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kAtcRun);  // { finding_count_bucket, duration_ms }

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Missing object name or URI. Usage: erpl-adt check [run] <name-or-uri>"));
        return 2;
    }

    // Empty: RunAtcCheck runs the system check variant, as Eclipse does.
    auto variant = GetFlag(args, "variant", "");
    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    auto uri_result = ResolveObjectUri(*session, args.positional[0]);
    if (uri_result.IsErr()) {
        fmt.PrintError(uri_result.Error());
        return uri_result.Error().ExitCode();
    }

    auto result = RunAtcCheck(*session, uri_result.Value(), variant);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& atc = result.Value();
    ft.SetStr("finding_count_bucket",
              BucketCount(static_cast<long long>(atc.findings.size())));
    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["worklist_id"] = atc.worklist_id;
        j["variant"] = atc.variant;
        j["error_count"] = atc.ErrorCount();
        j["warning_count"] = atc.WarningCount();
        nlohmann::json findings = nlohmann::json::array();
        for (const auto& f : atc.findings) {
            findings.push_back({{"uri", f.uri},
                                {"message", f.message},
                                {"priority", f.priority},
                                {"check_title", f.check_title},
                                {"message_title", f.message_title}});
        }
        j["findings"] = findings;
        j["checked_objects"] = atc.checked_objects;
        j["warnings"] = atc.warnings;
        fmt.PrintJson(j.dump());
    } else {
        if (atc.checked_objects == 0) {
            std::cout << "ATC Check (" << atc.variant << "): nothing was checked\n";
        } else {
            std::cout << "ATC Check (" << atc.variant << "): " << atc.ErrorCount()
                      << " errors, " << atc.WarningCount() << " warnings\n";
        }
        for (const auto& f : atc.findings) {
            auto prio = f.priority == 1 ? "ERR" : (f.priority == 2 ? "WARN" : "INFO");
            std::cout << "  [" << prio << "] " << f.message << "\n";
        }
    }
    fmt.PrintWarnings(atc.warnings);
    return AtcExitCode(atc);
}

// ---------------------------------------------------------------------------
// transport list
// ---------------------------------------------------------------------------
int HandleTransportList(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kTransportOp);  // { op, duration_ms }
    ft.SetStr("op", "list");

    // --user is the *connection* flag: passing someone else's name there
    // re-authenticates as them and answers HTTP 401, which is what
    // `transport list --user=ADMIN` used to do — the documented example could
    // never have worked. The owner filter is --owner, and it defaults to
    // whoever we are logged on as.

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();
    const auto user = HasFlag(args, "owner") ? GetFlag(args, "owner") : session->LogonUserName();
    auto result = ListTransports(*session, user);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    auto transports = std::move(result).Value();
    std::sort(transports.begin(), transports.end(), [](const auto& a, const auto& b) {
        return a.number < b.number;
    });

    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& t : transports) {
            j.push_back({{"number", t.number},
                         {"description", t.description},
                         {"owner", t.owner},
                         {"status", t.status},
                         {"target", t.target}});
        }
        fmt.PrintJson(j.dump());
    } else {
        std::vector<std::string> headers = {"Number", "Description", "Owner", "Status"};
        std::vector<std::vector<std::string>> rows;
        for (const auto& t : transports) {
            rows.push_back({t.number, t.description, t.owner, t.status});
        }
        fmt.PrintTable(headers, rows);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// transport show
// ---------------------------------------------------------------------------
namespace {


} // namespace

int HandleTransportShow(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kTransportOp);  // { op, duration_ms }
    ft.SetStr("op", "show");

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Missing transport number. Usage: erpl-adt transport show <number>"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    auto result = GetTransport(*session, args.positional[0]);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }
    const auto& tr = result.Value();

    if (fmt.IsJsonMode()) {
        fmt.PrintJson(TransportDetailToJson(tr).dump());
        return 0;
    }

    std::cout << tr.number << "  " << tr.description << "\n"
              << "  Owner: " << tr.owner << "   Status: " << tr.status;
    if (!tr.target.empty()) std::cout << "   Target: " << tr.target;
    std::cout << "\n\n";

    if (!tr.tasks.empty()) {
        std::vector<std::vector<std::string>> rows;
        for (const auto& t : tr.tasks) {
            rows.push_back({t.number, t.owner, t.status, t.type,
                            std::to_string(t.objects.size())});
        }
        fmt.PrintTable({"Task", "Owner", "Status", "Type", "Objects"}, rows);
    }

    std::vector<std::vector<std::string>> object_rows;
    for (const auto& o : tr.objects) {
        object_rows.push_back({tr.number, o.pgmid, o.type, o.name, o.lock_status});
    }
    for (const auto& t : tr.tasks) {
        for (const auto& o : t.objects) {
            object_rows.push_back({t.number, o.pgmid, o.type, o.name, o.lock_status});
        }
    }
    if (object_rows.empty()) {
        std::cout << "\nNo objects recorded.\n";
    } else {
        std::cout << "\n";
        fmt.PrintTable({"Request/Task", "PGMID", "Type", "Name", "Locked"}, object_rows);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// transport create
// ---------------------------------------------------------------------------
int HandleTransportCreate(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kTransportOp);  // { op, duration_ms }
    ft.SetStr("op", "create");

    auto desc = GetFlag(args, "desc");
    auto pkg = GetFlag(args, "package");
    if (desc.empty()) {
        fmt.PrintError(MakeValidationError("Missing --desc flag"));
        return 2;
    }
    if (pkg.empty()) {
        fmt.PrintError(MakeValidationError("Missing --package flag"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();
    auto result = CreateTransport(*session, desc, pkg);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["transport_number"] = result.Value();
        fmt.PrintJson(j.dump());
    } else {
        fmt.PrintSuccess("Created transport: " + result.Value());
    }
    return 0;
}

// ---------------------------------------------------------------------------
// transport release
// ---------------------------------------------------------------------------
int HandleTransportRelease(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kTransportOp);  // { op, duration_ms }
    ft.SetStr("op", "release");

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError("Missing transport number. Usage: erpl-adt transport release <number>"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();
    auto result = ReleaseTransport(*session, args.positional[0]);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    // The logon user's open tasks went first: SAP releases a request only
    // after its tasks.
    const auto& tasks = result.Value().released_tasks;
    if (fmt.IsJsonMode()) {
        nlohmann::json j = {{"success", true},
                            {"message", "Released transport: " + args.positional[0]},
                            {"transport_number", args.positional[0]},
                            {"released_tasks", tasks}};
        fmt.PrintJson(j.dump());
        return 0;
    }
    for (const auto& task : tasks) {
        fmt.PrintSuccess("Released task: " + task);
    }
    fmt.PrintSuccess("Released transport: " + args.positional[0]);
    return 0;
}

// ---------------------------------------------------------------------------
// ddic table
// ---------------------------------------------------------------------------
int HandleDdicTable(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kDdicRead);  // { kind, duration_ms }
    ft.SetStr("kind", "table");

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError("Missing table name. Usage: erpl-adt ddic table <name>"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    if (HasFlag(args, "raw")) {
        auto raw = GetTableRaw(*session, args.positional[0]);
        if (raw.IsErr()) {
            fmt.PrintError(raw.Error());
            return raw.Error().ExitCode();
        }
        std::cout << raw.Value();
        return 0;
    }

    const bool resolve_types = !HasFlag(args, "no-resolve-types");
    auto result = GetTableDefinition(*session, args.positional[0], resolve_types);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& table = result.Value();
    if (fmt.IsJsonMode()) {
        fmt.PrintJson(TableInfoToJson(table).dump());
    } else {
        if (!table.delivery_class.empty())
            std::cout << table.name << " [" << table.delivery_class << "] - " << table.description << "\n";
        else
            std::cout << table.name << " - " << table.description << "\n";

        // Row columns: 0=Field 1=DataElem 2=AbapType 3=Key 4=Length 5=Description 6=CheckTable
        std::vector<std::vector<std::string>> rows;
        for (const auto& f : table.fields) {
            std::string len_str;
            if (f.length.has_value()) {
                len_str = std::to_string(*f.length);
                if (f.decimals.has_value())
                    len_str += "," + std::to_string(*f.decimals);
            }
            rows.push_back({f.name, f.type, f.abap_type,
                            f.key_field ? "Y" : "", len_str,
                            f.description, f.check_table});
        }
        bool has_abap_type   = std::any_of(rows.begin(), rows.end(),
            [](const auto& r) { return !r[2].empty(); });
        bool has_length      = std::any_of(rows.begin(), rows.end(),
            [](const auto& r) { return !r[4].empty(); });
        bool has_desc        = std::any_of(rows.begin(), rows.end(),
            [](const auto& r) { return !r[5].empty(); });
        bool has_check_table = std::any_of(rows.begin(), rows.end(),
            [](const auto& r) { return !r[6].empty(); });

        std::vector<size_t> keep = {0, 1};
        if (has_abap_type)   keep.push_back(2);
        keep.push_back(3);  // Key always shown
        if (has_length)      keep.push_back(4);
        if (has_desc)        keep.push_back(5);
        if (has_check_table) keep.push_back(6);

        std::vector<std::string> all_headers = {
            "Field", "DataElem", "AbapType", "Key", "Length", "Description", "CheckTable"};
        std::vector<std::string> eff_headers;
        for (auto idx : keep) eff_headers.push_back(all_headers[idx]);
        std::vector<std::vector<std::string>> eff_rows;
        for (const auto& row : rows) {
            std::vector<std::string> r;
            for (auto idx : keep) r.push_back(row[idx]);
            eff_rows.push_back(std::move(r));
        }
        fmt.PrintTable(eff_headers, eff_rows);
        if (table.fields.empty()) {
            std::cerr << "Note: No field definitions found for " << table.name << ".\n";
        }
        fmt.PrintWarnings(DescribeTableGaps(table));
    }
    return 0;
}

// ---------------------------------------------------------------------------
// data preview
// ---------------------------------------------------------------------------
int HandleDataPreview(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    const auto fail = [&](const Error& error) {
        fmt.PrintError(error);
        return error.ExitCode();
    };

    if (args.positional.size() != 1) {
        return fail(MakeValidationError(
            "Usage: erpl-adt data preview <object-or-table> [--type <t>] [--rows <n>] "
            "[--columns a,b] [--where FIELD=VALUE ...]"));
    }
    PreviewRequest request;
    request.object = args.positional[0];
    request.type = GetFlag(args, "type");
    request.part = GetFlag(args, "part");
    if (HasFlag(args, "rows")) {
        auto rows = ParseIntInRange(GetFlag(args, "rows"), 1, kMaxPreviewRows, "--rows");
        if (rows.IsErr()) return fail(rows.Error());
        request.rows = rows.Value();
    }
    std::string name;
    for (char c : GetFlag(args, "columns") + ",") {
        if (c != ',') {
            if (c != ' ') name += c;
        } else if (!name.empty()) {
            request.columns.push_back(name);
            name.clear();
        }
    }
    if (HasFlag(args, "where")) {
        std::istringstream filters(GetFlag(args, "where"));
        std::string line;
        while (std::getline(filters, line)) {
            auto filter = ParsePreviewFilter(line);
            if (filter.IsErr()) return fail(filter.Error());
            request.where.push_back(std::move(filter).Value());
        }
    }

    // A preview is looked at while it loads: give up after a minute unless
    // --timeout says otherwise.
    auto configuration = ResolveSessionConfiguration(args.flags, kCredsFile,
                                                     std::chrono::seconds(60));
    if (configuration.IsErr()) return fail(configuration.Error());
    auto session = CreateSession(args, configuration.Value());
    if (session.IsErr()) return fail(session.Error());

    auto result = PreviewObject(*session.Value(), request);
    if (result.IsErr()) return fail(result.Error());
    auto saved = MaybeSaveSession(*session.Value(), args);
    if (saved.IsErr()) return fail(saved.Error());
    const auto& preview = result.Value();
    if (fmt.IsJsonMode()) {
        fmt.PrintJson(ObjectPreviewToJson(preview, request.rows)
                          .dump(-1, ' ', false, nlohmann::json::error_handler_t::replace));
        return 0;
    }
    std::vector<std::string> headers;
    for (const auto& column : preview.data.columns) headers.push_back(column.name);
    fmt.PrintTable(headers, preview.data.rows);
    std::cerr << preview.data.rows.size() << " rows from " << preview.data.table << " ("
              << preview.what << ")"
              << (preview.data.rows.size() >= static_cast<std::size_t>(request.rows)
                      ? "; the limit, there may be more"
                      : "")
              << "\n";
    fmt.PrintWarnings(preview.notes);
    return 0;
}

// ---------------------------------------------------------------------------
// ddic cds
// ---------------------------------------------------------------------------
int HandleDdicCds(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kDdicRead);  // { kind, duration_ms }
    ft.SetStr("kind", "cds");

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError("Missing CDS name. Usage: erpl-adt ddic cds <name>"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();
    auto result = GetCdsSource(*session, args.positional[0]);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["source"] = result.Value();
        fmt.PrintJson(j.dump());
    } else {
        std::cout << result.Value();
    }
    return 0;
}

// ---------------------------------------------------------------------------
// catalog build
// ---------------------------------------------------------------------------
// Formats a duration in seconds as "1h23m45s" (largest two non-zero units,
// dropped leading units) — used for `catalog sync`'s progress line.
std::string FormatDuration(long total_seconds) {
    if (total_seconds < 0) total_seconds = 0;
    long h = total_seconds / 3600;
    long m = (total_seconds % 3600) / 60;
    long s = total_seconds % 60;
    std::ostringstream out;
    if (h > 0) {
        out << h << "h" << m << "m";
    } else if (m > 0) {
        out << m << "m" << s << "s";
    } else {
        out << s << "s";
    }
    return out.str();
}

std::vector<std::string> SplitCommaList(const std::string& csv) {
    std::vector<std::string> parts;
    std::stringstream ss(csv);
    std::string item;
    while (std::getline(ss, item, ',')) {
        auto first = item.find_first_not_of(" \t");
        if (first == std::string::npos) continue;
        auto last = item.find_last_not_of(" \t");
        parts.push_back(item.substr(first, last - first + 1));
    }
    return parts;
}

// Parses --package/--infoarea/--sid/--max-depth into CatalogBuildOptions,
// shared by `catalog build` and `catalog export`. Returns nullopt (having
// already printed an error) on invalid input.
std::optional<CatalogBuildOptions> ParseCatalogBuildOptions(const CommandArgs& args,
                                                             OutputFormatter& fmt) {
    auto packages = SplitCommaList(GetFlag(args, "package"));
    auto infoareas = SplitCommaList(GetFlag(args, "infoarea"));
    if (packages.empty() && infoareas.empty()) {
        fmt.PrintError(MakeValidationError(
            "Missing scope. Usage: --package <pkg>[,<pkg>...] --infoarea <ia>[,<ia>...] "
            "--sid <sid>"));
        return std::nullopt;
    }
    if (!HasFlag(args, "sid") || GetFlag(args, "sid").empty()) {
        fmt.PrintError(MakeValidationError(
            "Missing --sid. Entity IDs are derived per system, so a system ID "
            "(e.g. A4H) is required."));
        return std::nullopt;
    }

    CatalogBuildOptions options;
    options.system_sid = GetFlag(args, "sid");
    options.packages = packages;
    options.infoareas = infoareas;
    if (HasFlag(args, "max-depth")) {
        auto depth_result = ParseIntInRange(
            GetFlag(args, "max-depth"), 1, std::numeric_limits<int>::max(), "--max-depth");
        if (depth_result.IsErr()) {
            fmt.PrintError(depth_result.Error());
            return std::nullopt;
        }
        options.max_depth = depth_result.Value();
    }
    options.resolve_ddic_types = HasFlag(args, "resolve-ddic-types");
    options.include_raw_source = HasFlag(args, "include-raw-source");
    options.iobj_details = !HasFlag(args, "no-iobj-details");
    options.with_routine_source = HasFlag(args, "with-routine-source");
    return options;
}

// Renders the default human-readable summary (entity/field/edge counts +
// one line per entity) — the "table" --format.
std::string RenderCatalogFeedSummary(const CatalogFeed& feed) {
    std::ostringstream out;
    out << "Entities: " << feed.entities.size() << "  Fields: " << feed.fields.size()
        << "  Edges: " << feed.edges.size() << "  Warnings: " << feed.warnings.size() << "\n";
    for (const auto& e : feed.entities) {
        out << "  [" << ToString(e.domain) << "] " << e.object_type << " " << e.technical_name
            << " (" << e.id.Value().substr(0, 12) << "...)\n";
    }
    for (const auto& w : feed.warnings) {
        out << "  warning: " << w << "\n";
    }
    return out.str();
}

int HandleCatalogBuild(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    auto options = ParseCatalogBuildOptions(args, fmt);
    if (!options) return 2;

    // Default format: "json" when the global --json flag is set (preserves
    // the pre-merge `--json catalog build` contract), "table" otherwise.
    // An explicit --format always wins.
    auto format = GetFlag(args, "format", fmt.IsJsonMode() ? "json" : "table");
    if (format != "table" && format != "json" && format != "openmetadata" && format != "mermaid") {
        fmt.PrintError(MakeValidationError(
            "Invalid --format: " + format + " (expected table|json|openmetadata|mermaid)"));
        return 2;
    }
    auto db_path = GetFlag(args, "db");
    if (db_path.empty() && HasFlag(args, "embed")) {
        fmt.PrintError(MakeValidationError("--embed requires --db <path.duckdb> (nothing to embed into)"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    auto result = CatalogBuild(*session, *options);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }
    const auto& feed = result.Value();

    // Persist first (if requested) — the persistence confirmation goes to
    // stderr so it never pollutes stdout, which carries whatever --format
    // asked for (e.g. `catalog build ... --db out.duckdb --format json | jq`
    // must see clean JSON on stdout).
    if (!db_path.empty()) {
        auto store_result = OpenCatalogForWriting(db_path);
        if (store_result.IsErr()) {
            fmt.PrintError(store_result.Error());
            return store_result.Error().ExitCode();
        }
        auto store = std::move(store_result).Value();

        auto write_result = store->WriteFeed(feed);
        if (write_result.IsErr()) {
            fmt.PrintError(write_result.Error());
            return write_result.Error().ExitCode();
        }

        int embedded_count = 0;
        std::vector<std::string> embed_warnings;
        if (HasFlag(args, "embed")) {
            auto provider = GeminiEmbeddingProvider::CreateFromEnv();
            if (provider.IsErr()) {
                fmt.PrintError(MakeValidationError("--embed requires " + provider.Error()));
                return 2;
            }
            for (const auto& e : feed.entities) {
                // Embedding source text: curated definition first (falls back
                // to the technical name when uncurated) — this is what lets
                // "procurement value" match 0PUR_VALUE even before a steward
                // has written a definition.
                std::string text = e.display_name.empty() ? e.technical_name : e.display_name;
                if (e.biz_definition.has_value() && !e.biz_definition->empty()) {
                    text += " " + *e.biz_definition;
                }
                auto embedding = provider.Value()->EmbedText(text);
                if (embedding.IsErr()) {
                    embed_warnings.push_back(e.technical_name + ": " + embedding.Error().ToString());
                    continue;
                }
                auto write_embed =
                    store->WriteEmbedding(e.id, embedding.Value(), provider.Value()->ModelName());
                if (write_embed.IsErr()) {
                    embed_warnings.push_back(e.technical_name + ": " + write_embed.Error().ToString());
                    continue;
                }
                ++embedded_count;
            }
        }

        std::cerr << "Wrote " << feed.entities.size() << " entities, " << feed.fields.size()
                  << " fields, " << feed.edges.size() << " edges to " << db_path << "\n";
        if (HasFlag(args, "embed")) {
            std::cerr << "Embedded " << embedded_count << " entities ("
                      << embed_warnings.size() << " failed)\n";
            for (const auto& w : embed_warnings) std::cerr << "  embed warning: " << w << "\n";
        }
    }

    // Render per --format.
    if (format == "table") {
        std::cout << RenderCatalogFeedSummary(feed);
        return 0;
    }
    std::string rendered;
    if (format == "openmetadata") {
        rendered = RenderCatalogFeedOpenMetadataJson(
            feed, GetFlag(args, "service-name", "erpl_adt"), GetFlag(args, "system-id", feed.system_sid));
    } else if (format == "mermaid") {
        rendered = RenderCatalogFeedMermaid(feed);
    } else {
        rendered = RenderCatalogFeedJson(feed);
    }
    if (format != "json") fmt.PrintWarnings(feed.warnings);
    if (fmt.IsJsonMode() && format != "mermaid") {
        fmt.PrintJson(rendered);
    } else {
        std::cout << rendered;
        if (!rendered.empty() && rendered.back() != '\n') std::cout << "\n";
    }
    return 0;
}

// ---------------------------------------------------------------------------
// catalog search
// ---------------------------------------------------------------------------
// Reads directly from a DuckDB file — no ADT/session involved, matching the
// "fast, cache-only" search contract (BRD.md FR-MCP-1): sub-100ms reads
// against an already-sunk catalog, not a live SAP round-trip. While another
// erpl-adt serves the file, the question goes to that server.

// The structured answer of a catalog_* tool, from the served catalog or from
// the tools over the one opened here.
Result<nlohmann::json, Error> CallCatalogTool(const CatalogAccess& access,
                                              const std::string& tool,
                                              const nlohmann::json& arguments) {
    using R = Result<nlohmann::json, Error>;
    if (access.remote) return access.remote->CallTool(tool, arguments);
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, access.store, nullptr, "cli");
    auto result = registry.Execute(tool, arguments);
    if (result.is_error) {
        return R::Err(Error{tool, "", std::nullopt,
                            result.content.at(0).value("text", std::string("failed")),
                            std::nullopt});
    }
    return R::Ok(std::move(result.structured));
}

int HandleCatalogSearch(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.size() < 2) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt catalog search <path.duckdb> <query> [--mode fts|vss|hybrid] "
            "[--max <n>]"));
        return 2;
    }
    const auto& db_path = args.positional[0];
    const auto& query = args.positional[1];
    auto mode = GetFlag(args, "mode", "fts");
    if (mode != "fts" && mode != "vss" && mode != "hybrid") {
        fmt.PrintError(MakeValidationError("Invalid --mode: " + mode + " (expected fts|vss|hybrid)"));
        return 2;
    }
    int max_results = 20;
    if (HasFlag(args, "max")) {
        auto max_parsed = ParseIntInRange(GetFlag(args, "max"), 1, 1000, "--max");
        if (max_parsed.IsErr()) {
            fmt.PrintError(max_parsed.Error());
            return 2;
        }
        max_results = max_parsed.Value();
    }

    auto opened = OpenCatalogAccess(db_path, /*read_only=*/true);
    if (opened.IsErr()) {
        fmt.PrintError(opened.Error());
        return opened.Error().ExitCode();
    }
    const auto access = std::move(opened).Value();

    // Both ways answer with the fields a search hit prints.
    nlohmann::json hits = nlohmann::json::array();
    const auto add = [&hits](const CatalogSearchHit& hit) {
        nlohmann::json hj = {{"id", hit.entity.id.Value()},
                             {"domain", ToString(hit.entity.domain)},
                             {"object_type", hit.entity.object_type},
                             {"technical_name", hit.entity.technical_name},
                             {"display_name", hit.entity.display_name},
                             {"curated", hit.entity.biz_curated_by.has_value() ||
                                             hit.entity.biz_curated_at.has_value()},
                             {"score", hit.score}};
        if (hit.entity.object_subtype) hj["object_subtype"] = *hit.entity.object_subtype;
        hits.push_back(std::move(hj));
    };
    if (access.remote) {
        if (mode != "fts") {
            fmt.PrintError(MakeValidationError(
                "--mode " + mode + " is not available while another process serves the "
                "catalog; use fts, or stop that server."));
            return 2;
        }
        auto answer = access.remote->CallTool("catalog_search",
                                              {{"query", query}, {"max_results", max_results}});
        if (answer.IsErr()) {
            fmt.PrintError(answer.Error());
            return answer.Error().ExitCode();
        }
        for (const auto& hit : answer.Value().value("hits", nlohmann::json::array())) {
            nlohmann::json hj;
            for (const char* key : {"id", "domain", "object_type", "technical_name",
                                    "display_name", "score"}) {
                hj[key] = hit.value(key, nlohmann::json());
            }
            if (hit.contains("object_subtype")) hj["object_subtype"] = hit["object_subtype"];
            hj["curated"] = hit.contains("biz_curated_by") || hit.contains("biz_curated_at") ||
                            hit.value("curated", false);
            hits.push_back(std::move(hj));
        }
    } else {
        auto& store = access.store;
        Result<std::vector<CatalogSearchHit>, Error> result =
            Result<std::vector<CatalogSearchHit>, Error>::Ok({});
        if (mode == "fts") {
            result = store->SearchFts(query, max_results);
        } else {
            auto provider = GeminiEmbeddingProvider::CreateFromEnv();
            if (provider.IsErr()) {
                fmt.PrintError(
                    MakeValidationError("--mode " + mode + " requires " + provider.Error()));
                return 2;
            }
            auto embedding = provider.Value()->EmbedText(query);
            if (embedding.IsErr()) {
                fmt.PrintError(embedding.Error());
                return embedding.Error().ExitCode();
            }
            result = (mode == "vss") ? store->SearchVss(embedding.Value(), max_results)
                                     : store->SearchHybrid(query, embedding.Value(), max_results);
        }
        if (result.IsErr()) {
            fmt.PrintError(result.Error());
            return result.Error().ExitCode();
        }
        for (const auto& hit : result.Value()) add(hit);
    }

    if (fmt.IsJsonMode()) {
        fmt.PrintJson(hits.dump());
        return 0;
    }
    if (hits.empty()) std::cout << "No matches for '" << query << "'.\n";
    for (const auto& hit : hits) {
        std::cout << "  [" << hit.value("domain", "") << "] " << hit.value("object_type", "")
                  << " " << hit.value("technical_name", "") << "  (score "
                  << hit.value("score", 0.0) << ")\n";
    }
    return 0;
}

// ---------------------------------------------------------------------------
// catalog get
// ---------------------------------------------------------------------------
// What people have said about an entity.
void PrintCuration(const nlohmann::json& entity) {
    static const std::pair<const char*, const char*> kFields[] = {
        {"biz_definition", "definition"},
        {"biz_owner", "owner"},
        {"biz_lob", "line of business"},
        {"biz_confidentiality", "confidentiality"},
        {"biz_curated_by", "curated by"},
        {"biz_curated_at", "curated at"}};
    for (const auto& [key, label] : kFields) {
        const auto text = entity.value(key, "");
        if (!text.empty()) std::cout << label << ": " << text << "\n";
    }
}

// One row of a bw block as "name value, name value". Long texts and the
// definition columns, which repeat the row, are only in --json.
std::string BwRowText(const nlohmann::json& row, bool& left_out) {
    if (!row.is_object()) return row.is_string() ? row.get<std::string>() : row.dump();
    std::string line;
    for (const auto& [key, value] : row.items()) {
        if (value.is_null() || (value.is_string() && value.get<std::string>().empty())) continue;
        if (key == "definition" || value.is_structured()) {
            left_out = true;
            continue;
        }
        auto text = value.is_string() ? value.get<std::string>() : value.dump();
        if (text.size() > 80) {
            left_out = true;
            continue;
        }
        line += (line.empty() ? "" : ", ") + key + " " + text;
    }
    return line;
}

void PrintBwSummary(const nlohmann::json& bw) {
    constexpr std::size_t kRows = 20;
    bool left_out = false;
    for (const auto& [section, value] : bw.items()) {
        if (section == "raw") {
            std::cout << "  bw.raw: stored (--json shows it)\n";
        } else if (value.is_array()) {
            std::cout << "  bw." << section << ": " << value.size() << " rows\n";
            for (std::size_t i = 0; i < value.size() && i < kRows; ++i) {
                std::cout << "    " << BwRowText(value[i], left_out) << "\n";
            }
            if (value.size() > kRows) {
                left_out = true;
                std::cout << "    ... " << value.size() - kRows << " more\n";
            }
        } else {
            std::cout << "  bw." << section << ": " << BwRowText(value, left_out) << "\n";
        }
    }
    if (left_out) std::cout << "  (shortened; --json shows everything)\n";
}

int HandleCatalogGet(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.size() < 2) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt catalog get <path.duckdb> <id|technical name>"));
        return 2;
    }
    auto opened = OpenCatalogAccess(args.positional[0], /*read_only=*/true);
    if (opened.IsErr()) {
        fmt.PrintError(opened.Error());
        return opened.Error().ExitCode();
    }
    const auto access = std::move(opened).Value();

    nlohmann::json entity;
    if (access.remote) {
        auto answer = access.remote->CallTool(
            "catalog_get", {{"id", args.positional[1]}, {"sections", {"all"}}});
        if (answer.IsErr()) {
            fmt.PrintError(answer.Error());
            return answer.Error().ExitCode();
        }
        entity = std::move(answer).Value();
        for (const char* key : {"schema_version", "cache_synced_at", "cache_synced_scope",
                                "cache_synced_status", "cache_last_run", "cache_warnings"}) {
            entity.erase(key);
        }
    } else {
        auto resolved = ResolveCatalogEntity(*access.store, args.positional[1]);
        if (resolved.IsErr()) {
            fmt.PrintError(resolved.Error());
            return resolved.Error().ExitCode();
        }
        auto found = CatalogGetJson(*access.store, resolved.Value().id);
        if (found.IsErr()) {
            fmt.PrintError(found.Error());
            return found.Error().ExitCode();
        }
        if (!found.Value().has_value()) {
            Error error{"catalog get", args.positional[1], std::nullopt, "No entity with this id",
                        std::nullopt, ErrorCategory::NotFound};
            fmt.PrintError(error);
            return error.ExitCode();
        }
        entity = *std::move(found).Value();
    }
    if (fmt.IsJsonMode()) {
        fmt.PrintJson(entity.dump());
        return 0;
    }

    std::cout << entity.value("object_type", "") << " " << entity.value("technical_name", "")
              << "  " << entity.value("display_name", "") << "\n";
    for (const auto& f : entity.at("fields")) {
        std::cout << "  " << (f.value("is_key", false) ? "* " : "  ") << f.value("name", "");
        for (const char* key : {"role", "data_type", "aggregation", "unit", "description"}) {
            const auto text = f.value(key, "");
            if (!text.empty()) std::cout << "  " << text;
        }
        std::cout << "\n";
    }
    PrintCuration(entity);
    if (entity.contains("bw")) PrintBwSummary(entity.at("bw"));
    return 0;
}
// catalog lineage --field: one field upstream, hop by hop.
int HandleCatalogFieldLineage(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    const auto field = GetFlag(args, "field");
    const auto wanted = HasFlag(args, "id")          ? GetFlag(args, "id")
                        : args.positional.size() > 1 ? args.positional[1]
                                                     : std::string();
    int depth = kDefaultFieldLineageDepth;
    const auto depth_text = GetFlag(args, "depth", std::to_string(kDefaultFieldLineageDepth));
    const auto parsed =
        std::from_chars(depth_text.data(), depth_text.data() + depth_text.size(), depth);
    const bool depth_ok = parsed.ec == std::errc{} &&
                          parsed.ptr == depth_text.data() + depth_text.size() && depth >= 1 &&
                          depth <= 50;
    if (args.positional.empty() || wanted.empty() || field.empty() || !depth_ok) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt catalog lineage <path.duckdb> <id|technical name> --field <name> "
            "[--depth 1..50] [--json]"));
        return 2;
    }
    auto opened = OpenCatalogAccess(args.positional[0], /*read_only=*/true);
    if (opened.IsErr()) {
        fmt.PrintError(opened.Error());
        return opened.Error().ExitCode();
    }
    const auto access = std::move(opened).Value();
    nlohmann::json json;
    if (access.remote) {
        auto answer = access.remote->CallTool(
            "catalog_field_lineage", {{"id", wanted}, {"field", field}, {"max_depth", depth}});
        if (answer.IsErr()) {
            fmt.PrintError(answer.Error());
            return answer.Error().ExitCode();
        }
        json = std::move(answer).Value();
    } else {
        auto entity = ResolveCatalogEntity(*access.store, wanted);
        if (entity.IsErr()) {
            fmt.PrintError(entity.Error());
            return entity.Error().ExitCode();
        }
        auto trace = CatalogFieldLineageJson(*access.store, entity.Value().id, field, depth);
        if (trace.IsErr()) {
            fmt.PrintError(trace.Error());
            return trace.Error().ExitCode();
        }
        json = std::move(trace).Value();
    }
    if (fmt.IsJsonMode() || GetFlag(args, "format", "") == "json") {
        std::cout << json.dump() << "\n";
        return 0;
    }
    // One line per hop, the target first; under it how the field came in.
    for (const auto& hop : json.at("hops")) {
        const auto type = hop.value("object_type", nlohmann::json()).is_string()
                              ? hop["object_type"].get<std::string>()
                              : std::string("?");
        std::cout << hop.value("hop", 0) << "  " << type << " "
                  << hop.value("technical_name", std::string()) << "  "
                  << hop.value("field", std::string()) << "\n";
        if (!hop.contains("via")) continue;
        const auto& mapping = hop["via"]["mapping"];
        std::string how = hop["via"].value("kind", std::string());
        if (mapping.is_object()) {
            for (const char* key : {"rule", "rule_type", "formula", "constant", "lookup_object",
                                    "role"}) {
                if (mapping.contains(key) && mapping[key].is_string()) {
                    how += std::string(" ") + key + "=" + mapping[key].get<std::string>();
                }
            }
        }
        std::cout << "   <- " << how << "\n";
    }
    if (json.contains("note")) std::cerr << "note: " << json["note"].get<std::string>() << "\n";
    if (!json.value("complete", true)) std::cerr << "note: the depth stopped the walk\n";
    return 0;
}

int HandleCatalogLineage(const CommandArgs& args) {
    if (HasFlag(args, "field")) return HandleCatalogFieldLineage(args);
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    const auto format = GetFlag(args, "format", fmt.IsJsonMode() ? "json" : "svg");
    const auto direction_text = GetFlag(args, "direction", "both");
    const auto direction = ParseLineageDirection(direction_text);
    const auto variant_text = GetFlag(args, "variant", "light");
    const auto variant = ParseDiagramVariant(variant_text);
    int depth = 3;
    const auto depth_text = GetFlag(args, "depth", "3");
    const auto parsed =
        std::from_chars(depth_text.data(), depth_text.data() + depth_text.size(), depth);
    const bool depth_ok = parsed.ec == std::errc{} &&
                          parsed.ptr == depth_text.data() + depth_text.size() && depth >= 1 &&
                          depth <= kMaxDiagramDepth;
    const auto wanted = HasFlag(args, "id")          ? GetFlag(args, "id")
                        : args.positional.size() > 1 ? args.positional[1]
                                                     : std::string();
    if (args.positional.empty() || wanted.empty() || !direction || !variant || !depth_ok ||
        (format != "svg" && format != "json")) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt catalog lineage <path.duckdb> <id|technical name> "
            "[--format svg|json] [--direction down|up|both] [--depth 1..8] "
            "[--variant light|dark]"));
        return 2;
    }
    auto opened = OpenCatalogAccess(args.positional[0], /*read_only=*/true);
    if (opened.IsErr()) {
        fmt.PrintError(opened.Error());
        return opened.Error().ExitCode();
    }
    const auto access = std::move(opened).Value();

    nlohmann::json json;
    if (access.remote) {
        auto answer = access.remote->CallTool("catalog_lineage_diagram",
                                              {{"id", wanted},
                                               {"direction", direction_text},
                                               {"max_depth", depth},
                                               {"variant", variant_text},
                                               {"include_svg", true}});
        if (answer.IsErr()) {
            fmt.PrintError(answer.Error());
            return answer.Error().ExitCode();
        }
        json = std::move(answer).Value();
    } else {
        auto entity = ResolveCatalogEntity(*access.store, wanted);
        if (entity.IsErr()) {
            fmt.PrintError(entity.Error());
            return entity.Error().ExitCode();
        }
        auto renderer = MakeAnofoxDiagramRenderer();
        auto diagram = CatalogLineageDiagramJson(*access.store, *renderer, entity.Value().id,
                                                 *direction, depth, *variant);
        if (diagram.IsErr()) {
            fmt.PrintError(diagram.Error());
            return diagram.Error().ExitCode();
        }
        // The entity was just resolved, so there is a diagram.
        json = *std::move(diagram).Value();
    }
    if (format == "json") {
        std::cout << json.dump() << "\n";
        return 0;
    }
    if (json.at("svg").is_null()) {
        Error error{"catalog lineage", args.positional[0], std::nullopt,
                    json.value("reason", "no picture"), std::nullopt, ErrorCategory::Internal};
        fmt.PrintError(error);
        return error.ExitCode();
    }
    if (json.at("truncated").get<bool>()) {
        std::cerr << "note: the flow goes on behind what is drawn\n";
    }
    std::cout << json.at("svg").get<std::string>() << "\n";
    return 0;
}

// ---------------------------------------------------------------------------
// catalog annotate
// ---------------------------------------------------------------------------
int HandleCatalogAnnotate(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Missing DuckDB file path. Usage: erpl-adt catalog annotate <path.duckdb> "
            "--file <overlay.yaml> | --id <id|technical name> --definition ... --owner ... "
            "--lob ... --confidentiality Public|Internal|Confidential"));
        return 2;
    }
    const auto& db_path = args.positional[0];

    std::vector<OverlayEntry> entries;
    if (HasFlag(args, "file")) {
        std::ifstream ifs(GetFlag(args, "file"));
        if (!ifs) {
            fmt.PrintError(MakeValidationError("Cannot open --file: " + GetFlag(args, "file")));
            return 2;
        }
        std::ostringstream buf;
        buf << ifs.rdbuf();
        auto parsed = ParseOverlayYaml(buf.str());
        if (parsed.IsErr()) {
            fmt.PrintError(MakeValidationError(parsed.Error()));
            return 2;
        }
        entries = std::move(parsed).Value();
    } else if (HasFlag(args, "id")) {
        OverlayEntry entry;
        entry.entity_id = GetFlag(args, "id");
        if (HasFlag(args, "definition")) entry.definition = GetFlag(args, "definition");
        if (HasFlag(args, "owner")) entry.owner = GetFlag(args, "owner");
        if (HasFlag(args, "lob")) entry.lob = GetFlag(args, "lob");
        if (HasFlag(args, "confidentiality")) entry.confidentiality = GetFlag(args, "confidentiality");
        if (auto why = CheckOverlayEntry(entry)) {
            fmt.PrintError(MakeValidationError(*why));
            return 2;
        }
        entries.push_back(std::move(entry));
    } else {
        fmt.PrintError(MakeValidationError(
            "Provide either --file <overlay.yaml> or --id <id|technical name> "
            "[--definition ...]"));
        return 2;
    }

    auto opened = OpenCatalogAccess(db_path, /*read_only=*/false);
    if (opened.IsErr()) {
        fmt.PrintError(opened.Error());
        return opened.Error().ExitCode();
    }
    const auto access = std::move(opened).Value();

    // Before anything is written: a missing key must not hide what was applied.
    std::unique_ptr<GeminiEmbeddingProvider> provider;
    if (HasFlag(args, "embed")) {
        if (access.remote) {
            fmt.PrintError(MakeValidationError(
                "--embed is not available while another process serves the catalog; stop that "
                "server, or annotate without --embed."));
            return 2;
        }
        auto created = GeminiEmbeddingProvider::CreateFromEnv();
        if (created.IsErr()) {
            fmt.PrintError(MakeValidationError("--embed requires " + created.Error()));
            return 2;
        }
        provider = std::move(created).Value();
    }

    const auto curated_by = GetFlag(args, "curated-by", "cli");
    ApplyOverlayResult result;
    if (access.remote) {
        for (auto& entry : entries) {
            if (auto why = CheckOverlayEntry(entry)) {
                result.write_errors.push_back(entry.entity_id + ": " + *why);
                continue;
            }
            nlohmann::json arguments = {{"id", entry.entity_id}, {"curated_by", curated_by}};
            if (entry.definition) arguments["definition"] = *entry.definition;
            if (entry.owner) arguments["owner"] = *entry.owner;
            if (entry.lob) arguments["lob"] = *entry.lob;
            if (entry.confidentiality) arguments["confidentiality"] = *entry.confidentiality;
            auto answer = access.remote->CallTool("catalog_annotate", arguments);
            if (answer.IsOk()) {
                ++result.applied_count;
            } else if (answer.Error().category == ErrorCategory::NotFound) {
                result.orphan_ids.push_back(entry.entity_id);
            } else {
                result.write_errors.push_back(answer.Error().message);
            }
        }
    } else {
        // A name stands for its id; what nothing has stays and is reported.
        for (auto& entry : entries) {
            auto entity = ResolveCatalogEntity(*access.store, entry.entity_id);
            if (entity.IsOk()) {
                entry.entity_id = entity.Value().id.Value();
            } else if (entity.Error().category != ErrorCategory::NotFound &&
                       entity.Error().message.rfind("Several entities", 0) == 0) {
                fmt.PrintError(entity.Error());
                return entity.Error().ExitCode();
            }
        }
        result = ApplyOverlay(*access.store, entries, curated_by);
    }

    // Re-embed curated entities (HLD: curating changes semantic-search
    // behavior — the embedding must be refreshed on every annotate, not
    // just a full sink).
    int reembedded_count = 0;
    std::vector<std::string> embed_warnings;
    if (provider && result.applied_count > 0) {
        auto& store = access.store;
        for (const auto& entry : entries) {
            auto id = EntityId::Create(entry.entity_id);
            if (id.IsErr()) continue;  // an orphan, already reported
            auto entity = store->GetEntity(id.Value());
            if (entity.IsErr()) {
                embed_warnings.push_back(entry.entity_id + ": " + entity.Error().ToString());
                continue;
            }
            if (!entity.Value().has_value()) continue;  // an orphan, already reported

            std::string text = entity.Value()->display_name;
            if (entity.Value()->biz_definition.has_value()) {
                text += " " + *entity.Value()->biz_definition;
            }
            auto embedding = provider->EmbedText(text);
            if (embedding.IsErr()) {
                embed_warnings.push_back(entry.entity_id + ": " + embedding.Error().ToString());
                continue;
            }
            auto write_embed =
                store->WriteEmbedding(id.Value(), embedding.Value(), provider->ModelName());
            if (write_embed.IsErr()) {
                embed_warnings.push_back(entry.entity_id + ": " + write_embed.Error().ToString());
                continue;
            }
            ++reembedded_count;
        }
    }

    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["applied"] = result.applied_count;
        j["orphan_ids"] = result.orphan_ids;
        j["write_errors"] = result.write_errors;
        if (HasFlag(args, "embed")) {
            j["reembedded"] = reembedded_count;
            j["embed_warnings"] = embed_warnings;
        }
        fmt.PrintJson(j.dump());
    } else {
        std::cout << "Applied: " << result.applied_count << "  Orphans: " << result.orphan_ids.size()
                  << "  Errors: " << result.write_errors.size() << "\n";
        for (const auto& id : result.orphan_ids) {
            std::cout << "  orphan: " << id << " (no such entity)\n";
        }
        for (const auto& err : result.write_errors) std::cout << "  error: " << err << "\n";
        if (provider) {
            std::cout << "Embeddings refreshed: " << reembedded_count << "\n";
            for (auto& warning : embed_warnings) {
                warning = "embedding not refreshed, semantic search uses the old text: " + warning;
            }
            fmt.PrintWarnings(embed_warnings);
        }
    }
    if (!result.write_errors.empty()) return 99;
    return result.orphan_ids.empty() ? 0 : 2;  // 2: not found
}

// ---------------------------------------------------------------------------
// catalog stats
// ---------------------------------------------------------------------------
int HandleCatalogStats(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    const auto db = args.positional.empty() ? GetFlag(args, "db") : args.positional[0];
    if (db.empty()) {
        fmt.PrintError(MakeValidationError("Usage: erpl-adt catalog stats <path.duckdb>"));
        return 2;
    }
    auto opened = OpenCatalogAccess(db, /*read_only=*/true);
    if (opened.IsErr()) {
        fmt.PrintError(opened.Error());
        return opened.Error().ExitCode();
    }
    const auto access = std::move(opened).Value();
    auto stats = CallCatalogTool(access, "catalog_stats", nlohmann::json::object());
    auto types = CallCatalogTool(access, "catalog_object_types", nlohmann::json::object());
    for (const auto* answer : {&stats, &types}) {
        if (answer->IsErr()) {
            fmt.PrintError(answer->Error());
            return answer->Error().ExitCode();
        }
    }
    auto j = stats.Value();
    j["object_types"] = types.Value().value("types", nlohmann::json::array());
    if (fmt.IsJsonMode()) {
        fmt.PrintJson(j.dump());
        return 0;
    }
    const auto text = [&j](const char* key) {
        const auto value = j.value(key, nlohmann::json());
        return value.is_string() ? value.get<std::string>()
               : value.is_null() ? std::string("-")
                                 : value.dump();
    };
    std::cout << "Catalog " << db << "\n"
              << "  entities:         " << text("entity_count") << "\n"
              << "  fields:           " << text("field_count") << "\n"
              << "  edges:            " << text("edge_count") << " ("
              << text("unresolved_edge_count") << " unresolved)\n"
              << "  curated entities: " << text("curated_entity_count") << "\n"
              << "  SAP system:       " << text("system_sid") << "\n";
    // "full" only for a run that read everything it was asked to.
    const auto synced_status = text("cache_synced_status");
    if (synced_status == "partial") {
        std::cout << "  last sync:        " << text("cache_synced_at")
                  << " (partial: not everything was read, see the warnings of the run)\n";
    } else {
        std::cout << "  last full sync:   " << text("cache_synced_at") << "\n";
    }
    if (const auto last = j.find("cache_last_run"); last != j.end() && last->is_object()) {
        std::cout << "  last run:         " << last->value("status", "") << " "
                  << last->value("finished_at", "") << " (" << last->value("scope", "") << ")\n";
    }
    if (j.value("orphaned_curation_count", 0) > 0) {
        std::cout << "  kept curation of objects that are gone: "
                  << text("orphaned_curation_count") << "\n";
        for (const auto& o : j["orphaned_curation"]) {
            std::cout << "    " << o.value("system_sid", "") << " " << o.value("object_type", "")
                      << " " << o.value("technical_name", "") << "\n";
        }
    }
    for (const auto& type : j["object_types"]) {
        std::cout << "    " << type.value("domain", "") << " " << type.value("object_type", "")
                  << ": " << type.value("count", 0) << "\n";
    }
    return 0;
}

// ---------------------------------------------------------------------------
// catalog export
// ---------------------------------------------------------------------------
int HandleCatalogExport(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    const auto db = args.positional.empty() ? GetFlag(args, "db") : args.positional[0];
    if (db.empty()) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt catalog export --db <path.duckdb> [--format "
            "json|csv|openmetadata|mermaid] [--infoarea <a> | --package <p>] [--no-curation] "
            "[--out <file>]"));
        return 2;
    }
    CatalogStoreExportOptions options;
    options.format = GetFlag(args, "format", "json");
    if (HasFlag(args, "infoarea")) options.infoarea = GetFlag(args, "infoarea");
    if (HasFlag(args, "package")) options.package = GetFlag(args, "package");
    for (const auto& scope : {options.infoarea, options.package}) {
        if (scope && scope->find(',') != std::string::npos) {
            fmt.PrintError(MakeValidationError(
                "An export of the stored catalog takes one --infoarea or one --package."));
            return 2;
        }
    }
    options.include_curation = !HasFlag(args, "no-curation");

    auto opened = OpenCatalogAccess(db, /*read_only=*/true);
    if (opened.IsErr()) {
        fmt.PrintError(opened.Error());
        return opened.Error().ExitCode();
    }
    const auto access = std::move(opened).Value();

    std::string text;
    if (access.remote) {
        nlohmann::json arguments = {{"format", options.format},
                                    {"include_curation", options.include_curation}};
        if (options.infoarea) arguments["scope"]["infoarea"] = *options.infoarea;
        if (options.package) arguments["scope"]["package"] = *options.package;
        arguments["max_chars"] = 0;  // the whole file
        auto answer = access.remote->CallTool("catalog_export", arguments);
        if (answer.IsErr()) {
            fmt.PrintError(answer.Error());
            return answer.Error().ExitCode();
        }
        text = answer.Value().value("text", std::string());
    } else {
        auto exported = ExportCatalogStore(*access.store, options);
        if (exported.IsErr()) {
            fmt.PrintError(exported.Error());
            return exported.Error().ExitCode();
        }
        text = std::move(exported).Value().text;
    }
    // Why something is missing belongs in front of the reader, not only in the file.
    if (options.format == "openmetadata") {
        const auto parsed = nlohmann::json::parse(text, nullptr, false);
        if (parsed.is_object() && parsed.contains("warnings")) {
            for (const auto& warning : parsed["warnings"]) {
                std::cerr << "Warning: " << warning.get<std::string>() << "\n";
            }
        }
    }
    const auto out = GetFlag(args, "out");
    if (out.empty()) {
        std::cout << text << (text.empty() || text.back() == '\n' ? "" : "\n");
        return 0;
    }
    std::ofstream file(out, std::ios::binary);
    file << text;
    file.close();
    if (!file) {
        fmt.PrintError(MakeValidationError("Cannot write --out: " + out));
        return 2;
    }
    std::cerr << "Written to " << out << "\n";
    return 0;
}

// ---------------------------------------------------------------------------
// catalog sync
// ---------------------------------------------------------------------------

// What Ctrl-C prints during a sync, kept ready: a signal handler may only
// write and leave. What a package or infoarea holds is committed when it is
// done, so the file is consistent however the process ends.
char g_interrupt_text[1024];
std::atomic<std::size_t> g_interrupt_length{0};
char g_interrupt_remove[2][1024];  // files of a catalog with nothing in it yet

// The signal that asked the sync to stop; 0: none.
std::atomic<int> g_interrupt_signal{0};

// The first signal asks the sync to stop, which records the run after the
// request in progress; a second one stops the process.
extern "C" void OnSyncInterrupt(int signal_number) {
    if (g_interrupt_signal.exchange(signal_number) == 0) {
        static const char notice[] =
            "\nStopping after the request in progress; signal again to stop at once.\n";
#ifdef _WIN32
        _write(2, notice, static_cast<unsigned>(sizeof(notice) - 1));
#else
        const auto written_notice = ::write(2, notice, sizeof(notice) - 1);
        static_cast<void>(written_notice);
#endif
        std::signal(signal_number, OnSyncInterrupt);  // one-shot on some systems
        return;
    }
    const auto length = g_interrupt_length.load();
#ifdef _WIN32
    _write(2, g_interrupt_text, static_cast<unsigned>(length));
    for (const auto& path : g_interrupt_remove) {
        if (path[0] != '\0') _unlink(path);
    }
    _exit(128 + signal_number);
#else
    const auto written = ::write(2, g_interrupt_text, length);
    static_cast<void>(written);
    for (const auto& path : g_interrupt_remove) {
        if (path[0] != '\0') ::unlink(path);
    }
    ::_exit(128 + signal_number);
#endif
}

void SetInterruptText(const std::string& text) {
    g_interrupt_length.store(0);
    const auto length = std::min(text.size(), sizeof(g_interrupt_text));
    std::copy_n(text.data(), length, g_interrupt_text);
    g_interrupt_length.store(length);
}

std::string InterruptText(const std::vector<std::string>& committed, int total) {
    std::string names;
    for (const auto& name : committed) names += (names.empty() ? "" : ", ") + name;
    return "\nInterrupted. Committed to the catalog: " + std::to_string(committed.size()) +
           " of " + std::to_string(total) + " packages/infoareas" +
           (names.empty() ? std::string() : " (" + names + ")") +
           ".\nThe one in progress is written as a whole or not at all, never in part.\n" +
           (committed.empty() ? std::string()
                              : "Repeat the command with --resume to continue behind them.\n");
}

void RemoveCatalogFiles(const std::string& db) {
    std::error_code ec;
    std::filesystem::remove(db, ec);
    std::filesystem::remove(db + ".wal", ec);
}

int HandleCatalogSync(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    auto options = ParseCatalogBuildOptions(args, fmt);
    if (!options) return 2;

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Missing DuckDB file path. Usage: erpl-adt catalog sync <path.duckdb> --sid <sid> "
            "--package <pkg>[,<pkg>...]"));
        return 2;
    }
    const auto db = args.positional[0];

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    std::error_code ec;
    const bool existed = std::filesystem::exists(db, ec);
    auto store_result = OpenCatalogForWriting(db);
    if (store_result.IsErr()) {
        fmt.PrintError(store_result.Error());
        return store_result.Error().ExitCode();
    }
    auto store = std::move(store_result).Value();

    std::vector<std::string> scope_parts;
    for (const auto& p : options->packages) scope_parts.push_back("package:" + p);
    for (const auto& i : options->infoareas) scope_parts.push_back("infoarea:" + i);
    std::string scope_label;
    for (size_t i = 0; i < scope_parts.size(); ++i) {
        if (i > 0) scope_label += ",";
        scope_label += scope_parts[i];
    }

    const int total = static_cast<int>(scope_parts.size());
    std::vector<std::string> committed;
    SetInterruptText(InterruptText(committed, total));
    if (!existed && db.size() + 5 < sizeof(g_interrupt_remove[0])) {
        const auto wal = db + ".wal";
        std::copy_n(db.c_str(), db.size() + 1, g_interrupt_remove[0]);
        std::copy_n(wal.c_str(), wal.size() + 1, g_interrupt_remove[1]);
    }
    g_interrupt_signal = 0;
    std::signal(SIGINT, OnSyncInterrupt);
    std::signal(SIGTERM, OnSyncInterrupt);

    CatalogSyncPipelineOptions pipeline;
    pipeline.interrupted = [] { return g_interrupt_signal.load() != 0; };
    pipeline.resume = HasFlag(args, "resume");
    pipeline.on_notice = [](const std::string& text) { std::cerr << text << "\n"; };
    auto sync_start = std::chrono::steady_clock::now();
    pipeline.on_progress = [&](const CatalogSyncProgress& p) {
        auto elapsed = std::chrono::steady_clock::now() - sync_start;
        auto elapsed_s = std::chrono::duration_cast<std::chrono::seconds>(elapsed).count();
        long eta_s = (p.index > 0)
            ? static_cast<long>(elapsed_s) * (p.total - p.index) / p.index
            : 0;
        std::cerr << "[" << p.index << "/" << p.total << "] " << p.item_kind << " " << p.item_name
                  << " (elapsed " << FormatDuration(static_cast<long>(elapsed_s)) << ", ETA "
                  << FormatDuration(eta_s) << ")\n";
        committed.push_back(p.item_kind + " " + p.item_name);
        g_interrupt_remove[0][0] = '\0';
        g_interrupt_remove[1][0] = '\0';
        SetInterruptText(InterruptText(committed, total));
    };
    options->on_object = [progress = ProgressThrottle(std::chrono::seconds(5),
                                                      std::chrono::steady_clock::now())](
                             std::size_t done) mutable {
        if (progress.Due(done, std::chrono::steady_clock::now())) {
            std::cerr << "  read " << done << " objects\n";
        }
    };

    auto result = CatalogSync(*session, *store, *options, scope_label, pipeline);
    std::signal(SIGINT, SIG_DFL);
    std::signal(SIGTERM, SIG_DFL);
    const bool nothing_stored = [&] {
        const auto count = store->EntityCount();
        return count.IsOk() && count.Value() == 0;
    }();
    // A run that failed must not leave behind a catalog it created for nothing.
    const auto discard_new = [&](bool failed) {
        if (!failed || existed || !nothing_stored) return false;
        store.reset();
        RemoveCatalogFiles(db);
        return true;
    };
    if (result.IsErr() && g_interrupt_signal.load() != 0) {
        discard_new(true);
        std::cerr << InterruptText(committed, total);
        return 128 + g_interrupt_signal.load();
    }
    if (result.IsErr()) {
        auto error = result.Error();
        discard_new(true);
        // With nothing committed there is nothing to continue behind.
        if ((!committed.empty() || pipeline.resume) && !error.hint.has_value()) {
            error.hint = "Repeat the same command with --resume to continue behind the last "
                         "completed package/infoarea.";
        }
        fmt.PrintError(error);
        if (!committed.empty()) std::cerr << InterruptText(committed, total);
        return error.ExitCode();
    }
    const auto& summary = result.Value();
    const bool failed = summary.status == "failed";
    const bool discarded = discard_new(failed);

    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["id"] = summary.id;
        j["mode"] = summary.mode;
        j["scope"] = summary.scope;
        j["added"] = summary.added;
        j["changed"] = summary.changed;
        j["removed"] = summary.removed;
        j["unchanged"] = summary.unchanged;
        j["status"] = summary.status;
        j["incomplete_scopes"] = summary.incomplete_scopes;
        j["missing_scopes"] = summary.missing_scopes;
        j["warnings"] = summary.warnings;
        fmt.PrintJson(j.dump());
    } else {
        std::cout << "Sync " << summary.status << ": +" << summary.added << " ~" << summary.changed
                  << " =" << summary.unchanged << " -" << summary.removed
                  << " (scope: " << summary.scope << ")\n";
        for (const auto& scope : summary.missing_scopes) {
            std::cout << "  does not exist in SAP: " << scope << " (check the name)\n";
        }
        const auto missing = [&summary](const std::string& scope) {
            return std::find(summary.missing_scopes.begin(), summary.missing_scopes.end(), scope) !=
                   summary.missing_scopes.end();
        };
        for (const auto& scope : summary.incomplete_scopes) {
            if (!missing(scope)) std::cout << "  not completely read: " << scope << "\n";
        }
        if (summary.incomplete_scopes.size() > summary.missing_scopes.size()) {
            std::cout << "What was not read is unchanged in the catalog. If the cause was "
                         "temporary, repeat the same command with --resume to read these scopes "
                         "again; the warnings name the causes.\n";
        }
        if (discarded) std::cout << "Nothing was read, so no catalog file was created.\n";
        fmt.PrintWarnings(summary.warnings);
    }
    if (!summary.missing_scopes.empty()) return 2;  // not found
    return failed ? 1 : 0;
}

// ---------------------------------------------------------------------------
// bw run-query
// ---------------------------------------------------------------------------
int HandleBwRunQuery(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        const auto error = MakeValidationError(
            "Missing query name. Usage: erpl-adt bw run-query <QUERY> [--var NAME=VALUE ...]");
        fmt.PrintError(error);
        return error.ExitCode();
    }
    RunQueryRequest request;
    request.query = args.positional[0];

    std::vector<std::string> specs;
    std::stringstream given(GetFlag(args, "var"));
    for (std::string line; std::getline(given, line);) specs.push_back(line);
    auto variables = ParseBicsVariables(specs);
    if (variables.IsErr()) {
        fmt.PrintError(variables.Error());
        return variables.Error().ExitCode();
    }
    request.variables = std::move(variables).Value();

    if (HasFlag(args, "rows")) {
        auto rows = ParseIntInRange(GetFlag(args, "rows"), 1, kMaxRunQueryRows, "--rows");
        if (rows.IsErr()) {
            fmt.PrintError(rows.Error());
            return rows.Error().ExitCode();
        }
        request.max_rows = rows.Value();
    }
    if (HasFlag(args, "timeout")) {
        auto seconds = ParseIntInRange(GetFlag(args, "timeout"), 1, 3600, "--timeout");
        if (seconds.IsErr()) {
            fmt.PrintError(seconds.Error());
            return seconds.Error().ExitCode();
        }
        request.timeout = std::chrono::seconds(seconds.Value());
    }

    auto result = MakeBicsQueryRunner(RfcParametersFromFlags(args.flags))->Run(request);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }
    const auto& table = result.Value();
    if (fmt.IsJsonMode()) {
        fmt.PrintJson(RunQueryResultJson(table).dump());
        return 0;
    }
    std::vector<std::string> headers;
    for (const auto& column : table.columns) headers.push_back(column.name);
    std::vector<std::vector<std::string>> rows;
    for (const auto& row : table.rows) {
        std::vector<std::string> cells;
        for (const auto& cell : row) {
            cells.push_back(cell.is_null()     ? std::string()
                            : cell.is_string() ? cell.get<std::string>()
                                               : cell.dump());
        }
        rows.push_back(std::move(cells));
    }
    if (rows.empty()) {
        std::cout << "The query returned no data.\n";
        return 0;
    }
    fmt.PrintTable(headers, rows);
    if (table.truncated) {
        std::cerr << "Only the first " << rows.size() << " rows are shown; see --rows.\n";
    }
    return 0;
}

// ---------------------------------------------------------------------------
// catalog webui
// ---------------------------------------------------------------------------
// The token as the fragment of a URL; a fragment is never sent to a server.
std::string UrlFragmentValue(const std::string& text) {
    static const char* hex = "0123456789ABCDEF";
    std::string out;
    for (unsigned char c : text) {
        if (std::isalnum(c) || c == '-' || c == '.' || c == '_' || c == '~') {
            out += static_cast<char>(c);
        } else {
            out += '%';
            out += hex[c >> 4];
            out += hex[c & 15];
        }
    }
    return out;
}

int HandleCatalogWebui(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    auto catalog_db = GetFlag(args, "catalog-db");
    if (catalog_db.empty() && !args.positional.empty()) {
        catalog_db = args.positional[0];
    }
    if (catalog_db.empty()) {
        fmt.PrintError(MakeValidationError(
            "Missing DuckDB file path. Usage: erpl-adt catalog webui <path.duckdb> "
            "[--port <n>] [--host <addr>]"));
        return 2;
    }

    auto port_result = ParsePort(GetFlag(args, "port", "8383"));
    if (port_result.IsErr()) {
        fmt.PrintError(port_result.Error());
        return 2;
    }
    auto port = std::move(port_result).Value();
    auto host = GetFlag(args, "host", "127.0.0.1");

    // Opened read-write, not read-only: catalog_annotate (curation) shares
    // this same connection, same rationale as `erpl-adt mcp --http
    // --catalog-db` in main.cpp. Never creates: a mistyped path is an error.
    auto opened = OpenCatalogAccess(catalog_db, /*read_only=*/false);
    if (opened.IsErr()) {
        fmt.PrintError(opened.Error());
        return opened.Error().ExitCode();
    }
    const auto access = std::move(opened).Value();
    if (access.remote) {
        Error error{"catalog webui", catalog_db, std::nullopt,
                    "The catalog is already served by process " +
                        std::to_string(access.remote->info().pid) + " on " +
                        access.remote->info().Url() + ".",
                    std::nullopt, ErrorCategory::LockConflict};
        error.hint = "Use that one, or stop it first.";
        fmt.PrintError(error);
        return error.ExitCode();
    }

    // --live: also offer the data preview and Run query, read with this
    // process's SAP logon.
    // Off unless asked for: the web UI works from the file alone.
    std::unique_ptr<IAdtSession> session;
    std::string system;
    std::shared_ptr<IBicsQueryRunner> queries;
    if (HasFlag(args, "live")) {
        const bool loopback = host == "127.0.0.1" || host == "::1" || host == "localhost";
        if (!loopback && GetFlag(args, "auth-token").empty() &&
            GetFlag(args, "auth-token-env").empty()) {
            fmt.PrintError(MakeValidationError(
                "--live serves SAP data with your logon: on " + host +
                " it needs --auth-token or --auth-token-env"));
            return 2;
        }
        // Here --host, --port and --config are the web server's, so SAP is
        // named by --sap-host and --sap-port (or a profile, or SAP_HOST ...).
        auto flags = args.flags;
        flags.erase("host");
        flags.erase("port");
        flags.erase("config");
        if (HasFlag(args, "sap-host")) flags["host"] = GetFlag(args, "sap-host");
        if (HasFlag(args, "sap-port")) flags["port"] = GetFlag(args, "sap-port");
        auto configuration = ResolveSessionConfiguration(flags, kCredsFile,
                                                         std::chrono::seconds(60));
        if (configuration.IsErr()) {
            fmt.PrintError(configuration.Error());
            return configuration.Error().ExitCode();
        }
        const auto& connection = configuration.Value().connection;
        system = connection.host + ", client " +
                 (connection.client ? connection.client->Value() : "");
        auto created = CreateSession(args, configuration.Value());
        if (created.IsErr()) {
            fmt.PrintError(created.Error());
            return created.Error().ExitCode();
        }
        session = std::move(created).Value();
        // BW queries run over RFC, resolved from the same flags at the first one.
        queries = MakeBicsQueryRunner(RfcParametersFromFlags(std::move(flags)));
    }

    ToolRegistry registry([&session] {
        if (session) session->RecoverForNextOperation();
    });
    RegisterCatalogStoreTools(registry, access.store, nullptr, "web");
    if (session) RegisterDataPreviewTool(registry, *session, system);
    if (queries) RegisterBwRunQueryTool(registry, queries);

    HttpSecurityFlagValues security_flags;
    security_flags.cors_origin = GetFlag(args, "cors-origin");
    security_flags.allowed_hosts = GetFlag(args, "allowed-hosts");
    security_flags.auth_token = GetFlag(args, "auth-token");
    security_flags.auth_token_env = GetFlag(args, "auth-token-env");
    security_flags.has_auth_token = HasFlag(args, "auth-token");
    security_flags.has_auth_token_env = HasFlag(args, "auth-token-env");
    security_flags.config_path = GetFlag(args, "config");
    security_flags.bind_host = host;
    auto security = ResolveHttpSecurityFromCli(security_flags, std::cerr);
    if (!security.has_value()) {
        return 2;
    }

    McpHttpServer server(std::move(registry), /*serve_webui=*/true, *security);
    const auto served = ServeCatalog(
        server, host, port, catalog_db, security->auth_token, [&] {
            const std::string shown = host == "0.0.0.0" || host == "::" ? "127.0.0.1" : host;
            const auto url = CatalogServerInfo{0, shown, port, "", ""}.Url() + "/";
            std::cerr << "erpl-adt catalog web UI listening on " << url << "\n";
            if (!security->auth_token.empty()) {
                // A token from the environment is kept out of logs: it is
                // printed only to a person at a terminal, or when it is on the
                // command line anyway.
                const bool show = !security_flags.auth_token.empty() || IsStderrTty();
                std::cerr << "Open " << url << "#token="
                          << (show ? UrlFragmentValue(security->auth_token)
                                   : std::string("<your token, URL-encoded>"))
                          << "  (the page takes the token from the address and removes it)\n";
            }
            PrintHttpSecurityPosture(*security, std::cerr);
        });
    if (served.IsErr()) {
        fmt.PrintError(served.Error());
        return served.Error().ExitCode();
    }
    return 0;
}

// ---------------------------------------------------------------------------
// package list
// ---------------------------------------------------------------------------
int HandlePackageList(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kPackageRead);  // { duration_ms }

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError("Missing package name. Usage: erpl-adt package list <name>"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();
    std::vector<PackageTreeGap> gaps;
    auto result = ListPackageContents(*session, args.positional[0], /*verify_existence=*/true,
                                      &gaps);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }
    fmt.PrintWarnings(DescribePackageGaps(gaps));

    auto entries = std::move(result).Value();
    std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) {
        return a.object_name < b.object_name;
    });

    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& e : entries) {
            j.push_back({{"object_type", e.object_type},
                         {"object_name", e.object_name},
                         {"object_uri", e.object_uri},
                         {"description", e.description}});
        }
        fmt.PrintJson(j.dump());
    } else {
        std::vector<std::string> headers = {"Type", "Name", "Description"};
        std::vector<std::vector<std::string>> rows;
        for (const auto& e : entries) {
            rows.push_back({e.object_type, e.object_name, e.description});
        }
        fmt.PrintTable(headers, rows);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// package tree
// ---------------------------------------------------------------------------
int HandlePackageTree(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kPackageRead);  // { duration_ms }

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Missing package name. Usage: erpl-adt package tree <name> [--type=CLAS]"));
        return 2;
    }

    PackageTreeOptions opts;
    opts.root_package = args.positional[0];
    if (HasFlag(args, "type")) {
        opts.type_filter = GetFlag(args, "type");
    }
    if (HasFlag(args, "max-depth")) {
        auto depth_result = ParseIntInRange(
            GetFlag(args, "max-depth"),
            1,
            std::numeric_limits<int>::max(),
            "--max-depth");
        if (depth_result.IsErr()) {
            fmt.PrintError(depth_result.Error());
            return 2;
        }
        opts.max_depth = depth_result.Value();
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();
    opts.fail_on_subpackage_error = true;
    std::vector<PackageTreeGap> gaps;
    auto result = ListPackageTree(*session, opts, &gaps);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }
    // With --max-depth the cut is what the user asked for.
    if (HasFlag(args, "max-depth")) {
        gaps.erase(std::remove_if(gaps.begin(), gaps.end(),
                                  [](const PackageTreeGap& gap) {
                                      return gap.kind == PackageTreeGap::Kind::BelowMaxDepth;
                                  }),
                   gaps.end());
    }
    fmt.PrintWarnings(DescribePackageGaps(gaps));

    auto entries = std::move(result).Value();
    std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) {
        return a.object_name < b.object_name;
    });

    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& e : entries) {
            j.push_back({{"object_type", e.object_type},
                         {"object_name", e.object_name},
                         {"object_uri", e.object_uri},
                         {"description", e.description},
                         {"package", e.package_name}});
        }
        fmt.PrintJson(j.dump());
    } else {
        std::vector<std::string> headers = {"Type", "Name", "Package", "Description"};
        std::vector<std::vector<std::string>> rows;
        for (const auto& e : entries) {
            rows.push_back({e.object_type, e.object_name, e.package_name, e.description});
        }
        fmt.PrintTable(headers, rows);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// package exists
// ---------------------------------------------------------------------------
int HandlePackageExists(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    FeatureTimer ft(feature::kPackageRead);  // { duration_ms }

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError("Missing package name. Usage: erpl-adt package exists <name>"));
        return 2;
    }

    auto pkg_result = PackageName::Create(args.positional[0]);
    if (pkg_result.IsErr()) {
        fmt.PrintError(MakeValidationError("Invalid package name: " + pkg_result.Error()));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();
    auto result = ResolvePackageExistence(*session, pkg_result.Value());
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["exists"] = result.Value().exists;
        j["package"] = args.positional[0];
        j["resolved_via"] = ToString(result.Value().resolved_via);
        fmt.PrintJson(j.dump());
    } else {
        if (result.Value().exists) {
            fmt.PrintSuccess("Package exists: " + args.positional[0]);
        } else {
            std::cout << "Package not found: " << args.positional[0] << "\n";
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// discover services
// ---------------------------------------------------------------------------
int HandleDiscoverServices(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();
    XmlCodec codec;
    auto result = Discover(*session, codec);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& disc = result.Value();
    auto workspace_filter = GetFlag(args, "workspace");

    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        nlohmann::json workspaces = nlohmann::json::array();
        for (const auto& ws : disc.workspaces) {
            if (!workspace_filter.empty() && ws.title != workspace_filter) {
                continue;
            }
            nlohmann::json ws_json;
            ws_json["title"] = ws.title;
            nlohmann::json services = nlohmann::json::array();
            for (const auto& s : ws.services) {
                nlohmann::json svc = {{"title", s.title},
                                      {"href", s.href},
                                      {"type", s.type}};
                if (!s.media_types.empty()) {
                    svc["media_types"] = s.media_types;
                }
                if (!s.category_term.empty()) {
                    svc["category_term"] = s.category_term;
                    svc["category_scheme"] = s.category_scheme;
                }
                services.push_back(std::move(svc));
            }
            ws_json["services"] = services;
            workspaces.push_back(std::move(ws_json));
        }
        j["workspaces"] = workspaces;
        j["has_abapgit"] = disc.has_abapgit_support;
        j["has_packages"] = disc.has_packages_support;
        j["has_activation"] = disc.has_activation_support;
        fmt.PrintJson(j.dump());
    } else {
        for (const auto& ws : disc.workspaces) {
            if (!workspace_filter.empty() && ws.title != workspace_filter) {
                continue;
            }
            std::cout << ws.title << " (" << ws.services.size()
                      << (ws.services.size() == 1 ? " service" : " services")
                      << ")\n";
            for (const auto& s : ws.services) {
                std::cout << "  " << s.title;
                // Pad to align hrefs.
                auto pad = (s.title.size() < 30)
                    ? std::string(30 - s.title.size(), ' ')
                    : std::string(2, ' ');
                std::cout << pad << s.href << "\n";
            }
            std::cout << "\n";
        }
        std::cout << "Capabilities:\n";
        std::cout << "  abapGit: " << (disc.has_abapgit_support ? "yes" : "no") << "\n";
        std::cout << "  Packages: " << (disc.has_packages_support ? "yes" : "no") << "\n";
        std::cout << "  Activation: " << (disc.has_activation_support ? "yes" : "no") << "\n";
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw discover
// ---------------------------------------------------------------------------
int HandleBwDiscover(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    auto result = BwDiscover(*session);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& disc = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& s : disc.services) {
            j.push_back({{"scheme", s.scheme},
                         {"term", s.term},
                         {"href", s.href},
                         {"content_type", s.content_type}});
        }
        fmt.PrintJson(j.dump());
    } else {
        std::vector<std::string> headers = {"Scheme", "Term", "URI", "Content-Type"};
        std::vector<std::vector<std::string>> rows;
        for (const auto& s : disc.services) {
            rows.push_back({s.scheme, s.term, s.href, s.content_type});
        }
        fmt.PrintTable(headers, rows);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw search (default action)
// ---------------------------------------------------------------------------
int HandleBwSearch(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Missing search pattern. Usage: erpl-adt bw search <pattern>"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    BwSearchOptions opts;
    opts.query = args.positional[0];
    if (HasFlag(args, "max")) {
        auto max_result = ParseIntInRange(
            GetFlag(args, "max"), 1,
            std::numeric_limits<int>::max(), "--max");
        if (max_result.IsErr()) {
            fmt.PrintError(max_result.Error());
            return 2;
        }
        opts.max_results = max_result.Value();
    }
    if (HasFlag(args, "type")) {
        opts.object_type = GetFlag(args, "type");
    }
    if (HasFlag(args, "subtype")) {
        opts.object_sub_type = GetFlag(args, "subtype");
    }
    if (HasFlag(args, "status")) {
        opts.object_status = GetFlag(args, "status");
    }
    if (HasFlag(args, "changed-by")) {
        opts.changed_by = GetFlag(args, "changed-by");
    }
    if (HasFlag(args, "changed-from")) {
        opts.changed_on_from = GetFlag(args, "changed-from");
    }
    if (HasFlag(args, "changed-to")) {
        opts.changed_on_to = GetFlag(args, "changed-to");
    }
    if (HasFlag(args, "created-by")) {
        opts.created_by = GetFlag(args, "created-by");
    }
    if (HasFlag(args, "created-from")) {
        opts.created_on_from = GetFlag(args, "created-from");
    }
    if (HasFlag(args, "created-to")) {
        opts.created_on_to = GetFlag(args, "created-to");
    }
    if (HasFlag(args, "depends-on-name")) {
        opts.depends_on_name = GetFlag(args, "depends-on-name");
    }
    if (HasFlag(args, "depends-on-type")) {
        opts.depends_on_type = GetFlag(args, "depends-on-type");
    }
    if (HasFlag(args, "infoarea")) {
        opts.info_area = GetFlag(args, "infoarea");
    }
    if (HasFlag(args, "search-desc")) {
        opts.search_in_description = true;
    }
    if (HasFlag(args, "search-name")) {
        opts.search_in_name = true;
    }
    const auto filters = BwPrepareSearchFilters(opts);
    if (filters.IsErr()) {
        fmt.PrintError(filters.Error());
        return filters.Error().ExitCode();
    }

    BwTemplateParams path_params;
    BwTemplateParams query_params{
        {"searchTerm", opts.query},
        {"maxSize", std::to_string(opts.max_results)},
    };
    if (opts.object_type.has_value()) query_params["objectType"] = *opts.object_type;
    if (opts.object_sub_type.has_value()) query_params["objectSubType"] = *opts.object_sub_type;
    if (opts.object_status.has_value()) query_params["objectStatus"] = *opts.object_status;
    if (opts.object_version.has_value()) query_params["objectVersion"] = *opts.object_version;
    if (opts.changed_by.has_value()) query_params["changedBy"] = *opts.changed_by;
    if (opts.changed_on_from.has_value()) query_params["changedOnFrom"] = *opts.changed_on_from;
    if (opts.changed_on_to.has_value()) query_params["changedOnTo"] = *opts.changed_on_to;
    if (opts.created_by.has_value()) query_params["createdBy"] = *opts.created_by;
    if (opts.created_on_from.has_value()) query_params["createdOnFrom"] = *opts.created_on_from;
    if (opts.created_on_to.has_value()) query_params["createdOnTo"] = *opts.created_on_to;
    if (opts.depends_on_name.has_value()) query_params["dependsOnObjectName"] = *opts.depends_on_name;
    if (opts.depends_on_type.has_value()) query_params["dependsOnObjectType"] = *opts.depends_on_type;
    if (opts.info_area.has_value()) query_params["infoArea"] = *opts.info_area;
    if (opts.search_in_description) query_params["searchInDescription"] = "true";
    if (!opts.search_in_name) query_params["searchInName"] = "false";

    // A system whose search has no infoarea filter ignores the parameter and
    // returns the objects of all infoareas, so never send it on a guess. Only
    // a discovery that answered can say so.
    if (opts.info_area.has_value()) {
        const auto discovery = BwDiscover(*session);
        if (discovery.IsErr()) {
            fmt.PrintError(discovery.Error());
            return discovery.Error().ExitCode();
        }
        const auto search_template = BwResolveEndpoint(
            discovery.Value(), "http://www.sap.com/bw/modeling/repo", "bwSearch");
        if (search_template.IsErr() ||
            search_template.Value().find("infoArea") == std::string::npos) {
            auto error = MakeValidationError(
                "The BW search of this system has no infoarea filter");
            error.hint = "'erpl-adt bw xref AREA " + *opts.info_area +
                         "' lists the objects assigned to the infoarea.";
            fmt.PrintError(error);
            return error.ExitCode();
        }
    }
    auto endpoint = ResolveBwEndpoint(
        *session, "http://www.sap.com/bw/modeling/repo", "bwSearch",
        path_params, query_params);
    if (endpoint.IsErr()) {
        fmt.PrintError(endpoint.Error());
        return endpoint.Error().ExitCode();
    }
    opts.endpoint_override = endpoint.Value();

    auto result = BwSearchObjectsDetailed(*session, opts);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    if (result.Value().feed_incomplete) {
        fmt.PrintWarnings({"There are more objects than the " +
                           std::to_string(result.Value().results.size()) +
                           " shown; raise --max or narrow the search"});
    }
    const auto& items = result.Value().results;
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& r : items) {
            nlohmann::json obj = {{"name", r.name},
                                  {"type", r.type},
                                  {"subtype", r.subtype},
                                  {"description", r.description},
                                  {"version", r.version},
                                  {"status", r.status},
                                  {"uri", r.uri}};
            if (!r.technical_name.empty()) obj["technical_name"] = r.technical_name;
            if (!r.last_changed.empty()) obj["last_changed"] = r.last_changed;
            j.push_back(std::move(obj));
        }
        fmt.PrintJson(j.dump());
    } else {
        std::vector<std::string> headers = {"Name", "Type", "Status", "Description", "Changed", "URI"};
        std::vector<std::vector<std::string>> rows;
        for (const auto& r : items) {
            rows.push_back({r.name, r.type, r.status, r.description, r.last_changed, r.uri});
        }
        fmt.PrintTable(headers, rows);
    }
    return 0;
}

// Fields and mappings of a CompositeProvider, as `bw read` and `bw read-hcpr`
// show them.
void PrintHcprTables(const OutputFormatter& fmt, const BwHcprDetail& detail) {
    const auto fields = BwHcprFieldTable(detail);
    if (!fields.rows.empty()) {
        std::cout << "\n";
        fmt.PrintTable(fields.headers, fields.rows);
    }
    const auto mappings = BwHcprMappingTable(detail);
    if (!mappings.rows.empty()) {
        std::cout << "\n";
        fmt.PrintTable(mappings.headers, mappings.rows);
    }
}

// ---------------------------------------------------------------------------
// bw read
// ---------------------------------------------------------------------------
int HandleBwRead(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    bool has_uri = HasFlag(args, "uri");
    if (args.positional.size() < 2 && !has_uri) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw read <type> <name> [--version=a|m|d]\n"
            "   or: erpl-adt bw read --uri <path>"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    BwReadOptions opts;
    if (args.positional.size() >= 1) {
        opts.object_type = args.positional[0];
    }
    if (args.positional.size() >= 2) {
        opts.object_name = args.positional[1];
    }
    opts.version = GetFlag(args, "version", "a");
    if (HasFlag(args, "source-system")) {
        opts.source_system = GetFlag(args, "source-system");
    }
    if (has_uri) {
        opts.uri = GetFlag(args, "uri");
    }
    opts.raw = HasFlag(args, "raw");

    if (!has_uri && !opts.object_type.empty() && !opts.object_name.empty()) {
        BwTemplateParams path_params = BuildBwObjectPathParams(opts);
        BwTemplateParams query_params;
        auto scheme = "http://www.sap.com/bw/modeling/" + ToLowerCopy(opts.object_type);
        auto term = ToLowerCopy(opts.object_type);
        // Prefer the template that carries {version}: the first template a
        // type advertises is rel="self", which has no version segment, and
        // letting it win drops --version on the floor (issue #41).
        auto endpoint = ResolveBwEndpoint(
            *session, scheme, term, path_params, query_params,
            opts.version.empty() ? "self" : "latest-version");
        // A template with a variable we do not know leaves the built-in path.
        if (endpoint.IsOk()) {
            opts.uri = endpoint.Value();
        }
    }

    // Resolve content type from discovery (best-effort)
    if (!opts.object_type.empty()) {
        auto disc = BwDiscover(*session);
        if (disc.IsOk()) {
            auto ct = BwResolveContentType(disc.Value(), opts.object_type);
            if (!ct.empty()) {
                opts.content_type = ct;
            }
        }
    }

    auto result = BwReadObject(*session, opts);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& meta = result.Value();
    if (opts.raw) {
        std::cout << meta.raw_xml;
        return 0;
    }

    // How the object behaves is in child elements the generic metadata does not
    // carry.
    BwStructuredOptions structured_options;
    structured_options.object_type = opts.object_type;
    structured_options.source_system = opts.source_system.value_or("");
    structured_options.routine_source = HasFlag(args, "with-routine-source");
    const auto structured = BwReadStructuredDefinition(*session, meta, structured_options);
    fmt.PrintWarnings(structured.warnings);

    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["name"] = meta.name;
        j["type"] = meta.type;
        j["description"] = meta.description;
        j["version"] = meta.version;
        j["status"] = meta.status;
        j["package"] = meta.package_name;
        j["last_changed_by"] = meta.last_changed_by;
        j["last_changed_at"] = meta.last_changed_at;
        if (!meta.sub_type.empty()) j["sub_type"] = meta.sub_type;
        if (!meta.long_description.empty()) j["long_description"] = meta.long_description;
        if (!meta.short_description.empty()) j["short_description"] = meta.short_description;
        if (!meta.content_state.empty()) j["content_state"] = meta.content_state;
        if (!meta.info_area.empty()) j["info_area"] = meta.info_area;
        if (!meta.responsible.empty()) j["responsible"] = meta.responsible;
        if (!meta.created_at.empty()) j["created_at"] = meta.created_at;
        if (!meta.language.empty()) j["language"] = meta.language;
        if (!meta.media_type.empty()) j["media_type"] = meta.media_type;
        if (!structured.key.empty()) j[structured.key] = structured.json;
        if (!structured.warnings.empty()) j["warnings"] = structured.warnings;
        if (!meta.properties.empty()) {
            nlohmann::json props = nlohmann::json::object();
            for (const auto& kv : meta.properties) {
                props[kv.first] = kv.second;
            }
            j["properties"] = props;
        }
        fmt.PrintJson(j.dump());
    } else {
        // Build detail sections for tree view
        std::string title = meta.type + " " + meta.name;
        if (!meta.long_description.empty()) {
            title += " — " + meta.long_description;
        } else if (!meta.short_description.empty()) {
            title += " — " + meta.short_description;
        } else if (!meta.description.empty()) {
            title += " — " + meta.description;
        }

        OutputFormatter::DetailSection main_section;
        if (!meta.description.empty())
            main_section.entries.emplace_back("Description", meta.description);
        if (!meta.sub_type.empty())
            main_section.entries.emplace_back("Sub Type", meta.sub_type);
        main_section.entries.emplace_back("Version", meta.version);

        // Status line: combine status and content_state
        if (!meta.status.empty()) {
            std::string status_str = meta.status;
            if (!meta.content_state.empty())
                status_str += " (" + meta.content_state + ")";
            main_section.entries.emplace_back("Status", status_str);
        }
        if (!meta.info_area.empty())
            main_section.entries.emplace_back("Info Area", meta.info_area);
        if (!meta.package_name.empty())
            main_section.entries.emplace_back("Package", meta.package_name);
        if (!meta.responsible.empty())
            main_section.entries.emplace_back("Responsible", meta.responsible);
        if (!meta.last_changed_by.empty()) {
            std::string changed = meta.last_changed_by;
            if (!meta.last_changed_at.empty())
                changed += " at " + meta.last_changed_at;
            main_section.entries.emplace_back("Changed", changed);
        }
        if (!meta.created_at.empty())
            main_section.entries.emplace_back("Created", meta.created_at);
        if (!meta.language.empty())
            main_section.entries.emplace_back("Language", meta.language);

        std::vector<OutputFormatter::DetailSection> sections;
        sections.push_back(std::move(main_section));

        if (!structured.key.empty()) {
            OutputFormatter::DetailSection section;
            section.title = structured.title;
            section.entries = structured.lines;
            sections.push_back(std::move(section));
        }

        // Properties sub-section
        if (!meta.properties.empty()) {
            OutputFormatter::DetailSection props_section;
            props_section.title = "Properties";
            for (const auto& kv : meta.properties) {
                props_section.entries.emplace_back(kv.first, kv.second);
            }
            sections.push_back(std::move(props_section));
        }

        fmt.PrintDetail(title, sections);
        if (structured.hcpr) PrintHcprTables(fmt, *structured.hcpr);
        if (structured.rsds && !structured.rsds->fields.empty()) {
            const auto table = BwRsdsFieldTable(*structured.rsds);
            fmt.PrintTable(table.headers, table.rows);
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw lock
// ---------------------------------------------------------------------------
int HandleBwLock(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.size() < 2) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw lock <type> <name>"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();
    session->SetStateful(true);

    BwLockOptions lock_options;
    lock_options.object_type = args.positional[0];
    lock_options.object_name = args.positional[1];
    lock_options.activity = GetFlag(args, "activity", "CHAN");
    if (HasFlag(args, "parent-name")) {
        lock_options.parent_name = GetFlag(args, "parent-name");
    }
    if (HasFlag(args, "parent-type")) {
        lock_options.parent_type = GetFlag(args, "parent-type");
    }
    lock_options.context_headers = ParseBwContextHeaders(args);
    lock_options.content_type = BwObjectMediaType(*session, lock_options.object_type);

    auto result = BwLockObject(*session, lock_options);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto saved_session = MaybeSaveSession(*session, args);
    if (saved_session.IsErr()) {
        fmt.PrintError(saved_session.Error());
        return saved_session.Error().ExitCode();
    }

    const auto& lock = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["lock_handle"] = lock.lock_handle;
        j["transport"] = lock.transport_number;
        j["timestamp"] = lock.timestamp;
        j["package"] = lock.package_name;
        j["is_local"] = lock.is_local;
        if (!lock.transport_text.empty()) j["transport_text"] = lock.transport_text;
        if (!lock.transport_owner.empty()) j["transport_owner"] = lock.transport_owner;
        fmt.PrintJson(j.dump());
    } else {
        std::cout << "Locked: " << args.positional[0] << " "
                  << args.positional[1] << "\n";
        std::cout << "  Handle: " << lock.lock_handle << "\n";
        if (!lock.transport_number.empty()) {
            std::cout << "  Transport: " << lock.transport_number;
            if (!lock.transport_text.empty()) std::cout << " (" << lock.transport_text << ")";
            if (!lock.transport_owner.empty()) std::cout << " [" << lock.transport_owner << "]";
            std::cout << "\n";
        }
        if (!lock.timestamp.empty())
            std::cout << "  Timestamp: " << lock.timestamp << "\n";
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw unlock
// ---------------------------------------------------------------------------
int HandleBwUnlock(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.size() < 2) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw unlock <type> <name>"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    auto result = BwUnlockObject(*session, args.positional[0], args.positional[1],
                                 BwObjectMediaType(*session, args.positional[0]));
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    session->SetStateful(false);
    MaybeDeleteSessionFile(args);
    fmt.PrintSuccess("Unlocked: " + args.positional[0] + " " + args.positional[1]);
    return 0;
}

// ---------------------------------------------------------------------------
// bw save
// ---------------------------------------------------------------------------
int HandleBwSave(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.size() < 2) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw save <type> <name> --lock-handle=... < file.xml"));
        return 2;
    }

    auto lock_handle = GetFlag(args, "lock-handle");
    if (lock_handle.empty()) {
        fmt.PrintError(MakeValidationError("Missing --lock-handle flag"));
        return 2;
    }

    // Content comes from --file or, as before, from stdin.
    std::string content;
    if (HasFlag(args, "file")) {
        std::ifstream ifs(GetFlag(args, "file"));
        if (!ifs) {
            fmt.PrintError(MakeValidationError("Unable to read --file path"));
            return 2;
        }
        std::ostringstream buffer;
        buffer << ifs.rdbuf();
        content = buffer.str();
    } else {
        std::ostringstream ss;
        ss << std::cin.rdbuf();
        content = ss.str();
    }
    if (content.empty()) {
        fmt.PrintError(MakeValidationError(
            "No content: pass --file <path> or pipe the XML on stdin"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    BwSaveOptions opts;
    opts.object_type = args.positional[0];
    opts.object_name = args.positional[1];
    opts.content = std::move(content);
    opts.lock_handle = lock_handle;
    opts.version = GetFlag(args, "version", "m");
    opts.transport = GetFlag(args, "transport");
    opts.timestamp = GetFlag(args, "timestamp");
    opts.context_headers = ParseBwContextHeaders(args);
    opts.content_type = BwObjectMediaType(*session, opts.object_type);

    auto result = BwSaveObject(*session, opts);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    fmt.PrintSuccess("Saved: " + args.positional[0] + " " + args.positional[1]);
    return 0;
}

// ---------------------------------------------------------------------------
// bw delete
// ---------------------------------------------------------------------------
int HandleBwDelete(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.size() < 2) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw delete <type> <name> --lock-handle=..."));
        return 2;
    }

    auto lock_handle = GetFlag(args, "lock-handle");
    if (lock_handle.empty()) {
        fmt.PrintError(MakeValidationError("Missing --lock-handle flag"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    BwDeleteOptions opts;
    opts.object_type = args.positional[0];
    opts.object_name = args.positional[1];
    opts.lock_handle = lock_handle;
    opts.transport = GetFlag(args, "transport");
    opts.context_headers = ParseBwContextHeaders(args);
    opts.content_type = BwObjectMediaType(*session, opts.object_type);

    auto result = BwDeleteObject(*session, opts);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    fmt.PrintSuccess("Deleted: " + args.positional[0] + " " + args.positional[1]);
    return 0;
}

// ---------------------------------------------------------------------------
// bw activate
// ---------------------------------------------------------------------------
int HandleBwActivate(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.size() < 2) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw activate <type> <name> [<name2> ...]"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    BwActivateOptions opts;

    // First positional is type, rest are names
    auto type = args.positional[0];
    for (size_t i = 1; i < args.positional.size(); ++i) {
        BwActivationObject obj;
        obj.name = args.positional[i];
        obj.type = type;
        obj.uri = BwObjectPath(type, args.positional[i], "m");
        opts.objects.push_back(std::move(obj));
    }

    std::string mode = "activate";
    if (HasFlag(args, "validate")) {
        opts.mode = BwActivationMode::Validate;
        mode = "validate";
    } else if (HasFlag(args, "simulate")) {
        opts.mode = BwActivationMode::Simulate;
        mode = "simulate";
    } else if (HasFlag(args, "background")) {
        opts.mode = BwActivationMode::Background;
        mode = "background";
    }
    const bool checks_only = mode == "validate" || mode == "simulate";
    opts.force = HasFlag(args, "force");
    opts.exec_checks = HasFlag(args, "exec-check");
    opts.with_cto = HasFlag(args, "with-cto");
    opts.sort = HasFlag(args, "sort");
    opts.only_inactive = HasFlag(args, "only-ina");
    if (HasFlag(args, "transport")) {
        opts.transport = GetFlag(args, "transport");
    }
    // Pass a lock we already hold, so the backend does not have to take its
    // own (and fail because we are holding it).
    opts.lock_handle = GetFlag(args, "lock-handle");
    if (opts.mode == BwActivationMode::Background) {
        // The BW activation route has no async variant — it checks and
        // activates in the request. Say so rather than pretending a job was
        // started and returning an empty GUID.
        std::cerr << "Note: this backend activates synchronously; "
                     "--background has no effect.\n";
    }

    {
        // Resolve the endpoint that matches the mode: a check-only run has its
        // own collection, and taking the activation one would activate the
        // object the user asked us only to check.
        BwTemplateParams path_params;
        BwTemplateParams query_params;
        auto endpoint = ResolveBwEndpoint(
            *session,
            checks_only ? "http://www.sap.com/bw/modeling/checkrun"
                        : "http://www.sap.com/bw/modeling/activation",
            checks_only ? "check" : "activate",
            path_params,
            query_params);
        if (endpoint.IsOk()) {
            opts.endpoint_override = endpoint.Value();
        }
    }

    auto result = BwActivateObjects(*session, opts);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& act = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["success"] = act.success;
        j["mode"] = mode;
        if (!act.job_guid.empty()) j["job_guid"] = act.job_guid;
        nlohmann::json msgs = nlohmann::json::array();
        for (const auto& m : act.messages) {
            msgs.push_back({{"severity", m.severity},
                            {"text", m.text},
                            {"object_name", m.object_name},
                            {"object_type", m.object_type}});
        }
        j["messages"] = msgs;
        fmt.PrintJson(j.dump());
    } else {
        if (act.success) {
            fmt.PrintSuccess(checks_only ? "Check found no errors; nothing was activated"
                                         : "Activation successful");
        } else {
            std::cerr << (checks_only ? "Check found errors; nothing was activated\n"
                                      : "Activation completed with errors\n");
        }
        if (!act.job_guid.empty()) {
            std::cout << "Job GUID: " << act.job_guid << "\n";
        }
        for (const auto& m : act.messages) {
            std::cout << "  [" << m.severity << "] " << m.text << "\n";
        }
    }
    return act.success ? 0 : 5;
}

// ---------------------------------------------------------------------------
// bw xref
// ---------------------------------------------------------------------------
int HandleBwXref(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.size() < 2) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw xref <type> <name> [flags]"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    BwXrefOptions opts;
    opts.object_type = args.positional[0];
    opts.object_name = args.positional[1];
    if (HasFlag(args, "version")) {
        opts.object_version = GetFlag(args, "version");
    }
    if (HasFlag(args, "association")) {
        opts.association = GetFlag(args, "association");
    }
    if (HasFlag(args, "assoc-type")) {
        opts.associated_object_type = GetFlag(args, "assoc-type");
    }
    if (HasFlag(args, "max")) {
        auto max_result = ParseIntInRange(
            GetFlag(args, "max"), 1,
            std::numeric_limits<int>::max(), "--max");
        if (max_result.IsErr()) {
            fmt.PrintError(max_result.Error());
            return 2;
        }
        opts.max_results = max_result.Value();
    }

    BwTemplateParams path_params;
    BwTemplateParams query_params{
        {"objectType", opts.object_type},
        {"objectName", opts.object_name},
    };
    if (opts.object_version.has_value()) query_params["objectVersion"] = *opts.object_version;
    if (opts.association.has_value()) query_params["association"] = *opts.association;
    if (opts.associated_object_type.has_value()) query_params["associatedObjectType"] = *opts.associated_object_type;

    auto endpoint = ResolveBwEndpoint(
        *session, "http://www.sap.com/bw/modeling/repo", "xref",
        path_params, query_params);
    if (endpoint.IsErr()) {
        fmt.PrintError(endpoint.Error());
        return endpoint.Error().ExitCode();
    }
    opts.endpoint_override = endpoint.Value();

    auto result = BwGetXrefsDetailed(*session, opts);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    if (result.Value().feed_incomplete) {
        fmt.PrintWarnings({"There are more references than the " +
                           std::to_string(result.Value().entries.size()) +
                           " shown; set a higher --max"});
    }
    const auto& items = result.Value().entries;
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& r : items) {
            j.push_back({{"name", r.name},
                         {"type", r.type},
                         {"association_type", r.association_type},
                         {"association_label", r.association_label},
                         {"version", r.version},
                         {"status", r.status},
                         {"description", r.description},
                         {"uri", r.uri}});
        }
        fmt.PrintJson(j.dump());
    } else {
        std::vector<std::string> headers = {"Name", "Type", "Association", "Description", "URI"};
        std::vector<std::vector<std::string>> rows;
        for (const auto& r : items) {
            rows.push_back({r.name, r.type, r.association_label, r.description, r.uri});
        }
        fmt.PrintTable(headers, rows);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw nodes
// ---------------------------------------------------------------------------
int HandleBwNodes(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.size() < 2) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw nodes <type> <name> [flags]"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    BwNodesOptions opts;
    opts.object_type = args.positional[0];
    opts.object_name = args.positional[1];
    opts.datasource = HasFlag(args, "datasource");
    if (HasFlag(args, "child-name")) {
        opts.child_name = GetFlag(args, "child-name");
    }
    if (HasFlag(args, "child-type")) {
        opts.child_type = GetFlag(args, "child-type");
    }

    BwTemplateParams path_params{
        {"objectType", opts.object_type},
        {"objectName", opts.object_name},
    };
    BwTemplateParams query_params;
    if (opts.child_name.has_value()) query_params["childName"] = *opts.child_name;
    if (opts.child_type.has_value()) query_params["childType"] = *opts.child_type;

    // The first template lists all children and has no filter; the filters
    // belong to the one for a single child.
    auto endpoint = ResolveBwEndpoint(
        *session,
        "http://www.sap.com/bw/modeling/repo",
        opts.datasource ? "datasourcenodes" : "nodes",
        path_params, query_params,
        query_params.empty() ? "" : "http://www.sap.com/bw/modeling/relations:child");
    if (endpoint.IsErr()) {
        fmt.PrintError(endpoint.Error());
        return endpoint.Error().ExitCode();
    }
    opts.endpoint_override = endpoint.Value();

    auto result = BwGetNodes(*session, opts);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& items = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& r : items) {
            j.push_back({{"name", r.name},
                         {"type", r.type},
                         {"subtype", r.subtype},
                         {"description", r.description},
                         {"version", r.version},
                         {"status", r.status},
                         {"uri", r.uri}});
        }
        fmt.PrintJson(j.dump());
    } else {
        std::vector<std::string> headers = {"Name", "Type", "Subtype", "Status", "Description"};
        std::vector<std::vector<std::string>> rows;
        for (const auto& r : items) {
            rows.push_back({r.name, r.type, r.subtype, r.status, r.description});
        }
        fmt.PrintTable(headers, rows);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw search-md
// ---------------------------------------------------------------------------
int HandleBwSearchMetadata(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    auto result = BwGetSearchMetadata(*session);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& entries = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& e : entries) {
            nlohmann::json row{
                {"name", e.name},
                {"value", e.value},
                {"description", e.description},
                {"category", e.category}};
            j.push_back(std::move(row));
        }
        fmt.PrintJson(j.dump());
    } else {
        std::vector<std::string> headers = {"Name", "Value", "Category", "Description"};
        std::vector<std::vector<std::string>> rows;
        for (const auto& e : entries) {
            rows.push_back({e.name, e.value, e.category, e.description});
        }
        fmt.PrintTable(headers, rows);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw favorites (sub-actions: list, clear)
// ---------------------------------------------------------------------------
int HandleBwFavorites(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    auto sub_action = args.positional.empty() ? "list" : args.positional[0];

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    if (sub_action == "clear") {
        auto result = BwDeleteAllBackendFavorites(*session);
        if (result.IsErr()) {
            fmt.PrintError(result.Error());
            return result.Error().ExitCode();
        }
        fmt.PrintSuccess("BW backend favorites cleared");
        return 0;
    }

    if (sub_action != "list") {
        fmt.PrintError(MakeValidationError(
            "Unknown favorites action: " + sub_action + ". Use list or clear."));
        return 2;
    }

    auto result = BwListBackendFavorites(*session);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& favorites = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& f : favorites) {
            j.push_back({{"name", f.name},
                         {"type", f.type},
                         {"description", f.description},
                         {"uri", f.uri}});
        }
        fmt.PrintJson(j.dump());
    } else {
        std::vector<std::string> headers = {"Name", "Type", "Description", "URI"};
        std::vector<std::vector<std::string>> rows;
        for (const auto& f : favorites) {
            rows.push_back({f.name, f.type, f.description, f.uri});
        }
        fmt.PrintTable(headers, rows);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw nodepath
// ---------------------------------------------------------------------------
int HandleBwNodePath(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    std::string object_uri;
    if (HasFlag(args, "object-uri")) {
        object_uri = GetFlag(args, "object-uri");
    } else if (!args.positional.empty()) {
        object_uri = args.positional[0];
    }

    if (object_uri.empty()) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw nodepath --object-uri <bw object uri>"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    auto result = BwGetNodePath(*session, object_uri);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& nodes = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& n : nodes) {
            j.push_back({{"name", n.name},
                         {"type", n.type},
                         {"uri", n.uri}});
        }
        fmt.PrintJson(j.dump());
    } else {
        std::vector<std::string> headers = {"Name", "Type", "URI"};
        std::vector<std::vector<std::string>> rows;
        for (const auto& n : nodes) {
            rows.push_back({n.name, n.type, n.uri});
        }
        fmt.PrintTable(headers, rows);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw applog
// ---------------------------------------------------------------------------
int HandleBwApplicationLog(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    // The mandatory parameters are defaulted in BwGetApplicationLog, so the
    // CLI and the MCP tool behave the same; only explicit flags are passed.
    BwApplicationLogOptions opts;
    if (HasFlag(args, "username")) opts.username = GetFlag(args, "username");
    if (HasFlag(args, "start")) opts.start_timestamp = GetFlag(args, "start");
    if (HasFlag(args, "end")) opts.end_timestamp = GetFlag(args, "end");

    auto result = BwGetApplicationLog(*session, opts);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& logs = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& l : logs) {
            j.push_back({{"identifier", l.identifier},
                         {"user", l.user},
                         {"timestamp", l.timestamp},
                         {"severity", l.severity},
                         {"text", l.text}});
        }
        fmt.PrintJson(j.dump());
    } else {
        std::vector<std::string> headers = {"Identifier", "User", "Timestamp", "Severity", "Text"};
        std::vector<std::vector<std::string>> rows;
        for (const auto& l : logs) {
            rows.push_back({l.identifier, l.user, l.timestamp, l.severity, l.text});
        }
        fmt.PrintTable(headers, rows);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw message
// ---------------------------------------------------------------------------
int HandleBwMessage(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.size() < 2) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw message <identifier> <textype> [--msgv1=...] [--msgv2=...] [--msgv3=...] [--msgv4=...]"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    BwMessageTextOptions opts;
    opts.identifier = args.positional[0];
    opts.text_type = args.positional[1];
    if (HasFlag(args, "msgv1")) opts.msgv1 = GetFlag(args, "msgv1");
    if (HasFlag(args, "msgv2")) opts.msgv2 = GetFlag(args, "msgv2");
    if (HasFlag(args, "msgv3")) opts.msgv3 = GetFlag(args, "msgv3");
    if (HasFlag(args, "msgv4")) opts.msgv4 = GetFlag(args, "msgv4");

    auto result = BwGetMessageText(*session, opts);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& message = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j{
            {"identifier", message.identifier},
            {"text_type", message.text_type},
            {"text", message.text}};
        fmt.PrintJson(j.dump());
    } else {
        std::cout << message.text << "\n";
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw validate
// ---------------------------------------------------------------------------
int HandleBwValidate(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.size() < 2) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw validate <type> <name> [--action=validate]"));
        return 2;
    }

    BwValidationOptions opts;
    opts.object_type = args.positional[0];
    opts.object_name = args.positional[1];
    // The backend accepts exists / new / standard_transport / is_plannable and
    // rejects anything else with "Action '<x>' is not valid" — the old default
    // "validate" was never one of them.
    opts.action = GetFlag(args, "action", "exists");

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    auto result = BwValidateObject(*session, opts);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& messages = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& m : messages) {
            j.push_back({{"severity", m.severity},
                         {"text", m.text},
                         {"object_type", m.object_type},
                         {"object_name", m.object_name},
                         {"code", m.code}});
        }
        fmt.PrintJson(j.dump());
    } else {
        std::vector<std::string> headers = {"Severity", "Code", "Type", "Name", "Text"};
        std::vector<std::vector<std::string>> rows;
        for (const auto& m : messages) {
            rows.push_back({m.severity, m.code, m.object_type, m.object_name, m.text});
        }
        fmt.PrintTable(headers, rows);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw move (sub-actions: list)
// ---------------------------------------------------------------------------
int HandleBwMove(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    auto sub_action = args.positional.empty() ? "list" : args.positional[0];
    if (sub_action != "list") {
        fmt.PrintError(MakeValidationError(
            "Unknown move action: " + sub_action + ". Use list."));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    auto result = BwListMoveRequests(*session);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& entries = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& e : entries) {
            j.push_back({{"request", e.request},
                         {"owner", e.owner},
                         {"status", e.status},
                         {"description", e.description}});
        }
        fmt.PrintJson(j.dump());
    } else {
        std::vector<std::string> headers = {"Request", "Owner", "Status", "Description"};
        std::vector<std::vector<std::string>> rows;
        for (const auto& e : entries) {
            rows.push_back({e.request, e.owner, e.status, e.description});
        }
        fmt.PrintTable(headers, rows);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw create
// ---------------------------------------------------------------------------
int HandleBwCreate(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    if (args.positional.size() < 2) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw create <type> <name> [--package=...] [--copy-from-name=...] [--copy-from-type=...] [--file=...]"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    BwCreateOptions opts;
    opts.object_type = args.positional[0];
    opts.object_name = args.positional[1];
    if (HasFlag(args, "package")) opts.package_name = GetFlag(args, "package");
    if (HasFlag(args, "copy-from-name")) opts.copy_from_name = GetFlag(args, "copy-from-name");
    if (HasFlag(args, "copy-from-type")) opts.copy_from_type = GetFlag(args, "copy-from-type");
    // Creating locks the new object; keep the lock only when the caller is
    // running a stateful workflow that can release it later.
    opts.keep_lock = HasFlag(args, "keep-lock");
    if (HasFlag(args, "file")) {
        std::ifstream ifs(GetFlag(args, "file"));
        if (!ifs) {
            fmt.PrintError(MakeValidationError("Unable to read --file path"));
            return 2;
        }
        std::ostringstream buffer;
        buffer << ifs.rdbuf();
        opts.content = buffer.str();
    }

    // Resolve the media type from discovery (best-effort); a system that
    // advertises a different version wins over the built-in default.
    auto disc = BwDiscover(*session);
    if (disc.IsOk()) {
        auto ct = BwResolveContentType(disc.Value(), opts.object_type);
        if (!ct.empty()) {
            opts.content_type = ct;
        }
    }

    auto result = BwCreateObject(*session, opts);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["uri"] = result.Value().uri;
        j["http_status"] = result.Value().http_status;
        fmt.PrintJson(j.dump());
    } else {
        std::cout << "Created: " << opts.object_type << " " << opts.object_name << "\n";
        std::cout << "  URI: " << result.Value().uri << "\n";
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw valuehelp
// ---------------------------------------------------------------------------
int HandleBwValueHelp(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw valuehelp <domain> [--query='k=v&k2=v2'] [--max=100] [--pattern=...]"));
        return 2;
    }

    BwValueHelpOptions opts;
    opts.domain = args.positional[0];
    if (HasFlag(args, "query")) opts.raw_query = GetFlag(args, "query");
    if (HasFlag(args, "max")) {
        auto max_result = ParseIntInRange(GetFlag(args, "max"), 1, 100000, "--max");
        if (max_result.IsErr()) {
            fmt.PrintError(max_result.Error());
            return 2;
        }
        opts.max_rows = max_result.Value();
    }
    if (HasFlag(args, "pattern")) opts.pattern = GetFlag(args, "pattern");
    if (HasFlag(args, "type")) opts.object_type = GetFlag(args, "type");
    if (HasFlag(args, "infoprovider")) opts.infoprovider = GetFlag(args, "infoprovider");

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    auto result = BwGetValueHelp(*session, opts);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& rows = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& row : rows) {
            nlohmann::json r = nlohmann::json::object();
            for (const auto& [k, v] : row.fields) r[k] = v;
            j.push_back(std::move(r));
        }
        fmt.PrintJson(j.dump());
    } else {
        std::cout << "Rows: " << rows.size() << "\n";
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw virtualfolders
// ---------------------------------------------------------------------------
int HandleBwVirtualFolders(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    std::optional<std::string> package_name;
    std::optional<std::string> object_type;
    std::optional<std::string> user_name;
    if (HasFlag(args, "package")) package_name = GetFlag(args, "package");
    if (HasFlag(args, "type")) object_type = GetFlag(args, "type");
    if (HasFlag(args, "user")) user_name = GetFlag(args, "user");

    auto result = BwGetVirtualFolders(*session, package_name, object_type, user_name);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& row : result.Value()) {
            nlohmann::json r = nlohmann::json::object();
            for (const auto& [k, v] : row.fields) r[k] = v;
            j.push_back(std::move(r));
        }
        fmt.PrintJson(j.dump());
    } else {
        std::cout << "Rows: " << result.Value().size() << "\n";
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw datavolumes
// ---------------------------------------------------------------------------
int HandleBwDataVolumes(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    std::optional<std::string> infoprovider;
    std::optional<int> max_rows;
    if (HasFlag(args, "infoprovider")) infoprovider = GetFlag(args, "infoprovider");
    if (HasFlag(args, "max")) {
        auto max_result = ParseIntInRange(GetFlag(args, "max"), 1, 100000, "--max");
        if (max_result.IsErr()) {
            fmt.PrintError(max_result.Error());
            return 2;
        }
        max_rows = max_result.Value();
    }

    auto result = BwGetDataVolumes(*session, infoprovider, max_rows);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& row : result.Value()) {
            nlohmann::json r = nlohmann::json::object();
            for (const auto& [k, v] : row.fields) r[k] = v;
            j.push_back(std::move(r));
        }
        fmt.PrintJson(j.dump());
    } else {
        std::cout << "Rows: " << result.Value().size() << "\n";
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw reporting
// ---------------------------------------------------------------------------
int HandleBwReporting(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw reporting <compid> [--dbgmode] [--metadata-only] [--incl-metadata]"));
        return 2;
    }
    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    BwReportingOptions opts;
    opts.compid = args.positional[0];
    opts.dbgmode = HasFlag(args, "dbgmode");
    opts.metadata_only = HasFlag(args, "metadata-only");
    opts.incl_metadata = HasFlag(args, "incl-metadata");
    opts.incl_object_values = HasFlag(args, "incl-object-values");
    opts.incl_except_def = HasFlag(args, "incl-except-def");
    opts.compact_mode = HasFlag(args, "compact-mode");
    if (HasFlag(args, "from-row")) {
        auto p = ParseIntInRange(GetFlag(args, "from-row"), 0, 1000000, "--from-row");
        if (p.IsErr()) {
            fmt.PrintError(p.Error());
            return 2;
        }
        opts.from_row = p.Value();
    }
    if (HasFlag(args, "to-row")) {
        auto p = ParseIntInRange(GetFlag(args, "to-row"), 0, 1000000, "--to-row");
        if (p.IsErr()) {
            fmt.PrintError(p.Error());
            return 2;
        }
        opts.to_row = p.Value();
    }

    auto result = BwGetReportingMetadata(*session, opts);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& row : result.Value()) {
            nlohmann::json r = nlohmann::json::object();
            for (const auto& [k, v] : row.fields) r[k] = v;
            j.push_back(std::move(r));
        }
        fmt.PrintJson(j.dump());
    } else {
        std::cout << "Records: " << result.Value().size() << "\n";
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw qprops
// ---------------------------------------------------------------------------
int HandleBwQueryProperties(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw qprops <infoprovider> [--type=<tlogo>] "
            "[--version=<a|m>]"));
        return 2;
    }
    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    auto result = BwGetQueryProperties(*session, args.positional[0],
                                       GetFlag(args, "type"),
                                       GetFlag(args, "version"));
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& row : result.Value()) {
            nlohmann::json r = nlohmann::json::object();
            for (const auto& [k, v] : row.fields) r[k] = v;
            j.push_back(std::move(r));
        }
        fmt.PrintJson(j.dump());
    } else {
        std::cout << "Records: " << result.Value().size() << "\n";
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw read-trfn
// ---------------------------------------------------------------------------
int HandleBwReadTrfn(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw read-trfn <name> [--version=a|m|d]"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    auto name = args.positional[0];
    auto version = GetFlag(args, "version", "a");

    // Resolve content type from discovery (best-effort)
    std::string resolved_ct;
    {
        auto disc = BwDiscover(*session);
        if (disc.IsOk()) {
            resolved_ct = BwResolveContentType(disc.Value(), "TRFN");
        }
    }

    auto result = BwReadTransformation(*session, name, version, resolved_ct);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    auto detail = std::move(result).Value();
    if (HasFlag(args, "with-routine-source")) {
        BwReadTrfnRoutineSources(*session, detail);
    }
    fmt.PrintWarnings(detail.warnings);
    if (fmt.IsJsonMode()) {
        fmt.PrintJson(BwTransformationToJson(detail).dump());
    } else {
        std::cout << "Transformation: " << detail.name << "\n";
        if (!detail.description.empty())
            std::cout << "  Description: " << detail.description << "\n";
        std::cout << "  Source: " << detail.source_type << " " << detail.source_name << "\n";
        std::cout << "  Target: " << detail.target_type << " " << detail.target_name << "\n";
        for (const auto& [label, value] : BwTransformationLines(detail)) {
            std::cout << "  " << label << ": " << value << "\n";
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw read-adso
// ---------------------------------------------------------------------------
int HandleBwReadAdso(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw read-adso <name> [--version=a|m|d]"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    auto name = args.positional[0];
    auto version = GetFlag(args, "version", "a");

    // Resolve content type from discovery (best-effort)
    std::string resolved_ct;
    {
        auto disc = BwDiscover(*session);
        if (disc.IsOk()) {
            resolved_ct = BwResolveContentType(disc.Value(), "ADSO");
        }
    }

    auto result = BwReadAdsoDetail(*session, name, version, resolved_ct);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& detail = result.Value();
    fmt.PrintWarnings(detail.warnings);
    if (fmt.IsJsonMode()) {
        fmt.PrintJson(BwAdsoDetailToJson(detail).dump());
    } else {
        std::cout << "ADSO: " << detail.name << "\n";
        if (!detail.description.empty())
            std::cout << "  Description: " << detail.description << "\n";
        if (!detail.package_name.empty())
            std::cout << "  Package: " << detail.package_name << "\n";
        for (const auto& [label, value] : BwAdsoLines(detail)) {
            std::cout << "  " << label << ": " << value << "\n";
        }
        if (!detail.fields.empty()) {
            std::cout << "\n";
            const auto table = BwAdsoFieldTable(detail);
            fmt.PrintTable(table.headers, table.rows);
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw read-iobj
// ---------------------------------------------------------------------------
int HandleBwReadIobj(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw read-iobj <name> [--version=a|m|d]"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    // Without --content-type the reader negotiates with discovery.
    auto result = BwReadInfoObjectDetail(*session, args.positional[0],
                                         GetFlag(args, "version", "a"),
                                         GetFlag(args, "content-type", ""));
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& detail = result.Value();
    fmt.PrintWarnings(detail.warnings);
    if (fmt.IsJsonMode()) {
        fmt.PrintJson(BwInfoObjectToJson(detail).dump());
    } else {
        std::cout << "InfoObject: " << detail.name << "\n";
        if (!detail.description.empty())
            std::cout << "  Description: " << detail.description << "\n";
        for (const auto& [label, value] : BwInfoObjectLines(detail)) {
            std::cout << "  " << label << ": " << value << "\n";
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw read-hcpr
// ---------------------------------------------------------------------------
int HandleBwReadHcpr(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw read-hcpr <name> [--version=a|m|d]"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    // The reader negotiates the media type with discovery itself.
    auto result = BwReadCompositeProviderDetail(*session, args.positional[0],
                                                GetFlag(args, "version", "a"),
                                                GetFlag(args, "content-type", ""));
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& detail = result.Value();
    fmt.PrintWarnings(detail.warnings);
    if (fmt.IsJsonMode()) {
        fmt.PrintJson(BwHcprToJson(detail).dump());
    } else {
        std::cout << "CompositeProvider: " << detail.name << "\n";
        if (!detail.description.empty())
            std::cout << "  Description: " << detail.description << "\n";
        if (!detail.package_name.empty())
            std::cout << "  Package: " << detail.package_name << "\n";
        for (const auto& [label, value] : BwHcprLines(detail)) {
            std::cout << "  " << label << ": " << value << "\n";
        }
        PrintHcprTables(fmt, detail);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw read-dtp
// ---------------------------------------------------------------------------
int HandleBwReadDtp(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw read-dtp <name> [--version=a|m|d]"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    auto name = args.positional[0];
    auto version = GetFlag(args, "version", "a");

    // Resolve content type from discovery (best-effort)
    std::string resolved_ct;
    {
        auto disc = BwDiscover(*session);
        if (disc.IsOk()) {
            resolved_ct = BwResolveContentType(disc.Value(), "DTPA");
        }
    }

    auto result = BwReadDtpDetail(*session, name, version, resolved_ct);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& detail = result.Value();
    fmt.PrintWarnings(detail.warnings);
    if (fmt.IsJsonMode()) {
        fmt.PrintJson(BwDtpToJson(detail).dump());
    } else {
        std::cout << "DTP: " << detail.name << "\n";
        if (!detail.description.empty())
            std::cout << "  Description: " << detail.description << "\n";
        std::cout << "  Source: " << detail.source_type << " " << detail.source_name << "\n";
        std::cout << "  Target: " << detail.target_type << " " << detail.target_name << "\n";
        if (!detail.source_system.empty())
            std::cout << "  Source System: " << detail.source_system << "\n";
        for (const auto& [label, value] : BwDtpLines(detail)) {
            std::cout << "  " << label << ": " << value << "\n";
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw read-rsds
// ---------------------------------------------------------------------------
int HandleBwReadRsds(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty() || !HasFlag(args, "source-system")) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw read-rsds <name> --source-system=<logsys> "
            "[--version=a|m|d]"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    const auto name = args.positional[0];
    const auto source_system = GetFlag(args, "source-system");
    const auto version = GetFlag(args, "version", "a");

    std::string resolved_ct;
    {
        auto disc = BwDiscover(*session);
        if (disc.IsOk()) {
            resolved_ct = BwResolveContentType(disc.Value(), "RSDS");
        }
    }

    auto result = BwReadRsdsDetail(*session, name, source_system, version, resolved_ct);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& detail = result.Value();
    fmt.PrintWarnings(detail.warnings);
    if (fmt.IsJsonMode()) {
        fmt.PrintJson(BwRsdsToJson(detail).dump());
    } else {
        std::cout << "RSDS: " << detail.name << "\n";
        std::cout << "  Source System: " << detail.source_system << "\n";
        if (!detail.description.empty()) {
            std::cout << "  Description: " << detail.description << "\n";
        }
        if (!detail.package_name.empty()) {
            std::cout << "  Package: " << detail.package_name << "\n";
        }
        std::cout << "  Fields: " << detail.fields.size() << "\n";
        for (const auto& [label, value] : BwRsdsLines(detail)) {
            std::cout << "  " << label << ": " << value << "\n";
        }
        if (!detail.fields.empty()) {
            std::cout << "\n";
            const auto table = BwRsdsFieldTable(detail);
            fmt.PrintTable(table.headers, table.rows);
        }
    }

    return 0;
}

// ---------------------------------------------------------------------------
// bw read-query
// ---------------------------------------------------------------------------
int HandleBwReadQuery(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw read-query <name> [--version=a|m|d] [--format=mermaid|table] "
            "[--layout=compact|detailed] [--direction=TD|LR]\n"
            "       erpl-adt bw read-query <query|variable|rkf|ckf|filter|structure> <name> [--version=a|m|d] "
            "[--format=mermaid|table] [--layout=compact|detailed] [--direction=TD|LR]"));
        return 2;
    }

    std::string component_type = "query";
    std::string name;
    if (args.positional.size() == 1) {
        name = args.positional[0];
    } else if (args.positional.size() == 2) {
        component_type = args.positional[0];
        name = args.positional[1];
    } else {
        fmt.PrintError(MakeValidationError(
            "Too many arguments. Usage: erpl-adt bw read-query <name> [--version=a|m|d] [--format=mermaid|table] "
            "[--layout=compact|detailed] [--direction=TD|LR]"));
        return 2;
    }

    const auto version = GetFlag(args, "version", "a");
    const auto format = GetFlag(args, "format", "mermaid");
    const auto layout = GetFlag(args, "layout", "detailed");
    const auto direction = GetFlag(args, "direction", "TD");
    const auto focus_role = GetFlag(args, "focus-role", "");
    const auto max_nodes_per_role = GetFlag(args, "max-nodes-per-role", "");
    const auto json_shape = GetFlag(args, "json-shape", "legacy");
    const auto upstream_mode = GetFlag(args, "upstream", "explicit");
    const auto upstream_dtp = GetFlag(args, "upstream-dtp", "");
    const auto upstream_max_xref = GetFlag(args, "upstream-max-xref", "100");
    const auto lineage_max_steps = GetFlag(args, "lineage-max-steps", "4");
    const bool upstream_no_xref = HasFlag(args, "upstream-no-xref");
    const bool lineage_strict = HasFlag(args, "lineage-strict");
    const bool lineage_explain = HasFlag(args, "lineage-explain");
    const auto component_type_lc = ToLowerCopy(component_type);
    static const std::set<std::string> kAllowedComponentTypes = {
        "query", "variable", "rkf", "ckf", "filter", "structure"};
    if (kAllowedComponentTypes.count(component_type_lc) == 0) {
        fmt.PrintError(MakeValidationError(
            "Unsupported query component type: " + component_type +
            ". Allowed: query, variable, rkf, ckf, filter, structure"));
        return 2;
    }
    static const std::set<std::string> kAllowedVersions = {"a", "m", "d"};
    if (kAllowedVersions.count(ToLowerCopy(version)) == 0) {
        fmt.PrintError(MakeValidationError(
            "Invalid --version: " + version + ". Allowed: a, m, d"));
        return 2;
    }
    static const std::set<std::string> kAllowedFormats = {"mermaid", "table"};
    if (kAllowedFormats.count(ToLowerCopy(format)) == 0) {
        fmt.PrintError(MakeValidationError(
            "Invalid --format: " + format + ". Allowed: mermaid, table"));
        return 2;
    }
    static const std::set<std::string> kAllowedLayouts = {"compact", "detailed"};
    if (kAllowedLayouts.count(ToLowerCopy(layout)) == 0) {
        fmt.PrintError(MakeValidationError(
            "Invalid --layout: " + layout + ". Allowed: compact, detailed"));
        return 2;
    }
    static const std::set<std::string> kAllowedDirections = {"td", "lr"};
    if (kAllowedDirections.count(ToLowerCopy(direction)) == 0) {
        fmt.PrintError(MakeValidationError(
            "Invalid --direction: " + direction + ". Allowed: TD, LR"));
        return 2;
    }
    static const std::set<std::string> kAllowedJsonShapes = {"legacy", "catalog", "truth"};
    if (kAllowedJsonShapes.count(ToLowerCopy(json_shape)) == 0) {
        fmt.PrintError(MakeValidationError(
            "Invalid --json-shape: " + json_shape + ". Allowed: legacy, catalog, truth"));
        return 2;
    }
    static const std::set<std::string> kAllowedUpstreamModes = {"explicit", "auto"};
    if (kAllowedUpstreamModes.count(ToLowerCopy(upstream_mode)) == 0) {
        fmt.PrintError(MakeValidationError(
            "Invalid --upstream: " + upstream_mode + ". Allowed: explicit, auto"));
        return 2;
    }
    if (!upstream_dtp.empty() && component_type_lc != "query") {
        fmt.PrintError(MakeValidationError(
            "--upstream-dtp is only supported for query components."));
        return 2;
    }
    if (ToLowerCopy(upstream_mode) == "auto" && component_type_lc != "query") {
        fmt.PrintError(MakeValidationError(
            "--upstream=auto is only supported for query components."));
        return 2;
    }
    int upstream_max_xref_value = 100;
    try {
        upstream_max_xref_value = std::stoi(upstream_max_xref);
    } catch (const std::exception&) {
        fmt.PrintError(MakeValidationError(
            "Invalid --upstream-max-xref: " + upstream_max_xref +
            ". Must be a positive integer."));
        return 2;
    }
    if (upstream_max_xref_value <= 0) {
        fmt.PrintError(MakeValidationError(
            "Invalid --upstream-max-xref: " + upstream_max_xref +
            ". Must be a positive integer."));
        return 2;
    }
    int lineage_max_steps_value = 4;
    try {
        lineage_max_steps_value = std::stoi(lineage_max_steps);
    } catch (const std::exception&) {
        fmt.PrintError(MakeValidationError(
            "Invalid --lineage-max-steps: " + lineage_max_steps +
            ". Must be a positive integer."));
        return 2;
    }
    if (lineage_max_steps_value <= 0) {
        fmt.PrintError(MakeValidationError(
            "Invalid --lineage-max-steps: " + lineage_max_steps +
            ". Must be a positive integer."));
        return 2;
    }
    static const std::set<std::string> kAllowedRoles = {
        "rows", "columns", "free", "filter", "member", "subcomponent", "component"};
    if (!focus_role.empty() && kAllowedRoles.count(ToLowerCopy(focus_role)) == 0) {
        fmt.PrintError(MakeValidationError(
            "Invalid --focus-role: " + focus_role +
            ". Allowed: rows, columns, free, filter, member, subcomponent, component"));
        return 2;
    }
    size_t max_nodes_per_role_value = 0;
    if (!max_nodes_per_role.empty()) {
        try {
            max_nodes_per_role_value = static_cast<size_t>(std::stoul(max_nodes_per_role));
        } catch (const std::exception&) {
            fmt.PrintError(MakeValidationError(
                "Invalid --max-nodes-per-role: " + max_nodes_per_role +
                ". Must be a positive integer."));
            return 2;
        }
        if (max_nodes_per_role_value == 0) {
            fmt.PrintError(MakeValidationError(
                "Invalid --max-nodes-per-role: 0. Must be a positive integer."));
            return 2;
        }
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    std::string resolved_ct;
    {
        auto disc = BwDiscover(*session);
        if (disc.IsOk()) {
            resolved_ct = BwResolveContentType(disc.Value(), component_type);
        }
    }

    auto result = BwReadQueryComponent(*session, component_type, name, version, resolved_ct);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& detail = result.Value();
    auto graph = BwBuildQueryGraph(detail);
    if (component_type_lc == "query") {
        auto assembled = BwAssembleQueryGraph(*session, detail, version);
        if (assembled.IsErr()) {
            fmt.PrintError(assembled.Error());
            return assembled.Error().ExitCode();
        }
        graph = assembled.Value();
    }
    nlohmann::json upstream_resolution = {
        {"mode", ToLowerCopy(upstream_mode)},
        {"selected_dtp", upstream_dtp},
        {"ambiguous", false},
        {"complete", true},
        {"steps", 0},
        {"strategy_version", "2"},
        {"candidates", nlohmann::json::array()},
        {"composed_candidates", nlohmann::json::array()},
        {"warnings", nlohmann::json::array()},
    };
    std::string resolved_upstream_dtp = upstream_dtp;
    std::vector<std::string> auto_upstream_candidates;
    if (component_type_lc == "query" && ToLowerCopy(upstream_mode) == "auto" &&
        resolved_upstream_dtp.empty()) {
        BwUpstreamLineagePlannerOptions plan_options;
        plan_options.max_steps = lineage_max_steps_value;
        auto plan_result = BwPlanQueryUpstreamLineage(*session, detail, plan_options);
        if (plan_result.IsErr()) {
            if (lineage_strict) {
                fmt.PrintError(plan_result.Error());
                return plan_result.Error().ExitCode();
            }
            upstream_resolution["complete"] = false;
            graph.warnings.push_back("Auto upstream planning failed: " +
                                     plan_result.Error().message);
            upstream_resolution["warnings"].push_back("planner error: " +
                                                      plan_result.Error().message);
        } else {
            const auto& plan = plan_result.Value();
            upstream_resolution["mode"] = plan.mode;
            upstream_resolution["ambiguous"] = plan.ambiguous;
            upstream_resolution["complete"] = plan.complete;
            upstream_resolution["steps"] = plan.steps;
            if (plan.selected_dtp.has_value()) {
                resolved_upstream_dtp = *plan.selected_dtp;
                upstream_resolution["selected_dtp"] = *plan.selected_dtp;
            }
            for (const auto& candidate : plan.candidates) {
                auto_upstream_candidates.push_back(candidate.object_name);
                upstream_resolution["candidates"].push_back({
                    {"object_name", candidate.object_name},
                    {"object_type", candidate.object_type},
                    {"object_version", candidate.object_version},
                    {"object_status", candidate.object_status},
                    {"uri", candidate.uri},
                    {"evidence", candidate.evidence},
                });
            }
            for (const auto& warning : plan.warnings) {
                graph.warnings.push_back(warning);
                upstream_resolution["warnings"].push_back(warning);
            }
            if (lineage_strict &&
                (!plan.selected_dtp.has_value() || plan.ambiguous || !plan.complete)) {
                fmt.PrintError(MakeValidationError(
                    "Strict upstream resolution failed: ambiguous, incomplete, or missing DTP candidate"));
                return 2;
            }
        }
    }

    if (!resolved_upstream_dtp.empty()) {
        BwLineageGraphOptions options;
        options.dtp_name = resolved_upstream_dtp;
        options.version = version;
        options.include_xref = !upstream_no_xref;
        options.max_xref = upstream_max_xref_value;
        auto lineage_result = BwBuildLineageGraph(*session, options);
        if (lineage_result.IsErr()) {
            upstream_resolution["complete"] = false;
            graph.warnings.push_back(
                "Failed to compose upstream lineage for DTP " + resolved_upstream_dtp + ": " +
                lineage_result.Error().message);
            upstream_resolution["warnings"].push_back(
                "compose error: " + lineage_result.Error().message);
            if (lineage_strict) {
                fmt.PrintError(lineage_result.Error());
                return lineage_result.Error().ExitCode();
            }
        } else {
            const auto gaps = UpstreamGaps(lineage_result.Value());
            if (!gaps.empty()) {
                upstream_resolution["complete"] = false;
                if (lineage_strict) {
                    fmt.PrintError(MakeValidationError(
                        "Strict upstream resolution failed: the lineage of DTP " +
                        resolved_upstream_dtp + " is incomplete: " + gaps.front()));
                    return 2;
                }
            }
            graph = BwMergeQueryAndLineageGraphs(graph, detail, lineage_result.Value());
        }
    } else if (component_type_lc == "query" && ToLowerCopy(upstream_mode) == "auto" &&
               !auto_upstream_candidates.empty() && !lineage_strict) {
        nlohmann::json composed = nlohmann::json::array();
        for (const auto& candidate_dtp : auto_upstream_candidates) {
            BwLineageGraphOptions options;
            options.dtp_name = candidate_dtp;
            options.version = version;
            options.include_xref = !upstream_no_xref;
            options.max_xref = upstream_max_xref_value;
            auto lineage_result = BwBuildLineageGraph(*session, options);
            if (lineage_result.IsErr()) {
                upstream_resolution["complete"] = false;
                graph.warnings.push_back(
                    "Failed to compose ambiguous upstream candidate " + candidate_dtp + ": " +
                    lineage_result.Error().message);
                upstream_resolution["warnings"].push_back(
                    "compose candidate error (" + candidate_dtp + "): " +
                    lineage_result.Error().message);
                continue;
            }
            if (!UpstreamGaps(lineage_result.Value()).empty()) {
                upstream_resolution["complete"] = false;
            }
            graph = BwMergeQueryAndLineageGraphs(graph, detail, lineage_result.Value());
            composed.push_back(candidate_dtp);
        }
        upstream_resolution["composed_candidates"] = composed;
    }
    BwQueryGraphReduceOptions reduction_options;
    if (!focus_role.empty()) {
        reduction_options.focus_role = ToLowerCopy(focus_role);
    }
    reduction_options.max_nodes_per_role = max_nodes_per_role_value;
    auto reduced_graph = BwReduceQueryGraph(graph, reduction_options);
    graph = std::move(reduced_graph.first);
    const auto& reduction = reduced_graph.second;
    const auto metrics = BwAnalyzeQueryGraph(graph);
    fmt.PrintWarnings(graph.warnings);

    if (fmt.IsJsonMode()) {
        if (ToLowerCopy(json_shape) == "truth") {
            nlohmann::json j;
            j["schema_version"] = "3.0";
            j["contract"] = "bw.query.lineage.truth";
            j["root"] = {
                {"component_type", detail.component_type},
                {"component_name", detail.name},
                {"node_id", graph.root_node_id},
            };
            j["resolution"] = upstream_resolution;
            j["candidate_roots"] = upstream_resolution["candidates"];
            j["ambiguities"] = nlohmann::json::array();
            if (upstream_resolution.value("ambiguous", false)) {
                j["ambiguities"].push_back({
                    {"kind", "multiple_upstream_candidates"},
                    {"candidate_count", upstream_resolution["candidates"].size()},
                });
            }
            j["warnings"] = graph.warnings;
            j["provenance"] = graph.provenance;
            nlohmann::json nodes = nlohmann::json::array();
            for (const auto& n : graph.nodes) {
                nodes.push_back({
                    {"node_id", n.id},
                    {"type", n.type},
                    {"name", n.name},
                    {"role", n.role},
                    {"label", n.label},
                    {"attributes", n.attributes},
                });
            }
            j["nodes"] = std::move(nodes);
            nlohmann::json edges = nlohmann::json::array();
            for (const auto& e : graph.edges) {
                edges.push_back({
                    {"edge_id", e.id},
                    {"from_node_id", e.from},
                    {"to_node_id", e.to},
                    {"edge_type", e.type},
                    {"role", e.role},
                    {"evidence", e.attributes},
                });
            }
            j["edges"] = std::move(edges);
            BwAddQueryJson(detail, j);
            fmt.PrintJson(j.dump());
            return 0;
        }
        if (ToLowerCopy(json_shape) == "catalog") {
            nlohmann::json j;
            j["schema_version"] = "2.0";
            j["contract"] = "bw.query.catalog";
            j["root_component_type"] = detail.component_type;
            j["root_component_name"] = detail.name;
            j["root_node_id"] = graph.root_node_id;
            j["provenance"] = graph.provenance;
            j["warnings"] = graph.warnings;

            nlohmann::json nodes = nlohmann::json::array();
            for (const auto& n : graph.nodes) {
                const auto business_key = n.type + ":" + n.name;
                const bool is_summary = n.type == "SUMMARY";
                nodes.push_back({
                    {"node_id", n.id},
                    {"business_key", business_key},
                    {"object_type", n.type},
                    {"object_name", n.name},
                    {"role", n.role},
                    {"label", n.label},
                    {"is_summary", is_summary},
                    {"source_component_type", detail.component_type},
                    {"source_component_name", detail.name},
                    {"attributes", n.attributes},
                });
            }
            j["nodes"] = std::move(nodes);

            nlohmann::json edges = nlohmann::json::array();
            for (const auto& e : graph.edges) {
                std::string from_business_key;
                std::string to_business_key;
                for (const auto& n : graph.nodes) {
                    if (n.id == e.from) from_business_key = n.type + ":" + n.name;
                    if (n.id == e.to) to_business_key = n.type + ":" + n.name;
                }
                edges.push_back({
                    {"edge_id", e.id},
                    {"from_node_id", e.from},
                    {"to_node_id", e.to},
                    {"from_business_key", from_business_key},
                    {"to_business_key", to_business_key},
                    {"edge_type", e.type},
                    {"role", e.role},
                    {"attributes", e.attributes},
                    {"source_component_type", detail.component_type},
                    {"source_component_name", detail.name},
                });
            }
            j["edges"] = std::move(edges);
            j["reduction"] = {
                {"applied", reduction.applied},
                {"focus_role", reduction.focus_role.has_value() ? *reduction.focus_role : ""},
                {"max_nodes_per_role", reduction.max_nodes_per_role}
            };
            nlohmann::json reduction_summaries = nlohmann::json::array();
            for (const auto& summary : reduction.summaries) {
                reduction_summaries.push_back({
                    {"summary_node_id", summary.summary_node_id},
                    {"role", summary.role},
                    {"omitted_node_ids", summary.omitted_node_ids},
                    {"kept_node_ids", summary.kept_node_ids},
                });
            }
            j["reduction"]["summaries"] = std::move(reduction_summaries);
            j["metrics"] = {
                {"node_count", metrics.node_count},
                {"edge_count", metrics.edge_count},
                {"max_out_degree", metrics.max_out_degree},
                {"summary_node_count", metrics.summary_node_count},
                {"high_fanout_node_ids", metrics.high_fanout_node_ids},
                {"ergonomics_flags", metrics.ergonomics_flags},
            };
            j["upstream_resolution"] = upstream_resolution;
            BwAddQueryJson(detail, j);
            fmt.PrintJson(j.dump());
            return 0;
        }

        nlohmann::json j;
        j["schema_version"] = graph.schema_version;
        j["root_node_id"] = graph.root_node_id;
        j["metadata"] = {
            {"name", detail.name},
            {"component_type", detail.component_type},
            {"description", detail.description},
            {"info_provider", detail.info_provider},
            {"info_provider_type", detail.info_provider_type},
            {"attributes", detail.attributes}
        };
        nlohmann::json nodes = nlohmann::json::array();
        for (const auto& n : graph.nodes) {
            nodes.push_back({{"id", n.id},
                             {"type", n.type},
                             {"name", n.name},
                             {"role", n.role},
                             {"label", n.label},
                             {"attributes", n.attributes}});
        }
        j["nodes"] = std::move(nodes);
        nlohmann::json edges = nlohmann::json::array();
        for (const auto& e : graph.edges) {
            edges.push_back({{"id", e.id},
                             {"from", e.from},
                             {"to", e.to},
                             {"type", e.type},
                             {"role", e.role},
                             {"attributes", e.attributes}});
        }
        j["edges"] = std::move(edges);
        j["warnings"] = graph.warnings;
        j["provenance"] = graph.provenance;
        j["reduction"] = {
            {"applied", reduction.applied},
            {"focus_role", reduction.focus_role.has_value() ? *reduction.focus_role : ""},
            {"max_nodes_per_role", reduction.max_nodes_per_role}
        };
        nlohmann::json reduction_summaries = nlohmann::json::array();
        for (const auto& summary : reduction.summaries) {
            reduction_summaries.push_back({
                {"summary_node_id", summary.summary_node_id},
                {"role", summary.role},
                {"omitted_node_ids", summary.omitted_node_ids},
                {"kept_node_ids", summary.kept_node_ids},
            });
        }
        j["reduction"]["summaries"] = std::move(reduction_summaries);
        j["metrics"] = {
            {"node_count", metrics.node_count},
            {"edge_count", metrics.edge_count},
            {"max_out_degree", metrics.max_out_degree},
            {"summary_node_count", metrics.summary_node_count},
            {"high_fanout_node_ids", metrics.high_fanout_node_ids},
            {"ergonomics_flags", metrics.ergonomics_flags},
        };
        j["upstream_resolution"] = upstream_resolution;

        // Backward-compatible fields retained during contract transition.
        j["name"] = detail.name;
        j["component_type"] = detail.component_type;
        j["description"] = detail.description;
        j["info_provider"] = detail.info_provider;
        j["info_provider_type"] = detail.info_provider_type;
        j["attributes"] = detail.attributes;
        nlohmann::json refs = nlohmann::json::array();
        for (const auto& r : detail.references) {
            refs.push_back({{"name", r.name},
                            {"type", r.type},
                            {"role", r.role},
                            {"attributes", r.attributes}});
            if (r.exception_aggregation) {
                refs.back()["exception_aggregation"] =
                    BwExceptionAggregationToJson(*r.exception_aggregation);
            }
        }
        j["references"] = std::move(refs);
        BwAddQueryJson(detail, j);
        fmt.PrintJson(j.dump());
    } else {
        if (format == "table") {
            std::cout << detail.component_type << ": " << detail.name << "\n";
            if (!detail.description.empty()) std::cout << "  Description: " << detail.description << "\n";
            if (!detail.info_provider.empty()) {
                std::cout << "  InfoProvider: " << detail.info_provider;
                if (!detail.info_provider_type.empty()) {
                    std::cout << " (" << detail.info_provider_type << ")";
                }
                std::cout << "\n";
            }
            std::cout << "  References: " << detail.references.size() << "\n";
            for (const auto& [label, value] : BwQueryLines(detail)) {
                std::cout << "  " << label << ": " << value << "\n";
            }
        } else {
            BwQueryMermaidOptions mermaid_options;
            mermaid_options.layout = layout;
            mermaid_options.direction = direction;
            if (lineage_explain && !upstream_resolution["warnings"].empty()) {
                std::cerr << "[lineage] upstream warnings:\n";
                for (const auto& warning : upstream_resolution["warnings"]) {
                    std::cerr << "  - " << warning.get<std::string>() << "\n";
                }
            }
            if (lineage_explain) {
                std::cerr << "[lineage] mode=" << upstream_resolution["mode"] << " complete="
                          << (upstream_resolution["complete"].get<bool>() ? "true" : "false")
                          << " ambiguous="
                          << (upstream_resolution["ambiguous"].get<bool>() ? "true" : "false")
                          << " steps=" << upstream_resolution["steps"] << "\n";
                if (!upstream_resolution["selected_dtp"].get<std::string>().empty()) {
                    std::cerr << "[lineage] selected_dtp="
                              << upstream_resolution["selected_dtp"].get<std::string>() << "\n";
                }
            }
            std::cout << BwRenderQueryGraphMermaid(graph, mermaid_options);
            // Mermaid comments, so that the output stays a diagram.
            for (const auto& [label, value] : BwQueryLines(detail)) {
                std::cout << "%% " << label << ": " << value << "\n";
            }
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw read-dmod
// ---------------------------------------------------------------------------
int HandleBwReadDmod(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw read-dmod <name> [--version=a|m|d]"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    const auto name = args.positional[0];
    const auto version = GetFlag(args, "version", "a");
    std::string resolved_ct;
    {
        auto disc = BwDiscover(*session);
        if (disc.IsOk()) {
            resolved_ct = BwResolveContentType(disc.Value(), "DMOD");
        }
    }

    auto result = BwReadDataFlow(*session, name, version, resolved_ct);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& detail = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["name"] = detail.name;
        j["description"] = detail.description;
        j["attributes"] = detail.attributes;
        nlohmann::json nodes = nlohmann::json::array();
        for (const auto& n : detail.nodes) {
            nodes.push_back({{"id", n.id},
                             {"name", n.name},
                             {"type", n.type},
                             {"attributes", n.attributes}});
        }
        j["nodes"] = std::move(nodes);
        nlohmann::json connections = nlohmann::json::array();
        for (const auto& c : detail.connections) {
            connections.push_back({{"from", c.from},
                                   {"to", c.to},
                                   {"type", c.type},
                                   {"attributes", c.attributes}});
        }
        j["connections"] = std::move(connections);
        fmt.PrintJson(j.dump());
    } else {
        std::cout << "DMOD: " << detail.name << "\n";
        if (!detail.description.empty()) std::cout << "  Description: " << detail.description << "\n";
        std::cout << "  Nodes: " << detail.nodes.size() << "\n";
        std::cout << "  Connections: " << detail.connections.size() << "\n";
    }

    return 0;
}

// ---------------------------------------------------------------------------
// bw lineage
// ---------------------------------------------------------------------------
int HandleBwLineage(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw lineage <dtp_name> [--trfn=<name>] "
            "[--version=a|m|d] [--max-xref=<n>] [--no-xref]"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    BwLineageGraphOptions opts;
    opts.dtp_name = args.positional[0];
    opts.version = GetFlag(args, "version", "a");
    if (HasFlag(args, "trfn")) {
        opts.trfn_name = GetFlag(args, "trfn");
    }
    opts.include_xref = !HasFlag(args, "no-xref");
    if (HasFlag(args, "max-xref")) {
        auto parsed = ParseIntInRange(GetFlag(args, "max-xref"), 1, 10000,
                                      "--max-xref");
        if (parsed.IsErr()) {
            fmt.PrintError(parsed.Error());
            return 2;
        }
        opts.max_xref = parsed.Value();
    }

    auto result = BwBuildLineageGraph(*session, opts);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& graph = result.Value();
    fmt.PrintWarnings(graph.warnings);
    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["schema_version"] = graph.schema_version;
        j["root"] = {{"type", graph.root_type}, {"name", graph.root_name}};

        nlohmann::json nodes = nlohmann::json::array();
        for (const auto& n : graph.nodes) {
            nlohmann::json nj{
                {"id", n.id},
                {"type", n.type},
                {"name", n.name},
                {"role", n.role},
            };
            if (!n.uri.empty()) nj["uri"] = n.uri;
            if (!n.version.empty()) nj["version"] = n.version;
            if (!n.attributes.empty()) nj["attributes"] = n.attributes;
            nodes.push_back(std::move(nj));
        }
        j["nodes"] = std::move(nodes);

        nlohmann::json edges = nlohmann::json::array();
        for (const auto& e : graph.edges) {
            nlohmann::json ej{
                {"id", e.id},
                {"from", e.from},
                {"to", e.to},
                {"type", e.type},
            };
            if (!e.attributes.empty()) ej["attributes"] = e.attributes;
            edges.push_back(std::move(ej));
        }
        j["edges"] = std::move(edges);

        nlohmann::json prov = nlohmann::json::array();
        for (const auto& p : graph.provenance) {
            prov.push_back({{"operation", p.operation},
                            {"endpoint", p.endpoint},
                            {"status", p.status}});
        }
        j["provenance"] = std::move(prov);
        j["warnings"] = graph.warnings;
        fmt.PrintJson(j.dump());
    } else {
        std::cout << "Lineage graph for DTP " << graph.root_name << "\n";
        std::cout << "  Nodes: " << graph.nodes.size() << "\n";
        std::cout << "  Edges: " << graph.edges.size() << "\n";
        if (!graph.warnings.empty()) {
            std::cout << "  Warnings: " << graph.warnings.size() << "\n";
        }
    }

    return 0;
}

// ---------------------------------------------------------------------------
// Shared output rendering for all three bw export-* commands.
// ---------------------------------------------------------------------------
// Checked before the export runs: it can take minutes.
static std::optional<Error> CheckBwExportOutput(const CommandArgs& args) {
    const auto shape = GetFlag(args, "shape", "catalog");
    if (shape != "catalog" && shape != "openmetadata") {
        return MakeValidationError("Invalid --shape: " + shape +
                                   ". Allowed: catalog, openmetadata");
    }
    if (HasFlag(args, "out-dir")) {
        const auto out_dir = GetFlag(args, "out-dir");
        std::error_code ec;
        if (!std::filesystem::is_directory(out_dir, ec)) {
            return MakeValidationError("--out-dir is not a directory: " + out_dir);
        }
    }
    return std::nullopt;
}

// "/BIC/ZCUBE" is no file name.
static std::string BwExportFileStem(std::string object_name) {
    for (char& c : object_name) {
        if (std::isalnum(static_cast<unsigned char>(c)) == 0 && c != '_' && c != '-' &&
            c != '$') {
            c = '_';
        }
    }
    return object_name;
}

// A path that cannot be opened is a bad value (exit 2); a disk that is full is not
// the caller's mistake (exit 99).
static std::optional<Error> WriteWholeFile(const std::string& path, const std::string& text) {
    std::ofstream file(path, std::ios::binary);
    if (!file) return MakeValidationError("Cannot write to: " + path);
    file << text;
    file.close();  // reports a full disk only here
    if (!file.fail()) return std::nullopt;
    auto error = MakeValidationError("Cannot write to: " + path + " (the disk may be full)");
    error.category = ErrorCategory::Internal;
    return error;
}

static int RenderBwExport(const CommandArgs& args,
                           const BwInfoareaExport& exp,
                           const std::string& object_name) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    fmt.PrintWarnings(exp.warnings);

    bool mermaid_mode = HasFlag(args, "mermaid");
    std::string shape = GetFlag(args, "shape", "catalog");
    std::string service_name = GetFlag(args, "service-name", "erpl_adt");
    std::string system_id = GetFlag(args, "system-id", "");

    BwMermaidOptions mopts;
    mopts.iobj_edges = HasFlag(args, "iobj-edges");

    std::string catalog_json = BwRenderExportCatalogJson(exp);
    std::string om_json;
    if (shape == "openmetadata") {
        om_json = BwRenderExportOpenMetadataJson(exp, service_name, system_id);
    }

    if (HasFlag(args, "out-dir")) {
        const auto stem = GetFlag(args, "out-dir") + "/" + BwExportFileStem(object_name);
        const bool openmetadata = shape == "openmetadata";
        const auto& json = openmetadata ? om_json : catalog_json;
        const auto json_path = stem + (openmetadata ? "_openmetadata.json" : "_catalog.json");
        const auto mmd_path = stem + "_dataflow.mmd";
        for (const auto& [path, text] :
             {std::make_pair(json_path, json),
              std::make_pair(mmd_path, BwRenderExportMermaid(exp, mopts))}) {
            if (const auto failed = WriteWholeFile(path, text)) {
                fmt.PrintError(*failed);
                return failed->ExitCode();
            }
        }
        if (fmt.IsJsonMode()) {
            fmt.PrintJson(json);
        } else {
            std::cout << "Exported " << exp.objects.size() << " objects from "
                      << object_name << "\n";
            std::cout << (openmetadata ? "  OpenMetadata:  " : "  Catalog JSON:  ")
                      << json_path << "\n";
            std::cout << "  Mermaid:       " << mmd_path << "\n";
            if (!exp.warnings.empty()) {
                std::cout << "  Warnings: " << exp.warnings.size() << "\n";
            }
        }
        return 0;
    }

    const bool editor_mode = HasFlag(args, "editor");

    if (mermaid_mode) {
        const auto mmd = BwRenderExportMermaid(exp, mopts);
        if (editor_mode) {
            auto tmp = MakeTempPath(".mmd");
            std::ofstream tf(tmp);
            tf << mmd;
            tf.close();
            LaunchEditor(tmp);
            std::remove(tmp.c_str());
        } else {
            std::cout << mmd;
        }
    } else if (shape == "openmetadata") {
        if (editor_mode) {
            auto tmp = MakeTempPath(".json");
            std::ofstream tf(tmp);
            tf << om_json;
            tf.close();
            LaunchEditor(tmp);
            std::remove(tmp.c_str());
        } else {
            fmt.PrintJson(om_json);
        }
    } else {
        if (fmt.IsJsonMode()) {
            if (editor_mode) {
                auto tmp = MakeTempPath(".json");
                std::ofstream tf(tmp);
                tf << catalog_json;
                tf.close();
                LaunchEditor(tmp);
                std::remove(tmp.c_str());
            } else {
                fmt.PrintJson(catalog_json);
            }
        } else {
            std::cout << "Object:   " << object_name << "\n";
            std::cout << "Objects:  " << exp.objects.size() << "\n";
            std::cout << "Dataflow nodes: " << exp.dataflow_nodes.size() << "\n";
            std::cout << "Dataflow edges: " << exp.dataflow_edges.size() << "\n";
            if (!exp.warnings.empty()) {
                std::cout << "Warnings: " << exp.warnings.size() << "\n";
            }
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw export-area — enumerate and export an entire infoarea
// ---------------------------------------------------------------------------
int HandleBwExport(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw export-area <infoarea> [--mermaid] [--shape catalog|openmetadata] "
            "[--max-depth N] [--types T1,T2,...] [--no-lineage] [--no-queries] [--no-search] "
            "[--version a|m] [--no-elem-edges] [--iobj-edges] [--out-dir <dir>] [--service-name <name>] [--system-id <id>]"));
        return 2;
    }

    if (auto error = CheckBwExportOutput(args)) {
        fmt.PrintError(*error);
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    BwExportOptions opts;
    opts.infoarea_name = args.positional[0];
    opts.version = GetFlag(args, "version", "a");
    opts.include_lineage = !HasFlag(args, "no-lineage");
    opts.include_queries = !HasFlag(args, "no-queries");
    // --no-search is accepted without effect: see the help text.
    opts.include_xref_edges = !HasFlag(args, "no-xref-edges");
    opts.include_elem_provider_edges = !HasFlag(args, "no-elem-edges");
    opts.include_iobj_refs = HasFlag(args, "iobj-edges");
    opts.include_iobj_details = !HasFlag(args, "no-iobj-details");
    opts.include_routine_source = HasFlag(args, "with-routine-source");

    if (HasFlag(args, "max-depth")) {
        auto parsed = ParseIntInRange(GetFlag(args, "max-depth"), 0, 100, "--max-depth");
        if (parsed.IsErr()) {
            fmt.PrintError(parsed.Error());
            return 2;
        }
        opts.max_depth = parsed.Value();
    }

    if (HasFlag(args, "types")) {
        auto types_str = GetFlag(args, "types");
        std::istringstream ss(types_str);
        std::string tok;
        while (std::getline(ss, tok, ',')) {
            if (!tok.empty()) opts.types_filter.push_back(tok);
        }
    }

    auto result = BwExportInfoarea(*session, opts);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }
    return RenderBwExport(args, result.Value(), opts.infoarea_name);
}

// ---------------------------------------------------------------------------
// bw export-query — export a single BW query and its connected graph
// ---------------------------------------------------------------------------
int HandleBwExportQuery(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw export-query <query-name> [--mermaid] [--shape catalog|openmetadata] "
            "[--no-lineage] [--no-queries] [--version a|m] [--no-elem-edges] [--iobj-edges] "
            "[--out-dir <dir>] [--service-name <name>] [--system-id <id>]"));
        return 2;
    }

    if (auto error = CheckBwExportOutput(args)) {
        fmt.PrintError(*error);
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    const std::string name = args.positional[0];
    BwExportOptions opts;
    opts.version = GetFlag(args, "version", "a");
    opts.include_lineage = !HasFlag(args, "no-lineage");
    opts.include_queries = !HasFlag(args, "no-queries");
    opts.include_xref_edges = !HasFlag(args, "no-xref-edges");
    opts.include_elem_provider_edges = !HasFlag(args, "no-elem-edges");
    opts.include_iobj_refs = HasFlag(args, "iobj-edges");
    opts.include_iobj_details = !HasFlag(args, "no-iobj-details");
    opts.include_routine_source = HasFlag(args, "with-routine-source");

    auto result = BwExportQuery(*session, name, opts);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }
    return RenderBwExport(args, result.Value(), name);
}

// ---------------------------------------------------------------------------
// bw export-cube — export a single BW infoprovider and its connected graph
// ---------------------------------------------------------------------------
int HandleBwExportCube(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw export-cube <cube-name> [--mermaid] [--shape catalog|openmetadata] "
            "[--no-lineage] [--version a|m] [--no-elem-edges] [--iobj-edges] "
            "[--out-dir <dir>] [--service-name <name>] [--system-id <id>]"));
        return 2;
    }

    if (auto error = CheckBwExportOutput(args)) {
        fmt.PrintError(*error);
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    const std::string name = args.positional[0];
    BwExportOptions opts;
    opts.version = GetFlag(args, "version", "a");
    opts.include_lineage = !HasFlag(args, "no-lineage");
    opts.include_xref_edges = !HasFlag(args, "no-xref-edges");
    opts.include_elem_provider_edges = !HasFlag(args, "no-elem-edges");
    opts.include_iobj_refs = HasFlag(args, "iobj-edges");
    opts.include_iobj_details = !HasFlag(args, "no-iobj-details");
    opts.include_routine_source = HasFlag(args, "with-routine-source");

    auto result = BwExportCube(*session, name, opts);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }
    return RenderBwExport(args, result.Value(), name);
}

// ---------------------------------------------------------------------------
// bw transport (sub-actions: check, write, list, collect)
// ---------------------------------------------------------------------------
int HandleBwTransport(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw transport <check|write|list|collect> [args]"));
        return 2;
    }

    auto sub_action = args.positional[0];

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    if (sub_action == "check" || sub_action == "list") {
        BwTransportCheckOptions options;
        options.own_only = HasFlag(args, "own-only");
        options.read_properties = HasFlag(args, "rdprops");
        options.all_messages = HasFlag(args, "allmsgs");
        if (HasFlag(args, "rddetails")) {
            options.read_details = GetFlag(args, "rddetails");
        }

        auto result = BwTransportCheck(*session, options);
        if (result.IsErr()) {
            fmt.PrintError(result.Error());
            return result.Error().ExitCode();
        }

        const auto& tr = result.Value();
        if (fmt.IsJsonMode()) {
            nlohmann::json j;
            j["writing_enabled"] = tr.writing_enabled;
            j["writing_enabled_known"] = tr.writing_enabled_known;
            j["messages"] = tr.messages;

            nlohmann::json reqs = nlohmann::json::array();
            for (const auto& r : tr.requests) {
                nlohmann::json rj;
                rj["number"] = r.number;
                rj["function_type"] = r.function_type;
                rj["status"] = r.status;
                rj["description"] = r.description;
                nlohmann::json tasks = nlohmann::json::array();
                for (const auto& t : r.tasks) {
                    tasks.push_back({{"number", t.number},
                                     {"function_type", t.function_type},
                                     {"status", t.status},
                                     {"owner", t.owner}});
                }
                rj["tasks"] = tasks;
                reqs.push_back(std::move(rj));
            }
            j["requests"] = reqs;

            if (sub_action == "check") {
                nlohmann::json objs = nlohmann::json::array();
                for (const auto& o : tr.objects) {
                    nlohmann::json oj = {{"name", o.name},
                                         {"type", o.type},
                                         {"operation", o.operation},
                                         {"lock_request", o.lock_request}};
                    if (!o.uri.empty()) oj["uri"] = o.uri;
                    if (!o.tadir_status.empty()) oj["tadir_status"] = o.tadir_status;
                    objs.push_back(std::move(oj));
                }
                j["objects"] = objs;

                nlohmann::json chgs = nlohmann::json::array();
                for (const auto& c : tr.changeability) {
                    chgs.push_back({{"tlogo", c.tlogo},
                                    {"transportable", c.transportable},
                                    {"changeable", c.changeable}});
                }
                j["changeability"] = chgs;
            }
            fmt.PrintJson(j.dump());
        } else {
            if (sub_action == "list") {
                std::vector<std::string> headers = {"Number", "Type", "Status", "Description"};
                std::vector<std::vector<std::string>> rows;
                for (const auto& r : tr.requests) {
                    rows.push_back({r.number, r.function_type, r.status, r.description});
                }
                fmt.PrintTable(headers, rows);
            } else {
                std::cout << "Writing enabled: "
                          << (!tr.writing_enabled_known ? "unknown (not reported)"
                              : tr.writing_enabled      ? "yes"
                                                        : "no")
                          << "\n\n";
                if (!tr.objects.empty()) {
                    std::cout << "Objects:\n";
                    for (const auto& o : tr.objects) {
                        std::cout << "  " << o.type << " " << o.name
                                  << " (" << o.operation << ")\n";
                    }
                }
                if (!tr.requests.empty()) {
                    std::cout << "\nTransport Requests:\n";
                    for (const auto& r : tr.requests) {
                        std::cout << "  " << r.number << " " << r.description
                                  << " [" << r.status << "]\n";
                    }
                }
            }
            if (!tr.messages.empty()) {
                std::cout << "\nMessages:\n";
                for (const auto& msg : tr.messages) {
                    std::cout << "  " << msg << "\n";
                }
            }
        }
        return 0;
    }

    if (sub_action == "write") {
        if (args.positional.size() < 3) {
            fmt.PrintError(MakeValidationError(
                "Usage: erpl-adt bw transport write <type> <name> --transport=..."));
            return 2;
        }

        BwTransportWriteOptions opts;
        opts.object_type = args.positional[1];
        opts.object_name = args.positional[2];
        opts.transport = GetFlag(args, "transport");
        opts.package_name = GetFlag(args, "package");
        opts.simulate = HasFlag(args, "simulate");
        opts.all_messages = HasFlag(args, "allmsgs");
        opts.context_headers = ParseBwContextHeaders(args);

        if (opts.transport.empty()) {
            fmt.PrintError(MakeValidationError("Missing --transport flag"));
            return 2;
        }

        auto result = BwTransportWrite(*session, opts);
        if (result.IsErr()) {
            fmt.PrintError(result.Error());
            return result.Error().ExitCode();
        }

        const auto& wr = result.Value();
        if (fmt.IsJsonMode()) {
            nlohmann::json j;
            j["success"] = wr.success;
            j["simulated"] = opts.simulate;
            j["messages"] = wr.messages;
            fmt.PrintJson(j.dump());
        } else {
            if (wr.success) {
                fmt.PrintSuccess(opts.simulate
                    ? "Simulation finished, nothing was written to " + opts.transport
                    : "Written to transport: " + opts.transport);
            } else {
                std::cerr << (opts.simulate ? "The simulation reports errors; "
                                            : "SAP reports an error; ")
                          << "nothing was confirmed as written to " << opts.transport << "\n";
            }
            for (const auto& m : wr.messages) {
                std::cout << "  " << m << "\n";
            }
        }
        return wr.success ? 0 : 9;
    }

    if (sub_action == "collect") {
        if (args.positional.size() < 3) {
            fmt.PrintError(MakeValidationError(
                "Usage: erpl-adt bw transport collect <type> <name> [--mode=000]"));
            return 2;
        }

        BwTransportCollectOptions opts;
        opts.object_type = args.positional[1];
        opts.object_name = args.positional[2];
        if (HasFlag(args, "mode")) {
            opts.mode = GetFlag(args, "mode");
        }
        if (HasFlag(args, "transport")) {
            opts.transport = GetFlag(args, "transport");
        }
        opts.context_headers = ParseBwContextHeaders(args);

        auto result = BwTransportCollect(*session, opts);
        if (result.IsErr()) {
            fmt.PrintError(result.Error());
            return result.Error().ExitCode();
        }

        const auto& cr = result.Value();
        if (fmt.IsJsonMode()) {
            nlohmann::json j;
            nlohmann::json details = nlohmann::json::array();
            for (const auto& d : cr.details) {
                details.push_back({{"name", d.name},
                                   {"type", d.type},
                                   {"description", d.description},
                                   {"status", d.status},
                                   {"uri", d.uri},
                                   {"last_changed_by", d.last_changed_by},
                                   {"last_changed_at", d.last_changed_at}});
            }
            j["details"] = details;

            nlohmann::json deps = nlohmann::json::array();
            for (const auto& d : cr.dependencies) {
                deps.push_back({{"name", d.name},
                                {"type", d.type},
                                {"version", d.version},
                                {"author", d.author},
                                {"package", d.package_name},
                                {"association_type", d.association_type},
                                {"associated_name", d.associated_name},
                                {"associated_type", d.associated_type}});
            }
            j["dependencies"] = deps;
            j["messages"] = cr.messages;
            fmt.PrintJson(j.dump());
        } else {
            if (!cr.details.empty()) {
                std::cout << "Collected Objects:\n";
                for (const auto& d : cr.details) {
                    std::cout << "  " << d.type << " " << d.name
                              << " [" << d.status << "] " << d.description << "\n";
                }
            }
            if (!cr.dependencies.empty()) {
                std::cout << "\nDependencies:\n";
                for (const auto& d : cr.dependencies) {
                    std::cout << "  " << d.type << " " << d.name
                              << " -> " << d.associated_type << " " << d.associated_name
                              << "\n";
                }
            }
            for (const auto& m : cr.messages) {
                std::cout << "  " << m << "\n";
            }
        }
        return 0;
    }

    fmt.PrintError(MakeValidationError(
        "Unknown transport action: " + sub_action + ". Use check, write, list, or collect."));
    return 2;
}

// ---------------------------------------------------------------------------
// bw locks (sub-actions: list, delete)
// ---------------------------------------------------------------------------
int HandleBwLocks(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw locks <list|delete> [flags]"));
        return 2;
    }

    auto sub_action = args.positional[0];

    if (sub_action == "list") {
        auto session_result = RequireSession(args, fmt);
        if (session_result.IsErr()) return session_result.Error().ExitCode();
        auto session = std::move(session_result).Value();

        BwListLocksOptions opts;
        if (HasFlag(args, "user")) {
            opts.user = GetFlag(args, "user");
        }
        if (HasFlag(args, "search")) {
            opts.search = GetFlag(args, "search");
        }
        if (HasFlag(args, "max")) {
            auto max_result = ParseIntInRange(
                GetFlag(args, "max"), 1,
                std::numeric_limits<int>::max(), "--max");
            if (max_result.IsErr()) {
                fmt.PrintError(max_result.Error());
                return 2;
            }
            opts.max_results = max_result.Value();
        }

        auto result = BwListLocks(*session, opts);
        if (result.IsErr()) {
            fmt.PrintError(result.Error());
            return result.Error().ExitCode();
        }

        const auto& locks = result.Value();
        if (fmt.IsJsonMode()) {
            nlohmann::json j = nlohmann::json::array();
            for (const auto& l : locks) {
                nlohmann::json lj = {{"user", l.user},
                                     {"client", l.client},
                                     {"mode", l.mode},
                                     {"object", l.object},
                                     {"table_name", l.table_name},
                                     {"timestamp", l.timestamp},
                                     {"arg", l.arg},
                                     {"owner1", l.owner1},
                                     {"owner2", l.owner2}};
                if (!l.table_desc.empty()) lj["table_desc"] = l.table_desc;
                if (l.upd_count != 0) lj["upd_count"] = l.upd_count;
                if (l.dia_count != 0) lj["dia_count"] = l.dia_count;
                j.push_back(std::move(lj));
            }
            fmt.PrintJson(j.dump());
        } else {
            std::vector<std::string> headers = {"User", "Object", "Mode", "Table", "Timestamp"};
            std::vector<std::vector<std::string>> rows;
            for (const auto& l : locks) {
                rows.push_back({l.user, l.object, l.mode, l.table_name, l.timestamp});
            }
            fmt.PrintTable(headers, rows);
        }
        return 0;
    }

    if (sub_action == "delete") {
        auto session_result = RequireSession(args, fmt);
        if (session_result.IsErr()) return session_result.Error().ExitCode();
        auto session = std::move(session_result).Value();

        BwDeleteLockOptions opts;
        if (!HasFlag(args, "user")) {
            fmt.PrintError(MakeValidationError("--user is required for lock delete"));
            return 2;
        }
        opts.user = GetFlag(args, "user");

        if (!HasFlag(args, "table-name")) {
            fmt.PrintError(MakeValidationError(
                "--table-name is required (from bw locks list output)"));
            return 2;
        }
        opts.table_name = GetFlag(args, "table-name");

        if (!HasFlag(args, "arg")) {
            fmt.PrintError(MakeValidationError(
                "--arg is required (base64 arg from bw locks list output)"));
            return 2;
        }
        opts.arg = GetFlag(args, "arg");
        opts.lock_mode = HasFlag(args, "mode") ? GetFlag(args, "mode") : "E";
        opts.scope = HasFlag(args, "scope") ? GetFlag(args, "scope") : "1";
        if (HasFlag(args, "owner1")) opts.owner1 = GetFlag(args, "owner1");
        if (HasFlag(args, "owner2")) opts.owner2 = GetFlag(args, "owner2");

        auto result = BwDeleteLock(*session, opts);
        if (result.IsErr()) {
            fmt.PrintError(result.Error());
            return result.Error().ExitCode();
        }
        fmt.PrintSuccess("Lock deleted for user " + opts.user);
        return 0;
    }

    fmt.PrintError(MakeValidationError(
        "Unknown locks action: " + sub_action + ". Use list or delete."));
    return 2;
}

// ---------------------------------------------------------------------------
// bw dbinfo
// ---------------------------------------------------------------------------
int HandleBwDbInfo(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    if (HasFlag(args, "raw")) {
        auto feed = BwGetSystemFeed(*session, BwSystemFeed::DbInfo);
        if (feed.IsErr()) {
            fmt.PrintError(feed.Error());
            return feed.Error().ExitCode();
        }
        std::cout << feed.Value();
        return 0;
    }

    auto result = BwGetDbInfo(*session);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& info = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j;
        j["host"] = info.host;
        j["port"] = info.port;
        j["schema"] = info.schema;
        j["database_type"] = info.database_type;
        if (!info.database_name.empty()) j["database_name"] = info.database_name;
        if (!info.instance.empty()) j["instance"] = info.instance;
        if (!info.user.empty()) j["user"] = info.user;
        if (!info.version.empty()) j["version"] = info.version;
        if (!info.patchlevel.empty()) j["patchlevel"] = info.patchlevel;
        fmt.PrintJson(j.dump());
    } else {
        std::vector<std::string> headers = {"Property", "Value"};
        std::vector<std::vector<std::string>> rows;
        rows.push_back({"Host", info.host});
        rows.push_back({"Port", info.port});
        rows.push_back({"Schema", info.schema});
        rows.push_back({"Database Type", info.database_type});
        if (!info.database_name.empty()) rows.push_back({"Database Name", info.database_name});
        if (!info.instance.empty()) rows.push_back({"Instance", info.instance});
        if (!info.user.empty()) rows.push_back({"User", info.user});
        if (!info.version.empty()) rows.push_back({"Version", info.version});
        if (!info.patchlevel.empty()) rows.push_back({"Patchlevel", info.patchlevel});
        fmt.PrintTable(headers, rows);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw sysinfo
// ---------------------------------------------------------------------------
int HandleBwSysInfo(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    if (HasFlag(args, "raw")) {
        auto feed = BwGetSystemFeed(*session, BwSystemFeed::SystemInfo);
        if (feed.IsErr()) {
            fmt.PrintError(feed.Error());
            return feed.Error().ExitCode();
        }
        std::cout << feed.Value();
        return 0;
    }

    auto result = BwGetSystemInfo(*session);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& props = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& p : props) {
            j.push_back({{"key", p.key},
                         {"value", p.value},
                         {"description", p.description}});
        }
        fmt.PrintJson(j.dump());
    } else {
        std::vector<std::string> headers = {"Key", "Value", "Description"};
        std::vector<std::vector<std::string>> rows;
        for (const auto& p : props) {
            rows.push_back({p.key, p.value, p.description});
        }
        fmt.PrintTable(headers, rows);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw changeability
// ---------------------------------------------------------------------------
int HandleBwChangeability(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    if (HasFlag(args, "raw")) {
        auto feed = BwGetSystemFeed(*session, BwSystemFeed::Changeability);
        if (feed.IsErr()) {
            fmt.PrintError(feed.Error());
            return feed.Error().ExitCode();
        }
        std::cout << feed.Value();
        return 0;
    }

    auto result = BwGetChangeability(*session);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& entries = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& e : entries) {
            j.push_back({{"object_type", e.object_type},
                         {"changeable", e.changeable},
                         {"transportable", e.transportable},
                         {"description", e.description}});
        }
        fmt.PrintJson(j.dump());
    } else {
        std::vector<std::string> headers = {"Type", "Changeable", "Transportable", "Description"};
        std::vector<std::vector<std::string>> rows;
        for (const auto& e : entries) {
            rows.push_back({e.object_type, e.changeable, e.transportable, e.description});
        }
        fmt.PrintTable(headers, rows);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw adturi
// ---------------------------------------------------------------------------
int HandleBwAdtUri(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));
    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    if (HasFlag(args, "raw")) {
        auto feed = BwGetSystemFeed(*session, BwSystemFeed::AdtUriMappings);
        if (feed.IsErr()) {
            fmt.PrintError(feed.Error());
            return feed.Error().ExitCode();
        }
        std::cout << feed.Value();
        return 0;
    }

    auto result = BwGetAdtUriMappings(*session);
    if (result.IsErr()) {
        fmt.PrintError(result.Error());
        return result.Error().ExitCode();
    }

    const auto& mappings = result.Value();
    if (fmt.IsJsonMode()) {
        nlohmann::json j = nlohmann::json::array();
        for (const auto& m : mappings) {
            j.push_back({{"bw_type", m.bw_type},
                         {"adt_type", m.adt_type},
                         {"bw_uri_template", m.bw_uri_template},
                         {"adt_uri_template", m.adt_uri_template}});
        }
        fmt.PrintJson(j.dump());
    } else {
        std::vector<std::string> headers = {"BW Type", "ADT Type", "BW URI", "ADT URI"};
        std::vector<std::vector<std::string>> rows;
        for (const auto& m : mappings) {
            rows.push_back({m.bw_type, m.adt_type, m.bw_uri_template, m.adt_uri_template});
        }
        fmt.PrintTable(headers, rows);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// bw job (sub-actions: list, result, status, progress, steps, step, messages,
// cancel, restart, cleanup)
// ---------------------------------------------------------------------------
int HandleBwJob(const CommandArgs& args) {
    OutputFormatter fmt(JsonMode(args), ColorMode(args));

    if (args.positional.empty()) {
        fmt.PrintError(MakeValidationError(
            "Usage: erpl-adt bw job <list|result|status|progress|steps|step|messages|cancel|restart|cleanup> [args]"));
        return 2;
    }

    auto sub_action = args.positional[0];

    if (sub_action == "list") {
        auto session_result = RequireSession(args, fmt);
        if (session_result.IsErr()) return session_result.Error().ExitCode();
        auto session = std::move(session_result).Value();

        auto result = BwListJobs(*session);
        if (result.IsErr()) {
            fmt.PrintError(result.Error());
            return result.Error().ExitCode();
        }
        const auto& jobs = result.Value();
        if (fmt.IsJsonMode()) {
            nlohmann::json j = nlohmann::json::array();
            for (const auto& job : jobs) {
                j.push_back({{"guid", job.guid},
                             {"status", job.status},
                             {"job_type", job.job_type},
                             {"description", job.description}});
            }
            fmt.PrintJson(j.dump());
        } else {
            std::vector<std::string> headers = {"GUID", "Status", "Type", "Description"};
            std::vector<std::vector<std::string>> rows;
            for (const auto& job : jobs) {
                rows.push_back({job.guid, job.status, job.job_type, job.description});
            }
            fmt.PrintTable(headers, rows);
        }
        return 0;
    }

    if (sub_action == "result") {
        if (args.positional.size() < 2) {
            fmt.PrintError(MakeValidationError("Missing job GUID"));
            return 2;
        }
        auto session_result = RequireSession(args, fmt);
        if (session_result.IsErr()) return session_result.Error().ExitCode();
        auto session = std::move(session_result).Value();

        auto result = BwGetJobResult(*session, args.positional[1]);
        if (result.IsErr()) {
            fmt.PrintError(result.Error());
            return result.Error().ExitCode();
        }
        const auto& job = result.Value();
        if (fmt.IsJsonMode()) {
            nlohmann::json j;
            j["guid"] = job.guid;
            j["status"] = job.status;
            j["job_type"] = job.job_type;
            j["description"] = job.description;
            fmt.PrintJson(j.dump());
        } else {
            std::cout << "Job " << job.guid << ": " << job.status << "\n";
            if (!job.job_type.empty()) {
                std::cout << "  Type: " << job.job_type << "\n";
            }
            if (!job.description.empty()) {
                std::cout << "  Description: " << job.description << "\n";
            }
        }
        return 0;
    }

    if (sub_action == "cancel") {
        if (args.positional.size() < 2) {
            fmt.PrintError(MakeValidationError("Missing job GUID"));
            return 2;
        }
        auto session_result = RequireSession(args, fmt);
        if (session_result.IsErr()) return session_result.Error().ExitCode();
        auto session = std::move(session_result).Value();

        auto result = BwCancelJob(*session, args.positional[1]);
        if (result.IsErr()) {
            fmt.PrintError(result.Error());
            return result.Error().ExitCode();
        }
        fmt.PrintSuccess("Job cancelled: " + args.positional[1]);
        return 0;
    }

    if (sub_action == "restart") {
        if (args.positional.size() < 2) {
            fmt.PrintError(MakeValidationError("Missing job GUID"));
            return 2;
        }
        auto session_result = RequireSession(args, fmt);
        if (session_result.IsErr()) return session_result.Error().ExitCode();
        auto session = std::move(session_result).Value();

        auto result = BwRestartJob(*session, args.positional[1]);
        if (result.IsErr()) {
            fmt.PrintError(result.Error());
            return result.Error().ExitCode();
        }
        fmt.PrintSuccess("Job restarted: " + args.positional[1]);
        return 0;
    }

    if (sub_action == "cleanup") {
        if (args.positional.size() < 2) {
            fmt.PrintError(MakeValidationError("Missing job GUID"));
            return 2;
        }
        auto session_result = RequireSession(args, fmt);
        if (session_result.IsErr()) return session_result.Error().ExitCode();
        auto session = std::move(session_result).Value();

        auto result = BwCleanupJob(*session, args.positional[1]);
        if (result.IsErr()) {
            fmt.PrintError(result.Error());
            return result.Error().ExitCode();
        }
        fmt.PrintSuccess("Job cleanup complete: " + args.positional[1]);
        return 0;
    }

    if (args.positional.size() < 2) {
        fmt.PrintError(MakeValidationError("Missing job GUID"));
        return 2;
    }

    auto session_result = RequireSession(args, fmt);
    if (session_result.IsErr()) return session_result.Error().ExitCode();
    auto session = std::move(session_result).Value();

    const auto& guid = args.positional[1];

    if (sub_action == "status") {
        auto result = BwGetJobStatus(*session, guid);
        if (result.IsErr()) {
            fmt.PrintError(result.Error());
            return result.Error().ExitCode();
        }
        const auto& st = result.Value();
        if (fmt.IsJsonMode()) {
            nlohmann::json j;
            j["guid"] = st.guid;
            j["status"] = st.status;
            j["job_type"] = st.job_type;
            j["description"] = st.description;
            fmt.PrintJson(j.dump());
        } else {
            std::cout << "Job " << st.guid << ": " << st.status << "\n";
            if (!st.job_type.empty())
                std::cout << "  Type: " << st.job_type << "\n";
            if (!st.description.empty())
                std::cout << "  Description: " << st.description << "\n";
        }
        return 0;
    }

    if (sub_action == "progress") {
        auto result = BwGetJobProgress(*session, guid);
        if (result.IsErr()) {
            fmt.PrintError(result.Error());
            return result.Error().ExitCode();
        }
        const auto& pr = result.Value();
        if (fmt.IsJsonMode()) {
            nlohmann::json j;
            j["guid"] = pr.guid;
            j["percentage"] = pr.percentage;
            j["status"] = pr.status;
            j["description"] = pr.description;
            fmt.PrintJson(j.dump());
        } else {
            std::cout << "Job " << pr.guid << ": " << pr.percentage << "%\n";
            if (!pr.description.empty())
                std::cout << "  " << pr.description << "\n";
        }
        return 0;
    }

    if (sub_action == "steps") {
        auto result = BwGetJobSteps(*session, guid);
        if (result.IsErr()) {
            fmt.PrintError(result.Error());
            return result.Error().ExitCode();
        }
        const auto& steps = result.Value();
        if (fmt.IsJsonMode()) {
            nlohmann::json j = nlohmann::json::array();
            for (const auto& s : steps) {
                j.push_back({{"name", s.name},
                             {"status", s.status},
                             {"description", s.description}});
            }
            fmt.PrintJson(j.dump());
        } else {
            std::vector<std::string> headers = {"Name", "Status", "Description"};
            std::vector<std::vector<std::string>> rows;
            for (const auto& s : steps) {
                rows.push_back({s.name, s.status, s.description});
            }
            fmt.PrintTable(headers, rows);
        }
        return 0;
    }

    if (sub_action == "step") {
        if (args.positional.size() < 3) {
            fmt.PrintError(MakeValidationError("Usage: erpl-adt bw job step <guid> <step>"));
            return 2;
        }
        auto result = BwGetJobStep(*session, guid, args.positional[2]);
        if (result.IsErr()) {
            fmt.PrintError(result.Error());
            return result.Error().ExitCode();
        }
        const auto& step = result.Value();
        if (fmt.IsJsonMode()) {
            nlohmann::json j;
            j["name"] = step.name;
            j["status"] = step.status;
            j["description"] = step.description;
            fmt.PrintJson(j.dump());
        } else {
            std::cout << step.name << " [" << step.status << "] " << step.description << "\n";
        }
        return 0;
    }

    if (sub_action == "messages") {
        auto result = BwGetJobMessages(*session, guid);
        if (result.IsErr()) {
            fmt.PrintError(result.Error());
            return result.Error().ExitCode();
        }
        const auto& msgs = result.Value();
        if (fmt.IsJsonMode()) {
            nlohmann::json j = nlohmann::json::array();
            for (const auto& m : msgs) {
                j.push_back({{"severity", m.severity},
                             {"text", m.text},
                             {"object_name", m.object_name}});
            }
            fmt.PrintJson(j.dump());
        } else {
            for (const auto& m : msgs) {
                std::cout << "[" << m.severity << "] " << m.text << "\n";
            }
        }
        return 0;
    }

    fmt.PrintError(MakeValidationError(
        "Unknown job action: " + sub_action +
        ". Use list, result, status, progress, steps, step, messages, cancel, restart, or cleanup."));
    return 2;
}

} // anonymous namespace

// ---------------------------------------------------------------------------
// Outcome reporters — exposed outside anonymous namespace for unit testing.
// ---------------------------------------------------------------------------

// The outcome rules live on the ADT result types (#84); these map them to the
// CLI's exit codes.
int ActivationExitCode(const ActivationResult& act) { return act.Failed() ? 5 : 0; }

int TestRunExitCode(const TestRunResult& run) { return run.AllPassed() ? 0 : 7; }

int AtcExitCode(const AtcResult& atc) { return atc.HasErrors() ? 8 : 0; }

int SyntaxCheckExitCode(const std::vector<SyntaxMessage>& messages) {
    return SyntaxHasError(messages) ? 8 : 0;
}

void PrintTestRun(const TestRunResult& run, std::ostream& out) {
    const auto print_detail = [&out](const TestAlert& alert, const char* indent) {
        std::istringstream detail(alert.detail);
        for (std::string line; std::getline(detail, line);) {
            out << indent << line << "\n";
        }
    };
    const auto print_alerts = [&out, &print_detail](const std::vector<TestAlert>& alerts) {
        for (const auto& a : alerts) {
            out << "    " << a.severity << ": " << a.title << "\n";
            print_detail(a, "      ");
        }
    };
    out << "Test results: " << run.TotalMethods() << " methods, " << run.TotalFailed()
        << " failed\n";
    if (run.TotalMethods() == 0 && run.TotalSkipped() == 0 && run.AllPassed()) {
        out << "No test methods found\n";
    }
    // Of the whole run, such as test code that does not compile.
    for (const auto& a : run.alerts) {
        out << "  [" << (a.IsFailure() ? "FAIL" : "WARN") << "] " << a.title << "\n";
        print_detail(a, "    ");
    }
    for (const auto& c : run.classes) {
        if (c.Skipped()) {
            out << "  [SKIP] " << c.name << "\n";
        } else if (!c.alerts.empty()) {
            out << "  [" << (HasFailure(c.alerts) ? "FAIL" : "WARN") << "] " << c.name << "\n";
        }
        print_alerts(c.alerts);
        for (const auto& m : c.methods) {
            out << "  [" << (m.Passed() ? "PASS" : "FAIL") << "] " << c.name << "->" << m.name
                << "\n";
            print_alerts(m.alerts);
        }
    }
}

namespace {

void PrintActivationMessages(const ActivationResult& act, std::ostream& err) {
    if (act.messages.size() != act.error_messages.size()) {
        for (const auto& m : act.error_messages) {
            err << "  " << m << "\n";
        }
        return;
    }
    // Compiler style when SAP names the place (#90):
    //   ZCL_X testclasses:9:23: Type "ZCL_Y" is unknown.
    for (const auto& m : act.messages) {
        err << "  ";
        if (m.object) {
            err << *m.object;
            if (m.include) err << " " << *m.include;
            if (m.line) {
                err << ":" << *m.line;
                if (m.column) err << ":" << *m.column;
            }
            err << ": ";
        }
        err << m.text << "\n";
    }
}

} // namespace

int ReportActivationOutcome(const ActivationResult& act,
                            OutputFormatter& fmt,
                            const std::string& label,
                            std::ostream& err) {
    if (act.total == 0) {
        if (act.activation_executed) {
            fmt.PrintSuccess("Activated: " + label);
        } else {
            fmt.PrintSuccess("Nothing to activate — object already active or no inactive version found");
        }
        return 0;
    }
    if (act.failed > 0) {
        err << "Activation completed with " << act.failed << " error(s)\n";
    } else {
        fmt.PrintSuccess("Activated: " + label);
    }
    PrintActivationMessages(act, err);  // warnings of a success, too (#133)
    return ActivationExitCode(act);
}

int ReportClassRunOutcome(const ClassRunResult& cr,
                          OutputFormatter& fmt,
                          std::ostream& out) {
    if (fmt.IsJsonMode()) {
        nlohmann::json j{{"class", cr.class_name}, {"output", cr.output}};
        fmt.PrintJson(j.dump());
        return 0;
    }
    if (cr.output.rfind("Error:", 0) == 0) {
        fmt.PrintError(Error{"Validation", "", std::nullopt, cr.output.substr(6), std::nullopt});
        return 99;
    }
    out << cr.output;
    return 0;
}

int ServicePublishExitCode(const ServicePublishResult& result) {
    return result.Succeeded() ? 0 : 5;
}

int ReportServicePublishOutcome(const ServicePublishResult& result,
                                OutputFormatter& fmt,
                                std::ostream& out,
                                std::ostream& err) {
    const int code = ServicePublishExitCode(result);
    if (fmt.IsJsonMode()) {
        fmt.PrintJson(ServicePublishResultToJson(result).dump());
        return code;
    }
    const bool publish = result.action == ServicePublishAction::Publish;
    const std::string label = result.binding + " (OData " + ODataVersionName(result.odata) +
                              ", version " + result.service_version + ")";
    if (code == 0) {
        fmt.PrintSuccess(std::string(publish ? "Published: " : "Unpublished: ") + label);
        if (!result.short_text.empty()) out << "  " << result.short_text << "\n";
        if (!result.long_text.empty()) out << "  " << result.long_text << "\n";
        return code;
    }
    err << (publish ? "Publish" : "Unpublish") << " of " << label << " failed (severity "
        << (result.severity.empty() ? std::string("<none>") : result.severity) << ")\n";
    if (!result.short_text.empty()) err << "  " << result.short_text << "\n";
    if (!result.long_text.empty()) err << "  " << result.long_text << "\n";
    return code;
}

void PrintTableAnnotationHintIfNeeded(const Error& err,
                                      const std::string& source_uri,
                                      std::ostream& err_stream) {
    if (source_uri.find("ddic/tables") == std::string::npos) return;
    std::string lower_msg = err.message;
    std::transform(lower_msg.begin(), lower_msg.end(), lower_msg.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (lower_msg.find("can't save") == std::string::npos &&
        lower_msg.find("can not save") == std::string::npos) return;
    err_stream << "Hint: TABL/DT (transparent table) CDS source requires these annotations "
                  "before the 'define table' statement:\n"
                  "  @AbapCatalog.enhancement.category : #NOT_EXTENSIBLE\n"
                  "  @AbapCatalog.tableCategory : #TRANSPARENT\n"
                  "  @AbapCatalog.deliveryClass : #A\n"
                  "  @AbapCatalog.dataMaintenance : #RESTRICTED\n";
}

// ---------------------------------------------------------------------------
// RunSourceEdit — core read→edit→write logic (exposed for unit testing).
// Lives outside the anonymous namespace so tests can link against it.
// ---------------------------------------------------------------------------
int RunSourceEdit(IAdtSession& session,
                  const std::string& source_uri,
                  const std::optional<std::string>& transport,
                  bool activate,
                  bool no_write,
                  SourceEditorFn editor_fn,
                  std::ostream& out,
                  std::ostream& err,
                  bool json_mode) {
    OutputFormatter fmt(json_mode, false, out, err);

    // 1. Read current source from ADT.
    auto read_result = ReadSource(session, source_uri);
    if (read_result.IsErr()) {
        fmt.PrintError(read_result.Error());
        return read_result.Error().ExitCode();
    }
    const std::string original = read_result.Value();

    // 2. Write to temp file.
    auto tmp = MakeTempPath(".abap");
    {
        std::ofstream tf(tmp);
        if (!tf) {
            fmt.PrintError(Error{"SourceEdit", tmp, std::nullopt,
                                 "Cannot create temp file: " + tmp,
                                 std::nullopt});
            return 99;
        }
        tf << original;
    }

    // From here on the file can hold the only copy of the user's work. It is
    // removed only when SAP has that work or nothing was changed (#133).
    const auto fail_keeping_edit = [&](Error error) {
        const std::string kept = "Your edit is kept in " + tmp +
                                 ". Write it with: erpl-adt source write " + source_uri +
                                 " --file " + tmp;
        error.hint = error.hint && !error.hint->empty() ? *error.hint + " " + kept : kept;
        fmt.PrintError(error);
        return error.ExitCode();
    };

    // 3. Invoke editor (blocks until editor closes).
    const int editor_rc = editor_fn(tmp);

    // 4. Read back modified content.
    std::string new_source;
    bool readable = false;
    {
        std::ifstream in(tmp);
        readable = static_cast<bool>(in);
        if (readable) {
            new_source = std::string(std::istreambuf_iterator<char>(in),
                                     std::istreambuf_iterator<char>());
        }
    }
    const bool changed = readable && new_source != original;
    if (editor_rc != 0) {
        Error error{"SourceEdit", source_uri, std::nullopt,
                    "Editor exited with non-zero status: " + std::to_string(editor_rc),
                    std::nullopt};
        if (changed) return fail_keeping_edit(std::move(error));
        std::remove(tmp.c_str());
        fmt.PrintError(error);
        return 99;
    }
    if (!readable) {
        fmt.PrintError(Error{"SourceEdit", tmp, std::nullopt,
                             "Cannot read back temp file: " + tmp,
                             std::nullopt});
        return 99;
    }

    // 5. No-change detection — skip write to avoid spurious ADT transport entries.
    if (!changed) {
        std::remove(tmp.c_str());
        fmt.PrintSuccess("No changes — skipping write.");
        return 0;
    }

    // 6. --no-write dry run: open editor but do not push back.
    if (no_write) {
        const std::string message =
            "No changes written (--no-write flag). Your edit is kept in " + tmp;
        if (json_mode) {
            fmt.PrintJson(nlohmann::json{{"success", true}, {"message", message}, {"kept", tmp}}
                              .dump());
        } else {
            fmt.PrintSuccess(message);
        }
        return 0;
    }

    // 7. Write back via auto-lock workflow.
    auto write_result = WriteSourceWithAutoLock(session, source_uri, new_source, transport);
    if (write_result.IsErr()) {
        return fail_keeping_edit(std::move(write_result).Error());
    }
    std::remove(tmp.c_str());  // SAP has it, at least as the inactive version

    // 8. Optional activation.
    return ReportSourceWritten(session, source_uri, activate ? write_result.Value() : "", fmt,
                               err);
}

// ---------------------------------------------------------------------------
// PrintTopLevelHelp
// ---------------------------------------------------------------------------

// Ansi helper — wraps ostream + color flag.
namespace {

struct Ansi {
    std::ostream& out;
    bool color;

    Ansi& Bold(const std::string& s) {
        if (color) out << ansi::kBold;
        out << s;
        if (color) out << ansi::kReset;
        return *this;
    }

    Ansi& Dim(const std::string& s) {
        if (color) out << ansi::kDim;
        out << s;
        if (color) out << ansi::kReset;
        return *this;
    }

    Ansi& Yellow(const std::string& s) {
        if (color) out << ansi::kYellow;
        out << s;
        if (color) out << ansi::kReset;
        return *this;
    }

    Ansi& Normal(const std::string& s) {
        out << s;
        return *this;
    }

    Ansi& Nl() {
        out << "\n";
        return *this;
    }
};

// Command display info for column alignment.
struct CmdDisplay {
    std::string left;  // e.g. "  search <pattern>"
    std::string desc;  // e.g. "Search for ABAP objects"
    std::vector<FlagHelp> flags;  // copied, since CommandsForGroup returns by value
};

} // anonymous namespace (Ansi helper)

void PrintTopLevelHelp(const CommandRouter& router, std::ostream& out, bool color) {
    Ansi a{out, color};

    // Title + tagline.
    a.Bold("erpl-adt").Normal(" - CLI for the SAP ADT REST API").Nl().Nl();
    a.Dim("  Talks the same HTTP endpoints Eclipse ADT uses. No Eclipse, no RFC SDK, no JVM.").Nl();
    a.Dim("  All commands accept --json for machine-readable output.").Nl();

    // Usage.
    out << "\n";
    a.Bold("USAGE").Nl();
    out << "  erpl-adt [global-flags] <command> [args] [flags]\n";

    // Group ordering.
    const std::vector<std::string> group_order = {
        "search", "object", "source", "activate", "test", "check", "dump", "log",
        "transport", "ddic", "data", "package", "discover", "doctor", "landscape", "setup", "profile", "service", "bw", "catalog", "screen",
        "abapgit"};

    // Group display names and short descriptions (overrides for cleaner display).
    struct GroupMeta {
        std::string label;
        std::string short_desc;  // Empty means use router's GroupDescription.
    };
    const std::map<std::string, GroupMeta> group_meta = {
        {"search",    {"SEARCH", ""}},
        {"object",    {"OBJECT", ""}},
        {"source",    {"SOURCE", ""}},
        {"activate",  {"ACTIVATE", ""}},
        {"test",      {"TEST", ""}},
        {"check",     {"CHECK", ""}},
        {"dump",      {"DUMP", "Runtime errors (short dumps, ST22)"}},
        {"log",       {"LOG", ""}},
        {"transport", {"TRANSPORT", ""}},
        {"ddic",      {"DATA DICTIONARY", "Tables and CDS views"}},
        {"data",      {"DATA", "Preview the rows of tables and BW objects"}},
        {"package",   {"PACKAGE", ""}},
        {"discover",  {"DISCOVER", ""}},
        {"service",   {"SERVICE", "Publish and unpublish OData service bindings (SRVB)"}},
        {"bw",        {"BW", "SAP BW/4HANA Modeling operations"}},
        {"catalog",   {"CATALOG", "Unified cross-domain metadata catalog"}},
        {"screen",    {"SCREEN", "Disposable classic Dynpro (Screen Painter) screens"}},
        {"abapgit",   {"ABAPGIT", "Deploy/export classic objects (dynpros, GUI status, transactions, ...) from abapGit files"}},
    };

    // Pre-compute max left-column width across ALL groups for alignment.
    size_t max_left = 0;
    std::map<std::string, std::vector<CmdDisplay>> all_displays;

    for (const auto& group : group_order) {
        auto cmds = router.CommandsForGroup(group);
        auto& displays = all_displays[group];

        for (const auto& cmd : cmds) {
            CmdDisplay d;
            // Build left column from usage string (strips "erpl-adt group" prefix).
            // Usage format: "erpl-adt <group> [<action>] [<positionals>] [flags]"
            std::string command_part;
            if (cmd.help.has_value() && !cmd.help->usage.empty()) {
                auto usage = cmd.help->usage;
                auto prefix = std::string("erpl-adt ") + group + " ";
                if (usage.substr(0, prefix.size()) == prefix) {
                    // Remainder after "erpl-adt <group> " — take until [flags] or --
                    auto rest = usage.substr(prefix.size());
                    auto bracket = rest.find('[');
                    auto dash = rest.find("--");
                    auto end = std::min(bracket, dash);
                    if (end != std::string::npos) {
                        command_part = rest.substr(0, end);
                    } else {
                        command_part = rest;
                    }
                    // Trim trailing whitespace.
                    while (!command_part.empty() && command_part.back() == ' ')
                        command_part.pop_back();
                    // Always prefix with group name so help output is copy-pasteable.
                    // e.g. "bw read-adso <name>" instead of just "read-adso <name>"
                    if (!command_part.empty()) {
                        command_part = group + " " + command_part;
                    }
                } else {
                    command_part = cmd.action;
                }
            } else {
                command_part = cmd.action;
            }
            d.left = "  " + command_part;
            d.desc = cmd.description;
            if (cmd.help.has_value()) {
                d.flags = cmd.help->flags;
            }
            max_left = std::max(max_left, d.left.size());
            displays.push_back(std::move(d));
        }
    }

    // Pad to at least 42, cap at 48.
    max_left = std::max(max_left, static_cast<size_t>(42));
    if (max_left > 48) max_left = 48;

    // Print each group.
    for (const auto& group : group_order) {
        auto meta_it = group_meta.find(group);
        auto label = (meta_it != group_meta.end()) ? meta_it->second.label : group;
        auto desc = (meta_it != group_meta.end() && !meta_it->second.short_desc.empty())
            ? meta_it->second.short_desc
            : router.GroupDescription(group);

        out << "\n";
        a.Bold(label);
        if (!desc.empty()) {
            a.Dim(" \xe2\x80\x94 " + desc);  // em dash (UTF-8: E2 80 94)
        }
        a.Nl();

        const auto& displays = all_displays[group];
        for (const auto& d : displays) {
            // Print command line with padding.
            size_t pad = (max_left > d.left.size()) ? (max_left - d.left.size()) : 2;
            out << d.left << std::string(pad, ' ') << d.desc << "\n";

            // Print flags indented under the command.
            for (const auto& f : d.flags) {
                std::string flag_line = "      --" + f.name;
                if (!f.placeholder.empty()) {
                    flag_line += " " + f.placeholder;
                }
                // Pad flag description.
                size_t flag_pad = (max_left > flag_line.size())
                    ? (max_left - flag_line.size()) : 2;
                if (color) out << ansi::kDim;
                out << flag_line << std::string(flag_pad, ' ') << f.description;
                if (color) out << ansi::kReset;
                if (f.required) {
                    out << "  ";
                    a.Yellow("(required)");
                }
                out << "\n";
            }
        }
    }

    // MCP server section.
    out << "\n";
    a.Bold("MCP SERVER").Nl();
    out << "  mcp                                       Start MCP server (JSON-RPC over stdio)\n";

    // Credentials section.
    out << "\n";
    a.Bold("CREDENTIALS").Nl();
    out << "  login                                     Save connection credentials\n";
    out << "  logout                                    Remove saved credentials\n";

    // Global flags.
    out << "\n";
    a.Bold("GLOBAL FLAGS").Nl();

    // Flag entries: {flag_text, description}.
    struct GlobalFlag {
        const char* flag;
        const char* desc;
    };

    const GlobalFlag global_flags[] = {
        {"--host <host>",           "SAP hostname (default: localhost)"},
        {"--message-server-host <host>", "SNC message-server hostname"},
        {"--message-server-service <port>", "Message-server TCP port"},
        {"--message-server-sid <SID>", "Expected three-character SAP system ID"},
        {"--logon-group <name>", "SNC logon group (up to 10 ASCII characters)"},
        {"--port <port>",           "SAP port (default: 50000)"},
        {"--user <user>",           "Basic username; expected mapped user for SSO"},
        {"--password <pass>",       "SAP password"},
        {"--password-env <var>",    "Read password from env var (default: SAP_PASSWORD)"},
        {"--client <num>",          "SAP client (default: 001)"},
        {"--language <iso>",        "SAP logon language (ISO, e.g. EN, DE; default: EN)"},
        {"--auth <mode>",           "Authentication: basic (default), x509, snc, negotiate (in development)"},
        {"--config <file>",         "YAML connection profile"},
        {"--client-certificate <file>", "PEM client certificate chain (X.509)"},
        {"--client-key <file>",     "PEM private key (X.509)"},
        {"--ca-certificate <file>", "PEM server trust bundle (HTTPS)"},
        {"--client-certificate-thumbprint <sha1>", "Windows current-user MY certificate (X.509)"},
        {"--sysnr <nn>",            "RFC system number (SNC, default: 00)"},
        {"--snc-library <file>",    "SNC mechanism library (SNC)"},
        {"--kerberos-principal <spn>", "Exact HTTP/hostname@REALM principal (Negotiate)"},
        {"--negotiate-server-auth <policy>", "kerberos-mutual (default) or explicit tls; use config/profile for persistence"},
        {"--snc-partner <name>",    "Expected SAP SNC identity (SNC)"},
        {"--snc-name <name>",       "Own SNC identity (default: mechanism credential)"},
        {"--proxy-mode <mode>",     "HTTP routing: direct, explicit, system or pac"},
        {"--proxy-url <url>",       "Explicit HTTP proxy URL (HTTPS CONNECT only)"},
        {"--proxy-bypass <hosts>",  "Comma-separated exact hosts or domain suffixes"},
        {"--proxy-pac-url <url>",   "PAC URL for Windows native certificate transport"},
        {"--proxy-user <name>",     "Proxy username (paired with password environment reference)"},
        {"--proxy-password-env <name>", "Proxy password variable: PROXY_PASSWORD or *_PROXY_PASSWORD"},
        {"--snc-qop <level>",       "SNC protection: 1, 2, 3, 9 (default: 9)"},
        {"--https",                 "Use HTTPS"},
        {"--insecure",              "Skip TLS verification (with --https)"},
        {"--json",                  "JSON output"},
        {"--timeout <sec>",         "Per-request read timeout in seconds (default: 600)"},
        {"--session-file <path>",   "Persist session for lock/write/unlock workflows"},
        {"--color",                 "Force colored output"},
        {"--no-color",              "Disable colored output"},
        {"-v",                      "Verbose logging (INFO level)"},
        {"-vv",                     "Debug logging (DEBUG level)"},
    };

    for (const auto& gf : global_flags) {
        std::string left = std::string("  ") + gf.flag;
        size_t pad = (max_left > left.size()) ? (max_left - left.size()) : 2;
        out << left << std::string(pad, ' ') << gf.desc << "\n";
    }

    out << "\n";
    a.Bold("ENVIRONMENT").Nl();
    out << "  ERPL_ADT_HOST / SAP_HOST          SAP hostname\n";
    out << "  ERPL_ADT_PORT / SAP_PORT          SAP port\n";
    out << "  ERPL_ADT_USER / SAP_USER          SAP username\n";
    out << "  ERPL_ADT_CLIENT / SAP_CLIENT      SAP client\n";
    out << "  ERPL_ADT_PASSWORD / SAP_PASSWORD  SAP password\n";
    out << "  ERPL_ADT_LANGUAGE / SAP_LANGUAGE  SAP logon language\n";

    out << "\n";
    a.Dim("  Connection priority: flags > --password-env > environment > "
          ".adt.creds (via login) > defaults").Nl();

    // Exit codes — compact 3-column layout.
    out << "\n";
    a.Bold("EXIT CODES").Nl();
    out << "  0  Success          1  Connection/auth     2  Not found / usage\n";
    out << "  3  Clone error      4  Pull error          5  Activation error\n";
    out << "  6  Lock conflict    7  Test failure        8  ATC check error\n";
    out << "  9  Transport error  10 Timeout             99 Internal error\n";

    out << "\n";
    a.Dim("  Use \"erpl-adt <command> --help\" for examples and workflows.").Nl();

    // Permanent, not rate-limited: help output is already a "where do I go
    // next" surface, and someone reading it is exactly who we want reporting
    // what did not work.
    a.Dim("  Bugs, feedback and stars: https://github.com/DataZooDE/erpl-adt").Nl();
}

// ---------------------------------------------------------------------------
// PrintLoginHelp / PrintLogoutHelp
// ---------------------------------------------------------------------------
void PrintLoginHelp(std::ostream& out, bool color) {
    Ansi a{out, color};

    a.Bold("erpl-adt login").Normal(" ").Dim("- Save SAP connection credentials to .adt.creds").Nl();
    out << "\n";
    a.Bold("USAGE").Nl();
    out << "  erpl-adt login                                                  # Interactive mode\n";
    out << "  erpl-adt login --host <host> --user <user> --password <pass>    # Flag mode\n";
    out << "\nWhen called with no flags (and stdin is a terminal), an interactive form is shown.\n";
    out << "Existing saved credentials are pre-populated as defaults.\n";
    out << "\n";
    a.Bold("FLAGS").Nl();
    out << "  --host <host>         SAP hostname (required in flag mode)\n";
    out << "  --user <user>         SAP username (required in flag mode)\n";
    out << "  --password <pass>     SAP password (Basic authentication only)\n";
    out << "  --password-env <var>  Read password from env var (default: SAP_PASSWORD)\n";
    out << "  --port <port>         SAP port (default: 50000)\n";
    out << "  --client <num>        SAP client (default: 001)\n";
    out << "  --language <iso>      SAP logon language (ISO, e.g. EN, DE; default: EN)\n";
    out << "  --https               Use HTTPS\n";
    out << "\n";
    a.Bold("EXAMPLES").Nl();
    a.Dim("  # Interactive wizard (recommended for first-time setup)").Nl();
    out << "  erpl-adt login\n";
    out << "\n";
    a.Dim("  # Flag mode (for scripts/CI)").Nl();
    out << "  erpl-adt login --host sap.example.com --user DEV --password secret\n";
    out << "  erpl-adt login --host sap.example.com --user DEV --password-env MY_PASS\n";
}

void PrintLogoutHelp(std::ostream& out, bool color) {
    Ansi a{out, color};

    a.Bold("erpl-adt logout").Normal(" ").Dim("- Remove saved credentials").Nl();
    out << "\n";
    a.Bold("USAGE").Nl();
    out << "  erpl-adt logout\n";
    out << "\nRemoves the .adt.creds file containing saved connection credentials.\n";
}

// ---------------------------------------------------------------------------
// IsNewStyleCommand
// ---------------------------------------------------------------------------
// Boolean flags that don't consume a following value argument.
bool IsBooleanFlag(std::string_view arg) {
    return CommandRouter::IsBooleanFlag(arg);
}

bool IsNewStyleCommand(int argc, const char* const* argv) {
    for (int i = 1; i < argc; ++i) {
        std::string_view arg{argv[i]};
        // Skip short verbosity flags.
        if (arg == "-v" || arg == "-vv") {
            continue;
        }
        if (arg.substr(0, 2) == "--") {
            // Skip flags (and their values).
            auto eq = arg.find('=');
            if (eq == std::string_view::npos && !IsBooleanFlag(arg) &&
                i + 1 < argc &&
                std::string_view{argv[i + 1]}.substr(0, 2) != "--") {
                ++i; // skip the value
            }
            continue;
        }
        // First non-flag arg — is it a new-style group?
        return kNewStyleGroups.count(std::string(arg)) > 0;
    }
    return false;
}

// ---------------------------------------------------------------------------
// IsBwHelpRequest
// ---------------------------------------------------------------------------
bool IsBwHelpRequest(int argc, const char* const* argv) {
    bool found_bw = false;

    for (int i = 1; i < argc; ++i) {
        std::string_view arg{argv[i]};
        // Skip short verbosity flags.
        if (arg == "-v" || arg == "-vv") continue;
        // Track help flags but keep scanning for positionals.
        if (arg == "--help" || arg == "-h") continue;
        // Skip boolean flags.
        if (IsBooleanFlag(arg)) continue;
        // Skip other flags (and their values).
        if (arg.substr(0, 2) == "--") {
            auto eq = arg.find('=');
            if (eq == std::string_view::npos &&
                i + 1 < argc &&
                std::string_view{argv[i + 1]}.substr(0, 2) != "--") {
                ++i; // skip the value
            }
            continue;
        }
        // Positional argument.
        if (!found_bw) {
            if (arg != "bw") return false;
            found_bw = true;
            continue;
        }
        // Second positional after "bw" — "help" means group help, anything else
        // is a real action (let the router handle it).
        return arg == "help";
    }

    // "bw" alone or "bw" + only flags (including --help) → show group help.
    return found_bw;
}

// ---------------------------------------------------------------------------
// PrintBwGroupHelp
// ---------------------------------------------------------------------------
void PrintBwGroupHelp(const CommandRouter& router, std::ostream& out, bool color) {
    Ansi a{out, color};

    // Title + tagline.
    a.Bold("erpl-adt bw").Normal(" - SAP BW/4HANA Modeling operations").Nl().Nl();
    a.Dim("  Search, read, and manage BW/4HANA modeling objects (ADSO, TRFN, DTP, IOBJ, ...).").Nl();
    a.Dim("  All commands accept --json for machine-readable output.").Nl();

    // Usage.
    out << "\n";
    a.Bold("USAGE").Nl();
    out << "  erpl-adt bw <action> [args] [flags]\n";

    // Build a lookup from action name to command info.
    auto cmds = router.CommandsForGroup("bw");
    std::map<std::string, CommandInfo> cmd_map;
    for (auto& cmd : cmds) {
        cmd_map[cmd.action] = cmd;
    }

    // Sub-categories.
    struct Category {
        const char* label;
        std::vector<std::string> actions;
    };
    const std::vector<Category> categories = {
        {"SEARCH & READ",    {"search", "read", "read-adso", "read-iobj", "read-hcpr", "read-trfn", "read-dtp", "read-rsds", "read-query", "run-query", "read-dmod", "lineage", "export-area", "export-query", "export-cube", "discover"}},
        {"CROSS-REFERENCES", {"xref", "nodes", "nodepath"}},
        {"REPOSITORY",       {"search-md", "favorites", "applog", "message"}},
        {"LIFECYCLE",        {"create", "lock", "unlock", "save", "delete", "activate"}},
        {"TRANSPORT",        {"transport"}},
        {"VALIDATION",       {"validate", "move"}},
        {"ADVANCED",         {"valuehelp", "virtualfolders", "datavolumes", "reporting", "qprops"}},
        {"JOBS",             {"job"}},
        {"SYSTEM",           {"sysinfo", "changeability", "dbinfo", "adturi"}},
        {"LOCKS",            {"locks"}},
    };

    // Pre-compute display entries and max width.
    size_t max_left = 0;
    std::vector<std::vector<CmdDisplay>> cat_entries(categories.size());

    for (size_t c = 0; c < categories.size(); ++c) {
        for (const auto& action : categories[c].actions) {
            auto it = cmd_map.find(action);
            if (it == cmd_map.end()) continue;

            CmdDisplay d;
            // Build left column from usage string.
            std::string command_part;
            if (it->second.help.has_value() && !it->second.help->usage.empty()) {
                auto usage = it->second.help->usage;
                auto prefix = std::string("erpl-adt bw ");
                if (usage.substr(0, prefix.size()) == prefix) {
                    auto rest = usage.substr(prefix.size());
                    // Take until [flags], newline, or --
                    auto bracket = rest.find('[');
                    auto nl = rest.find('\n');
                    auto dash = rest.find("--");
                    auto end_pos = std::min({bracket, nl, dash});
                    if (end_pos != std::string::npos) {
                        command_part = rest.substr(0, end_pos);
                    } else {
                        command_part = rest;
                    }
                    // Trim trailing whitespace.
                    while (!command_part.empty() && command_part.back() == ' ')
                        command_part.pop_back();
                } else {
                    command_part = action;
                }
            } else {
                command_part = action;
            }

            d.left = "  " + command_part;
            d.desc = it->second.description;
            if (it->second.help.has_value()) {
                d.flags = it->second.help->flags;
            }
            max_left = std::max(max_left, d.left.size());
            // Also account for flag widths for alignment.
            for (const auto& f : d.flags) {
                std::string flag_line = "      --" + f.name;
                if (!f.placeholder.empty()) flag_line += " " + f.placeholder;
                max_left = std::max(max_left, flag_line.size());
            }
            cat_entries[c].push_back(std::move(d));
        }
    }

    max_left = std::max(max_left, static_cast<size_t>(42));
    if (max_left > 52) max_left = 52;

    // Print each category.
    for (size_t c = 0; c < categories.size(); ++c) {
        out << "\n";
        a.Bold(categories[c].label).Nl();

        for (const auto& d : cat_entries[c]) {
            size_t pad = (max_left > d.left.size()) ? (max_left - d.left.size()) : 2;
            out << d.left << std::string(pad, ' ') << d.desc << "\n";

            for (const auto& f : d.flags) {
                std::string flag_line = "      --" + f.name;
                if (!f.placeholder.empty()) flag_line += " " + f.placeholder;
                size_t flag_pad = (max_left > flag_line.size())
                    ? (max_left - flag_line.size()) : 2;
                if (color) out << ansi::kDim;
                out << flag_line << std::string(flag_pad, ' ') << f.description;
                if (color) out << ansi::kReset;
                if (f.required) {
                    out << "  ";
                    a.Yellow("(required)");
                }
                out << "\n";
            }
        }
    }

    // Examples.
    auto examples = router.GroupExamples("bw");
    if (!examples.empty()) {
        out << "\n";
        a.Bold("EXAMPLES").Nl();
        for (const auto& ex : examples) {
            a.Dim("  " + ex).Nl();
        }
    }

    // Shorthand note.
    out << "\n";
    a.Dim("  Shorthand: 'search' is the default action, so 'erpl-adt bw <args>'").Nl();
    a.Dim("  is equivalent to 'erpl-adt bw search <args>'.").Nl();

    out << "\n";
    a.Dim("  Use \"erpl-adt bw <action> --help\" for details on a specific action.").Nl();
}

// ---------------------------------------------------------------------------
// RegisterAllCommands
// ---------------------------------------------------------------------------
void RegisterAllCommands(CommandRouter& router) {
    RegisterDoctorCommand(router);
    RegisterLandscapeCommands(router);
    RegisterSetupCommands(router);
    RegisterProfileCommands(router);
    // -----------------------------------------------------------------------
    // Group descriptions and examples
    // -----------------------------------------------------------------------
    router.SetGroupDescription("activate", "Activate inactive ABAP objects");
    router.SetGroupExamples("activate", {
        "$ erpl-adt activate ZCL_MY_CLASS",
        "$ erpl-adt --json activate /sap/bc/adt/oo/classes/zcl_my_class",
    });

    router.SetGroupDescription("search", "Search for ABAP objects");
    router.SetGroupExamples("search", {
        "$ erpl-adt search \"ZCL_*\" --type=CLAS --max=50",
        "$ erpl-adt --json search \"FLIGHT*\" --max=10",
    });

    router.SetGroupDescription("object", "Read, create, delete, lock/unlock ABAP objects");
    router.SetGroupExamples("object", {
        "$ erpl-adt object read /sap/bc/adt/oo/classes/ZCL_EXAMPLE",
        "$ erpl-adt object create --type=CLAS/OC --name=ZCL_NEW --package=ZTEST",
        "# Lock, write, unlock workflow:",
        "$ erpl-adt --json object lock /sap/bc/adt/oo/classes/ZCL_TEST --session-file=s.json",
        "$ erpl-adt source write .../source/main --file=src.abap --handle=H --session-file=s.json",
        "$ erpl-adt object unlock /sap/bc/adt/oo/classes/ZCL_TEST --handle=H --session-file=s.json",
    });

    router.SetGroupDescription("source", "Read, write, and check ABAP source code");
    router.SetGroupExamples("source", {
        "# Read source by class name (no URI required)",
        "$ erpl-adt source read ZCL_MY_CLASS",
        "",
        "# Read all class source sections (main + local types)",
        "$ erpl-adt source read ZCL_MY_CLASS --section all",
        "",
        "# Read active source by full URI",
        "$ erpl-adt source read /sap/bc/adt/oo/classes/zcl_test/source/main",
        "",
        "# Write source (auto-lock mode)",
        "$ erpl-adt source write /sap/bc/adt/oo/classes/zcl_test/source/main --file=source.abap",
        "",
        "# Syntax check",
        "$ erpl-adt source check /sap/bc/adt/oo/classes/zcl_test/source/main",
    });

    router.SetGroupDescription("test", "Run ABAP Unit tests");
    router.SetGroupExamples("test", {
        "$ erpl-adt test ZCL_MY_TEST_CLASS",
        "$ erpl-adt test run /sap/bc/adt/oo/classes/ZCL_TEST",
        "$ erpl-adt --json test ZCL_TEST",
    });

    router.SetGroupDescription("check", "Run ATC quality checks");
    router.SetGroupExamples("check", {
        "$ erpl-adt check ZCL_MY_CLASS",
        "$ erpl-adt check run /sap/bc/adt/packages/ZTEST --variant=FUNCTIONAL_DB_ADDITION",
    });

    router.SetGroupDescription("dump", "Runtime errors (short dumps, ST22): list and show");
    router.SetGroupExamples("dump", {
        "$ erpl-adt dump list --owner DEVELOPER --max 5",
        "$ erpl-adt dump show <id>",
    });
    RegisterLogCommands(router, LogCommandContext{
        [](const CommandArgs& args) { return CreateSession(args); },
        [] { return std::chrono::system_clock::now(); }, std::cout, std::cerr,
        [](std::chrono::seconds time, const std::function<bool()>& stopped) {
            const auto end = std::chrono::steady_clock::now() + time;
            while (!stopped() && std::chrono::steady_clock::now() < end) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        },
        [](const CommandArgs& args) -> std::string {
            const auto configuration =
                ResolveSessionConfiguration(args.flags, kCredsFile, std::chrono::seconds(60));
            if (configuration.IsErr()) return "SAP/";
            const auto& connection = configuration.Value().connection;
            return connection.host + ":" + std::to_string(connection.port) + "/" +
                   (connection.client ? connection.client->Value() : "");
        }});
    router.SetGroupDescription("transport", "List, show, create, and release transports");
    router.SetGroupExamples("transport", {
        "$ erpl-adt transport list",
        "$ erpl-adt transport create --desc=\"Feature X\" --package=ZTEST",
        "$ erpl-adt transport release NPLK900001",
    });

    router.SetGroupDescription("ddic", "Data Dictionary — tables and CDS views");
    router.SetGroupExamples("ddic", {
        "$ erpl-adt ddic table SFLIGHT",
        "$ erpl-adt --json ddic cds I_BUSINESSPARTNER",
    });

    router.SetGroupDescription("data", "Preview the rows of tables and BW objects");
    router.SetGroupDescription("package", "List contents and check package existence");
    router.SetGroupExamples("package", {
        "$ erpl-adt package list ZTEST",
        "$ erpl-adt --json package exists ZTEST",
    });

    router.SetGroupDescription("discover", "Discover available ADT services");
    router.SetGroupExamples("discover", {
        "$ erpl-adt discover services",
        "$ erpl-adt --json discover services",
    });

    router.SetGroupDescription("service", "Publish and unpublish OData service bindings (SRVB)");
    router.SetGroupExamples("service", {
        "$ erpl-adt service publish ZUI_TRAVEL_O2",
        "$ erpl-adt --json service publish ZUI_TRAVEL_O4 --odata v4",
        "$ erpl-adt service unpublish ZUI_TRAVEL_O2",
    });

    router.SetGroupDescription(
        "screen", "Disposable classic Dynpro (Screen Painter) screens");
    router.SetGroupExamples("screen", {
        "$ erpl-adt screen create --program ZJR66_HOST --screen 9001 --package "
        "'$TMP' --fields HEADERNAME:Header:5:3:30,VALUE:Value:7:3:30",
        "$ erpl-adt screen read --program ZJR66_HOST --screen 9001 --package '$TMP'",
        "$ erpl-adt screen delete --program ZJR66_HOST --screen 9001 --package '$TMP'",
    });

    // -----------------------------------------------------------------------
    // screen create / read / delete
    //
    // ADT has no REST collection for classic screens. These commands drive
    // SAP's own repository function modules through a disposable
    // IF_OO_ADT_CLASSRUN helper class (created, run, and deleted again on
    // every call unless --keep-helper is passed). See workflow/screen_workflow.hpp.
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt screen create --program <PROG> --screen <NNNN> "
                     "--package <PKG> --fields <NAME:Text:line:col:len,...> [flags]";
        help.flags = {
            {"program", "<name>", "Owning program (ideally a disposable $TMP program)", true},
            {"screen", "<number>", "Screen number, e.g. 9001", true},
            {"package", "<pkg>", "Package for the disposable helper class, e.g. $TMP", true},
            {"fields", "<spec>", "Comma-separated NAME:Text:line:col:len entries", true},
            {"description", "<text>", "Screen description", false},
            {"next-screen", "<number>", "Next screen after this one (default: self-loop)", false},
            {"lines", "<n>", "Screen height (default 24)", false},
            {"columns", "<n>", "Screen width (default 83)", false},
            {"helper-class", "<name>", "Disposable helper class name (default: derived from --program)", false},
            {"keep-helper", "", "Do not delete the helper class afterwards", false},
        };
        help.long_description =
            "There is no ADT REST endpoint for classic Dynpro screens (confirmed "
            "against live discovery). This command generates and runs a disposable "
            "IF_OO_ADT_CLASSRUN helper class that calls RPY_DYNPRO_INSERT, the same "
            "backend API the Screen Painter uses, then deletes the helper class again.";
        help.examples = {
            "erpl-adt screen create --program ZJR66_HOST --screen 9001 --package "
            "'$TMP' --fields HEADERNAME:Header:5:3:30,VALUE:Value:7:3:30",
        };
        router.Register("screen", "create", "Create a disposable classic Dynpro screen",
                         HandleScreenCreate, std::move(help));
    }
    {
        CommandHelp help;
        help.usage = "erpl-adt screen read --program <PROG> --screen <NNNN> --package <PKG> [flags]";
        help.flags = {
            {"program", "<name>", "Owning program", true},
            {"screen", "<number>", "Screen number, e.g. 9001", true},
            {"package", "<pkg>", "Package for the disposable helper class", true},
            {"helper-class", "<name>", "Disposable helper class name (default: derived from --program)", false},
            {"keep-helper", "", "Do not delete the helper class afterwards", false},
        };
        help.long_description =
            "Reads the screen's real deployed layout via RPY_DYNPRO_READ (the same "
            "API RPY_DYNPRO_INSERT/Screen Painter use) so a create can be verified.";
        help.examples = {
            "erpl-adt screen read --program ZJR66_HOST --screen 9001 --package '$TMP'",
        };
        router.Register("screen", "read", "Read a classic Dynpro screen's layout",
                         HandleScreenRead, std::move(help));
    }
    {
        CommandHelp help;
        help.usage = "erpl-adt screen delete --program <PROG> --screen <NNNN> --package <PKG> [flags]";
        help.flags = {
            {"program", "<name>", "Owning program", true},
            {"screen", "<number>", "Screen number, e.g. 9001", true},
            {"package", "<pkg>", "Package for the disposable helper class", true},
            {"helper-class", "<name>", "Disposable helper class name (default: derived from --program)", false},
            {"keep-helper", "", "Do not delete the helper class afterwards", false},
        };
        help.examples = {
            "erpl-adt screen delete --program ZJR66_HOST --screen 9001 --package '$TMP'",
        };
        router.Register("screen", "delete", "Delete a classic Dynpro screen",
                         HandleScreenDelete, std::move(help));
    }

    // -----------------------------------------------------------------------
    // abapgit deploy / status / export / delete
    // -----------------------------------------------------------------------
    router.SetGroupDescription(
        "abapgit",
        "Deploy and export classic objects (dynpros, GUI status, transactions, domains, "
        "text pools, function modules) from abapGit files");
    // A typo in a safety flag (--dryrun) must fail, not run destructively.
    router.SetGroupExamples("abapgit", {
        "$ erpl-adt abapgit status ./my-repo --package ZDEMO --transport A4HK900042",
        "$ erpl-adt abapgit deploy ./my-repo --package ZDEMO --transport A4HK900042",
        "$ erpl-adt abapgit deploy ./my-repo/src/zdemo.prog.xml --package '$TMP'",
        "$ erpl-adt abapgit export ./my-repo --package ZDEMO",
        "$ erpl-adt abapgit export ./new-repo --package '$TMP' --object PROG:ZDEMO,TRAN:ZDEMO",
        "$ erpl-adt abapgit cleanup    # helper classes left by interrupted runs",
    });
    {
        const std::string how_it_works =
            "ADT has no REST endpoint for classic GUI objects. erpl-adt calls the "
            "workbench function modules SE51/SE41/SE93/SE11 use (RPY_DYNPRO_INSERT, "
            "RS_CUA_INTERNAL_WRITE, RPY_TRANSACTION_INSERT, DDIF_DOMA_PUT, ...) from a "
            "temporary helper class in $TMP, which is deleted afterwards. Changes are "
            "recorded on --transport like in the GUI tools; objects are locked while they "
            "are written. Only customer objects (Y*, Z*, registered /NAMESPACE/) are touched.";
        const std::vector<FlagHelp> common = {
            {"package", "<pkg>", "Target package (root package of the repository)", true},
            {"transport", "<request>", "Workbench request; required for transportable packages", false},
            {"helper-package", "<pkg>", "Local package for the temporary helper class (default $TMP)", false},
            {"keep-helper", "", "Keep the temporary helper class (for debugging)", false},
        };
        {
            CommandHelp help;
            help.usage = "erpl-adt abapgit deploy <path> --package <PKG> [--transport <TR>] [flags]";
            help.args_description =
                "<path>    abapGit repository folder (with .abapgit.xml) or one object file";
            help.flags = common;
            help.flags.push_back({"dry-run", "", "Only report what would change (same as 'status')", false});
            help.flags.push_back({"strict", "", "With --dry-run: exit with the code of any refusal (a missing --transport is one)", false});
            help.flags.push_back({"force", "", "Overwrite objects changed in the system outside git", false});
            help.long_description =
                "Creates or updates every object in dependency order (DOMA, DTEL, FUGR, PROG "
                "with text pool, dynpros, GUI status and system variants, TRAN) and activates it. Objects whose "
                "system state already equals the files are left alone, so re-running is safe. "
                "SAP's messages are shown per object. Exit codes (the most severe object "
                "decides): 0 ok, 1 authorization / guard rail / connection, 2 not found, "
                "5 activation, 6 lock or drift, 8 part the deploy cannot write, 9 transport, "
                "10 timeout, 99 internal. " + how_it_works;
            help.examples = {
                "erpl-adt abapgit deploy ./erpl-sap-demo --package ZERPL_DEMO --transport A4HK900042",
                "erpl-adt abapgit deploy ./erpl-sap-demo/src/zerpl_d_so_status.doma.xml --package '$TMP'",
            };
            router.Register("abapgit", "deploy", "Create/update classic objects from abapGit files",
                            HandleAbapGitDeploy, std::move(help));
        }
        {
            CommandHelp help;
            help.usage = "erpl-adt abapgit status <path> --package <PKG> [flags]";
            help.args_description =
                "<path>    abapGit repository folder (with .abapgit.xml) or one object file";
            help.flags = common;
            help.long_description =
                "Shows per object whether a deploy would create, update or leave it "
                "unchanged, and what it would refuse (objects changed in the system outside "
                "git, parts the deploy cannot write). Changes no object, but it reads through "
                "SAP's function modules from a temporary helper class in $TMP (created and "
                "deleted again), so it needs the same development authorization (S_DEVELOP) "
                "as a deploy. Exits 0 when it could run - refusals are reported, not fatal; "
                "--strict makes any refusal exit with its code (6 drift, 9 missing transport). "
                "Use it in pull-request checks: without --transport, transportable packages "
                "only get a note (--strict makes that a refusal).";
            help.flags.push_back({"strict", "", "Exit with the most severe code of any refusal (drift 6, missing --transport 9)", false});
            help.flags.push_back({"force", "", "Preview a 'deploy --force': show drifted objects as updates instead of refusals", false});
            help.examples = {"erpl-adt abapgit status ./erpl-sap-demo --package ZERPL_DEMO"};
            router.Register("abapgit", "status", "Show what a deploy would change (no writes)",
                            HandleAbapGitStatus, std::move(help));
        }
        {
            CommandHelp help;
            help.usage = "erpl-adt abapgit export <dir> --package <PKG> [--object TYPE:NAME,...]";
            help.args_description = "<dir>    Repository folder to write (created if missing)";
            // Export writes files only: no --transport.
            for (const auto& f : common) {
                if (f.name != "transport") {
                    help.flags.push_back(f);
                }
            }
            help.flags.push_back({"dry-run", "", "Only report what would be written", false});
            help.flags.push_back({"object", "<TYPE:NAME,...>", "Objects to export; default: refresh the objects already in <dir>", false});
            help.flags.push_back({"master-language", "<lang>", "Master language for a new repository (default E)", false});
            help.long_description =
                "Writes objects from the system as abapGit files (byte-identical to what "
                "abapGit writes). Use it to pull changes made in SE51/SE41/SE93 back into "
                "git, or to start a repository from existing objects. " + how_it_works;
            help.examples = {
                "erpl-adt abapgit export ./erpl-sap-demo --package ZERPL_DEMO",
                "erpl-adt abapgit export ./erpl-sap-demo --package '$TMP' --object PROG:ZERPL_SO_DISPLAY,TRAN:ZERPL_VA03",
            };
            router.Register("abapgit", "export", "Write classic objects from the system as abapGit files",
                            HandleAbapGitExport, std::move(help));
        }
        {
            CommandHelp help;
            help.usage = "erpl-adt abapgit delete <path> --package <PKG> [--transport <TR>] [flags]";
            help.args_description =
                "<path>    abapGit repository folder (with .abapgit.xml) or one object file";
            help.flags = common;
            help.flags.push_back({"dry-run", "", "Only report what would be deleted", false});
            help.flags.push_back({"force", "", "Also delete objects changed in the system outside git", false});
            help.long_description =
                "Deletes the objects described by the files, in reverse dependency order. "
                "Objects that do not exist are reported as missing, not as errors. An object "
                "whose system version differs from the files (and from their git history) "
                "and was last changed by someone else is refused unless --force is given.";
            help.examples = {"erpl-adt abapgit delete ./erpl-sap-demo --package '$TMP'"};
            router.Register("abapgit", "delete", "Delete the objects described by abapGit files",
                            HandleAbapGitDelete, std::move(help));
        }
        {
            CommandHelp help;
            help.usage = "erpl-adt abapgit cleanup [--older-than <minutes>]";
            help.flags = {
                {"older-than", "<minutes>", "Only helpers last changed at least this long ago (default 60)", false},
            };
            help.long_description =
                "Deletes temporary helper classes (ZCL_ERPLHLP_<8 hex>) that interrupted runs left "
                "behind — only your own, and only old ones, so runs in progress are never "
                "disturbed. Every abapgit command already does this quietly for helpers older "
                "than two hours.";
            help.examples = {"erpl-adt abapgit cleanup", "erpl-adt abapgit cleanup --older-than 10"};
            router.Register("abapgit", "cleanup", "Remove helper classes left by interrupted runs",
                            HandleAbapGitCleanup, std::move(help));
        }
    }

    // -----------------------------------------------------------------------
    // activate run (default action — "erpl-adt activate <name>" works)
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt activate <name-or-uri>... [flags]";
        help.args_description = "<name-or-uri>    Object name (e.g. ZCL_TEST) or full ADT URI; "
            "several are activated in one request";
        help.long_description = "Activates inactive ABAP objects. Accepts an object name or URI. "
            "Names are resolved via search. Exits 5 when an object fails to "
            "activate, with --json too (the JSON still lists failed and error_messages).";
        help.examples = {
            "erpl-adt activate ZCL_MY_CLASS",
            "erpl-adt activate /sap/bc/adt/oo/classes/zcl_my_class",
            "erpl-adt --json activate ZCL_MY_CLASS",
            "erpl-adt activate /sap/bc/adt/functions/groups/zfg/source/main /sap/bc/adt/functions/groups/zfg",
        };
        router.Register("activate", "run", "Activate an ABAP object",
                         HandleActivateRun, std::move(help));
        router.SetDefaultAction("activate", "run");
    }

    // -----------------------------------------------------------------------
    // search query (default action — "erpl-adt search <pattern>" works)
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt search <pattern> [flags]";
        help.args_description = "<pattern>    Search pattern with wildcards (e.g., ZCL_*)";
        help.long_description =
            "The SAP server caps results at its configured limit. "
            "For exhaustive object enumeration, use 'erpl-adt package tree <pkg>' "
            "to recursively traverse package contents.";
        help.flags = {
            {"type", "<type>", "Object type: CLAS, PROG, TABL, INTF, FUGR", false},
            {"max", "<n>", "Maximum number of results", false},
        };
        help.examples = {
            "erpl-adt search \"ZCL_*\" --type=CLAS",
            "erpl-adt search \"FLIGHT*\" --max=10",
            "erpl-adt --json search \"ZCL_*\"",
        };
        router.Register("search", "query", "Search for ABAP objects",
                         HandleSearchQuery, std::move(help));
        router.SetDefaultAction("search", "query");
    }

    // -----------------------------------------------------------------------
    // object read
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt object read <name-or-uri>";
        help.args_description = "<name-or-uri>    Object name (e.g. ZCL_MY_CLASS) or ADT URI";
        help.examples = {
            "erpl-adt object read ZCL_MY_CLASS",
            "erpl-adt object read /sap/bc/adt/oo/classes/ZCL_EXAMPLE",
            "erpl-adt --json object read /sap/bc/adt/programs/programs/ZREPORT",
        };
        router.Register("object", "read", "Read object structure",
                         HandleObjectRead, std::move(help));
    }

    // -----------------------------------------------------------------------
    // object create
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt object create --type <type> --name <name> --package <pkg> [flags]";
        help.flags = {
            {"type", "<type>", "Object type (e.g., CLAS/OC, PROG/P)", true},
            {"name", "<name>", "Object name", true},
            {"package", "<pkg>", "Target package", true},
            {"description", "<text>", "Object description", false},
            {"transport", "<id>", "Transport request number", false},
            {"responsible", "<user>", "Person responsible (defaults to the logon user)", false},
            {"software-component", "<name>", "DEVC/K only: software component (default LOCAL, which is not transportable; any other records changes on requests)", false},
            {"binding-type", "<type>", "SRVB/SVB: required binding type, e.g. ODATA", false},
            {"binding-version", "<version>", "SRVB/SVB: required binding version, e.g. V2 or V4", false},
            {"binding-category", "<category>", "SRVB/SVB: required SAP binding category (0 or 1)", false},
            {"service-definition", "<name>", "SRVB/SVB: required service definition to bind", false},
        };
        help.long_description =
            "RAP objects BDEF/BDO, SRVD/SRV and SRVB/SVB are supported. "
            "Service bindings require --binding-type, --binding-version, --binding-category and --service-definition.\n"
            "For DEVC/K (packages): SAP requires a person responsible; it defaults to the "
            "logon user and can be overridden with --responsible.\n"
            "A package defaults to the LOCAL software component, which is not "
            "transportable - passing --transport alongside it is rejected with "
            "\"may not be assigned to software component LOCAL\". Pass "
            "--software-component (commonly HOME) to create a transportable package.\n"
            "For TABL/DT (transparent tables): after create, write CDS source including "
            "@AbapCatalog.enhancement.category : #NOT_EXTENSIBLE, "
            "@AbapCatalog.tableCategory : #TRANSPARENT, "
            "@AbapCatalog.deliveryClass : #A, and "
            "@AbapCatalog.dataMaintenance : #RESTRICTED before the 'define table' statement.";
        help.examples = {
            "erpl-adt object create --type=CLAS/OC --name=ZCL_NEW --package=ZTEST",
            "erpl-adt object create --type=PROG/P --name=ZREPORT --package=ZTEST --description=\"My report\"",
            "erpl-adt object create --type=TABL/DT --name=ZMY_TABLE --package=ZTEST --description=\"My table\"",
            "erpl-adt object create --type=DEVC/K --name=ZMY_PKG --package=ZPARENT --software-component=HOME --transport=A4HK900123",
        };
        router.Register("object", "create", "Create an ABAP object",
                         HandleObjectCreate, std::move(help));
    }

    // -----------------------------------------------------------------------
    // object delete
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt object delete <uri> [flags]";
        help.args_description = "<uri>    Object URI to delete";
        help.long_description = "Without --handle, auto-locks, deletes, and unlocks in one session.";
        help.flags = {
            {"handle", "<handle>", "Lock handle (skips auto-lock if provided)", false},
            {"transport", "<id>", "Transport request number", false},
        };
        help.examples = {
            "erpl-adt object delete /sap/bc/adt/oo/classes/ZCL_OLD",
            "erpl-adt object delete /sap/bc/adt/oo/classes/ZCL_OLD --transport=NPLK900001",
        };
        router.Register("object", "delete", "Delete an ABAP object",
                         HandleObjectDelete, std::move(help));
    }

    // -----------------------------------------------------------------------
    // object lock
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt object lock <uri> --session-file <path> [flags]";
        help.args_description = "<uri>    Object URI";
        help.flags = {
            {"session-file", "<path>", "Keeps the session, and with it the lock", true},
        };
        help.examples = {
            "erpl-adt --json object lock /sap/bc/adt/oo/classes/ZCL_TEST --session-file=session.json",
        };
        router.Register("object", "lock", "Lock an object for editing",
                         HandleObjectLock, std::move(help));
    }

    // -----------------------------------------------------------------------
    // object unlock
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt object unlock <uri> --handle <handle> [flags]";
        help.args_description = "<uri>    Object URI";
        help.flags = {
            {"handle", "<handle>", "Lock handle", true},
            {"session-file", "<path>", "Session file for stateful workflow", false},
        };
        help.examples = {
            "erpl-adt object unlock /sap/bc/adt/oo/classes/ZCL_TEST --handle=LOCK_HANDLE "
            "--session-file s.json  (LOCK_HANDLE: printed by object lock)",
        };
        router.Register("object", "unlock", "Unlock an object",
                         HandleObjectUnlock, std::move(help));
    }

    // -----------------------------------------------------------------------
    // object run
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt object run <class-name-or-uri> [flags]";
        help.args_description = "<class-name-or-uri>  Class name (e.g. /DMO/CL_FLIGHT_DATA_GENERATOR) or full ADT URI";
        help.long_description =
            "Executes an ABAP class implementing IF_OO_ADT_CLASSRUN and prints its "
            "console output. Useful for running data generators, migration utilities, "
            "and console-mode tools without Eclipse.";
        help.examples = {
            "erpl-adt object run /DMO/CL_FLIGHT_DATA_GENERATOR",
            "erpl-adt --json object run ZCL_MY_CONSOLE_APP",
        };
        router.Register("object", "run", "Run an ABAP console class (IF_OO_ADT_CLASSRUN)",
                         HandleObjectRun, std::move(help));
    }

    // -----------------------------------------------------------------------
    // source read
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt source read <name-or-uri> [flags]";
        help.args_description = "<name-or-uri>    Object technical name (e.g. ZCL_MY_CLASS) or full ADT source URI";
        help.flags = {
            {"version", "<version>",  "active or inactive (default: active)",                                        false},
            {"section", "<section>",  "Source section: main, localdefinitions, localimplementations, testclasses, all (default: the section of a source URI, else main)", false},
            {"type",    "<type>",     "Object type to disambiguate name resolution (e.g. CLAS, PROG, INTF)",          false},
            {"color",   "",           "Force ANSI syntax highlighting even when piped",                               false},
            {"no-color","",           "Disable ANSI syntax highlighting",                                             false},
            {"editor",  "",           "Open source in $VISUAL/$EDITOR (plain text, no ANSI codes)",                  false},
        };
        help.examples = {
            "erpl-adt source read ZCL_MY_CLASS",
            "erpl-adt source read /DMO/CL_FLIGHT_LEGACY --section localimplementations",
            "erpl-adt source read /DMO/CL_FLIGHT_LEGACY --section all",
            "erpl-adt source read /DMO/CL_FLIGHT_LEGACY --type CLAS",
            "erpl-adt source read /sap/bc/adt/oo/classes/zcl_test/source/main",
            "erpl-adt source read /sap/bc/adt/oo/classes/zcl_test/source/main --version=inactive",
            "erpl-adt source read ZCL_MY_CLASS --editor",
            "erpl-adt source read ZCL_MY_CLASS --color | less -R",
        };
        router.Register("source", "read", "Read source code",
                         HandleSourceRead, std::move(help));
    }

    // -----------------------------------------------------------------------
    // source edit
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt source edit <name-or-uri> [flags]";
        help.args_description = "<name-or-uri>    Object technical name (e.g. ZCL_MY_CLASS) or full ADT source URI";
        help.long_description = "Opens ABAP source in the editor set by $VISUAL or $EDITOR (fallback: vi). "
            "On save + close, the changed source is written back to the SAP system via auto-lock. "
            "If the file is closed unchanged, no write is performed. If your edit is not "
            "written (the write fails, the editor fails, or --no-write), it is kept in a "
            "temporary file whose path is printed.";
        help.flags = {
            {"type",      "<type>",    "Object type for name resolution (e.g. CLAS, PROG, INTF)", false},
            {"section",   "<section>", "Source section: main, localdefinitions, localimplementations, testclasses (default: the section of a source URI, else main)", false},
            {"transport", "<id>",      "Transport request number",                                 false},
            {"activate",  "",          "Activate the object after writing",                        false},
            {"no-write",  "",          "Open editor but do not write back (dry run / inspection)", false},
        };
        help.examples = {
            "erpl-adt source edit ZCL_MY_CLASS",
            "erpl-adt source edit ZCL_MY_CLASS --type=CLAS --activate",
            "erpl-adt source edit /sap/bc/adt/oo/classes/zcl_test/source/main",
            "erpl-adt source edit ZCL_MY_CLASS --section=testclasses --transport=NPLK900001",
            "EDITOR=nano erpl-adt source edit ZCL_MY_CLASS",
        };
        router.Register("source", "edit", "Open ABAP source in editor and write back changes",
                         HandleSourceEdit, std::move(help));
    }

    // -----------------------------------------------------------------------
    // source write
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt source write <name-or-uri> --file <path> [flags]";
        help.args_description = "<name-or-uri>    Object name (e.g. ZCL_MY_CLASS) or source URI";
        help.long_description =
            "Without --handle, the object is automatically locked, written, and unlocked. "
            "Use --activate to activate the object after writing. "
            "Note: For TABL/DT transparent tables, the CDS source must include "
            "@AbapCatalog.enhancement.category, @AbapCatalog.tableCategory, "
            "@AbapCatalog.deliveryClass, and "
            "@AbapCatalog.dataMaintenance before the 'define table' statement. "
            "ABAP Cloud: use 'DELETE FROM table.' without WHERE mandt clause "
            "(client filtering is automatic).";
        help.flags = {
            {"file", "<path>", "Path to local source file", true},
            {"section", "<section>", "Source section: main, localdefinitions, localimplementations, testclasses (default: the section of a source URI, else main)", false},
            {"type", "<type>", "Object type for name resolution (e.g. CLAS, PROG, DDLS)", false},
            {"handle", "<handle>", "Lock handle (skips auto-lock if provided)", false},
            {"transport", "<id>", "Transport request number", false},
            {"session-file", "<path>", "Session file for stateful workflow", false},
            {"activate", "", "Activate the object after writing", false},
            {"optimistic", "", "Try lockless write first; fall back to auto-lock if rejected. Useful on SAP < 7.51 where stateful sessions may not work.", false},
        };
        help.examples = {
            "erpl-adt source write ZCL_MY_CLASS --file source.abap --activate",
            "erpl-adt source write /sap/bc/adt/oo/classes/zcl_test/source/main --file=source.abap",
            "erpl-adt source write /sap/bc/adt/oo/classes/zcl_test/source/main --file=source.abap --activate",
            "erpl-adt source write /sap/bc/adt/oo/classes/zcl_test/source/main --file=source.abap --handle=LOCK_HANDLE --transport=NPLK900001",
            "erpl-adt source write ZCL_MY_CLASS --file source.abap --optimistic",
        };
        router.Register("source", "write", "Write source code",
                         HandleSourceWrite, std::move(help));
    }

    // -----------------------------------------------------------------------
    // source check
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt source check <name-or-uri> [--version active|inactive]";
        help.args_description = "<name-or-uri>    Object name or source URI";
        help.long_description =
            "Exits 8 when the check reports an error (type E, A or X) or SAP did "
            "not check the object; "
            "warnings and infos exit 0. Source that was written but not "
            "activated yet exists only in the inactive version: check it "
            "with --version inactive before activating.";
        help.flags = {
            {"version", "<version>", "Version to check: active (default) or inactive", false},
        };
        help.examples = {
            "erpl-adt source check ZCL_MY_CLASS",
            "erpl-adt source check ZCL_MY_CLASS --version inactive",
            "erpl-adt source check /sap/bc/adt/oo/classes/zcl_test/source/main",
            "erpl-adt --json source check /sap/bc/adt/oo/classes/zcl_test/source/main",
        };
        router.Register("source", "check", "Check syntax",
                         HandleSourceCheck, std::move(help));
    }

    // -----------------------------------------------------------------------
    // test run (default action — "erpl-adt test <name>" works)
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt test <name-or-uri> [flags]";
        help.args_description = "<name-or-uri>    Object name (e.g. ZCL_TEST) or full ADT URI";
        help.long_description = "Accepts an object name or URI. Names are resolved via search. "
            "Exits 7 when a test method, class_setup or class_teardown fails or the "
            "test code does not compile, with --json too (the JSON still "
            "carries all_passed and total_failed). No test methods at all exits 0.";
        help.examples = {
            "erpl-adt test ZCL_MY_TEST_CLASS",
            "erpl-adt test run /sap/bc/adt/oo/classes/ZCL_TEST",
            "erpl-adt --json test ZCL_TEST",
        };
        router.Register("test", "run", "Run ABAP unit tests",
                         HandleTestRun, std::move(help));
        router.SetDefaultAction("test", "run");
    }

    // -----------------------------------------------------------------------
    // check run (default action — "erpl-adt check <name>" works)
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt check <name-or-uri> [flags]";
        help.args_description = "<name-or-uri>    Object name (e.g. ZCL_TEST) or full ADT URI";
        help.long_description = "Accepts an object name or URI. Names are resolved via search. "
            "Exits 8 when ATC reports a priority-1 finding, with --json too "
            "(the JSON still carries findings and error_count); priority 2 and 3 "
            "findings exit 0. A warning says when no object was checked "
            "(checked_objects 0) or a check of the variant could not run.";
        help.flags = {
            {"variant", "<name>", "ATC check variant (default: the system check variant, as in Eclipse); an unknown name exits 2", false},
        };
        help.examples = {
            "erpl-adt check ZCL_MY_CLASS",
            "erpl-adt check run /sap/bc/adt/packages/ZTEST",
            "erpl-adt check run /sap/bc/adt/oo/classes/ZCL_TEST --variant=FUNCTIONAL_DB_ADDITION",
        };
        router.Register("check", "run", "Run ATC checks",
                         HandleCheckRun, std::move(help));
        router.SetDefaultAction("check", "run");
    }

    // -----------------------------------------------------------------------
    // dump list / dump show
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt dump list [flags]";
        help.long_description =
            "Lists runtime errors (short dumps, ST22), newest first. Each row has the "
            "id `dump show` takes. Times are UTC.";
        help.flags = {
            {"owner", "<user>", "Only dumps of this user (default: every user)", false},
            {"since", "<time>", "Only dumps written at or after this UTC time: 2026-11-21T16:12:00Z, "
                                "2026-11-21T16:12, 2026-11-21 or 20261121161200", false},
            {"max", "<n>", "Maximum number of dumps (default 20)", false},
        };
        help.examples = {
            "erpl-adt dump list --owner DEVELOPER --max 5",
            "erpl-adt --json dump list --since 2026-11-21T16:00:00Z",
        };
        router.Register("dump", "list", "List runtime errors (short dumps)",
                        HandleDumpList, std::move(help));
    }
    {
        CommandHelp help;
        help.usage = "erpl-adt dump show <id> [flags]";
        help.args_description = "<id>    Dump id from `dump list` (or its ADT URI)";
        help.long_description =
            "Shows a runtime error: what it was (error, exception, short text), where it "
            "terminated (program, include and line as the runtime saw them) and the place in "
            "the source as ADT resolves it (`uri`, `line` - open it with `source read`). "
            "An id that does not exist exits 2.";
        help.flags = {
            {"full", "", "Add the whole formatted dump (`text`) as ST22 shows it", false},
        };
        help.examples = {
            "erpl-adt dump show <id>",
            "erpl-adt --json dump show <id> --full",
        };
        router.Register("dump", "show", "Show a runtime error and where it happened",
                        HandleDumpShow, std::move(help));
    }

    // -----------------------------------------------------------------------
    // service publish / unpublish (#104)
    // -----------------------------------------------------------------------
    const std::vector<FlagHelp> service_flags = {
        {"service-version", "<version>", "Service version (default: 0001)", false},
        {"odata", "<v2|v4>", "OData version of the binding (default: v2)", false},
    };
    {
        CommandHelp help;
        help.usage = "erpl-adt service publish <binding> [flags]";
        help.args_description = "<binding>    Service binding (SRVB) name, e.g. ZUI_TRAVEL_O2";
        help.long_description =
            "Publishes the OData service of an activated service binding, as the Publish "
            "button of ADT's binding editor does; a V2 service then answers at "
            "/sap/opu/odata/sap/<binding>. Prints SAP's severity and texts. Exits 5 when "
            "SAP answers a severity other than OK, with --json too (the JSON keeps "
            "severity, short_text and long_text).";
        help.flags = service_flags;
        help.examples = {
            "erpl-adt service publish ZUI_TRAVEL_O2",
            "erpl-adt service publish ZUI_TRAVEL_O2 --service-version 0001",
            "erpl-adt --json service publish ZUI_TRAVEL_O4 --odata v4",
        };
        router.Register("service", "publish", "Publish an OData service binding",
                        HandleServicePublish, std::move(help));
    }
    {
        CommandHelp help;
        help.usage = "erpl-adt service unpublish <binding> [flags]";
        help.args_description = "<binding>    Service binding (SRVB) name, e.g. ZUI_TRAVEL_O2";
        help.long_description =
            "Removes the published OData service of a service binding (the binding itself "
            "stays). Exits 5 when SAP answers a severity other than OK.";
        help.flags = service_flags;
        help.examples = {
            "erpl-adt service unpublish ZUI_TRAVEL_O2",
            "erpl-adt --json service unpublish ZUI_TRAVEL_O4 --odata v4",
        };
        router.Register("service", "unpublish", "Unpublish an OData service binding",
                        HandleServiceUnpublish, std::move(help));
    }

    // -----------------------------------------------------------------------
    // transport list
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt transport list [flags]";
        help.flags = {
            {"owner", "<user>", "Filter by transport owner (default: the logon user)", false},
        };
        help.examples = {
            "erpl-adt transport list",
            "erpl-adt --json transport list --owner=ADMIN",
        };
        router.Register("transport", "list", "List transports",
                         HandleTransportList, std::move(help));
    }

    // -----------------------------------------------------------------------
    // transport show
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt transport show <number>";
        help.args_description = "<number>    Transport request or task number (e.g. A4HK900001)";
        help.long_description =
            "Shows a request with its tasks and the object entries recorded on "
            "them (PGMID/type/name, lock status) — what a release would ship. "
            "Review it before `transport release`, which cannot be undone. "
            "A number that does not exist exits 2.";
        help.examples = {
            "erpl-adt transport show A4HK900001",
            "erpl-adt --json transport show A4HK900001",
        };
        router.Register("transport", "show", "Show a transport's tasks and objects",
                         HandleTransportShow, std::move(help));
    }

    // -----------------------------------------------------------------------
    // transport create
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt transport create --desc <text> --package <pkg>";
        help.flags = {
            {"desc", "<text>", "Transport description", true},
            {"package", "<pkg>", "Target package", true},
        };
        help.examples = {
            "erpl-adt transport create --desc=\"Feature X\" --package=ZTEST",
        };
        router.Register("transport", "create", "Create a transport",
                         HandleTransportCreate, std::move(help));
    }

    // -----------------------------------------------------------------------
    // transport release
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt transport release <number>";
        help.args_description = "<number>    Transport number";
        help.long_description =
            "Releasing cannot be undone: review the request first with "
            "`erpl-adt transport show <number>`. A request is released with its "
            "tasks, as SAP requires: your own open tasks are released first, then "
            "the request. Another user's open task stops it before anything is "
            "released. Exit code 9 is a release SAP refused (its reason is shown).";
        help.examples = {
            "erpl-adt transport release NPLK900001",
        };
        router.Register("transport", "release", "Release a transport",
                         HandleTransportRelease, std::move(help));
    }

    // -----------------------------------------------------------------------
    // data preview
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt data preview <object-or-table> [flags]";
        help.args_description =
            "<object-or-table>    Table, CDS view, ADSO, InfoObject or DataSource";
        help.long_description =
            "Shows the first rows of a table or view through the data preview of the ADT "
            "API (POST /sap/bc/adt/datapreview/freestyle, as Eclipse does). Read only. "
            "BW objects are mapped to their generated tables: an ADSO to its active data "
            "(/BIC/A<name>2), an InfoObject to its master data (/BIC/P<name>, active "
            "version) or texts, a DataSource to the PSA table RSTSODS lists for it (name its source system with --part). "
            "A name alone is read as a table or view; if there is none, as an ADSO or "
            "InfoObject. Filters are equality only; no SQL is taken.";
        help.flags = {
            {"type", "<t>", "table, view, adso, infoobject or datasource", false},
            {"part", "<p>", "adso: active|inbound|changelog; infoobject: attributes|time-dependent|texts; datasource: source system", false},
            {"rows", "<n>", "Rows to read, 1-1000 (default: 100)", false},
            {"columns", "<a,b>", "Only these columns", false},
            {"where", "<FIELD=VALUE>", "Equality filter; repeat for more (AND)", false},
        };
        help.examples = {
            "erpl-adt data preview T000",
            "erpl-adt data preview ZSALES --type adso --rows 20",
            "erpl-adt data preview 0CUSTOMER --type infoobject --part texts --where LANGU=E",
            "erpl-adt --json data preview MARA --columns MATNR,MTART --where MTART=FERT",
        };
        router.Register("data", "preview", "Show the first rows of a table or BW object",
                        HandleDataPreview, std::move(help));
    }

    // -----------------------------------------------------------------------
    // ddic table
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt ddic table <name> [flags]";
        help.args_description = "<name>    Table or structure name";
        help.long_description =
            "Lists every column, including those of includes and append structures. Falls back to\n"
            "/sap/bc/adt/ddic/structures where the system has no tables resource (old\n"
            "releases); \"resolved_via\" in the JSON says which one answered. Whatever could\n"
            "not be read is named: \"unresolved_includes\", \"unchecked_appends\",\n"
            "\"unconfirmed_includes\", \"unparsed_statements\", \"unresolved_types\",\n"
            "\"unresolved_domains\" in the JSON, a note on stderr otherwise.";
        help.flags = {
            {"no-resolve-types", "", "Read the table only: no lengths or descriptions; includes are named, not expanded; appends are not looked up (fast)", false},
            {"raw", "", "Print raw SAP XML response", false},
        };
        help.examples = {
            "erpl-adt ddic table SFLIGHT",
            "erpl-adt --json ddic table MARA",
            "erpl-adt ddic table SFLIGHT --no-resolve-types",
            "erpl-adt ddic table SFLIGHT --raw",
        };
        router.Register("ddic", "table", "Get table or structure definition",
                         HandleDdicTable, std::move(help));
    }

    // -----------------------------------------------------------------------
    // ddic cds
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt ddic cds <name>";
        help.args_description = "<name>    CDS view name";
        help.examples = {
            "erpl-adt ddic cds ZCDS_VIEW",
            "erpl-adt --json ddic cds I_BUSINESSPARTNER",
        };
        router.Register("ddic", "cds", "Get CDS source",
                         HandleDdicCds, std::move(help));
    }

    // -----------------------------------------------------------------------
    // catalog build
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt catalog build --sid <sid> --package <pkg>[,<pkg>...] "
                     "--infoarea <ia>[,<ia>...] [--format table|json|openmetadata|mermaid] "
                     "[--db <path.duckdb>] [--embed]";
        help.long_description =
            "Walks a scope of ABAP/DDIC/CDS packages and/or BW infoareas and normalizes the "
            "objects found into a unified Catalog Feed (entities + fields + edges), with "
            "stable, cross-run entity IDs. At least one of --package/--infoarea is required — "
            "there is no 'whole system' default: SAP has no call to enumerate every BW "
            "infoarea, and ABAP/DDIC package search has no pagination, so a silent 'catalog "
            "everything' default risks an incomplete catalog with no signal it was truncated. "
            "To discover packages to pass in, use the generic search command, e.g. "
            "`erpl-adt search 'Z*' --type DEVC --json` for all custom-namespace packages.\n\n"
            "By default this only prints a summary (--format table) — nothing is written "
            "anywhere. Add --format to render the feed as JSON / an OpenMetadata table "
            "profile / a Mermaid flowchart instead. Add --db <path.duckdb> to also persist "
            "the feed into a DuckDB file (full rebuild, replacing any prior content) — that "
            "file is what `catalog search`, `catalog annotate`, `catalog sync`, and "
            "`catalog webui` all read from.\n\n"
            "--db here is a single-shot, all-or-nothing write with no progress output and no "
            "resume — fine for a small scope, but for anything large or long-running "
            "(thousands of packages, an hour-plus run), use `catalog sync` instead, even for "
            "the very first build: it processes one package/infoarea at a time with a "
            "progress line per item, and a fatal error partway through leaves everything "
            "already-synced durably committed and resumable with --resume, rather than "
            "discarding the whole run.";
        help.flags = {
            {"sid", "<sid>", "System ID to stamp on entities (e.g. A4H) — required", true},
            {"package", "<pkg>[,<pkg>...]", "ABAP/DDIC/CDS package(s), comma-separated", false},
            {"infoarea", "<ia>[,<ia>...]", "BW infoarea(s), comma-separated", false},
            {"max-depth", "<n>", "Levels to read (default: 50). 1 is the package alone; an infoarea is read with its n direct levels below. What lies deeper is not read", false},
            {"format", "<table|json|openmetadata|mermaid>", "Output format (default: table)", false},
            {"db", "<path.duckdb>", "Also persist the feed into this DuckDB file (created if missing)", false},
            {"embed", "", "With --db: also embed entities via the Gemini API (needs GEMINI_API_KEY) for VSS search", false},
            {"resolve-ddic-types", "", "Also read the fields of includes and append structures, and length, description and fixed values of every TABL field (slower — one extra lookup per include, append list, data element and domain)", false},
            {"no-iobj-details", "", "BW: do not read the InfoObjects the objects refer to (faster, fewer API calls)", false},
            {"with-routine-source", "", "BW: also fetch the source (ABAP, SQLScript) of transformation routines (implied by --include-raw-source)", false},
            {"include-raw-source", "", "Also stash each object's full raw source/XML for later inspection (slower, larger DB — one extra fetch per object)", false},
            {"service-name", "<name>", "--format openmetadata: service name (default: erpl_adt)", false},
            {"system-id", "<id>", "--format openmetadata: system id (default: --sid)", false},
        };
        help.examples = {
            "erpl-adt search 'Z*' --type DEVC --json                         # discover packages first",
            "erpl-adt catalog build --sid A4H --package ZTEST                # summary, nothing persisted",
            "erpl-adt catalog build --sid A4H --package ZTEST --format mermaid",
            "erpl-adt catalog build --sid A4H --package ZTEST --db catalog.duckdb --embed",
        };
        router.Register("catalog", "build", "Build a unified cross-domain catalog (optionally persist/render it)",
                         HandleCatalogBuild, std::move(help));
    }

    // -----------------------------------------------------------------------
    // catalog search
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt catalog search <path.duckdb> <query> [--mode fts|vss|hybrid] [--max <n>]";
        help.args_description =
            "<path.duckdb>    Path to a DuckDB file written by `catalog build --db`\n"
            "  <query>          Search text";
        help.long_description =
            "Fast, cache-only search over an already-sunk catalog — reads the DuckDB file "
            "directly, no ADT/SAP round-trip. --mode vss/hybrid require entities to have "
            "been embedded (`catalog build --db ... --embed`) and GEMINI_API_KEY set.";
        help.flags = {
            {"mode", "<fts|vss|hybrid>", "Search mode (default: fts)", false},
            {"max", "<n>", "Max results (default: 20)", false},
        };
        help.examples = {
            "erpl-adt catalog search catalog.duckdb \"procurement value\"",
            "erpl-adt --json catalog search catalog.duckdb \"procurement value\" --mode hybrid",
        };
        router.Register("catalog", "search", "Search an already-sunk catalog (fast, no ADT call)",
                         HandleCatalogSearch, std::move(help));
    }

    // -----------------------------------------------------------------------
    // catalog get
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt catalog get <path.duckdb> <id>";
        help.args_description =
            "<path.duckdb>    Path to a DuckDB file written by `catalog build --db`\n"
            "  <id>             Entity ID (from `--json catalog search`)";
        help.long_description =
            "One cached entity with its fields (role, key, aggregation, unit), without an "
            "ADT/SAP round-trip. A BW object also has a `bw` block: how it behaves "
            "(InfoObject master data and texts, DataStore settings, CompositeProvider "
            "mappings, query components, transformation rules, DTP filters).";
        help.examples = {
            "erpl-adt --json catalog search catalog.duckdb ZSALES",
            "erpl-adt --json catalog get catalog.duckdb <id>",
        };
        router.Register("catalog", "get", "Show one cached entity with its fields and BW details",
                         HandleCatalogGet, std::move(help));
    }

    // -----------------------------------------------------------------------
    // catalog lineage
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt catalog lineage <path.duckdb> <id|technical name> "
                     "[--format svg|json] [--direction down|up|both] [--depth <n>] "
                     "[--variant light|dark] [--field <name>]";
        help.args_description = "<path.duckdb>    Path to a DuckDB file written by `catalog build --db`";
        help.long_description =
            "Draws the data flow around one entity (DataSource, transformation, provider, "
            "query) from the cache — no ADT/SAP round-trip. The picture is drawn by the "
            "optional anofox_visualization DuckDB extension (BSL-1.1, not part of erpl-adt), "
            "by default downloaded from the DuckDB community repository and loaded on first "
            "use; set ERPL_ADT_NO_EXTENSION_INSTALL=1 to only load an installed one. --format json "
            "gives the nodes and edges too, with or without the extension. With --field it draws "
            "nothing: it follows that one field upstream, hop by hop, over the field mappings "
            "(query, CompositeProvider, DataStore object, transformation rule, DataSource).";
        help.flags = {
            {"id", "<id|name>", "Entity id or technical name, instead of the argument", false},
            {"format", "<svg|json>", "Output (default: svg, json with --json)", false},
            {"direction", "<down|up|both>", "Which side of the flow (default: both)", false},
            {"depth", "<n>", "Hops to follow, 1..8 (default: 3)", false},
            {"variant", "<light|dark>", "Colours of the picture (default: light)", false},
            {"field", "<name>", "Trace this field upstream instead (depth default 10)", false},
        };
        help.examples = {
            "erpl-adt catalog lineage catalog.duckdb --id ZSDC01 > lineage.svg",
            "erpl-adt catalog lineage catalog.duckdb ZERPL_Q_SALES --field 0D_NW_NETV",
            "erpl-adt catalog lineage catalog.duckdb --id ZSDC01 --direction up --format json",
        };
        router.Register("catalog", "lineage", "Draw the data flow around one entity",
                         HandleCatalogLineage, std::move(help));
    }

    // -----------------------------------------------------------------------
    // catalog annotate
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt catalog annotate <path.duckdb> (--file <overlay.yaml> | --id <id> "
                     "[--definition ...] [--owner ...] [--lob ...] [--confidentiality ...])";
        help.args_description = "<path.duckdb>    Path to a DuckDB file written by `catalog build --db`";
        help.long_description =
            "Optional — the catalog is fully usable without ever running this. Technical "
            "metadata from SAP gives you the *what* (a table's fields, a CDS view's "
            "associations); annotate adds the *why*, written by a human: what an entity "
            "means to the business, who owns it, and how sensitive it is. Useful once "
            "people or AI agents start browsing/searching the catalog and 'ZFI_0034' or "
            "'0PUR_VALUE' isn't self-explanatory — e.g. --definition 'Total procurement "
            "value' turns a search for \"procurement spend\" into a real hit. Never touches "
            "SAP — it only writes to the DuckDB file's business-overlay columns. An overlay "
            "entry referencing an unknown entity_id is reported as an orphan, not silently "
            "dropped, and ends the command with exit code 2; a technical name stands for the "
            "id when only one entity has it. An entry that cannot be written is reported and ends the command with exit "
            "code 99, after the other entries were written. --embed re-embeds curated entities "
            "so semantic search reflects the new definition immediately; what could not be "
            "re-embedded is reported as a warning.";
        help.flags = {
            {"file", "<path>", "Bulk overlay YAML, keyed by entity_id", false},
            {"id", "<id|name>", "Entity ID or technical name to curate", false},
            {"definition", "<text>", "Business definition", false},
            {"owner", "<text>", "Business owner/contact", false},
            {"lob", "<text>", "Line of Business", false},
            {"confidentiality", "<Public|Internal|Confidential>", "Confidentiality level", false},
            {"curated-by", "<name>", "Attribution (default: cli)", false},
            {"embed", "", "Re-embed curated entities (needs GEMINI_API_KEY)", false},
        };
        help.examples = {
            "erpl-adt catalog annotate catalog.duckdb --file overlay.yaml",
            "erpl-adt catalog annotate catalog.duckdb --id <entity_id> "
            "--definition \"Total procurement value\" --lob Procurement --embed",
        };
        router.Register("catalog", "annotate", "Curate business-overlay fields onto cached entities",
                         HandleCatalogAnnotate, std::move(help));
    }

    // -----------------------------------------------------------------------
    // catalog sync
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt catalog sync <path.duckdb> --sid <sid> --package <pkg>[,<pkg>...] "
                     "[--infoarea <ia>[,<ia>...]]";
        help.args_description = "<path.duckdb>    Path to a DuckDB file written by `catalog build --db`";
        help.long_description =
            "Incremental sync: walks the scope one package/infoarea at a time, upserting each "
            "item's entities/fields/edges into the DuckDB file as it goes (not one all-or-"
            "nothing pass), and prints one progress line per item to stderr. This is the "
            "recommended command for large or long-running scopes — including the very first "
            "build of a system, not just later updates — because it's upsert-based (safe to "
            "call repeatedly) and resumable: a fatal error (connection drop, auth expiry) "
            "leaves every already-completed item durably committed, and rerunning with "
            "--resume picks up exactly where it left off instead of starting over. Checkpoint/"
            "audit state (which items are done, and whether the last attempt was interrupted) "
            "lives in the same DuckDB file as the catalog data itself — no separate sidecar "
            "file to lose track of. Once every item in the scope has completed (whether "
            "freshly this run or resumed from an earlier one), a final "
            "pass deletes entities that are gone from a package (sub-packages included) or "
            "infoarea that this run listed completely — this removal pass "
            "is skipped on a resumed run (it needs the complete picture from a single "
            "uninterrupted pass); run a plain sync without --resume afterwards if you need "
            "removal detection for a scope that was built up over several resumed runs. "
            "Nothing is removed from a package/infoarea whose objects were not all listed, "
            "and what was not read of an object keeps its stored value. If something could not "
            "be read, the run ends with status partial and exit code 0, names these scopes and "
            "prints a warning per gap. What you left out with --max-depth or without "
            "--resolve-ddic-types is kept as well, and that is no partial run. "
            "--resume needs the same scope and read options as the run it continues; when "
            "nothing is open it starts a new sync. "
            "An object that is stored as it was read is not written again; only the time it was "
            "read is updated. The summary line reads +added ~changed =unchanged -removed: "
            "changed objects differ in what is stored of them (fields, relationships, BW "
            "details), unchanged ones were read and are the same; curation made with catalog "
            "annotate does not count. "
            "A run in which every scope is missing or could not be read, and no object was met, "
            "is failed and exits non-zero. Ctrl-C (SIGINT) or SIGTERM stops after the request "
            "in progress, keeps the completed items, records the run as interrupted and exits "
            "130 or 143; a second signal stops at once. "
            "Records one sync_runs row per invocation (status ok/partial/failed/interrupted), "
            "surfaced via the catalog_sync_status MCP tool.";
        help.flags = {
            {"sid", "<sid>", "System ID to stamp on entities (e.g. A4H) — required", true},
            {"package", "<pkg>[,<pkg>...]", "ABAP/DDIC/CDS package(s), comma-separated", false},
            {"infoarea", "<ia>[,<ia>...]", "BW infoarea(s), comma-separated", false},
            {"max-depth", "<n>", "Levels to read (default: 50). 1 is the package alone; an infoarea is read with its n direct levels below. What lies deeper is not read", false},
            {"resume", "", "Continue from the checkpoint left by an interrupted or partial sync of "
                           "the same scope and options, instead of starting over", false},
            {"resolve-ddic-types", "", "Also read the fields of includes and append structures, and length, description and fixed values of every TABL field (slower). Without it, what an earlier sync stored of these stays as it is", false},
            {"no-iobj-details", "", "BW: do not read the InfoObjects the objects refer to (faster, fewer API calls)", false},
            {"with-routine-source", "", "BW: also fetch the source (ABAP, SQLScript) of transformation routines (implied by --include-raw-source)", false},
            {"include-raw-source", "", "Also stash each object's full raw source/XML (slower, larger DB). Without it, stored source stays as it is", false},
        };
        help.examples = {
            "erpl-adt catalog sync catalog.duckdb --sid A4H --package ZTEST",
            "erpl-adt catalog sync catalog.duckdb --sid A4H --package ZTEST --resume",
        };
        router.Register("catalog", "sync", "Incrementally sync a scope into an existing DuckDB file",
                         HandleCatalogSync, std::move(help));
    }

    // -----------------------------------------------------------------------
    // catalog webui
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt catalog webui <path.duckdb> [--port <n>] [--host <addr>] [--live]";
        help.args_description = "<path.duckdb>    Path to a DuckDB file written by `catalog build --db`";
        help.long_description =
            "Starts a single blocking server exposing the catalog web UI "
            "and its JSON-RPC catalog API on the same origin — the web "
            "UI is compiled into the erpl-adt binary itself, so no separate static file "
            "server or CORS setup is needed. If the binary was built without the web UI "
            "(see 'make ui'), this serves an instructional message instead of the app.\n\n"
            "Access control: requests without an Origin header (curl, native clients), "
            "same-origin requests and loopback origins are allowed; any other browser "
            "origin is refused with 403 unless named with --cors-origin. Origin alone "
            "does not stop DNS rebinding, though: a page that points its own name at "
            "127.0.0.1 arrives with a Host it controls and an Origin to match. So the "
            "Host is checked too — loopback, IP literals and the address bound are "
            "always served, and a browser asking for any other name is refused with "
            "403 until it is named with --allowed-hosts (or ERPL_ADT_ALLOWED_HOSTS, or "
            "http.allowed_hosts in a --config file). Non-browser clients are "
            "unaffected. Binding beyond 127.0.0.1 without --auth-token exposes the "
            "catalog API — including the curation writes of catalog_annotate — to "
            "everyone who can reach the port.";
        help.flags = {
            {"port", "<n>", "Port to listen on (default: 8383)", false},
            {"host", "<addr>", "Host/address to bind (default: 127.0.0.1)", false},
            {"catalog-db", "<path.duckdb>", "DuckDB file, instead of the positional argument", false},
            {"live", "", "Offer data preview and Run query (BW), read live from SAP (--profile, .adt.creds, SAP_HOST, or --sap-host and --user ...)", false},
            {"sap-host", "<host>", "SAP host for --live (--host is the web server's)", false},
            {"sap-port", "<port>", "SAP port for --live (--port is the web server's)", false},
            {"rfc-host", "<host>", "With --live: application server for RFC when it is not --host of the connection", false},
            {"rfc-sysnr", "<nn>", "With --live: SAP instance number for RFC (default 00)", false},
            {"cors-origin", "<list>", "Comma-separated extra origins allowed to call the API", false},
            {"allowed-hosts", "<list>", "Host headers this server answers to beyond loopback and IP literals; a browser using any other is refused", false},
            {"config", "<path>", "YAML file whose http: block supplies these settings", false},
            {"auth-token", "<tok>", "Require 'Authorization: Bearer <tok>' on the API", false},
            {"auth-token-env", "<var>", "Read that token from an environment variable", false},
        };
        help.examples = {
            "erpl-adt catalog webui catalog.duckdb",
            "erpl-adt catalog webui catalog.duckdb --port 9000",
            "erpl-adt catalog webui catalog.duckdb --live --profile dev",
            // Binding beyond loopback serves the curation API (catalog_annotate
            // writes) to the whole network, so the example pairs the two.
            "erpl-adt catalog webui catalog.duckdb --host 0.0.0.0 --auth-token-env ERPL_ADT_WEBUI_TOKEN",
        };
        router.Register("catalog", "webui", "Serve the embedded web catalog client + API (blocking)",
                         HandleCatalogWebui, std::move(help));
    }

    // -----------------------------------------------------------------------
    // catalog stats / catalog export: what the catalog holds, no SAP
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt catalog stats <path.duckdb>";
        help.args_description = "<path.duckdb>    Catalog file";
        help.long_description =
            "Counts of the stored catalog: entities, fields, edges, curated entities, the SAP "
            "system and the last complete sync. No SAP connection.";
        help.flags = {{"db", "<path.duckdb>", "Catalog file, instead of the argument", false}};
        help.examples = {"erpl-adt catalog stats catalog.duckdb",
                         "erpl-adt --json catalog stats catalog.duckdb"};
        router.Register("catalog", "stats", "Show what the catalog holds", HandleCatalogStats,
                        std::move(help));
    }
    {
        CommandHelp help;
        help.usage = "erpl-adt catalog export --db <path.duckdb> [--format "
                     "json|csv|openmetadata|mermaid] [--infoarea <a> | --package <p>] [--out <f>]";
        help.args_description = "<path.duckdb>    Catalog file (or --db)";
        help.long_description =
            "Writes the stored catalog, with what was curated, to stdout or a file. It reads "
            "the file only, never SAP. openmetadata holds DDIC and CDS tables; a scope "
            "without any says so. csv has one row per object.";
        help.flags = {
            {"db", "<path.duckdb>", "Catalog file, instead of the argument", false},
            {"format", "<f>", "json (default) | csv | openmetadata | mermaid", false},
            {"infoarea", "<area>", "Only the objects of this BW InfoArea", false},
            {"package", "<pkg>", "Only the objects of this ABAP package", false},
            {"no-curation", "", "Leave out curated definitions, owners, LoB, confidentiality", false},
            {"out", "<file>", "Write to this file instead of stdout", false},
        };
        help.examples = {
            "erpl-adt catalog export --db catalog.duckdb --format csv --out catalog.csv",
            "erpl-adt catalog export --db catalog.duckdb --format mermaid --infoarea ZSALES",
        };
        router.Register("catalog", "export", "Export the stored catalog (no SAP)",
                        HandleCatalogExport, std::move(help));
    }

    // -----------------------------------------------------------------------
    // package list
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt package list <name>";
        help.args_description = "<name>    Package name";
        help.examples = {
            "erpl-adt package list ZTEST",
            "erpl-adt --json package list $TMP",
        };
        router.Register("package", "list", "List package contents",
                         HandlePackageList, std::move(help));
    }

    // -----------------------------------------------------------------------
    // package tree
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt package tree <name> [flags]";
        help.args_description = "<name>    Root package name";
        help.long_description = "Recursively lists all objects in a package and its sub-packages. "
            "Useful for exhaustive enumeration when search maxResults is not sufficient.";
        help.flags = {
            {"type", "<type>", "Filter by object type: CLAS, PROG, TABL, INTF, FUGR", false},
            {"max-depth", "<n>", "Maximum recursion depth (default: 50)", false},
        };
        help.examples = {
            "erpl-adt package tree ZTEST",
            "erpl-adt package tree $TMP --type=TABL",
            "erpl-adt --json package tree ZTEST --type=CLAS",
        };
        router.Register("package", "tree", "List package contents recursively",
                         HandlePackageTree, std::move(help));
    }

    // -----------------------------------------------------------------------
    // package exists
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt package exists <name>";
        help.args_description = "<name>    Package name";
        help.examples = {
            "erpl-adt package exists ZTEST",
            "erpl-adt --json package exists ZTEST",
        };
        router.Register("package", "exists", "Check if package exists",
                         HandlePackageExists, std::move(help));
    }

    // -----------------------------------------------------------------------
    // discover services
    // -----------------------------------------------------------------------
    {
        CommandHelp help;
        help.usage = "erpl-adt discover services [flags]";
        help.long_description = "Lists all ADT REST API services grouped by workspace, with capabilities (abapGit, packages, activation).";
        help.flags = {
            {"workspace", "<name>", "Filter by workspace name (e.g., \"Object Repository\")", false},
        };
        help.examples = {
            "erpl-adt discover services",
            "erpl-adt discover services --workspace=\"Sources\"",
            "erpl-adt --json discover services",
        };
        router.Register("discover", "services", "Discover ADT services",
                         HandleDiscoverServices, std::move(help));
    }

    // -----------------------------------------------------------------------
    // BW commands
    // -----------------------------------------------------------------------
    router.SetGroupDescription("bw", "SAP BW/4HANA Modeling operations");
    router.SetGroupExamples("bw", {
        "$ erpl-adt bw search \"Z*\" --type=ADSO",
        "$ erpl-adt bw ZADSO*                  # shorthand (default action)",
        "$ erpl-adt bw read ADSO ZSALES_DATA",
        "$ erpl-adt bw read-adso ZSALES_DATA   # structured field list",
        "$ erpl-adt bw read-trfn ZTRFN_SALES   # transformation lineage",
        "$ erpl-adt bw read-dtp DTP_ZSALES     # DTP connection details",
        "$ erpl-adt bw read-rsds ZSRC --source-system=ECLCLNT100",
        "$ erpl-adt bw read-query query ZQ_SALES",
        "$ erpl-adt bw read-dmod ZDMOD_SALES",
        "$ erpl-adt bw lineage DTP_ZSALES       # canonical lineage graph",
        "$ erpl-adt bw xref ADSO ZSALES_DATA",
        "$ erpl-adt bw nodes ADSO ZSALES_DATA",
        "$ erpl-adt bw discover",
        "$ erpl-adt --json bw activate ADSO ZSALES_DATA",
    });

    // bw discover
    {
        CommandHelp help;
        help.usage = "erpl-adt bw discover";
        help.long_description = "Lists available BW Modeling services from the "
            "discovery endpoint. Shows scheme/term pairs and URI templates.";
        help.examples = {
            "erpl-adt bw discover",
            "erpl-adt --json bw discover",
        };
        router.Register("bw", "discover", "Discover BW modeling services",
                         HandleBwDiscover, std::move(help));
    }

    // bw search (default action)
    {
        CommandHelp help;
        help.usage = "erpl-adt bw search <pattern> [flags]";
        help.args_description = "<pattern>    Search term with wildcards (e.g., Z*, *SALES*)";
        help.long_description = "Search BW repository for modeling objects by name pattern.";
        help.flags = {
            {"type", "<code>", "Object type (ADSO, HCPR, IOBJ, TRFN, DTPA, RSDS, ...)", false},
            {"subtype", "<code>", "Object subtype (REP, SOB, RKF, ...)", false},
            {"max", "<n>", "Maximum results (default: 100)", false},
            {"status", "<status>", "Object status: active, inactive, off, productive", false},
            {"changed-by", "<user>", "Last changed by filter", false},
            {"changed-from", "<date>", "Changed on or after date (YYYY-MM-DD)", false},
            {"changed-to", "<date>", "Changed on or before date (YYYY-MM-DD)", false},
            {"created-by", "<user>", "Created by filter", false},
            {"created-from", "<date>", "Created on or after date (YYYY-MM-DD)", false},
            {"created-to", "<date>", "Created on or before date (YYYY-MM-DD)", false},
            {"depends-on-name", "<name>", "Objects that use this HANA object (for BW objects: bw xref)", false},
            {"depends-on-type", "<type>", "HAOB, the only type the BW search supports here", false},
            {"infoarea", "<name>", "Filter by infoarea, if the BW search of the system offers it; "
                                   "otherwise use 'bw xref AREA <name>'", false},
            {"search-desc", "", "Also search in descriptions", false},
            {"search-name", "", "Search in names (default: true)", false},
        };
        help.examples = {
            "erpl-adt bw search \"Z*\"",
            "erpl-adt bw search \"SALES*\" --type=ADSO --max=50",
            "erpl-adt bw search \"*\" --changed-by=DEVELOPER --changed-from=2026-01-01",
            "erpl-adt bw ZADSO*",
        };
        router.Register("bw", "search", "Search BW objects",
                         HandleBwSearch, std::move(help));
        router.SetDefaultAction("bw", "search");
    }

    // bw read
    {
        CommandHelp help;
        help.usage = "erpl-adt bw read <type> <name> [flags]\n"
                     "       erpl-adt bw read --uri <path>";
        help.args_description = "<type>    Object type (ADSO, IOBJ, TRFN, ...)\n"
                                "  <name>    Object name";
        help.long_description = "Read a BW object definition. Use --uri to pass the URI "
            "directly from search results (avoids type-to-path mapping issues).";
        help.flags = {
            {"with-routine-source", "", "TRFN: also fetch the ABAP source of the routines", false},
            {"version", "<v>", "Version: a (active, default), m (modified), d (delivery)", false},
            {"source-system", "<name>", "Source system (required for RSDS, APCO)", false},
            {"uri", "<path>", "Direct URI from search results (overrides type/name path)", false},
            {"raw", "", "Output raw XML", false},
        };
        help.examples = {
            "erpl-adt bw read ADSO ZSALES_DATA",
            "erpl-adt bw read IOBJ 0MATERIAL --version=m",
            "erpl-adt bw read RSDS ZSRC --source-system=ECLCLNT100",
            "erpl-adt bw read --uri /sap/bw/modeling/query/0D_FC_NW_C01_Q0007/a",
            "erpl-adt bw read ELEM NAME --uri /sap/bw/modeling/query/NAME/a",
        };
        router.Register("bw", "read", "Read BW object definition",
                         HandleBwRead, std::move(help));
    }

    // bw read-trfn
    {
        CommandHelp help;
        help.usage = "erpl-adt bw read-trfn <name> [--version=a|m|d] [--with-routine-source]";
        help.args_description = "<name>    Transformation name";
        help.long_description = "Read a BW transformation definition with source/target "
            "fields and mapping rules. Provides structured lineage data.";
        help.flags = {
            {"version", "<v>", "Version: a (active, default), m (modified), d (delivery)", false},
            {"with-routine-source", "", "Also fetch the ABAP source of the routines", false},
        };
        help.examples = {
            "erpl-adt bw read-trfn ZTRFN_SALES",
            "erpl-adt --json bw read-trfn ZTRFN_SALES --with-routine-source",
            "erpl-adt --json bw read-trfn ZTRFN_SALES --version=m",
        };
        router.Register("bw", "read-trfn", "Read BW transformation definition",
                         HandleBwReadTrfn, std::move(help));
    }

    // bw read-adso
    {
        CommandHelp help;
        help.usage = "erpl-adt bw read-adso <name> [--version=a|m|d]";
        help.args_description = "<name>    ADSO name";
        help.long_description = "Read a BW ADSO (Advanced DataStore Object) definition "
            "with field list including types, lengths, key flags, role (characteristic, key "
            "figure, unit ...), aggregation, unit and navigation attributes, plus the ADSO "
            "settings and model type.";
        help.flags = {
            {"version", "<v>", "Version: a (active, default), m (modified), d (delivery)", false},
        };
        help.examples = {
            "erpl-adt bw read-adso ZSALES_DATA",
            "erpl-adt --json bw read-adso ZSALES_DATA",
        };
        router.Register("bw", "read-adso", "Read BW ADSO field structure",
                         HandleBwReadAdso, std::move(help));
    }

    // bw read-iobj
    {
        CommandHelp help;
        help.usage = "erpl-adt bw read-iobj <name> [--version=a|m|d]";
        help.args_description = "<name>    InfoObject name";
        help.long_description = "Read how a BW InfoObject behaves: type, aggregation and "
            "exception aggregation, unit, non-cumulative flows, compounding, attributes, "
            "master data, texts and hierarchies.";
        help.flags = {
            {"version", "<v>", "Version: a (active, default), m (modified), d (delivery)", false},
            {"content-type", "<type>", "Media type to request instead of the negotiated one", false},
        };
        help.examples = {
            "erpl-adt bw read-iobj 0D_FC_PRICE",
            "erpl-adt --json bw read-iobj 0D_FC_N_STK",
        };
        router.Register("bw", "read-iobj", "Read BW InfoObject definition",
                         HandleBwReadIobj, std::move(help));
    }

    // bw read-hcpr
    {
        CommandHelp help;
        help.usage = "erpl-adt bw read-hcpr <name> [--version=a|m|d]";
        help.args_description = "<name>    CompositeProvider name";
        help.long_description = "Read a BW CompositeProvider: its union and join nodes, the "
            "part providers with their field mappings, join conditions, fields and settings.";
        help.flags = {
            {"version", "<v>", "Version: a (active, default), m (modified), d (delivery)", false},
            {"content-type", "<type>", "Media type to request instead of the negotiated one", false},
        };
        help.examples = {
            "erpl-adt bw read-hcpr ZSALES_CP",
            "erpl-adt --json bw read-hcpr ZSALES_CP",
        };
        router.Register("bw", "read-hcpr", "Read BW CompositeProvider definition",
                         HandleBwReadHcpr, std::move(help));
    }

    // bw read-dtp
    {
        CommandHelp help;
        help.usage = "erpl-adt bw read-dtp <name> [--version=a|m|d]";
        help.args_description = "<name>    DTP name";
        help.long_description = "Read a BW DTP (Data Transfer Process) definition showing "
            "source/target connections and source system.";
        help.flags = {
            {"version", "<v>", "Version: a (active, default), m (modified), d (delivery)", false},
        };
        help.examples = {
            "erpl-adt bw read-dtp DTP_ZSALES",
            "erpl-adt --json bw read-dtp DTP_ZSALES",
        };
        router.Register("bw", "read-dtp", "Read BW DTP connection details",
                         HandleBwReadDtp, std::move(help));
    }

    // bw read-rsds
    {
        CommandHelp help;
        help.usage = "erpl-adt bw read-rsds <name> --source-system=<logsys> [--version=a|m|d]";
        help.args_description = "<name>    DataSource (RSDS) name";
        help.long_description = "Read BW DataSource (RSDS) with parsed segment/field metadata.";
        help.flags = {
            {"source-system", "<logsys>", "Source system (required, e.g. ECLCLNT100)", false},
            {"version", "<v>", "Version: a (active, default), m (modified), d (delivery)", false},
        };
        help.examples = {
            "erpl-adt bw read-rsds ZSRC_SALES --source-system=ECLCLNT100",
            "erpl-adt --json bw read-rsds ZSRC_SALES --source-system=ECLCLNT100 --version=m",
        };
        router.Register("bw", "read-rsds", "Read BW RSDS field structure",
                         HandleBwReadRsds, std::move(help));
    }

    // bw read-query
    {
        CommandHelp help;
        help.usage = "erpl-adt bw read-query <name> [--version=a|m|d] [--format=mermaid|table] [--layout=compact|detailed] [--direction=TD|LR]\n"
                     "       erpl-adt bw read-query <query|variable|rkf|ckf|filter|structure> <name> [--version=a|m|d] [--format=mermaid|table] [--layout=compact|detailed] [--direction=TD|LR]\n"
                     "       erpl-adt bw read-query <name> [--max-nodes-per-role=<n>] [--focus-role=<role>] [--json-shape=legacy|catalog|truth]\n"
                     "       erpl-adt bw read-query query <name> [--upstream=explicit|auto] [--upstream-dtp=<dtp>] [--upstream-no-xref] [--upstream-max-xref=<n>] [--lineage-max-steps=<n>] [--lineage-strict] [--lineage-explain]";
        help.args_description = "<name>               Query component technical name\n"
                                "  <component-type>     Optional explicit type (default: query)";
        help.long_description = "Read BW query-family component definitions with structured references "
            "for query lineage modeling. Non-JSON output defaults to Mermaid graph text.";
        help.flags = {
            {"version", "<v>", "Version: a (active, default), m (modified), d (delivery)", false},
            {"format", "<f>", "Non-JSON output format: mermaid (default) or table", false},
            {"layout", "<l>", "Mermaid layout: detailed (default) or compact", false},
            {"direction", "<d>", "Mermaid direction: TD (default) or LR", false},
            {"max-nodes-per-role", "<n>", "Reduce graph fan-out: keep at most n nodes per role; add summary nodes", false},
            {"focus-role", "<r>", "Limit reduction to a specific role (rows|columns|free|filter|member|subcomponent|component)", false},
            {"json-shape", "<s>", "JSON output shape: legacy (default), catalog (flat), or truth (lineage v3)", false},
            {"upstream", "<m>", "Upstream resolution mode: explicit (default) or auto", false},
            {"upstream-dtp", "<name>", "Compose query graph with upstream BW lineage rooted at DTP", false},
            {"upstream-no-xref", "", "Disable xref expansion for upstream lineage composition", false},
            {"upstream-max-xref", "<n>", "Maximum xref neighbors in upstream lineage composition (default: 100)", false},
            {"lineage-max-steps", "<n>", "Maximum auto-upstream planner expansion steps (default: 4)", false},
            {"lineage-strict", "", "Fail when auto-upstream resolution is ambiguous or incomplete", false},
            {"lineage-explain", "", "Emit upstream resolution warnings/decisions for troubleshooting", false},
        };
        help.examples = {
            "erpl-adt bw read-query 0D_FC_NW_C01_Q0007",
            "erpl-adt bw read-query 0D_FC_NW_C01_Q0007 --layout=detailed --direction=LR",
            "erpl-adt --json bw read-query 0D_FC_NW_C01_Q0007 --max-nodes-per-role=5 --focus-role=filter",
            "erpl-adt --json bw read-query query 0D_FC_NW_C01_Q0007 --json-shape=catalog",
            "erpl-adt --json bw read-query query 0D_FC_NW_C01_Q0007 --json-shape=truth --upstream=auto",
            "erpl-adt --json bw read-query query 0D_FC_NW_C01_Q0007 --upstream=auto --lineage-explain",
            "erpl-adt --json bw read-query query 0D_FC_NW_C01_Q0007 --upstream-dtp=DTP_ZSALES --upstream-no-xref",
            "erpl-adt bw read-query query ZQ_SALES --format=table",
            "erpl-adt --json bw read-query variable ZVAR_FISCYEAR",
            "erpl-adt --json bw read-query rkf ZRKF_MARGIN",
        };
        router.Register("bw", "read-query", "Read BW query-family component",
                         HandleBwReadQuery, std::move(help));
    }

    // bw run-query
    {
        CommandHelp help;
        help.usage = "erpl-adt bw run-query <QUERY> [--var NAME=VALUE ...] [--rows <n>]";
        help.args_description = "<QUERY>    Technical name of the BW query";
        help.long_description =
            "Run a BW query over RFC and print its result table, with the query's own "
            "rows and columns. It needs the optional erpl DuckDB extension (BSL-1.1, not "
            "part of erpl-adt, downloaded from get.erpl.io on first use), which bundles "
            "the SAP NW RFC SDK. Host, client, user and password are those of the "
            "connection; RFC connects to instance --rfc-sysnr (default 00).";
        help.flags = {
            {"var", "<NAME=VALUE>", "Variable value, or NAME=LOW..HIGH; repeatable, in SAP's internal format", false},
            {"rows", "<n>", "Rows to return (default and maximum 1000)", false},
            {"rfc-host", "<host>", "Application server for RFC when it is not --host", false},
            {"rfc-sysnr", "<nn>", "SAP instance number for RFC (default 00)", false},
        };
        help.examples = {
            "erpl-adt bw run-query ZQ_SALES",
            "erpl-adt --json bw run-query ZQ_SALES --var ZVAR_YEAR=2026 --rows 100",
            "erpl-adt bw run-query ZQ_SALES --var ZVAR_DATE=20260101..20260131 --rfc-sysnr 00",
        };
        router.Register("bw", "run-query", "Run a BW query and show its result",
                         HandleBwRunQuery, std::move(help));
    }

    // bw read-dmod
    {
        CommandHelp help;
        help.usage = "erpl-adt bw read-dmod <name> [--version=a|m|d]";
        help.args_description = "<name>    DataFlow (DMOD) name";
        help.long_description = "Read BW DataFlow topology with nodes and connections.";
        help.flags = {
            {"version", "<v>", "Version: a (active, default), m (modified), d (delivery)", false},
        };
        help.examples = {
            "erpl-adt bw read-dmod ZDMOD_SALES",
            "erpl-adt --json bw read-dmod ZDMOD_SALES --version=m",
        };
        router.Register("bw", "read-dmod", "Read BW DMOD topology",
                         HandleBwReadDmod, std::move(help));
    }

    // bw lineage
    {
        CommandHelp help;
        help.usage =
            "erpl-adt bw lineage <dtp_name> [--trfn=<name>] [--version=a|m|d] "
            "[--max-xref=<n>] [--no-xref]";
        help.args_description = "<dtp_name>    DTP name used as lineage root";
        help.long_description =
            "Build canonical BW lineage graph JSON combining DTP, TRFN field mappings, "
            "and optional XREF relations.";
        help.flags = {
            {"trfn", "<name>", "Optional explicit transformation name", false},
            {"version", "<v>", "Version: a (active, default), m (modified), d (delivery)", false},
            {"max-xref", "<n>", "Maximum xref neighbors to include (default: 100)", false},
            {"no-xref", "", "Disable xref expansion for a strict DTP/TRFN graph", false},
        };
        help.examples = {
            "erpl-adt bw lineage DTP_ZSALES",
            "erpl-adt --json bw lineage DTP_ZSALES --trfn=ZTRFN_SALES --max-xref=20",
            "erpl-adt --json bw lineage DTP_ZSALES --no-xref",
        };
        router.Register("bw", "lineage", "Build canonical BW lineage graph",
                         HandleBwLineage, std::move(help));
    }

    // bw export-area
    {
        CommandHelp help;
        help.usage =
            "erpl-adt bw export-area <infoarea> [--mermaid] [--shape catalog|openmetadata]\n"
            "                        [--max-depth N] [--types T1,T2,...]\n"
            "                        [--no-lineage] [--no-queries] [--no-search] [--version a|m]\n"
            "                        [--out-dir <dir>] [--service-name <name>] [--system-id <id>]";
        help.args_description = "<infoarea>    InfoArea name to export (e.g. 0D_NW_DEMO)";
        help.long_description =
            "Enumerate all objects in a BW InfoArea (ADSOs, RSDs, TRFNs, DTPs, Queries) "
            "and export them as structured JSON or a Mermaid dataflow diagram. "
            "Optionally writes catalog JSON + Mermaid to --out-dir. "
            "DTP lineage is collected per-object and merged into a unified dataflow graph. "
            "Exported is what SAP lists below the InfoArea, plus the queries that use it; "
            "InfoObjects appear only if the system lists them there, because the BW search "
            "cannot filter by InfoArea.";
        help.flags = {
            {"mermaid", "", "Output Mermaid dataflow diagram instead of JSON", false},
            {"shape", "<catalog|openmetadata>",
             "JSON output shape: catalog (default) or openmetadata", false},
            {"max-depth", "<N>", "Max recursion depth for nested infoareas (default: 10)", false},
            {"types", "<T1,T2,...>",
             "Comma-separated TLOGO type filter (e.g. ADSO,DTPA). Default: all", false},
            {"no-lineage", "", "Skip DTP lineage graph collection (faster)", false},
            {"no-queries", "", "Skip query graph collection", false},
            {"no-search", "", "Accepted without effect: the BW search is no longer used", false},
            {"no-xref-edges", "",
             "Skip xref-based INFOPROVIDER→QUERY edge collection (faster, fewer API calls)",
             false},
            {"no-elem-edges", "",
             "Skip orphan ELEM XML parsing for provider edge recovery (faster, fewer API calls)",
             false},
            {"no-iobj-details", "", "Do not read the referenced InfoObjects (faster)", false},
            {"with-routine-source", "", "Also fetch the ABAP source of transformation routines", false},
            {"iobj-edges", "",
             "Show InfoObject nodes (dimensions, filters, variables) in Mermaid diagram",
             false},
            {"version", "<a|m>", "Object version: a (active, default) or m (modified)", false},
            {"out-dir", "<dir>",
             "Save {name}_catalog.json (or _openmetadata.json) and {name}_dataflow.mmd "
             "to an existing directory", false},
            {"service-name", "<name>",
             "Service name for openmetadata FQN (default: erpl_adt)", false},
            {"system-id", "<id>", "System ID for openmetadata FQN prefix", false},
            {"editor", "", "With --mermaid: open the diagram in $VISUAL/$EDITOR", false},
        };
        help.examples = {
            "erpl-adt --json bw export-area 0D_NW_DEMO",
            "erpl-adt bw export-area 0D_NW_DEMO --mermaid",
            "erpl-adt --json bw export-area 0D_NW_DEMO --shape openmetadata --system-id A4H",
            "erpl-adt --json bw export-area 0D_NW_DEMO --types ADSO,DTPA --no-lineage",
            "erpl-adt bw export-area 0D_NW_DEMO --out-dir /tmp/bw_export",
        };
        router.Register("bw", "export-area",
                         "Export all objects in a BW InfoArea to JSON/Mermaid",
                         HandleBwExport, std::move(help));
    }

    // bw export-query
    {
        CommandHelp help;
        help.usage =
            "erpl-adt bw export-query <query-name> [--mermaid] [--shape catalog|openmetadata]\n"
            "                         [--no-lineage] [--no-queries] [--version a|m]\n"
            "                         [--no-elem-edges] [--iobj-edges]\n"
            "                         [--out-dir <dir>] [--service-name <name>] [--system-id <id>]";
        help.args_description = "<query-name>  Technical name of the BW query/ELEM";
        help.long_description =
            "Export a single BW query (ELEM) and its connected graph: info provider, "
            "consuming queries discovered via xref, and InfoObject references "
            "(dimensions, filters, variables, key figures). "
            "Produces the same JSON/Mermaid output format as export-area.";
        help.flags = {
            {"mermaid", "", "Output Mermaid dataflow diagram instead of JSON", false},
            {"shape", "<catalog|openmetadata>",
             "JSON output shape: catalog (default) or openmetadata", false},
            {"no-lineage", "", "Skip DTP lineage graph collection (faster)", false},
            {"no-queries", "", "Skip query graph collection", false},
            {"no-xref-edges", "",
             "Skip xref-based edge collection (faster, fewer API calls)", false},
            {"no-elem-edges", "",
             "Skip orphan ELEM XML parsing for provider edge recovery (faster)", false},
            {"no-iobj-details", "", "Do not read the referenced InfoObjects (faster)", false},
            {"with-routine-source", "", "Also fetch the ABAP source of transformation routines", false},
            {"iobj-edges", "",
             "Show InfoObject nodes (dimensions, filters, variables) in Mermaid diagram",
             false},
            {"version", "<a|m>", "Object version: a (active, default) or m (modified)", false},
            {"out-dir", "<dir>",
             "Save {name}_catalog.json (or _openmetadata.json) and {name}_dataflow.mmd "
             "to an existing directory", false},
            {"service-name", "<name>",
             "Service name for openmetadata FQN (default: erpl_adt)", false},
            {"system-id", "<id>", "System ID for openmetadata FQN prefix", false},
            {"editor", "", "With --mermaid: open the diagram in $VISUAL/$EDITOR", false},
        };
        help.examples = {
            "erpl-adt --json bw export-query 0D_FC_NW_C01_Q0001",
            "erpl-adt bw export-query 0D_FC_NW_C01_Q0001 --mermaid --iobj-edges",
            "erpl-adt bw export-query 0D_FC_NW_C01_Q0001 --out-dir /tmp",
        };
        router.Register("bw", "export-query",
                         "Export a single BW query and its connected graph to JSON/Mermaid",
                         HandleBwExportQuery, std::move(help));
    }

    // bw export-cube
    {
        CommandHelp help;
        help.usage =
            "erpl-adt bw export-cube <cube-name> [--mermaid] [--shape catalog|openmetadata]\n"
            "                        [--no-lineage] [--version a|m]\n"
            "                        [--no-elem-edges] [--iobj-edges]\n"
            "                        [--out-dir <dir>] [--service-name <name>] [--system-id <id>]";
        help.args_description = "<cube-name>   Technical name of the infoprovider (ADSO, CUBE, MPRO)";
        help.long_description =
            "Export a single BW infoprovider (ADSO, classic CUBE, MultiProvider) and its "
            "connected graph: consuming queries discovered via xref, DTP lineage, and "
            "InfoObject references on queries. "
            "Produces the same JSON/Mermaid output format as export-area.";
        help.flags = {
            {"mermaid", "", "Output Mermaid dataflow diagram instead of JSON", false},
            {"shape", "<catalog|openmetadata>",
             "JSON output shape: catalog (default) or openmetadata", false},
            {"no-lineage", "", "Skip DTP lineage graph collection (faster)", false},
            {"no-xref-edges", "",
             "Skip xref-based edge collection (faster, fewer API calls)", false},
            {"no-elem-edges", "",
             "Skip orphan ELEM XML parsing for provider edge recovery (faster)", false},
            {"no-iobj-details", "", "Do not read the referenced InfoObjects (faster)", false},
            {"with-routine-source", "", "Also fetch the ABAP source of transformation routines", false},
            {"iobj-edges", "",
             "Show InfoObject nodes (dimensions, filters, variables) in Mermaid diagram",
             false},
            {"version", "<a|m>", "Object version: a (active, default) or m (modified)", false},
            {"out-dir", "<dir>",
             "Save {name}_catalog.json (or _openmetadata.json) and {name}_dataflow.mmd "
             "to an existing directory", false},
            {"service-name", "<name>",
             "Service name for openmetadata FQN (default: erpl_adt)", false},
            {"system-id", "<id>", "System ID for openmetadata FQN prefix", false},
            {"editor", "", "With --mermaid: open the diagram in $VISUAL/$EDITOR", false},
        };
        help.examples = {
            "erpl-adt --json bw export-cube 0D_NW_C01",
            "erpl-adt bw export-cube 0D_NW_C01 --mermaid",
            "erpl-adt bw export-cube 0D_NW_C01 --out-dir /tmp",
        };
        router.Register("bw", "export-cube",
                         "Export a single BW infoprovider and its connected graph to JSON/Mermaid",
                         HandleBwExportCube, std::move(help));
    }

    // bw lock
    {
        CommandHelp help;
        help.usage = "erpl-adt bw create <type> <name> [flags]";
        help.args_description = "<type>    Object type\n  <name>    Object name";
        help.long_description =
            "Create a BW modeling object. The backend always parses a request body: "
            "ADSO can be created from --package alone (a minimal definition is "
            "generated for it), every other type needs --file <xml> or "
            "--copy-from-name/--copy-from-type, which sends a renamed copy of the "
            "source definition. New objects are created inactive — read them back "
            "with --version=m and activate them with 'bw activate'. Creating "
            "locks the object; the lock is released again unless --keep-lock is "
            "given.";
        help.flags = {
            {"package", "<pkg>", "Target package", false},
            {"copy-from-name", "<name>", "Copy source object name", false},
            {"copy-from-type", "<type>", "Copy source object type", false},
            {"file", "<path>", "XML payload file for the create request body", false},
            {"keep-lock", "", "Keep the lock the create acquires (stateful workflows)", false},
        };
        help.examples = {
            "erpl-adt bw create ADSO ZNEW_ADSO --package='$TMP'",
            "erpl-adt bw create ADSO ZCOPY --copy-from-name=ZSALES --copy-from-type=ADSO",
            "erpl-adt bw create IOBJ ZNEW_IOBJ --copy-from-name=0MATERIAL --copy-from-type=IOBJ",
            "erpl-adt bw create TRFN ZTRFN --file=trfn.xml",
        };
        router.Register("bw", "create", "Create BW object",
                         HandleBwCreate, std::move(help));
    }

    // bw lock
    {
        CommandHelp help;
        help.usage = "erpl-adt bw lock <type> <name> [flags]";
        help.args_description = "<type>    Object type\n  <name>    Object name";
        help.long_description = "Lock a BW object for editing. Returns lock handle "
            "and transport information.";
        help.flags = {
            {"activity", "<code>", "Activity: CHAN (default), DELE, MAIN", false},
            {"parent-name", "<name>", "Parent object name (lock context)", false},
            {"parent-type", "<type>", "Parent object type (lock context)", false},
            {"transport-lock-holder", "<corrnr>", "Explicit Transport-Lock-Holder header", false},
            {"foreign-objects", "<value>", "Foreign-Objects header", false},
            {"foreign-object-locks", "<value>", "Foreign-Object-Locks header", false},
            {"foreign-correction-number", "<corrnr>", "Foreign-Correction-Number header", false},
            {"foreign-package", "<pkg>", "Foreign-Package header", false},
            {"session-file", "<path>", "Save session state for multi-step workflow", false},
        };
        help.examples = {
            "erpl-adt bw lock ADSO ZSALES_DATA",
            "erpl-adt --json bw lock ADSO ZSALES_DATA --session-file=s.json",
        };
        router.Register("bw", "lock", "Lock BW object for editing",
                         HandleBwLock, std::move(help));
    }

    // bw unlock
    {
        CommandHelp help;
        help.usage = "erpl-adt bw unlock <type> <name>";
        help.args_description = "<type>    Object type\n  <name>    Object name";
        help.long_description = "Release a lock on a BW object.";
        help.examples = {
            "erpl-adt bw unlock ADSO ZSALES_DATA",
        };
        router.Register("bw", "unlock", "Release BW object lock",
                         HandleBwUnlock, std::move(help));
    }

    // bw save
    {
        CommandHelp help;
        help.usage = "erpl-adt bw save <type> <name> [flags]";
        help.args_description = "<type>    Object type\n  <name>    Object name";
        help.long_description =
            "Save modified BW object XML, read from --file or from stdin. The PUT "
            "addresses a version segment (default: m, the inactive version) — the "
            "backend rejects a save without one.";
        help.flags = {
            {"lock-handle", "<handle>", "Lock handle from bw lock", true},
            {"file", "<path>", "XML payload file (default: read stdin)", false},
            {"version", "<v>", "Version to write: m (default) or a", false},
            {"transport", "<corrnr>", "Transport request number", false},
            {"timestamp", "<ts>", "Server timestamp from lock response", false},
            {"transport-lock-holder", "<corrnr>", "Explicit Transport-Lock-Holder header", false},
            {"foreign-objects", "<value>", "Foreign-Objects header", false},
            {"foreign-object-locks", "<value>", "Foreign-Object-Locks header", false},
            {"foreign-correction-number", "<corrnr>", "Foreign-Correction-Number header", false},
            {"foreign-package", "<pkg>", "Foreign-Package header", false},
        };
        help.examples = {
            "erpl-adt bw save ADSO ZSALES --lock-handle=ABC123 < modified.xml",
            "erpl-adt bw save ADSO ZSALES --lock-handle=ABC123 --file=modified.xml",
        };
        router.Register("bw", "save", "Save modified BW object",
                         HandleBwSave, std::move(help));
    }

    // bw delete
    {
        CommandHelp help;
        help.usage = "erpl-adt bw delete <type> <name> [flags]";
        help.args_description = "<type>    Object type\n  <name>    Object name";
        help.long_description = "Delete a BW object.";
        help.flags = {
            {"lock-handle", "<handle>", "Lock handle", true},
            {"transport", "<corrnr>", "Transport request number", false},
            {"transport-lock-holder", "<corrnr>", "Explicit Transport-Lock-Holder header", false},
            {"foreign-objects", "<value>", "Foreign-Objects header", false},
            {"foreign-object-locks", "<value>", "Foreign-Object-Locks header", false},
            {"foreign-correction-number", "<corrnr>", "Foreign-Correction-Number header", false},
            {"foreign-package", "<pkg>", "Foreign-Package header", false},
        };
        help.examples = {
            "erpl-adt bw delete ADSO ZSALES --lock-handle=ABC123 --transport=K900001",
        };
        router.Register("bw", "delete", "Delete BW object",
                         HandleBwDelete, std::move(help));
    }

    // bw activate
    {
        CommandHelp help;
        help.usage = "erpl-adt bw activate <type> <name> [<name2> ...] [flags]";
        help.args_description = "<type>     Object type\n"
                                "  <name>     Object name(s) to activate";
        help.long_description =
            "Activate BW objects, reporting the backend's check messages. Each "
            "object is one request: the API takes a single object at a time. "
            "--validate (and --simulate) run the same checks against the "
            "checkruns endpoint and stop short of activating. Activation is "
            "synchronous — the backend has no async variant, so --background "
            "behaves like a normal activation.";
        help.flags = {
            {"validate", "", "Run the checks only, don't activate", false},
            {"simulate", "", "Dry run: same as --validate", false},
            {"background", "", "Accepted for compatibility; runs synchronously", false},
            {"force", "", "Force activation even with warnings", false},
            {"exec-check", "", "Set execChk=true in activation payload", false},
            {"with-cto", "", "Set withCTO=true in activation payload", false},
            {"sort", "", "Validate mode: sort dependency order", false},
            {"only-ina", "", "Validate mode: only inactive objects", false},
            {"transport", "<corrnr>", "Transport request", false},
            {"lock-handle", "<handle>", "Lock handle from a prior 'bw lock'", false},
        };
        help.examples = {
            "erpl-adt bw activate ADSO ZSALES_DATA",
            "erpl-adt bw activate ADSO ZSALES_DATA --validate",
            "erpl-adt bw activate ADSO ZSALES_DATA --transport=K900001",
        };
        router.Register("bw", "activate", "Activate BW objects",
                         HandleBwActivate, std::move(help));
    }

    // bw xref
    {
        CommandHelp help;
        help.usage = "erpl-adt bw xref <type> <name> [flags]";
        help.args_description = "<type>    Object type (ADSO, IOBJ, TRFN, ...)\n"
                                "  <name>    Object name";
        help.long_description = "Show cross-references (dependencies) for a BW object. "
            "Shows which objects use or are used by the specified object.";
        help.flags = {
            {"version", "<v>", "Object version: A (active), M (modified)", false},
            {"association", "<code>", "Filter by association code (001, 002, 003, ...)", false},
            {"assoc-type", "<type>", "Filter by associated object type (IOBJ, ADSO, ...)", false},
            {"max", "<n>", "Maximum number of results to return", false},
        };
        help.examples = {
            "erpl-adt bw xref ADSO ZSALES_DATA",
            "erpl-adt bw xref ADSO ZSALES_DATA --association=001",
            "erpl-adt bw xref IOBJ 0MATERIAL --max=10",
            "erpl-adt bw xref AREA 0D_NW_DEMO",
            "erpl-adt --json bw xref IOBJ 0MATERIAL",
        };
        router.Register("bw", "xref", "Show BW cross-references",
                         HandleBwXref, std::move(help));
    }

    // bw nodes
    {
        CommandHelp help;
        help.usage = "erpl-adt bw nodes <type> <name> [flags]";
        help.args_description = "<type>    Object type (ADSO, IOBJ, TRFN, ...)\n"
                                "  <name>    Object name";
        help.long_description = "Show child node structure of a BW object. Lists component "
            "objects (transformations, DTPs, etc.) belonging to the specified object.";
        help.flags = {
            {"datasource", "", "Use DataSource structure path instead of InfoProvider", false},
            {"child-name", "<name>", "Filter by child name", false},
            {"child-type", "<type>", "Filter by child type", false},
        };
        help.examples = {
            "erpl-adt bw nodes ADSO ZSALES_DATA",
            "erpl-adt bw nodes RSDS ZSOURCE --datasource",
            "erpl-adt --json bw nodes ADSO ZSALES --child-type=TRFN",
        };
        router.Register("bw", "nodes", "Show BW object node structure",
                         HandleBwNodes, std::move(help));
    }

    // bw search-md
    {
        CommandHelp help;
        help.usage = "erpl-adt bw search-md";
        help.long_description = "Read BW search metadata definitions used by the BW repository search service.";
        help.examples = {
            "erpl-adt bw search-md",
            "erpl-adt --json bw search-md",
        };
        router.Register("bw", "search-md", "Show BW search metadata",
                         HandleBwSearchMetadata, std::move(help));
    }

    // bw favorites
    {
        CommandHelp help;
        help.usage = "erpl-adt bw favorites [list|clear]";
        help.long_description = "List backend favorites or clear all backend favorites.";
        help.examples = {
            "erpl-adt bw favorites",
            "erpl-adt bw favorites list",
            "erpl-adt bw favorites clear",
        };
        router.Register("bw", "favorites", "List/clear BW backend favorites",
                         HandleBwFavorites, std::move(help));
    }

    // bw nodepath
    {
        CommandHelp help;
        help.usage = "erpl-adt bw nodepath --object-uri <uri>";
        help.long_description = "Resolve repository node path for a BW object URI.";
        help.flags = {
            {"object-uri", "<uri>", "BW object URI (e.g. /sap/bw/modeling/adso/...) ", true},
        };
        help.examples = {
            "erpl-adt bw nodepath --object-uri=/sap/bw/modeling/adso/ZSALES/a",
            "erpl-adt --json bw nodepath /sap/bw/modeling/adso/ZSALES/a",
        };
        router.Register("bw", "nodepath", "Resolve BW object node path",
                         HandleBwNodePath, std::move(help));
    }

    // bw valuehelp
    {
        CommandHelp help;
        help.usage = "erpl-adt bw valuehelp <domain> [flags]";
        help.args_description = "<domain>   Value-help domain path segment (e.g. infoareas, infoobject)";
        help.long_description = "Read BW value-help endpoints under /sap/bw/modeling/is/values/*.";
        help.flags = {
            {"query", "<qs>", "Raw query string (k=v&k2=v2)", false},
            {"max", "<n>", "Max rows", false},
            {"pattern", "<text>", "Pattern filter", false},
            {"type", "<code>", "Object type filter", false},
            {"infoprovider", "<name>", "InfoProvider filter", false},
        };
        help.examples = {
            "erpl-adt bw valuehelp infoareas --max=100",
            "erpl-adt bw valuehelp infoobject --query='feedSize=20&pattern=0*'",
        };
        router.Register("bw", "valuehelp", "BW value-help lookup",
                         HandleBwValueHelp, std::move(help));
    }

    // bw virtualfolders
    {
        CommandHelp help;
        help.usage = "erpl-adt bw virtualfolders [flags]";
        help.long_description = "Read BW virtual folder tree when service is available.";
        help.flags = {
            {"package", "<pkg>", "Package filter", false},
            {"type", "<type>", "Object type filter", false},
            {"user", "<user>", "User filter", false},
        };
        help.examples = {
            "erpl-adt bw virtualfolders",
            "erpl-adt bw virtualfolders --package=ZPKG",
        };
        router.Register("bw", "virtualfolders", "Read BW virtual folders",
                         HandleBwVirtualFolders, std::move(help));
    }

    // bw datavolumes
    {
        CommandHelp help;
        help.usage = "erpl-adt bw datavolumes [flags]";
        help.long_description = "Read BW data-volume service when available.";
        help.flags = {
            {"infoprovider", "<name>", "InfoProvider filter", false},
            {"max", "<n>", "Max rows", false},
        };
        help.examples = {
            "erpl-adt bw datavolumes --infoprovider=ZSALES",
        };
        router.Register("bw", "datavolumes", "Read BW data volumes",
                         HandleBwDataVolumes, std::move(help));
    }

    // bw applog
    {
        CommandHelp help;
        help.usage = "erpl-adt bw applog [flags]";
        help.long_description = "List the headers of the application logs a user wrote. SAP loads all messages "
            "of the time window into memory, so a long window of a busy user can fail.";
        help.flags = {
            {"username", "<user>", "User who wrote the log (default: the logon user)", false},
            {"start", "<timestamp>", "Start, yyyyMMddHHmmss in UTC (default: 24 hours ago)", false},
            {"end", "<timestamp>", "End, yyyyMMddHHmmss in UTC (default: now)", false},
        };
        help.examples = {
            "erpl-adt bw applog",
            "erpl-adt bw applog --username=DEVELOPER",
            "erpl-adt --json bw applog --start=20260105080000 --end=20260105180000",
        };
        router.Register("bw", "applog", "Read BW repository application logs",
                         HandleBwApplicationLog, std::move(help));
    }

    // bw message
    {
        CommandHelp help;
        help.usage = "erpl-adt bw message <identifier> <textype> [flags]";
        help.args_description = "<identifier>    Message class/identifier\n"
                                "  <textype>      Message text type";
        help.long_description = "Resolve localized BW message text for a message identifier and type.";
        help.flags = {
            {"msgv1", "<value>", "Message variable 1", false},
            {"msgv2", "<value>", "Message variable 2", false},
            {"msgv3", "<value>", "Message variable 3", false},
            {"msgv4", "<value>", "Message variable 4", false},
        };
        help.examples = {
            "erpl-adt bw message RSDHA 001",
            "erpl-adt bw message RSDHA 001 --msgv1=ZOBJ --msgv2=ADSO",
        };
        router.Register("bw", "message", "Resolve BW message text",
                         HandleBwMessage, std::move(help));
    }

    // bw validate
    {
        CommandHelp help;
        help.usage = "erpl-adt bw validate <type> <name> [--action=validate]";
        help.args_description = "<type>    BW object type\n  <name>    BW object name";
        help.long_description = "Run BW validation endpoint for a specific BW object.";
        help.flags = {
            {"action", "<name>", "exists (default), new, standard_transport, is_plannable", false},
        };
        help.examples = {
            "erpl-adt bw validate ADSO ZSALES",
            "erpl-adt --json bw validate ADSO ZSALES --action=check",
        };
        router.Register("bw", "validate", "Validate BW object",
                         HandleBwValidate, std::move(help));
    }

    // bw reporting
    {
        CommandHelp help;
        help.usage = "erpl-adt bw reporting <compid> [flags]";
        help.args_description = "<compid>   Query/component id";
        help.long_description = "Run BW reporting metadata request (BICS reporting endpoint).";
        help.flags = {
            {"dbgmode", "", "Set dbgmode=true query parameter", false},
            {"metadata-only", "", "MetadataOnly header", false},
            {"incl-metadata", "", "InclMetadata header", false},
            {"incl-object-values", "", "InclObjectValues header", false},
            {"incl-except-def", "", "InclExceptDef header", false},
            {"compact-mode", "", "CompactMode header", false},
            {"from-row", "<n>", "FromRow header", false},
            {"to-row", "<n>", "ToRow header", false},
        };
        help.examples = {
            "erpl-adt bw reporting 0D_FC_NW_C01_Q0007 --metadata-only --incl-metadata",
        };
        router.Register("bw", "reporting", "Read BW reporting metadata",
                         HandleBwReporting, std::move(help));
    }

    // bw qprops
    {
        CommandHelp help;
        help.usage = "erpl-adt bw qprops <infoprovider> [--type=<tlogo>] [--version=<a|m>]";
        help.args_description = "<infoprovider>    InfoProvider whose query properties to read";
        help.long_description = "Read BW query-properties rule service (rules/qprops).";
        help.flags = {
            {"type", "<tlogo>", "InfoProvider type (e.g. ADSO, HCPR)", false},
            {"version", "<a|m>", "Object version: a (active, default) or m (modified)", false},
        };
        help.examples = {
            "erpl-adt bw qprops 0D_NW_C01",
            "erpl-adt --json bw qprops 0D_NW_C01 --type=CUBE",
        };
        router.Register("bw", "qprops", "Read BW query properties rules",
                         HandleBwQueryProperties, std::move(help));
    }

    // bw move
    {
        CommandHelp help;
        help.usage = "erpl-adt bw move [list]";
        help.long_description = "List BW move request entries from the BW move-requests endpoint.";
        help.examples = {
            "erpl-adt bw move",
            "erpl-adt bw move list",
            "erpl-adt --json bw move",
        };
        router.Register("bw", "move", "List BW move requests",
                         HandleBwMove, std::move(help));
    }

    // bw transport
    {
        CommandHelp help;
        help.usage = "erpl-adt bw transport <check|write|list|collect> [args]";
        help.args_description = "<action>    check, write, list, or collect";
        help.long_description = "BW transport operations. 'check' shows transport state "
            "and changeability. 'write' adds objects to a transport. 'list' shows requests. "
            "'collect' gathers dependent objects for transport with dataflow grouping.";
        help.flags = {
            {"transport", "<corrnr>", "Transport number (for write/collect)", false},
            {"package", "<pkg>", "Package name (for write)", false},
            {"own-only", "", "Show only own transport requests", false},
            {"rddetails", "<mode>", "Check/list detail mode: off|objs|all (default all)", false},
            {"rdprops", "", "Check/list include properties section", false},
            {"allmsgs", "", "Include all messages where supported", false},
            {"simulate", "", "Dry run (write only)", false},
            {"mode", "<code>", "Collection mode (e.g. 000,001,002,003,004,005,033)", false},
            {"transport-lock-holder", "<corrnr>", "Explicit Transport-Lock-Holder header", false},
            {"foreign-objects", "<value>", "Foreign-Objects header", false},
            {"foreign-object-locks", "<value>", "Foreign-Object-Locks header", false},
            {"foreign-correction-number", "<corrnr>", "Foreign-Correction-Number header", false},
            {"foreign-package", "<pkg>", "Foreign-Package header", false},
        };
        help.examples = {
            "erpl-adt bw transport check",
            "erpl-adt bw transport list --own-only",
            "erpl-adt bw transport write ADSO ZSALES --transport=K900001",
            "erpl-adt bw transport collect ADSO ZSALES --mode=001",
        };
        router.Register("bw", "transport", "BW transport operations",
                         HandleBwTransport, std::move(help));
    }

    // bw locks
    {
        CommandHelp help;
        help.usage = "erpl-adt bw locks <list|delete> [flags]";
        help.args_description = "<action>    list or delete";
        help.long_description = "Monitor and manage BW object locks. "
            "'list' shows active locks. 'delete' removes a stuck lock (admin operation).";
        help.flags = {
            {"user", "<name>", "Filter/specify lock owner user", false},
            {"search", "<pattern>", "Search pattern for list", false},
            {"max", "<n>", "Maximum results (default: 100)", false},
            {"table-name", "<name>", "Table name from list (for delete)", false},
            {"arg", "<base64>", "Encoded arg from list (for delete)", false},
            {"mode", "<code>", "Lock mode, default: E (for delete)", false},
            {"scope", "<n>", "Lock scope, default: 1 (for delete)", false},
            {"owner1", "<base64>", "Owner1 from list (for delete)", false},
            {"owner2", "<base64>", "Owner2 from list (for delete)", false},
        };
        help.examples = {
            "erpl-adt bw locks list",
            "erpl-adt bw locks list --user=DEVELOPER",
            "erpl-adt --json bw locks list",
            "erpl-adt bw locks delete --user=DEVELOPER --table-name=RSBWOBJ_ENQUEUE --arg=...",
        };
        router.Register("bw", "locks", "Monitor BW object locks",
                         HandleBwLocks, std::move(help));
    }

    // bw dbinfo
    {
        CommandHelp help;
        help.usage = "erpl-adt bw dbinfo";
        help.long_description = "Show HANA database connection info (host, port, schema).";
        help.flags = {
            {"raw", "", "Output the raw Atom XML", false},
        };
        help.examples = {
            "erpl-adt bw dbinfo",
            "erpl-adt --json bw dbinfo",
        };
        router.Register("bw", "dbinfo", "Show HANA database info",
                         HandleBwDbInfo, std::move(help));
    }

    // bw sysinfo
    {
        CommandHelp help;
        help.usage = "erpl-adt bw sysinfo";
        help.long_description = "Show BW system properties.";
        help.flags = {
            {"raw", "", "Output the raw Atom XML", false},
        };
        help.examples = {
            "erpl-adt bw sysinfo",
            "erpl-adt --json bw sysinfo",
        };
        router.Register("bw", "sysinfo", "Show BW system properties",
                         HandleBwSysInfo, std::move(help));
    }

    // bw changeability
    {
        CommandHelp help;
        help.usage = "erpl-adt bw changeability";
        help.long_description = "Show per-TLOGO changeability and transport settings.";
        help.flags = {
            {"raw", "", "Output the raw Atom XML", false},
        };
        help.examples = {
            "erpl-adt bw changeability",
            "erpl-adt --json bw changeability",
        };
        router.Register("bw", "changeability", "Show BW changeability settings",
                         HandleBwChangeability, std::move(help));
    }

    // bw adturi
    {
        CommandHelp help;
        help.usage = "erpl-adt bw adturi";
        help.long_description = "Show BW-to-ADT URI mappings.";
        help.flags = {
            {"raw", "", "Output the raw Atom XML", false},
        };
        help.examples = {
            "erpl-adt bw adturi",
            "erpl-adt --json bw adturi",
        };
        router.Register("bw", "adturi", "Show BW-to-ADT URI mappings",
                         HandleBwAdtUri, std::move(help));
    }

    // bw job
    {
        CommandHelp help;
        help.usage = "erpl-adt bw job <action> [args]";
        help.args_description = "<action>    list, result, status, progress, steps, step, messages, cancel, restart, cleanup\n"
                                "  [guid]      25-character job GUID (not required for list)\n"
                                "  [step]      Step name/id (required for 'step')";
        help.long_description = "Monitor and manage BW background jobs. "
            "'restart' restarts a failed job. 'cleanup' removes temporary job resources.";
        help.examples = {
            "erpl-adt bw job list",
            "erpl-adt bw job result ABC12345678901234567890",
            "erpl-adt bw job status ABC12345678901234567890",
            "erpl-adt bw job step ABC12345678901234567890 ACTIVATE",
            "erpl-adt bw job messages ABC12345678901234567890",
            "erpl-adt bw job cancel ABC12345678901234567890",
            "erpl-adt bw job restart ABC12345678901234567890",
            "erpl-adt bw job cleanup ABC12345678901234567890",
        };
        router.Register("bw", "job", "BW background job operations",
                         HandleBwJob, std::move(help));
    }
}

// ---------------------------------------------------------------------------
// HandleLogin / HandleLogout
// ---------------------------------------------------------------------------

int HandleLogin(int argc, const char* const* argv) {
    if (!CanWriteLegacyCredentials()) {
        std::cerr << "Error: .adt.creds contains a migrated profile reference, proxy settings, or cannot be read. "
                     "Login will not replace it with plaintext credentials. Use profile commands "
                     "to manage the destination, or run logout to remove the local reference first.\n";
        return 1;
    }
    // Parse flags manually — "login" is a single-word command, not group+action.
    std::map<std::string, std::string> flags;
    for (int i = 1; i < argc; ++i) {
        std::string_view arg{argv[i]};
        if (arg == "login" || arg == "-v" || arg == "-vv") {
            continue;
        }
        if (arg.substr(0, 2) == "--") {
            auto eq = arg.find('=');
            if (eq != std::string_view::npos) {
                flags[std::string(arg.substr(2, eq - 2))] =
                    std::string(arg.substr(eq + 1));
            } else {
                auto key = std::string(arg.substr(2));
                if (i + 1 < argc &&
                    std::string_view{argv[i + 1]}.substr(0, 2) != "--") {
                    flags[key] = argv[i + 1];
                    ++i;
                } else {
                    flags[key] = "true";
                }
            }
        }
    }

    const bool negotiate_login = flags.count("auth") && flags.at("auth") == "negotiate";
    const auto has_environment_value = [](const char* name) {
        const auto* value = std::getenv(name);
        return value && *value;
    };
    if (flags.count("negotiate-server-auth") ||
        (negotiate_login && (has_environment_value("ERPL_ADT_NEGOTIATE_SERVER_AUTH") ||
                             has_environment_value("SAP_NEGOTIATE_SERVER_AUTH")))) {
        std::cerr << "Error: Legacy login cannot persist a Negotiate server-authentication policy; remove --negotiate-server-auth and nonempty SAP_NEGOTIATE_SERVER_AUTH/ERPL_ADT_NEGOTIATE_SERVER_AUTH, then use connection YAML and profile import.\n";
        return 1;
    }

    auto get = [&](const std::string& key,
                    const std::string& def = "") -> std::string {
        auto it = flags.find(key);
        return (it != flags.end()) ? it->second : def;
    };

    for (const auto* field : {"mode", "url", "bypass", "pac-url", "user", "password-env"}) {
        auto variable = std::string("PROXY_") + field;
        std::transform(variable.begin(), variable.end(), variable.begin(), [](unsigned char c) {
            return c == '-' ? '_' : static_cast<char>(std::toupper(c));
        });
        if (flags.count(std::string("proxy-") + field) || std::getenv(("SAP_" + variable).c_str()) ||
            std::getenv(("ERPL_ADT_" + variable).c_str())) {
            std::cerr << "Error: Legacy login cannot persist proxy settings; use connection YAML and profile import.\n";
            return 1;
        }
    }
    // Check if any login-specific flags were provided.
    const bool has_login_flags = std::any_of(flags.begin(), flags.end(), [](const auto& entry) {
        return entry.first != "json" && entry.first != "verbose" &&
               entry.first != "quiet" && entry.first != "no-color";
    });

    if (!has_login_flags && IsStdinTty()) {
        // Wizard mode: load existing creds as defaults.
        auto existing = LoadCredentials();
        if (existing && existing->message_server) {
            std::cerr << "Error: This destination uses a message-server route. Use explicit login flags or profile commands to change it.\n";
            return 1;
        }
        std::optional<LoginCredentials> defaults;
        if (existing) {
            LoginCredentials lc;
            lc.host = existing->host;
            lc.port = existing->port;
            lc.user = existing->user;
            lc.password = "";  // Never pre-fill password.
            lc.client = existing->client;
            lc.use_https = existing->use_https;
            defaults = std::move(lc);
        }
        auto result = RunLoginWizard(defaults);
        if (!result) {
            std::cout << "Login cancelled.\n";
            return 0;
        }
        SavedCredentials creds;
        creds.host = result->host;
        creds.port = result->port;
        creds.user = result->user;
        creds.password = result->password;
        creds.client = result->client;
        creds.use_https = result->use_https;
        // The wizard doesn't prompt for language; keep any previously saved one.
        if (existing) {
            creds.language = existing->language;
        }
        const auto saved = SaveCredentials(creds);
        if (saved.IsErr()) {
            std::cerr << "Error: " << saved.Error() << "\n";
            return 99;
        }
        std::cout << "Credentials saved to " << kCredsFile << "\n";
        return 0;
    }

    // Flag-based mode (existing behavior).
    auto host = get("host");
    auto user = get("user");
    auto password = get("password");
    auto client = get("client", "001");
    auto port_str = get("port", "50000");
    const auto https = ParseConnectionBoolean("https", get("https", "false"));
    const auto insecure = ParseConnectionBoolean("insecure", get("insecure", "false"));
    if (https.IsErr() || insecure.IsErr()) {
        const auto& error = https.IsErr() ? https.Error() : insecure.Error();
        std::cerr << "Error: " << error.message << "\n";
        return error.ExitCode();
    }
    const bool use_https = https.Value();

    const auto auth = ParseAuthenticationMode(get("auth", "basic"));
    if (auth.IsErr()) {
        std::cerr << "Error: " << auth.Error().message << "\n";
        return 2;
    }
    const bool basic = auth.Value() == AuthenticationMode::Basic;
    ConnectionConfig authentication;
    authentication.auth = auth.Value();
    authentication.use_https = use_https;
    auto optional_flag = [&](const std::string& name) -> std::optional<std::string> {
        const auto value = get(name);
        return value.empty() ? std::nullopt : std::optional<std::string>(value);
    };
    authentication.client_certificate = optional_flag("client-certificate");
    authentication.client_key = optional_flag("client-key");
    authentication.ca_certificate = optional_flag("ca-certificate");
    authentication.client_certificate_thumbprint = optional_flag("client-certificate-thumbprint");
    if (authentication.client_certificate_thumbprint) {
        authentication.client_certificate_thumbprint = NormalizeCertificateThumbprint(*authentication.client_certificate_thumbprint);
    }
    authentication.sysnr = optional_flag("sysnr");
    authentication.snc_library = optional_flag("snc-library");
    authentication.snc_partner = optional_flag("snc-partner");
    if (auto value = optional_flag("kerberos-principal")) {
        auto principal = KerberosServicePrincipal::Create(*value);
        if (principal.IsErr()) {
            std::cerr << "Error: " << principal.Error() << '\n';
            return 2;
        }
        authentication.kerberos_principal = std::move(principal).Value();
    }
    authentication.snc_name = optional_flag("snc-name");
    authentication.snc_qop = optional_flag("snc-qop");
    authentication.host = host;
    bool grouped = false;
    for (const auto* name : {"message-server-host", "message-server-service", "message-server-sid", "logon-group"}) {
        const auto found = flags.find(name);
        if (found == flags.end()) continue;
        grouped = true;
        if (found->second.empty() || found->second == "true") {
            std::cerr << "Error: Supply --" << name << " with a value.\n";
            return 1;
        }
    }
    if (grouped) {
        auto route = MessageServerRoute::Create(get("message-server-host"), get("message-server-service"),
                                               get("message-server-sid"), get("logon-group"));
        if (route.IsErr()) {
            std::cerr << "Error: " << route.Error() << '\n';
            return 1;
        }
        authentication.message_server = std::move(route).Value();
    }
    const auto valid_authentication = ValidateAuthentication(authentication, insecure.Value());
    if (valid_authentication.IsErr()) {
        std::cerr << "Error: " << valid_authentication.Error().message << "\n";
        return valid_authentication.Error().ExitCode();
    }
    if (host.empty() && !authentication.message_server) {
        std::cerr << "Error: --host is required for login\n";
        return 2;
    }
    if (basic && user.empty()) {
        std::cerr << "Error: --user is required for login\n";
        return 2;
    }
    if (basic && password.empty()) {
        auto env_var = get("password-env", "SAP_PASSWORD");
        const char* env_val = std::getenv(env_var.c_str());
        if (env_val != nullptr) {
            password = env_val;
        }
    }
    if (basic && password.empty()) {
        std::cerr << "Error: --password is required for login\n";
        return 2;
    }

    auto port_result = ParsePort(port_str);
    if (port_result.IsErr()) {
        std::cerr << "Error: " << port_result.Error().message << "\n";
        return 2;
    }

    auto client_result = SapClient::Create(client);
    if (client_result.IsErr()) {
        std::cerr << "Error: Invalid --client: " << client_result.Error() << "\n";
        return 2;
    }

    auto language = get("language");
    if (!language.empty()) {
        auto lang_result = SapLanguage::Create(language);
        if (lang_result.IsErr()) {
            std::cerr << "Error: Invalid --language: " << lang_result.Error() << "\n";
            return 2;
        }
        language = std::move(lang_result).Value().Value();
    }

    SavedCredentials creds;
    creds.host = host;
    creds.message_server = authentication.message_server;
    creds.port = port_result.Value();
    creds.user = user;
    creds.password = basic ? password : "";
    creds.auth = std::string(AuthenticationModeName(auth.Value()));
    // References remain valid if the saved profile is used from another directory.
    auto absolute_reference = [&](const std::string& name) -> Result<std::string, Error> {
        const auto value = get(name);
        if (value.empty()) return Result<std::string, Error>::Ok("");
        std::error_code error;
        const auto path = std::filesystem::absolute(value, error);
        if (error) return Result<std::string, Error>::Err(
            MakeValidationError("Cannot resolve --" + name + ": " + error.message()));
        return Result<std::string, Error>::Ok(path.lexically_normal().string());
    };
    const auto certificate_path = absolute_reference("client-certificate");
    const auto key_path = absolute_reference("client-key");
    const auto ca_path = absolute_reference("ca-certificate");
    for (const auto* path : {&certificate_path, &key_path, &ca_path}) {
        if (path->IsErr()) {
            std::cerr << "Error: " << path->Error().message << "\n";
            return path->Error().ExitCode();
        }
    }
    creds.client_certificate = certificate_path.Value();
    creds.client_key = key_path.Value();
    creds.ca_certificate = ca_path.Value();
    creds.client_certificate_thumbprint = authentication.client_certificate_thumbprint.value_or("");
    creds.sysnr = get("sysnr");
    creds.snc_partner = get("snc-partner");
    creds.kerberos_principal = authentication.kerberos_principal;
    creds.snc_name = get("snc-name");
    creds.snc_qop = get("snc-qop");

    creds.client = std::move(client_result).Value().Value();
    creds.use_https = use_https;
    creds.insecure = insecure.Value();
    creds.language = language;

    const auto saved = SaveCredentials(creds);
    if (saved.IsErr()) {
        std::cerr << "Error: " << saved.Error() << "\n";
        return 99;
    }

    std::cout << "Credentials saved to " << kCredsFile << "\n";
    return 0;
}

int HandleLogout() {
    const auto lock = AcquireFileWriteLock(kCredsFile);
    if (lock.IsErr()) {
        std::cerr << "Error: " << lock.Error() << '\n';
        return 99;
    }

    if (DeleteCredentials()) {
        std::cout << "Credentials removed (" << kCredsFile << " deleted)\n";
    } else {
        std::cout << "No credentials file found\n";
    }
    return 0;
}

} // namespace erpl_adt

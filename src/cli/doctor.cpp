#include <erpl_adt/cli/doctor.hpp>
#include <erpl_adt/adt/capabilities.hpp>
#include <erpl_adt/config/session_factory.hpp>
#include <erpl_adt/config/config_loader.hpp>

#include <nlohmann/json.hpp>
#include <tinyxml2.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <set>
#include <string_view>

namespace erpl_adt {
namespace {
using Json = nlohmann::json;

// Reports deliberately contain controlled diagnostic text, not backend messages,
// URLs, configured identities, certificate paths or request/response bodies.
class Report {
public:
    void Capabilities(const std::vector<CapabilityEvidence>& evidence) {
        capabilities_ = Json::array();
        for (const auto& entry : evidence) {
            Json item{{"id", entry.id}, {"advertised", entry.advertised},
                      {"status", CapabilityStatusName(entry.status)}, {"detail", entry.detail}};
            item["http_status"] = entry.http_status ? Json(*entry.http_status) : Json(nullptr);
            capabilities_->push_back(std::move(item));
        }
    }
    void Add(const char* stage, const char* status, const char* detail,
             const char* action = "") {
        checks_.push_back({{"stage", stage}, {"status", status},
                           {"detail", detail}, {"next_action", action}});
        if (std::string_view(status) == "failed") ok_ = false;
    }
    int Print(bool json) const {
        if (json) {
            Json output{{"schema_version", 1}, {"ok", ok_}, {"checks", checks_}};
            if (capabilities_) output["capabilities"] = *capabilities_;
            std::cout << output.dump() << '\n';
        } else {
            for (const auto& check : checks_) {
                std::cout << check.at("status").get<std::string>() << " "
                          << check.at("stage").get<std::string>() << ": "
                          << check.at("detail").get<std::string>() << '\n';
                const auto action = check.at("next_action").get<std::string>();
                if (!action.empty()) std::cout << "  Next: " << action << '\n';
            }
            if (capabilities_) for (const auto& entry : *capabilities_) {
                std::cout << entry.at("status").get<std::string>() << " "
                          << entry.at("id").get<std::string>() << " (advertised: "
                          << (entry.at("advertised").get<bool>() ? "yes" : "no") << "): "
                          << entry.at("detail").get<std::string>() << '\n';
            }
        }
        return ok_ ? 0 : 1;
    }
    void Failure(const Error& error, bool creating, AuthenticationMode mode) {
        if (error.transport_failure_phase == TransportFailurePhase::Proxy) {
            // Proxy transport errors contain only locally authored diagnostics,
            // never intermediary response bodies or authentication challenges.
            Add("proxy", "failed", error.message.c_str(),
                error.hint ? error.hint->c_str() : "Check proxy routing and proxy credentials; the SAP connection has not been established.");
        } else if (error.transport_failure_phase == TransportFailurePhase::Setup && mode == AuthenticationMode::Negotiate) {
            Add("configuration", "failed", "Local HTTPS or Kerberos provider initialization failed.",
                "Check CA trust and platform support. On Linux install the MIT Kerberos GSSAPI runtime (libgssapi_krb5.so.2).");
        } else if (error.transport_failure_phase == TransportFailurePhase::Setup) {
            Add("configuration", "failed", "The local certificate or trust configuration could not be loaded.",
                "Check certificate and key files, their validity and permissions, or the selected Windows certificate store entry.");
        } else if (error.transport_failure_phase == TransportFailurePhase::Tls) {
            Add("tls", "failed", "TLS trust, server identity or client-certificate negotiation failed.",
                "Check the server hostname and CA trust, certificate validity and private-key access. Do not bypass verification.");
        } else if (error.transport_failure_phase == TransportFailurePhase::Exchange &&
                   error.category == ErrorCategory::Connection) {
            Add("connection", "failed", "The connection ended before a complete HTTP response arrived.",
                "Check HTTP versus HTTPS, proxy resets and TLS/client-certificate requirements; this is not evidence of an expired timeout.");
        } else if (error.transport_failure_phase == TransportFailurePhase::Connect &&
                   error.category == ErrorCategory::Timeout) {
            Add("timeout", "failed", "The connection timeout expired (the lesser of the configured timeout and 10 seconds).",
                "Check the destination host and port, VPN connectivity, firewall rules and SAP service availability.");
        } else if (error.category == ErrorCategory::Timeout && !error.http_status) {
            Add("timeout", "failed", "The configured request or connection timeout expired.",
                "Check destination reachability and SAP availability; adjust timeout in the profile or with --timeout if needed.");
        } else if (mode == AuthenticationMode::Negotiate &&
                   (error.category == ErrorCategory::Authentication || error.http_status == 401)) {
            Add("authentication", "failed", "HTTP Negotiate or SAP identity verification did not complete.",
                "Check the process Kerberos ticket, KDC reachability, clock, explicit HTTP service principal and SAP client/user mapping. Use discover services for provider diagnostics.");
        } else if (error.category == ErrorCategory::Authentication || error.http_status == 401) {
            Add("authentication", "failed", "SAP authentication or identity verification failed.",
                "Check the SAP client and credentials; for SSO verify the current login and SAP identity mapping.");
        } else if (error.category == ErrorCategory::Authorization || error.http_status == 403) {
            Add("authorization", "failed", "The requested SAP operation was forbidden.",
                "Ask your SAP administrator to check ADT service activation and authorization for this user.");
        } else if (error.http_status && (*error.http_status >= 500 || *error.http_status == 429)) {
            Add("server_unavailable", "failed", "The server or intermediary is temporarily unable to serve this request.",
                "Check SAP or proxy availability and rate limits, then retry later.");
        } else if (error.http_status && *error.http_status >= 300 && *error.http_status < 400) {
            Add("redirect", "failed", "The ADT request was redirected instead of returning its document.",
                "Check the configured endpoint and SSO mechanism; a browser login redirect does not authenticate this CLI.");
        } else if (error.operation == "ResolveSsoIdentity" &&
                   (error.http_status || error.category == ErrorCategory::Validation)) {
            Add("identity", "failed", "SAP systeminformation did not return a usable mapped identity.",
                "Check access to /sap/bc/adt/core/http/systeminformation and its userName/client response with your administrator.");
        } else if (error.http_status || error.category == ErrorCategory::NotFound) {
            Add("discovery", "failed", "The ADT request did not return a usable discovery response.",
                "Check the destination, SAP client and activation of /sap/bc/adt with your administrator.");
        } else if (error.category == ErrorCategory::Validation) {
            Add("configuration", "failed", "Connection settings are invalid or incomplete.",
                "Check --config and explicit flags against 'erpl-adt doctor --help' and docs/sso.md.");
        } else {
            Add(creating ? "session" : "connection", "failed",
                creating ? "The transport or credential provider could not initialize." : "The transport could not complete the ADT request.",
                "Check DNS, VPN, host/port, TLS trust and the SNC provider. Use the trace guide if the cause remains unclear.");
        }
        Add("remaining_checks", "skipped", "Later stages could not be verified after this failure.");
    }
private:
    Json checks_ = Json::array();
    std::optional<Json> capabilities_;
    bool ok_ = true;
};

bool IsAppElement(const tinyxml2::XMLElement* element, std::string_view local) {
    if (!element) return false;
    const std::string_view name(element->Name());
    const auto colon = name.find(':');
    if (name.substr(colon == std::string_view::npos ? 0 : colon + 1) != local) return false;
    const auto attribute = colon == std::string_view::npos ? "xmlns" : "xmlns:" + std::string(name.substr(0, colon));
    for (auto* node = element; node; node = node->Parent() ? node->Parent()->ToElement() : nullptr) {
        const auto* value = node->Attribute(attribute.c_str());
        if (value) return std::string_view(value) == "http://www.w3.org/2007/app";
    }
    return false;
}

bool ValidDiscovery(const std::string& body) {
    tinyxml2::XMLDocument document;
    if (document.Parse(body.data(), body.size()) != tinyxml2::XML_SUCCESS) return false;
    const auto* root = document.RootElement();
    if (!IsAppElement(root, "service")) return false;
    for (auto* workspace = root->FirstChildElement(); workspace; workspace = workspace->NextSiblingElement()) {
        if (!IsAppElement(workspace, "workspace")) continue;
        for (auto* collection = workspace->FirstChildElement(); collection; collection = collection->NextSiblingElement()) {
            const auto* href = collection->Attribute("href");
            if (IsAppElement(collection, "collection") && href && *href) return true;
        }
    }
    return false;
}

int Doctor(const CommandArgs& args) {
    Report report;
    const auto json_flag = args.flags.find("json");
    const bool json = json_flag != args.flags.end() && json_flag->second == "true";
    const auto capabilities = args.flags.find("capabilities");
    const bool probe_capabilities = capabilities != args.flags.end() && capabilities->second == "true";
    for (const auto* name : {"SAPRFC_TRACE_WIRE", "SAPRFC_TRACE_INVOKE",
                             "SAPRFC_TRACE_ABI", "SAPRFC_TRACE_STUBS"}) {
        // A native provider may interpret presence differently from a boolean.
        // Refuse any present inherited value rather than risk a raw payload.
        const auto* value = std::getenv(name);
        if (value) return PrintDoctorTracingFailure(json);
    }
    const std::set<std::string> allowed = {
        "config", "profile", "capabilities", "json", "host", "port", "user", "password", "password-env",
        "client", "language", "timeout", "https", "insecure", "auth",
        "client-certificate", "client-key", "ca-certificate",
        "client-certificate-thumbprint", "kerberos-principal", "negotiate-server-auth", "snc-library", "snc-partner",
        "message-server-host", "message-server-service", "message-server-sid", "logon-group",
        "proxy-mode", "proxy-url", "proxy-bypass", "proxy-pac-url", "proxy-user", "proxy-password-env",
        "snc-name", "snc-qop", "sysnr", "color", "no-color", "no-telemetry"};
    if (!args.positional.empty() || std::any_of(args.flags.begin(), args.flags.end(),
            [&](const auto& flag) { return allowed.count(flag.first) == 0; })) {
        return PrintDoctorConfigurationFailure(json);
    }
    auto configuration = ResolveSessionConfiguration(args.flags, ".adt.creds", std::chrono::seconds(10));
    if (configuration.IsErr()) {
        report.Add("configuration", "failed", "Connection settings could not be loaded or validated.",
                   "Check the selected YAML profile, flag values and required credential environment variables.");
        return report.Print(json);
    }
    auto settings = std::move(configuration).Value();
    auto& options = settings.options;
    if (probe_capabilities) options.retry_csrf_on_get = false;
    if (settings.connection.auth.value_or(AuthenticationMode::Basic) == AuthenticationMode::Basic &&
        (settings.connection.user.empty() || settings.connection.password.empty())) {
        report.Add("configuration", "failed", "Basic authentication requires a user and password.",
                   "Select a configured profile, supply --user and --password-env, or choose an SSO authentication mode.");
        return report.Print(json);
    }
    const auto valid = ValidateAuthentication(settings.connection, options.disable_tls_verify, settings.sources);
    if (valid.IsErr()) {
        if (settings.connection.ca_certificate && !settings.connection.use_https &&
            settings.connection.auth.value_or(AuthenticationMode::Basic) != AuthenticationMode::Snc) {
            report.Add("configuration", "failed", "CA certificate settings require HTTPS.",
                       "Enable --https for this destination or remove the CA certificate setting.");
            return report.Print(json);
        }
        return PrintDoctorConfigurationFailure(json);
    }
    // Preserve explicit read timeouts; connection attempts remain capped at 10 seconds.
    options.connect_timeout = std::min(options.read_timeout, std::chrono::seconds(10));
    report.Add("configuration", "passed", "Connection settings resolved using normal CLI precedence.");
    const auto auth = settings.connection.auth.value_or(AuthenticationMode::Basic);
    const auto authentication_name = std::string(AuthenticationModeName(auth));
    report.Add("authentication_mode", "passed", authentication_name.c_str());
    if (auth == AuthenticationMode::Negotiate) {
        const auto policy = std::string(NegotiateServerAuthName(
            settings.connection.negotiate_server_auth.value_or(NegotiateServerAuth::KerberosMutual)));
        report.Add("negotiate_server_auth",
            settings.connection.negotiate_server_auth == NegotiateServerAuth::Tls ? "warning" : "passed", policy.c_str());
    }
    auto created = CreateAdtSession(settings);
    if (created.IsErr()) {
        report.Failure(created.Error(), true, auth);
        return report.Print(json);
    }
    auto session = std::move(created).Value();
    auto response = session->Get("/sap/bc/adt/discovery", {{"Accept", "application/atomsvc+xml"}});
    if (response.IsErr()) {
        if (response.Error().transport_failure_phase != TransportFailurePhase::Setup) {
            report.Add("session", "passed", "Transport initialized; this alone does not prove SAP access.");
        }
        report.Failure(response.Error(), false, auth);
        return report.Print(json);
    }
    report.Add("session", "passed", "Transport initialized; this alone does not prove SAP access.");
    if (response.Value().status_code != 200) {
        report.Failure(Error::FromHttpStatus("Doctor", "", response.Value().status_code), false, auth);
        return report.Print(json);
    }
    report.Add("connection", "passed", "The configured transport returned an HTTP response.");
    if (auth == AuthenticationMode::Negotiate) {
        const bool mutual = settings.connection.negotiate_server_auth != NegotiateServerAuth::Tls;
        report.Add("kerberos_mutual", mutual ? "passed" : "warning",
                   mutual ? "true (server proof verified)" : "false (server authentication uses verified TLS)");
        report.Add("channel_binding", "warning", "Sent; SAP enforcement unverified.");
    }
    if (settings.connection.use_https && auth != AuthenticationMode::Snc) {
        if (options.disable_tls_verify) {
            report.Add("tls", "warning", "TLS certificate verification is disabled; server identity is unverified.",
                       "Remove insecure mode and configure trusted CA certificates before relying on this connection.");
        } else {
            report.Add("tls", "passed", "The HTTPS transport verified the server certificate and hostname.");
        }
    }
    if (!ValidDiscovery(response.Value().body)) {
        report.Add("discovery", "failed", "HTTP 200 did not contain usable ADT discovery XML.",
                   "Check for a browser login page, proxy response or incorrect endpoint; verify ADT service activation.");
        return report.Print(json);
    }
    if (settings.connection.auth.value_or(AuthenticationMode::Basic) != AuthenticationMode::Basic) {
        if (session->LogonUserName().empty()) {
            report.Add("identity", "failed", "The SSO session did not establish a mapped SAP identity.",
                       "Check SSO credential enrollment and the SAP client/user mapping.");
            return report.Print(json);
        }
        report.Add("identity", "passed", "The SSO transport verified the mapped SAP identity.");
    } else {
        report.Add("identity", "unknown", "Discovery access succeeded; Basic user identity was not independently queried.");
    }
    report.Add("discovery", "passed", "ADT discovery returned a service document containing collections.");
    report.Add("write_authorization", "unknown", "Read-only discovery does not establish permission to change SAP objects.");
    if (probe_capabilities) {
        report.Capabilities(ProbeCapabilities(*session, response.Value().body));
    }
    return report.Print(json);
}
}  // namespace

int PrintDoctorConfigurationFailure(bool json) {
    Report report;
    report.Add("configuration", "failed", "Connection settings or diagnostic arguments are invalid.",
               "Check the selected YAML profile and 'erpl-adt doctor --help'.");
    return report.Print(json);
}

int PrintDoctorTracingFailure(bool json) {
    Report report;
    report.Add("tracing", "failed", "Raw tracing or verbose logging is incompatible with the sanitized doctor report.",
               "Remove -v/-vv and disable RFC tracing in the profile/environment. For raw diagnostics, use discover with the trace guide in docs/sso.md.");
    return report.Print(json);
}

void RegisterDoctorCommand(CommandRouter& router) {
    CommandHelp help;
    help.usage = "erpl-adt doctor [--capabilities] [--config file] [connection flags] [--json]";
    help.long_description = "Read-only connection diagnosis. Uses CLI connection settings, requests ADT discovery, and reports evidence without saving credentials or modifying SAP objects.";
    help.flags = {
        {"capabilities", "", "Three sequential read probes using this session; each uses the configured timeout"},
        {"config", "<file>", "YAML connection profile (replaces saved credentials)"},
        {"profile", "<name>", "Named SAP destination"},
        {"host", "<hostname>", "SAP application server"},
        {"port", "<port>", "HTTP/HTTPS port"},
        {"message-server-host", "<hostname>", "SNC message server"},
        {"message-server-service", "<port>", "Message-server TCP port"},
        {"message-server-sid", "<SID>", "Expected SAP system ID"},
        {"logon-group", "<name>", "Logon group, up to 10 ASCII characters"},
        {"proxy-mode", "<mode>", "HTTP routing: direct, explicit, system or pac"},
        {"proxy-url", "<url>", "Explicit HTTP proxy URL (HTTPS CONNECT only)"},
        {"proxy-bypass", "<hosts>", "Comma-separated exact hosts or .domain suffixes"},
        {"proxy-pac-url", "<url>", "PAC URL for Windows native certificate transport"},
        {"proxy-user", "<name>", "Proxy username"},
        {"proxy-password-env", "<variable>", "Proxy password variable: PROXY_PASSWORD or *_PROXY_PASSWORD"},
        {"client", "<number>", "SAP client"},
        {"auth", "<basic|x509|snc>", "Authentication mode; see docs/sso.md"},
        {"user", "<name>", "Basic user or expected SSO identity"},
        {"password-env", "<variable>", "Environment variable holding the Basic password"},
        {"https", "", "Use HTTPS"},
        {"timeout", "<seconds>", "Per-request timeout; default 10, also configurable in YAML"},
        {"json", "", "Print the diagnostic report as JSON"}};
    help.examples = {"erpl-adt doctor --config sap.yaml", "erpl-adt doctor --capabilities --config sap.yaml --json"};
    router.SetGroupDescription("doctor", "Diagnose SAP connectivity without modifying objects");
    router.Register("doctor", "check", "Diagnose the configured SAP connection", Doctor, std::move(help));
    router.SetDefaultAction("doctor", "check", true);
}
}  // namespace erpl_adt

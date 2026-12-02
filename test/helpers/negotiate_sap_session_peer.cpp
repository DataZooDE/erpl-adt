// Test-only live probe. Cookies remain in memory and never enter its report.
#include "../../src/adt/http_transport.hpp"
#include <erpl_adt/config/session_factory.hpp>
#include <erpl_adt/mcp/mcp_server.hpp>
#include <erpl_adt/mcp/mcp_tool_handlers.hpp>

#include <algorithm>
#include <cctype>
#include <iostream>
#include <memory>
#include <string>

namespace {
using namespace erpl_adt;
using namespace erpl_adt::detail;

// Presence of nonempty values, not proof of cookie validity or authentication.
// Fixed categories avoid emitting backend-controlled names or secret values.
struct CookieInventory {
    bool security_session = false;
    bool sso_ticket = false;
    bool context = false;
    bool other = false;
    void Observe(const std::string& pair) {
        const auto start = pair.find_first_not_of(" \t");
        const auto equals = pair.find('=', start);
        if (start == std::string::npos || equals == std::string::npos || equals == start || equals + 1 == pair.size()) return;
        const auto name = pair.substr(start, equals - start);
        if (name.rfind("SAP_SESSIONID_", 0) == 0) security_session = true;
        else if (name == "MYSAPSSO2") sso_ticket = true;
        else if (name == "sap-contextid") context = true;
        else other = true;
    }
    nlohmann::json Report() const {
        return {{"security_session", security_session}, {"sso_ticket", sso_ticket},
            {"context", context}, {"other", other}};
    }
};

struct Evidence {
    std::string cookie;
    CookieInventory received;
    CookieInventory received_before_logoff;
    CookieInventory post_logoff_sent;
    bool post_logoff_observed = false;
    bool inventory_next_request = false;
    bool drop_sso = false;
    unsigned int sso_removed = 0;
    bool security_cookie_preserved = false;
    bool security_cookie_alone_accepted = false;
    unsigned int requests = 0;
    unsigned int authorizations = 0;
    unsigned int unauthorized = 0;
    unsigned int logoffs = 0;
    unsigned int successful_logoffs = 0;
};

bool HeaderIs(std::string name, const std::string& expected) {
    std::transform(name.begin(), name.end(), name.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return name == expected;
}

void DropSupplementalSsoCookie(TransportRequest& request, Evidence& evidence) {
    for (auto& header : request.headers) {
        if (!HeaderIs(header.first, "cookie")) continue;
        std::string retained;
        size_t start = 0;
        while (start < header.second.size()) {
            const auto end = header.second.find(';', start);
            auto pair = header.second.substr(start,
                end == std::string::npos ? std::string::npos : end - start);
            const auto first = pair.find_first_not_of(" \t");
            if (first != std::string::npos) pair.erase(0, first);
            if (pair.rfind("MYSAPSSO2=", 0) == 0) {
                if (pair.size() > std::string("MYSAPSSO2=").size()) ++evidence.sso_removed;
            } else {
                if (pair == evidence.cookie && !evidence.cookie.empty()) evidence.security_cookie_preserved = true;
                if (!retained.empty()) retained += "; ";
                retained += pair;
            }
            if (end == std::string::npos) break;
            start = end + 1;
        }
        header.second = std::move(retained);
    }
}

class ObservedTransport final : public IHttpTransport {
public:
    ObservedTransport(std::unique_ptr<IHttpTransport> inner, std::shared_ptr<Evidence> evidence)
        : inner_(std::move(inner)), evidence_(std::move(evidence)) {}
    Result<TransportResponse, Error> Send(const TransportRequest& request) override {
        ++evidence_->requests;
        const bool logoff = request.path == "/sap/public/bc/icf/logoff";
        if (logoff) ++evidence_->logoffs;
        for (const auto& header : request.headers) {
            if (HeaderIs(header.first, "authorization")) ++evidence_->authorizations;
        }
        auto outgoing = request;
        if (evidence_->inventory_next_request) {
            evidence_->post_logoff_observed = true;
            if (evidence_->drop_sso) DropSupplementalSsoCookie(outgoing, *evidence_);
            for (const auto& header : outgoing.headers) {
                if (!HeaderIs(header.first, "cookie")) continue;
                size_t start = 0;
                while (start < header.second.size()) {
                    const auto end = header.second.find(';', start);
                    evidence_->post_logoff_sent.Observe(header.second.substr(start,
                        end == std::string::npos ? std::string::npos : end - start));
                    if (end == std::string::npos) break;
                    start = end + 1;
                }
            }
            evidence_->inventory_next_request = false;
        }
        auto response = inner_->Send(outgoing);
        if (response.IsOk()) {
            if (logoff && response.Value().status >= 200 && response.Value().status < 300)
                ++evidence_->successful_logoffs;
            if (response.Value().status == 401) ++evidence_->unauthorized;
            for (const auto& header : response.Value().headers) {
                if (!HeaderIs(header.first, "set-cookie")) continue;
                const auto pair = header.second.substr(0, header.second.find(';'));
                evidence_->received.Observe(pair);
                const auto equals = pair.find('=');
                if (pair.rfind("SAP_SESSIONID_", 0) == 0 && equals != std::string::npos &&
                    equals + 1 < pair.size()) evidence_->cookie = pair;
            }
        }
        return response;
    }
    std::string CertificateIdentity() const override { return inner_->CertificateIdentity(); }
private:
    std::unique_ptr<IHttpTransport> inner_;
    std::shared_ptr<Evidence> evidence_;
};

class ObservedFactory final : public IHttpTransportFactory {
public:
    explicit ObservedFactory(std::shared_ptr<Evidence> evidence) : evidence_(std::move(evidence)) {}
    Result<std::unique_ptr<IHttpTransport>, Error> Create(const std::string& host,
        uint16_t port, bool https, const std::string& user, const std::string& password,
        const AdtSessionOptions& options) const override {
        auto inner = CreateHttpTransport(host, port, https, user, password, options);
        if (inner.IsErr()) return Result<std::unique_ptr<IHttpTransport>, Error>::Err(inner.Error());
        std::unique_ptr<IHttpTransport> transport =
            std::make_unique<ObservedTransport>(std::move(inner).Value(), evidence_);
        return Result<std::unique_ptr<IHttpTransport>, Error>::Ok(std::move(transport));
    }
private:
    std::shared_ptr<Evidence> evidence_;
};

bool Succeeded(const std::optional<nlohmann::json>& reply) {
    return reply && reply->contains("result") &&
        !reply->at("result").value("isError", false);
}

nlohmann::json Run(const SessionConfiguration& configuration,
                   const std::string& uri, const std::string& marker, bool drop_sso) {
    nlohmann::json checks = nlohmann::json::object();
    const auto& connection = configuration.connection;
    auto options = configuration.options;
    options.connect_timeout = std::chrono::seconds(5);
    options.read_timeout = std::chrono::seconds(10);
    options.proxy = connection.proxy.value_or(HttpProxyOptions{});
    options.language = connection.language;
    options.ca_certificate_path = connection.ca_certificate;
    options.kerberos_principal = connection.kerberos_principal;
    options.negotiate_server_auth = connection.negotiate_server_auth.value_or(NegotiateServerAuth::KerberosMutual);
    options.negotiate_expected_user = connection.user;
    const auto evidence = std::make_shared<Evidence>();
    evidence->drop_sso = drop_sso;
    const auto other_evidence = std::make_shared<Evidence>();
    {
        AdtSession other_session(connection.host, connection.port, true, "", "", *connection.client,
            options, std::make_shared<ObservedFactory>(other_evidence));
        const auto other_initial = other_session.Get("/sap/bc/adt/discovery");
        checks["other_session_established"] = other_initial.IsOk() && other_initial.Value().status_code == 200;
        AdtSession session(connection.host, connection.port, true, "", "", *connection.client,
            options, std::make_shared<ObservedFactory>(evidence));
        ToolRegistry registry([&session] { (void)session.RecoverForNextOperation(); });
        RegisterAdtTools(registry, session);
        McpServer server(std::move(registry));
        checks["initialize"] = Succeeded(server.HandleMessage({{"jsonrpc", "2.0"}, {"id", 1},
            {"method", "initialize"}, {"params", {{"protocolVersion", "2025-06-18"}}}}));
        auto call = [&server](int id, const std::string& name, const nlohmann::json& arguments) {
            return server.HandleMessage({{"jsonrpc", "2.0"}, {"id", id}, {"method", "tools/call"},
                {"params", {{"name", name}, {"arguments", arguments}}}});
        };
        checks["initial_discovery"] = Succeeded(call(2, "adt_discover", nlohmann::json::object()));
        checks["server_issued_cookie"] = !evidence->cookie.empty();
        const auto initial_requests = evidence->requests;
        const auto initial_auth = evidence->authorizations;
        const auto initial_unauthorized = evidence->unauthorized;
        checks["healthy_reused_session_before_logoff"] =
            Succeeded(call(20, "adt_discover", nlohmann::json::object())) &&
            evidence->requests == initial_requests + 1 &&
            evidence->authorizations == initial_auth && evidence->unauthorized == initial_unauthorized;
        evidence->received_before_logoff = evidence->received;
        const std::string original_cookie = evidence->cookie;
        bool logged_off = false;
        if (checks["initial_discovery"].get<bool>() && !evidence->cookie.empty()) {
            // Separate real TLS connection. No authorization header, fresh login or
            // client-side reset: only the already-issued cookie of this probe.
            auto transport = CreateHttpTransport(connection.host, connection.port, true,
                "", "", options);
            if (transport.IsOk()) {
                TransportRequest request;
                request.method = "GET";
                request.path = "/sap/public/bc/icf/logoff";
                request.headers.emplace_back("Cookie", evidence->cookie);
                request.headers.emplace_back("sap-client", connection.client->Value());
                if (drop_sso) {
                    auto control = request;
                    control.path = "/sap/bc/adt/discovery";
                    control.headers.emplace_back("Accept", "application/atomsvc+xml");
                    const auto baseline = transport.Value()->Send(control);
                    evidence->security_cookie_alone_accepted = baseline.IsOk() &&
                        baseline.Value().status == 200 &&
                        baseline.Value().body.find("http://www.w3.org/2007/app") != std::string::npos;
                    if (baseline.IsOk()) {
                        for (const auto& header : baseline.Value().headers) {
                            if (!HeaderIs(header.first, "set-cookie")) continue;
                            const auto pair = header.second.substr(0, header.second.find(';'));
                            const auto equals = pair.find('=');
                            if (pair.rfind("SAP_SESSIONID_", 0) == 0 && equals != std::string::npos &&
                                equals + 1 < pair.size()) evidence->security_cookie_alone_accepted = false;
                        }
                    }
                }
                const auto response = transport.Value()->Send(request);
                logged_off = response.IsOk() && response.Value().status >= 200 && response.Value().status < 300;
            }
        }
        checks["server_logoff"] = logged_off;
        if (logged_off) {
            const auto other_requests = other_evidence->requests;
            const auto other_auth = other_evidence->authorizations;
            const auto other_unauthorized = other_evidence->unauthorized;
            const auto other_reused = other_session.Get("/sap/bc/adt/discovery");
            checks["other_session_unchanged"] = other_reused.IsOk() && other_reused.Value().status_code == 200 &&
                other_evidence->requests == other_requests + 1 && other_evidence->authorizations == other_auth &&
                other_evidence->unauthorized == other_unauthorized;
            const auto requests_before = evidence->requests;
            const auto auth_before = evidence->authorizations;
            const auto unauthorized_before = evidence->unauthorized;
            evidence->inventory_next_request = true;
            const auto rejected = call(3, "adt_discover", nlohmann::json::object());
            checks["stale_session_rejected"] = rejected && rejected->contains("result") &&
                rejected->at("result").value("isError", false) &&
                rejected->dump().find("no application request was replayed") != std::string::npos &&
                evidence->unauthorized == unauthorized_before + 1;
            checks["no_automatic_replay"] = evidence->requests == requests_before + 1 &&
                evidence->authorizations == auth_before;
            checks["same_mcp_discovery_after_reauthentication"] =
                Succeeded(call(4, "adt_discover", nlohmann::json::object()));
            checks["new_authentication_exchange"] = evidence->authorizations > auth_before;
            checks["new_server_session_cookie"] = !evidence->cookie.empty() && evidence->cookie != original_cookie;
            const auto source = call(5, "adt_read_source", {{"uri", uri}});
            checks["same_mcp_source_after_reauthentication"] = Succeeded(source) &&
                source->at("result").value("structuredContent", nlohmann::json::object())
                    .value("source", "").find(marker) != std::string::npos;
        }
    }
    checks["final_session_logged_off"] = evidence->logoffs == 1 && evidence->successful_logoffs == 1;
    checks["other_session_logged_off"] = other_evidence->logoffs == 1 && other_evidence->successful_logoffs == 1;
    const bool injection_verified = !drop_sso || (evidence->sso_removed == 1 && evidence->security_cookie_preserved &&
        evidence->security_cookie_alone_accepted);
    const bool verified = injection_verified && checks.size() == 15 && std::all_of(checks.begin(), checks.end(),
        [](const nlohmann::json& value) { return value.is_boolean() && value.get<bool>(); });
    return {{"verified", verified}, {"checks", checks},
        {"fault_injection", {{"requested", drop_sso}, {"applied_once", evidence->sso_removed == 1},
            {"original_security_cookie_preserved", evidence->security_cookie_preserved},
            {"security_cookie_alone_accepted_before_logoff", evidence->security_cookie_alone_accepted}}},
        {"cookie_inventory", {{"received", evidence->received_before_logoff.Report()},
            {"post_logoff_observed", evidence->post_logoff_observed},
            {"post_logoff_sent", evidence->post_logoff_sent.Report()}}},
        {"scope", "production McpServer and AdtSession; not the CLI IdentifiedSession wrapper"},
        {"invalidation", drop_sso ? "own-session server logoff plus one-request supplemental SSO-cookie loss; not natural idle expiry" : "own-session server logoff; not natural idle expiry"}};
}
} // namespace

int main(int argc, char** argv) {
    if ((argc != 4 && argc != 5) || std::string(argv[3]).empty()) return 2;
    const bool drop_sso = argc == 5 && std::string(argv[4]) == "--drop-sso-after-logoff";
    if (argc == 5 && !drop_sso) return 2;
    try {
        const auto configuration = erpl_adt::ResolveSessionConfiguration({{"config", argv[1]}});
        if (configuration.IsErr() || !configuration.Value().connection.use_https ||
            !configuration.Value().connection.client ||
            configuration.Value().connection.auth != erpl_adt::AuthenticationMode::Negotiate ||
            !configuration.Value().connection.kerberos_principal ||
            configuration.Value().options.disable_tls_verify) {
            std::cout << "{\"verified\":false,\"stage\":\"configuration\"}\n";
            return 2;
        }
        const auto report = Run(configuration.Value(), argv[2], argv[3], drop_sso);
        std::cout << report.dump() << '\n';
        return report.at("verified").get<bool>() ? 0 : 1;
    } catch (const std::exception&) {
        std::cout << "{\"verified\":false,\"stage\":\"probe\"}\n";
        return 2;
    }
}

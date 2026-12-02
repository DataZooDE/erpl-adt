#include <catch2/catch_test_macros.hpp>
#include <erpl_adt/adt/adt_session.hpp>
#include <erpl_adt/adt/i_http_transport.hpp>
#include "../../src/adt/negotiate_exchange.hpp"
#include <deque>
#include <filesystem>

using namespace erpl_adt;
namespace {
using namespace erpl_adt::detail;
struct State {
    std::deque<TransportResponse> replies;
    std::vector<TransportRequest> requests;
    std::vector<std::string> credentials;
    int contexts = 0;
    bool tls_mode = false;
};
TransportResponse Reply(int status, TransportHeaders headers = {}) {
    TransportResponse response;
    response.status = status;
    response.headers = std::move(headers);
    response.tls_server_end_point = std::string(32, 'b');
    return response;
}
std::string Header(const TransportRequest& request, const std::string& name) {
    for (const auto& entry : request.headers) if (entry.first == name) return entry.second;
    return {};
}
class Context final : public INegotiateSecurityContext {
public:
    explicit Context(bool tls_mode = false) : tls_mode_(tls_mode) {}
    Result<SecurityContextStep, Error> Step(std::optional<std::string_view> token) override {
        SecurityContextStep step;
        step.mechanism = SecurityMechanism::Kerberos;
        if (!token) {
            step.output_token = "client";
            if (tls_mode_) step.state = SecurityContextState::Complete;
        }
        else {
            REQUIRE(*token == "server");
            step.state = SecurityContextState::Complete;
            step.mutual_authenticated = true;
        }
        return Result<SecurityContextStep, Error>::Ok(std::move(step));
    }
private:
    bool tls_mode_;
};
class ContextFactory final : public INegotiateContextFactory {
public:
    explicit ContextFactory(std::shared_ptr<State> state) : state_(std::move(state)) {}
    Result<void, Error> CheckSupport() const override { return Result<void, Error>::Ok(); }
    Result<std::unique_ptr<INegotiateSecurityContext>, Error> Create(
            const KerberosServicePrincipal& principal, const std::string& binding) const override {
        CHECK(principal.Value() == "HTTP/sap.test@TEST");
        CHECK(binding == std::string(32, 'b'));
        ++state_->contexts;
        return Result<std::unique_ptr<INegotiateSecurityContext>, Error>::Ok(std::make_unique<Context>(state_->tls_mode));
    }
private:
    std::shared_ptr<State> state_;
};
class Transport final : public IHttpTransport {
public:
    explicit Transport(std::shared_ptr<State> state) : state_(std::move(state)) {}
    Result<TransportResponse, Error> Send(const TransportRequest& request) override {
        state_->requests.push_back(request);
        REQUIRE_FALSE(state_->replies.empty());
        auto response = std::move(state_->replies.front());
        state_->replies.pop_front();
        return Result<TransportResponse, Error>::Ok(std::move(response));
    }
    std::string CertificateIdentity() const override { return {}; }
private:
    std::shared_ptr<State> state_;
};
class Factory final : public IHttpTransportFactory {
public:
    explicit Factory(std::shared_ptr<State> state) : state_(std::move(state)) {}
    Result<std::unique_ptr<IHttpTransport>, Error> Create(const std::string&, uint16_t, bool,
        const std::string& user, const std::string& password, const AdtSessionOptions&) const override {
        state_->credentials = {user, password};
        return Result<std::unique_ptr<IHttpTransport>, Error>::Ok(std::make_unique<Transport>(state_));
    }
private:
    std::shared_ptr<State> state_;
};
std::unique_ptr<AdtSession> Session(const std::shared_ptr<State>& state, bool tls_mode = false) {
    AdtSessionOptions options;
    options.kerberos_principal = KerberosServicePrincipal::Create("HTTP/sap.test@TEST").Value();
    state->tls_mode = tls_mode;
    if (tls_mode) {
        options.negotiate_server_auth = NegotiateServerAuth::Tls;
        options.ca_certificate_path = "mock-trust.pem";
        options.negotiate_expected_user = "DEVELOPER";
    }
    return std::make_unique<AdtSession>("sap.test", 443, true, "ambient-user", "ambient-password",
        SapClient::Create("001").Value(), options, std::make_shared<Factory>(state), std::make_shared<ContextFactory>(state));
}
}

TEST_CASE("TLS Negotiate rejects unverified SAP identity and retains logoff only", "[adt][negotiate-session]") {
    auto answer = Reply(200, {{"Set-Cookie", "SAP_SESSIONID_TST_001=rejected; Path=/"}});
    answer.body = R"({"userName":"DEVELOPER","client":"001"})";
    SECTION("wrong user") { answer.body = R"({"userName":"OTHER","client":"001"})"; }
    SECTION("wrong client") { answer.body = R"({"userName":"DEVELOPER","client":"040"})"; }
    SECTION("missing user") { answer.body = R"({"client":"001"})"; }
    SECTION("non-JSON body") { answer.body = "Login successful"; }
    SECTION("empty 204") { answer.status = 204; answer.body.clear(); }
    SECTION("unexpected mutual proof") { answer.headers.emplace_back("WWW-Authenticate", "Negotiate c2VydmVy"); }
    auto state = std::make_shared<State>();
    state->replies = {Reply(401, {{"WWW-Authenticate", "Negotiate"}}), answer, Reply(200)};
    auto session = Session(state, true);
    CHECK(session->Get("/sap/bc/adt/discovery").IsErr());
    CHECK(session->Get("/sap/bc/adt/discovery").IsErr());
    REQUIRE(state->requests.size() == 2);
    session.reset();
    REQUIRE(state->requests.size() == 3);
    CHECK(state->requests.back().path == "/sap/public/bc/icf/logoff");
    CHECK(state->requests.back().expected_tls_server_end_point == std::string(32, 'b'));
    CHECK(Header(state->requests.back(), "Authorization").empty());
    CHECK(Header(state->requests.back(), "Cookie").find("SAP_SESSIONID_TST_001=rejected") != std::string::npos);
    CHECK(state->contexts == 1);
}

TEST_CASE("TLS Negotiate checks identity before the first application request", "[adt][negotiate-session]") {
    auto answer = Reply(200, {{"Set-Cookie", "SAP_SESSIONID_TST_001=verified; Path=/"}});
    answer.body = R"({"userName":"DEVELOPER","client":"001"})";
    auto state = std::make_shared<State>();
    state->replies = {Reply(401, {{"WWW-Authenticate", "Negotiate"}}), answer, Reply(200), Reply(200)};
    auto session = Session(state, true);
    CHECK(session->Get("/sap/bc/adt/discovery").IsOk());
    REQUIRE(state->requests.size() == 3);
    CHECK(state->requests.back().path == "/sap/bc/adt/discovery");
    CHECK(Header(state->requests.back(), "Authorization").empty());
    CHECK(Header(state->requests.back(), "Cookie").find("SAP_SESSIONID_TST_001=verified") != std::string::npos);
}

TEST_CASE("TLS Negotiate prerequisites fail before creating a transport", "[adt][negotiate-session]") {
    auto state = std::make_shared<State>();
    AdtSessionOptions options;
    options.kerberos_principal = KerberosServicePrincipal::Create("HTTP/sap.test@TEST").Value();
    options.negotiate_server_auth = NegotiateServerAuth::Tls;
    options.negotiate_expected_user = "DEVELOPER";
    options.ca_certificate_path = "mock-trust.pem";
    SECTION("missing expected user") { options.negotiate_expected_user.reset(); }
    SECTION("missing trust") { options.ca_certificate_path.reset(); }
    SECTION("missing principal") { options.kerberos_principal.reset(); }
    SECTION("unverified TLS") { options.disable_tls_verify = true; }
    AdtSession session("sap.test", 443, true, "", "", SapClient::Create("001").Value(), options,
        std::make_shared<Factory>(state), std::make_shared<ContextFactory>(state));
    CHECK(session.Get("/sap/bc/adt/discovery").IsErr());
    CHECK(state->credentials.empty());
    CHECK(state->requests.empty());
    CHECK(state->contexts == 0);
}

TEST_CASE("Negotiate session authenticates using safe GET and preserves challenge cookies", "[adt][negotiate-session]") {
    auto state = std::make_shared<State>();
    state->replies = {Reply(401, {{"WWW-Authenticate", "Negotiate"}, {"Set-Cookie", "route=one; Path=/"}}),
        Reply(200, {{"WWW-Authenticate", "Negotiate c2VydmVy"}, {"Set-Cookie", "authenticated=yes; Path=/"}}), Reply(200)};
    auto session = Session(state);
    auto result = session->Get("/sap/bc/adt/discovery");
    REQUIRE(result.IsOk());
    CHECK(result.Value().status_code == 200);
    REQUIRE(state->requests.size() == 3);
    CHECK(state->credentials == std::vector<std::string>{"", ""});
    CHECK(state->contexts == 1);
    CHECK(state->requests[0].method == "GET");
    CHECK(state->requests[0].path == "/sap/bc/adt/core/http/systeminformation");
    CHECK(Header(state->requests[0], "Authorization").empty());
    CHECK(Header(state->requests[1], "Authorization") == "Negotiate Y2xpZW50");
    CHECK(Header(state->requests[1], "Cookie").find("route=one") != std::string::npos);
    CHECK(state->requests[1].expected_tls_server_end_point == std::string(32, 'b'));
    CHECK(state->requests[2].expected_tls_server_end_point == std::string(32, 'b'));
    CHECK(Header(state->requests[2], "Authorization").empty());
    CHECK(Header(state->requests[2], "Cookie").find("authenticated=yes") != std::string::npos);
}

TEST_CASE("Negotiate session requires verified binding and mutual proof before application requests", "[adt][negotiate-session]") {
    auto state = std::make_shared<State>();
    auto first = Reply(401, {{"WWW-Authenticate", "Negotiate"}});
    SECTION("missing binding") { first.tls_server_end_point.reset(); state->replies = {first}; }
    SECTION("no mutual proof") { state->replies = {first, Reply(200), Reply(200)}; }
    SECTION("redirect") { state->replies = {Reply(302, {{"Location", "https://other.test/"}})}; }
    auto session = Session(state);
    CHECK(session->Get("/sap/bc/adt/discovery").IsErr());
    for (const auto& request : state->requests) CHECK(request.path != "/sap/bc/adt/discovery");
}

TEST_CASE("Negotiate never replays a rejected write", "[adt][negotiate-session]") {
    auto state = std::make_shared<State>();
    state->replies = {Reply(401, {{"WWW-Authenticate", "Negotiate"}}),
        Reply(200, {{"WWW-Authenticate", "Negotiate c2VydmVy"}}),
        Reply(200, {{"x-csrf-token", "csrf"}}), Reply(401)};
    auto session = Session(state);
    CHECK(session->Post("/sap/bc/adt/write", "payload", "text/plain").IsErr());
    REQUIRE(state->requests.size() == 4);
    CHECK(state->requests.back().method == "POST");
    CHECK(state->requests.back().body == "payload");
    CHECK(state->contexts == 1);
    CHECK(session->Get("/sap/bc/adt/discovery").IsErr());
    CHECK(state->requests.size() == 4);
}

TEST_CASE("Negotiate stateless recovery uses a fresh context after explicit operation recovery", "[adt][negotiate-session]") {
    auto state = std::make_shared<State>();
    state->replies = {Reply(401, {{"WWW-Authenticate", "Negotiate"}}),
        Reply(200, {{"WWW-Authenticate", "Negotiate c2VydmVy"}}), Reply(401),
        Reply(401, {{"WWW-Authenticate", "Negotiate"}}),
        Reply(200, {{"WWW-Authenticate", "Negotiate c2VydmVy"}}), Reply(200)};
    auto session = Session(state);
    CHECK(session->Get("/sap/bc/adt/discovery").IsErr());
    CHECK(session->RecoverForNextOperation());
    auto recovered = session->Get("/sap/bc/adt/discovery");
    REQUIRE(recovered.IsOk());
    CHECK(recovered.Value().status_code == 200);
    CHECK(state->contexts == 2);
}

TEST_CASE("Negotiate stateful authentication loss does not silently replace the session", "[adt][negotiate-session]") {
    auto state = std::make_shared<State>();
    state->replies = {Reply(401, {{"WWW-Authenticate", "Negotiate"}}),
        Reply(200, {{"WWW-Authenticate", "Negotiate c2VydmVy"}}), Reply(401)};
    auto session = Session(state);
    session->SetStateful(true);
    CHECK(session->Get("/sap/bc/adt/locked-resource").IsErr());
    const auto recovered = session->RecoverForNextOperation();
    CHECK_FALSE(recovered);
    CHECK(session->IsStateful());
    if (!recovered) CHECK(session->Get("/sap/bc/adt/locked-resource").IsErr());
    CHECK(state->requests.size() == 3);
}

TEST_CASE("Negotiate binds new authentication after explicit logoff", "[adt][negotiate-session]") {
    auto state = std::make_shared<State>();
    state->replies = {Reply(401, {{"WWW-Authenticate", "Negotiate"}}),
        Reply(200, {{"WWW-Authenticate", "Negotiate c2VydmVy"}}), Reply(200), Reply(200),
        Reply(401, {{"WWW-Authenticate", "Negotiate"}}),
        Reply(200, {{"WWW-Authenticate", "Negotiate c2VydmVy"}}), Reply(200)};
    auto session = Session(state);
    REQUIRE(session->Get("/sap/bc/adt/discovery").IsOk());
    REQUIRE(session->Get("/sap/public/bc/icf/logoff").IsOk());
    const auto next = session->Get("/sap/bc/adt/discovery");
    REQUIRE(next.IsOk());
    CHECK(next.Value().status_code == 200);
    CHECK(state->contexts == 2);
}

TEST_CASE("Negotiate recovery cleans up a live logon before dropping its cookies", "[adt][negotiate-session]") {
    bool cleanup_fails = false;
    SECTION("successful cleanup") {}
    SECTION("failed cleanup is retained") { cleanup_fails = true; }
    auto state = std::make_shared<State>();
    state->replies = {Reply(401, {{"WWW-Authenticate", "Negotiate"}}),
        Reply(200, {{"WWW-Authenticate", "Negotiate c2VydmVy"}, {"Set-Cookie", "SAP_SESSIONID_TST_001=live; Path=/"}}),
        Reply(429), Reply(cleanup_fails ? 503 : 200), Reply(200)};
    auto session = Session(state);
    const auto initial = session->Get("/sap/bc/adt/discovery");
    REQUIRE(initial.IsOk());
    CHECK(initial.Value().status_code == 429);
    CHECK(session->RecoverForNextOperation() == !cleanup_fails);
    REQUIRE(state->requests.size() == 4);
    CHECK(state->requests.back().path == "/sap/public/bc/icf/logoff");
    CHECK(Header(state->requests.back(), "Cookie").find("SAP_SESSIONID_TST_001=live") != std::string::npos);
    CHECK(state->contexts == 1);
    if (cleanup_fails) {
        CHECK(session->Get("/sap/bc/adt/discovery").IsErr());
        CHECK(state->requests.size() == 4);
    }
}

TEST_CASE("Rejected Negotiate success retains only a TLS-bound cleanup capability", "[adt][negotiate-session]") {
    auto failed_cleanup = Reply(503);
    SECTION("logoff unavailable") {}
    SECTION("logoff TLS binding changed") {
        failed_cleanup = Reply(200);
        failed_cleanup.tls_server_end_point = std::string(32, 'x');
    }
    auto state = std::make_shared<State>();
    state->replies = {Reply(401, {{"WWW-Authenticate", "Negotiate"}}),
        Reply(200, {{"Set-Cookie", "SAP_SESSIONID_TST_001=rejected; Path=/"}}), failed_cleanup, Reply(200)};
    auto session = Session(state);
    const auto rejected = session->Get("/sap/bc/adt/discovery");
    REQUIRE(rejected.IsErr());
    CHECK(rejected.Error().message.find("final token") != std::string::npos);
    CHECK(state->requests.size() == 2);
    CHECK(session->Get("/sap/bc/adt/discovery").IsErr());
    CHECK(state->requests.size() == 2);
    CHECK_FALSE(session->RecoverForNextOperation());
    REQUIRE(state->requests.size() == 3);
    CHECK(session->Get("/sap/bc/adt/discovery").IsErr());
    CHECK(state->requests.size() == 3);
    session.reset(); // Retry failed cleanup, without another Kerberos handshake.
    REQUIRE(state->requests.size() == 4);
    for (std::size_t i = 2; i < state->requests.size(); ++i) {
        const auto& cleanup = state->requests[i];
        CHECK(cleanup.method == "GET");
        CHECK(cleanup.path == "/sap/public/bc/icf/logoff");
        CHECK(cleanup.require_tls_channel_binding);
        CHECK(cleanup.expected_tls_server_end_point == std::string(32, 'b'));
        CHECK(Header(cleanup, "Authorization").empty());
        CHECK(Header(cleanup, "Cookie").find("SAP_SESSIONID_TST_001=rejected") != std::string::npos);
    }
    CHECK(state->contexts == 1);
}

TEST_CASE("Negotiate blocks conflicting authentication before network access", "[adt][negotiate-session]") {
    auto state = std::make_shared<State>();
    AdtSessionOptions options;
    options.kerberos_principal = KerberosServicePrincipal::Create("HTTP/sap.test@TEST").Value();
    bool https = true;
    SECTION("HTTP") { https = false; }
    SECTION("unverified TLS") { options.disable_tls_verify = true; }
    SECTION("PEM identity") { options.client_certificate_path = "certificate.pem"; }
    SECTION("PEM key") { options.client_key_path = "key.pem"; }
    SECTION("native identity") { options.windows_certificate_thumbprint = "thumbprint"; }
    AdtSession session("sap.test", 443, https, "user", "secret", SapClient::Create("001").Value(), options,
        std::make_shared<Factory>(state), std::make_shared<ContextFactory>(state));
    CHECK(session.Get("/sap/bc/adt/discovery").IsErr());
    CHECK(state->credentials.empty());
    CHECK(state->requests.empty());
}

TEST_CASE("Negotiate refuses other challenge mechanisms and explicit Authorization", "[adt][negotiate-session]") {
    auto state = std::make_shared<State>();
    HttpHeaders headers;
    SECTION("Basic") { state->replies = {Reply(401, {{"WWW-Authenticate", "Basic realm=SAP"}})}; }
    SECTION("NTLM") { state->replies = {Reply(401, {{"WWW-Authenticate", "NTLM"}})}; }
    SECTION("caller credential") { headers["Authorization"] = "Basic must-not-send"; }
    auto session = Session(state);
    CHECK(session->Get("/sap/bc/adt/discovery", headers).IsErr());
    CHECK(state->contexts == 0);
    for (const auto& request : state->requests) {
        CHECK(Header(request, "Authorization").empty());
        CHECK(request.path != "/sap/bc/adt/discovery");
    }
}


TEST_CASE("Negotiate does not export or import process-bound sessions", "[adt][negotiate-session]") {
    auto state = std::make_shared<State>();
    auto session = Session(state);
    const auto path = std::filesystem::temp_directory_path() /
        ("erpl-negotiate-session-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".json");
    const auto saved = session->SaveSession(path.string());
    CHECK(saved.IsErr());
    CHECK_FALSE(std::filesystem::exists(path));
    const auto loaded = session->LoadSession(path.string());
    CHECK(loaded.IsErr());
    if (loaded.IsErr()) CHECK(loaded.Error().message.find("Negotiate") != std::string::npos);
    std::filesystem::remove(path);
}

TEST_CASE("Negotiate retries transient cleanup after leaving stateful mode before recovering", "[adt][negotiate-session]") {
    auto state = std::make_shared<State>();
    state->replies = {Reply(401, {{"WWW-Authenticate", "Negotiate"}}),
        Reply(200, {{"WWW-Authenticate", "Negotiate c2VydmVy"}, {"Set-Cookie", "SAP_SESSIONID_TST_001=live; Path=/"}}),
        Reply(200, {{"Set-Cookie", "sap-contextid=locked; Path=/"}}), Reply(401), Reply(503), Reply(200),
        Reply(401, {{"WWW-Authenticate", "Negotiate"}}), Reply(200, {{"WWW-Authenticate", "Negotiate c2VydmVy"}}), Reply(200)};
    auto session = Session(state);
    session->SetStateful(true);
    REQUIRE(session->Get("/sap/bc/adt/locked-resource").IsOk());
    CHECK(session->Get("/sap/bc/adt/locked-resource").IsErr());
    session->SetStateful(false);
    REQUIRE(state->requests.size() == 5);
    CHECK(state->requests.back().path == "/sap/public/bc/icf/logoff");
    REQUIRE(session->RecoverForNextOperation());
    REQUIRE(state->requests.size() == 6);
    CHECK(state->requests.back().path == "/sap/public/bc/icf/logoff");
    CHECK(Header(state->requests.back(), "Cookie").find("sap-contextid=locked") != std::string::npos);
    REQUIRE(session->Get("/sap/bc/adt/discovery").IsOk());
    CHECK(state->contexts == 2);
    CHECK(Header(state->requests[6], "Cookie").find("sap-contextid") == std::string::npos);
}

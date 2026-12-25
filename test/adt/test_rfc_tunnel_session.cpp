#include <erpl_adt/adt/rfc_tunnel_session.hpp>
#include <erpl_adt/adt/capabilities.hpp>
#include <catch2/catch_test_macros.hpp>
#include <deque>

using namespace erpl_adt;
namespace {
struct Request { std::string method; std::string path; std::string body; HttpHeaders headers; };
struct State {
    std::vector<std::optional<std::chrono::seconds>> read_timeouts;
    std::vector<Request> requests;
    int closes = 0;
    int connections = 0;
    bool unavailable = false;
    std::string user = "SNC_MAPPED_USER";
    std::optional<std::string> reconnected_user;
};
class Client final : public IRfcTunnelClient {
public:
    explicit Client(State& state) : state_(state) {}
    std::deque<Result<HttpResponse, Error>> responses;
    Result<void, Error> EnsureConnected() override {
        ++state_.connections;
        if (state_.unavailable) {
            Error error; error.category = ErrorCategory::Connection; error.message = "offline";
            return Result<void, Error>::Err(error);
        }
        if (state_.reconnected_user) {
            state_.user = *state_.reconnected_user;
            state_.reconnected_user.reset();
        }
        return Result<void, Error>::Ok();
    }
    Result<HttpResponse, Error> Execute(std::string_view method, std::string_view path,
        std::string_view body, const HttpHeaders& headers) override {
        const auto connected = EnsureConnected();
        if (connected.IsErr()) return Result<HttpResponse, Error>::Err(connected.Error());
        state_.requests.push_back({std::string(method), std::string(path), std::string(body), headers});
        if (responses.empty()) return Result<HttpResponse, Error>::Ok(HttpResponse{200, {}, "ok"});
        auto response = std::move(responses.front()); responses.pop_front(); return response;
    }
    std::string AuthenticatedUser() const override { return state_.user; }
    void Close() override { ++state_.closes; }
    void SetReadTimeout(std::optional<std::chrono::seconds> timeout) override {
        state_.read_timeouts.push_back(timeout);
    }
private:
    State& state_;
};
}
TEST_CASE("RFC tunnel forwards HTTP semantics and binary bodies", "[rfc][session]") {
    State state;
    RfcTunnelSession session(std::make_unique<Client>(state));
    REQUIRE(session.LogonUserName() == "SNC_MAPPED_USER");
    const std::string bytes("\0\xff\xc3\xa4", 4);
    const auto response = session.Put("/sap/bc/adt/test?version=inactive", bytes,
        "application/octet-stream", {{"Accept", "application/test"}});
    REQUIRE(response.IsOk());
    REQUIRE(state.requests.size() == 1);
    CHECK(state.requests[0].method == "PUT");
    CHECK(state.requests[0].path == "/sap/bc/adt/test?version=inactive");
    CHECK(state.requests[0].body == bytes);
    CHECK(state.requests[0].headers.at("Content-Type") == "application/octet-stream");
    CHECK(state.requests[0].headers.at("Accept") == "application/test");
}
TEST_CASE("RFC tunnel discovery needs Accept but no ICF CSRF preflight", "[rfc][session]") {
    State state;
    RfcTunnelSession session(std::make_unique<Client>(state));
    const auto token = session.FetchCsrfToken();
    REQUIRE(token.IsOk());
    CHECK(token.Value().empty());
    CHECK(state.requests.empty());
    REQUIRE(session.Get("/sap/bc/adt/discovery").IsOk());
    REQUIRE(state.requests.size() == 1);
    CHECK(state.requests[0].headers.at("Accept") == "*/*");
}
TEST_CASE("RFC tunnel never replays uncertain mutations", "[rfc][session]") {
    State state;
    auto client = std::make_unique<Client>(state);
    Error error; error.category = ErrorCategory::Connection; error.message = "connection lost";
    client->responses.push_back(Result<HttpResponse, Error>::Err(error));
    RfcTunnelSession session(std::move(client));
    REQUIRE(session.Post("/sap/bc/adt/test", "data", "text/plain").IsErr());
    REQUIRE(session.Post("/sap/bc/adt/test", "data", "text/plain").IsErr());
    CHECK(state.requests.size() == 1);
}
TEST_CASE("RFC tunnel releases ABAP context at stateful boundary and destruction", "[rfc][session]") {
    State state;
    {
        RfcTunnelSession session(std::make_unique<Client>(state));
        session.SetStateful(true);
        CHECK(session.IsStateful());
        REQUIRE(session.Get("/sap/bc/adt/test").IsOk());
        session.SetStateful(false);
        CHECK_FALSE(session.IsStateful());
        CHECK(state.closes == 1);
    }
    CHECK(state.closes == 2);
}
TEST_CASE("RFC tunnel polls async completion preserving final body", "[rfc][session]") {
    State state;
    auto client = std::make_unique<Client>(state);
    client->responses.push_back(Result<HttpResponse, Error>::Ok(HttpResponse{202, {}, "pending"}));
    client->responses.push_back(Result<HttpResponse, Error>::Ok(HttpResponse{200, {}, "finished"}));
    RfcTunnelSession session(std::move(client), std::chrono::seconds{0});
    const auto result = session.PollUntilComplete("/sap/bc/adt/tasks/1", std::chrono::seconds{2});
    REQUIRE(result.IsOk());
    CHECK(result.Value().status == PollStatus::Completed);
    CHECK(result.Value().body == "finished");
    CHECK(state.requests.size() == 2);
}
TEST_CASE("RFC tunnel preserves server errors without authentication retries", "[rfc][session]") {
    State state;
    auto client = std::make_unique<Client>(state);
    client->responses.push_back(Result<HttpResponse, Error>::Ok(HttpResponse{403,
        {{"Content-Type", "application/xml"}}, "permission denied"}));
    RfcTunnelSession session(std::move(client));
    const auto response = session.Post("/sap/bc/adt/test", "mutation", "text/plain");
    REQUIRE(response.IsOk());
    CHECK(response.Value().status_code == 403);
    CHECK(response.Value().body == "permission denied");
    CHECK(state.requests.size() == 1);
    REQUIRE(session.Get("/sap/bc/adt/test").IsOk());
    CHECK(state.requests.size() == 2);
}
TEST_CASE("RFC tunnel refuses external polling URLs", "[rfc][session]") {
    State state;
    RfcTunnelSession session(std::make_unique<Client>(state));
    REQUIRE(session.Get("https://another-system/sap/bc/adt/test").IsErr());
    REQUIRE(session.Get("//another-system/sap/bc/adt/test").IsErr());
    CHECK(state.requests.empty());
}
TEST_CASE("RFC tunnel polling stops at the deadline", "[rfc][session]") {
    State state;
    auto client = std::make_unique<Client>(state);
    client->responses.push_back(Result<HttpResponse, Error>::Ok(HttpResponse{202, {}, "pending"}));
    RfcTunnelSession session(std::move(client));
    const auto result = session.PollUntilComplete("/sap/bc/adt/tasks/1", std::chrono::seconds{0});
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::Timeout);
    CHECK(state.requests.size() == 1);
}
#ifndef ERPL_ADT_WITH_RFC
TEST_CASE("RFC tunnel unavailable builds fail without falling back to HTTP", "[rfc][session]") {
    const auto result = CreateRfcTunnelClient({{"ashost", "localhost"}});
    REQUIRE(result.IsErr());
    CHECK(result.Error().message.find("ERPL_ADT_WITH_RFC") != std::string::npos);
}
#endif
TEST_CASE("RFC tunnel recovers only between independent operations", "[rfc][session]") {
    State state;
    auto client = std::make_unique<Client>(state);
    Error error; error.category = ErrorCategory::Connection; error.message = "connection lost";
    client->responses.push_back(Result<HttpResponse, Error>::Err(error));
    RfcTunnelSession session(std::move(client));
    session.SetStateful(true);
    REQUIRE(session.Post("/sap/bc/adt/test", "mutation", "text/plain").IsErr());
    REQUIRE(session.Get("/sap/bc/adt/test").IsErr());
    CHECK(state.requests.size() == 1);
    session.RecoverForNextOperation();
    REQUIRE(session.Get("/sap/bc/adt/discovery").IsOk());
    CHECK(state.requests.size() == 2);
    CHECK(state.closes == 1);
    CHECK_FALSE(session.IsStateful());
}
TEST_CASE("RFC tunnel independent healthy operations retain explicit locks", "[rfc][session]") {
    State state;
    RfcTunnelSession session(std::make_unique<Client>(state));
    session.SetStateful(true);
    REQUIRE(session.Post("/sap/bc/adt/test?_action=LOCK", "", "application/xml").IsOk());
    session.RecoverForNextOperation();
    CHECK(session.IsStateful());
    CHECK(state.closes == 0);
}

TEST_CASE("RFC reconnect checks the authenticated identity before sending mutations", "[rfc][session][review]") {
    State state;
    RfcTunnelSession session(std::make_unique<Client>(state));
    session.SetStateful(true);
    REQUIRE(session.Get("/sap/bc/adt/discovery").IsOk());
    session.SetStateful(false);
    SECTION("changed user") { state.reconnected_user = "DIFFERENT_USER"; }
    SECTION("missing user") { state.reconnected_user = ""; }
    const auto changed = session.Post("/sap/bc/adt/test", "mutation", "text/plain");
    REQUIRE(changed.IsErr());
    CHECK(changed.Error().category == ErrorCategory::Authentication);
    CHECK(state.requests.size() == 1);
    CHECK(session.LogonUserName() == "SNC_MAPPED_USER");
    CHECK(session.Get("/sap/bc/adt/test").IsErr());
    CHECK(state.requests.size() == 1);
}

TEST_CASE("RFC reconnect permits the same authenticated identity", "[rfc][session][review]") {
    State state;
    RfcTunnelSession session(std::make_unique<Client>(state));
    session.SetStateful(true);
    REQUIRE(session.Get("/sap/bc/adt/discovery").IsOk());
    session.SetStateful(false);
    state.reconnected_user = "SNC_MAPPED_USER";
    REQUIRE(session.Post("/sap/bc/adt/test", "mutation", "text/plain").IsOk());
    CHECK(state.requests.size() == 2);
}

TEST_CASE("RFC polling preserves failed operation results like HTTP", "[rfc][session][review]") {
    State state;
    auto client = std::make_unique<Client>(state);
    client->responses.push_back(Result<HttpResponse, Error>::Ok(HttpResponse{500, {}, "activation failed"}));
    RfcTunnelSession session(std::move(client));
    const auto result = session.PollUntilComplete("/sap/bc/adt/task/1", std::chrono::seconds{1});
    REQUIRE(result.IsOk());
    CHECK(result.Value().status == PollStatus::Failed);
    CHECK(result.Value().body == "activation failed");
    CHECK(state.requests.size() == 1);
}

TEST_CASE("RFC rejects control characters in resource paths before dispatch", "[rfc][session][review]") {
    State state;
    RfcTunnelSession session(std::make_unique<Client>(state));
    CHECK(session.Get("/sap/bc/adt/test\r\nInjected: header").IsErr());
    const std::string nul_path("/sap/bc/adt/test\0ignored", 24);
    CHECK(session.Get(nul_path).IsErr());
    CHECK(state.requests.empty());
}

TEST_CASE("RFC lazy identity failure prevents mutations and recovers between calls", "[rfc][session][review]") {
    State state;
    state.user.clear();
    state.unavailable = true;
    RfcTunnelSession session(std::make_unique<Client>(state));
    CHECK(state.connections == 0);
    CHECK(session.LogonUserName().empty());
    state.unavailable = false;
    state.reconnected_user = "SNC_MAPPED_USER";
    REQUIRE(session.Put("/sap/bc/adt/test", "mutation", "text/plain").IsErr());
    CHECK(state.requests.empty());
    session.RecoverForNextOperation();
    REQUIRE(session.Put("/sap/bc/adt/test", "mutation", "text/plain").IsOk());
    CHECK(session.LogonUserName() == "SNC_MAPPED_USER");
    CHECK(state.requests.size() == 1);
    state.reconnected_user = "OTHER_USER";
    REQUIRE(session.Put("/sap/bc/adt/test", "mutation", "text/plain").IsErr());
    CHECK(state.requests.size() == 1);
}

TEST_CASE("RFC expected identity is checked on lazy first connect", "[rfc][session][review]") {
    State state;
    state.user.clear();
    state.reconnected_user = "OTHER_USER";
    RfcTunnelSession session(std::make_unique<Client>(state), std::chrono::seconds{2}, "EXPECTED_USER");
    CHECK(state.connections == 0);
    const auto result = session.Post("/sap/bc/adt/test", "mutation", "text/plain");
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::Authentication);
    CHECK(result.Error().ExitCode() == 1);
    CHECK(state.requests.empty());
}

TEST_CASE("Capability diagnostics stop after terminal RFC errors", "[rfc][session][capabilities]") {
    State state;
    auto client = std::make_unique<Client>(state);
    auto& responses = client->responses;
    RfcTunnelSession session(std::move(client));
    REQUIRE(session.Get("/sap/bc/adt/discovery").IsOk());
    size_t expected_requests = 1;
    auto expected_status = CapabilityStatus::Unknown;
    SECTION("execute loses the connection") {
        Error error;
        error.category = ErrorCategory::Connection;
        error.message = "connection lost";
        responses.push_back(Result<HttpResponse, Error>::Err(error));
        expected_requests = 2;
    }
    SECTION("connection cannot be reestablished") { state.unavailable = true; }
    SECTION("authenticated identity changes") { state.reconnected_user = "ANOTHER_USER"; }
    SECTION("client returns a session limit error") {
        auto error = Error::FromHttpStatus("Execute", "/sap/bc/adt/test", 429);
        responses.push_back(Result<HttpResponse, Error>::Err(error));
        expected_requests = 2;
        expected_status = CapabilityStatus::Unavailable;
    }
    const auto evidence = ProbeCapabilities(session, "<unused/>");
    REQUIRE(evidence.size() == 3);
    CHECK(evidence[0].status == expected_status);
    for (size_t i = 1; i < evidence.size(); ++i) {
        CHECK(evidence[i].status == CapabilityStatus::Unknown);
        CHECK_FALSE(evidence[i].http_status.has_value());
        CHECK(evidence[i].detail.find("no probe was sent") != std::string::npos);
    }
    CHECK(state.requests.size() == expected_requests);
    const auto latched = session.Get("/sap/bc/adt/test");
    REQUIRE(latched.IsErr());
    CHECK(latched.Error().IsSessionFailure());
}

TEST_CASE("RFC tunnel passes a request time limit to the connection", "[rfc][session]") {
    State state;
    RfcTunnelSession session(std::make_unique<Client>(state));
    session.SetReadTimeout(std::chrono::seconds(120));
    session.SetReadTimeout(std::nullopt);
    REQUIRE(state.read_timeouts.size() == 2);
    CHECK(state.read_timeouts[0] == std::chrono::seconds(120));
    CHECK_FALSE(state.read_timeouts[1].has_value());
}

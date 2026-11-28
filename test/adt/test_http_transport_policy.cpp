#include <catch2/catch_test_macros.hpp>
#include <erpl_adt/adt/adt_session.hpp>
#include <erpl_adt/adt/i_http_transport.hpp>

#include <deque>
#include <memory>
#include <string>
#include <vector>

using namespace erpl_adt;

namespace {
using detail::TransportRequest;
using detail::TransportResponse;
struct TransportState {
    std::string identity;
    std::vector<TransportRequest> requests;
    std::deque<TransportResponse> responses;
};
class RecordingTransport final : public detail::IHttpTransport {
public:
    explicit RecordingTransport(std::shared_ptr<TransportState> state) : state_(std::move(state)) {}
    Result<TransportResponse, Error> Send(const TransportRequest& request) override {
        state_->requests.push_back(request);
        if (state_->responses.empty()) {
            Error error;
            error.category = ErrorCategory::Connection;
            error.message = "Unexpected transport request";
            return Result<TransportResponse, Error>::Err(std::move(error));
        }
        auto response = std::move(state_->responses.front());
        state_->responses.pop_front();
        return Result<TransportResponse, Error>::Ok(std::move(response));
    }
    std::string CertificateIdentity() const override { return state_->identity; }
private:
    std::shared_ptr<TransportState> state_;
};
struct FactoryState {
    std::deque<std::shared_ptr<TransportState>> transports;
    std::vector<AdtSessionOptions> options;
};
class RecordingFactory final : public detail::IHttpTransportFactory {
public:
    explicit RecordingFactory(std::shared_ptr<FactoryState> state) : state_(std::move(state)) {}
    Result<std::unique_ptr<detail::IHttpTransport>, Error> Create(
            const std::string&, uint16_t, bool, const std::string&, const std::string&,
            const AdtSessionOptions& options) const override {
        using Outcome = Result<std::unique_ptr<detail::IHttpTransport>, Error>;
        state_->options.push_back(options);
        if (state_->transports.empty()) {
            Error error;
            error.category = ErrorCategory::Authentication;
            error.message = "No validated replacement identity";
            return Outcome::Err(std::move(error));
        }
        auto next = state_->transports.front();
        state_->transports.pop_front();
        if (!next) {
            Error error;
            error.category = ErrorCategory::Authentication;
            error.message = "Transient PEM certificate/key mismatch";
            return Outcome::Err(std::move(error));
        }
        return Outcome::Ok(std::make_unique<RecordingTransport>(std::move(next)));
    }
private:
    std::shared_ptr<FactoryState> state_;
};
TransportResponse Reply(int status, detail::TransportHeaders headers = {}, std::string body = {}) {
    TransportResponse response;
    response.status = status;
    response.headers = std::move(headers);
    response.body = std::move(body);
    return response;
}
std::string Header(const TransportRequest& request, const std::string& name) {
    for (const auto& header : request.headers) if (header.first == name) return header.second;
    return {};
}
}

TEST_CASE("Injected HTTP transports share CSRF cookies binary bodies and origin confinement", "[adt][session][transport-policy]") {
    auto transport = std::make_shared<TransportState>();
    transport->responses = {
        Reply(200, {{"x-csrf-token", "first"}, {"Set-Cookie", "SAP_SESSIONID_TST_001=logon; Path=/"},
                    {"Set-Cookie", "route=one; Path=/"}}),
        Reply(403), Reply(200, {{"x-csrf-token", "second"}}), Reply(200), Reply(200)};
    auto state = std::make_shared<FactoryState>();
    state->transports.push_back(transport);
    auto factory = std::make_shared<RecordingFactory>(state);
    {
        AdtSession session("sap.example.test", 443, true, "USER", "PASSWORD",
                           SapClient::Create("001").Value(), {}, factory);
        const std::string body("a\0b", 3);
        const auto written = session.Post("https://SAP.EXAMPLE.TEST/sap/bc/adt/resource", body, "application/octet-stream");
        REQUIRE(written.IsOk());
        REQUIRE(transport->requests.size() == 4);
        CHECK(transport->requests[1].path == "/sap/bc/adt/resource");
        CHECK(transport->requests[1].body == body);
        CHECK(Header(transport->requests[1], "Content-Type") == "application/octet-stream");
        CHECK(Header(transport->requests[1], "sap-client") == "001");
        CHECK(Header(transport->requests[1], "Accept-Language") == "en");
        CHECK(Header(transport->requests[1], "Cookie").find("SAP_SESSIONID_TST_001=logon") != std::string::npos);
        CHECK(Header(transport->requests[1], "Cookie").find("route=one") != std::string::npos);
        CHECK(Header(transport->requests[1], "x-csrf-token") == "first");
        CHECK(Header(transport->requests[3], "x-csrf-token") == "second");
        const auto outside = session.Get("https://other.example.test/sap/bc/adt/resource");
        REQUIRE(outside.IsErr());
        CHECK(outside.Error().category == ErrorCategory::Authentication);
        CHECK(transport->requests.size() == 4);
    }
    REQUIRE(transport->requests.size() == 5);
    CHECK(transport->requests.back().path == "/sap/public/bc/icf/logoff");
}

TEST_CASE("HTTP origins normalize host case and default ports without trusting userinfo",
          "[adt][session][origin][transport-policy]") {
    bool https = false;
    uint16_t port = 8123;
    std::string address;
    SECTION("case normalization with explicit port") {
        address = "HTTP://SAP.EXAMPLE.TEST:8123/poll?state=1";
    }
    SECTION("implicit HTTP default port") {
        port = 80;
        address = "http://SAP.EXAMPLE.TEST/poll?state=1";
    }
    SECTION("implicit HTTPS default port") {
        https = true;
        port = 443;
        address = "HTTPS://SAP.EXAMPLE.TEST/poll?state=1";
    }
    auto transport = std::make_shared<TransportState>();
    transport->responses = {Reply(200, {}, "same origin")};
    auto state = std::make_shared<FactoryState>();
    state->transports.push_back(transport);
    auto factory = std::make_shared<RecordingFactory>(state);
    AdtSession session("sap.example.test", port, https, "", "",
                       SapClient::Create("001").Value(), {}, factory);
    const auto response = session.Get(address);
    REQUIRE(response.IsOk());
    CHECK(response.Value().body == "same origin");
    REQUIRE(transport->requests.size() == 1);
    CHECK(transport->requests.front().path == "/poll?state=1");

    const std::string scheme = https ? "https://" : "http://";
    const std::vector<std::string> rejected = {
        scheme + "sap.example.test@elsewhere.invalid/poll",
        scheme + "sap.example.test.evil.invalid/poll",
        scheme + "sap.example.test:999999/poll",
        scheme + "sap.example.test:1/poll",
        "//elsewhere.invalid/poll",
        std::string(https ? "http://" : "https://") + "sap.example.test/poll"};
    for (const auto& location : rejected) {
        INFO(location);
        CHECK(session.Get(location).IsErr());
        CHECK(transport->requests.size() == 1);
    }
}

TEST_CASE("PEM renewal reuses the injected factory and retires old identity before new requests", "[adt][session][transport-policy]") {
    auto old_transport = std::make_shared<TransportState>();
    old_transport->identity = "validated-old-fingerprint";
    old_transport->responses = {Reply(200, {{"Set-Cookie", "SAP_SESSIONID_TST_001=old; Path=/"}}), Reply(200)};
    auto new_transport = std::make_shared<TransportState>();
    new_transport->identity = "validated-new-fingerprint";
    new_transport->responses = {Reply(200)};
    auto state = std::make_shared<FactoryState>();
    state->transports = {old_transport, new_transport};
    auto factory = std::make_shared<RecordingFactory>(state);
    AdtSessionOptions options;
    options.client_certificate_path = "provider-certificate.pem";
    options.client_key_path = "provider-key.pem";
    AdtSession session("sap.example.test", 443, true, "", "",
                       SapClient::Create("001").Value(), options, factory);
    REQUIRE(session.Get("/sap/bc/adt/discovery").IsOk());
    REQUIRE(session.RecoverForNextOperation());
    REQUIRE(state->options.size() == 2);
    CHECK(state->options[1].client_certificate_path == options.client_certificate_path);
    REQUIRE(old_transport->requests.size() == 2);
    CHECK(old_transport->requests.back().path == "/sap/public/bc/icf/logoff");
    CHECK(Header(old_transport->requests.back(), "Cookie").find("=old") != std::string::npos);
    REQUIRE(session.Get("/sap/bc/adt/discovery").IsOk());
    REQUIRE(new_transport->requests.size() == 1);
    CHECK(Header(new_transport->requests.front(), "Cookie").empty());
}

TEST_CASE("Transient PEM refresh failure preserves an unchanged live context", "[adt][session][refresh-retry]") {
    auto original = std::make_shared<TransportState>();
    original->identity = "same-certificate";
    original->responses = {Reply(200, {{"Set-Cookie", "SAP_SESSIONID_TST_001=owned; Path=/"},
                                      {"Set-Cookie", "sap-contextid=locked; Path=/"}}), Reply(200), Reply(200)};
    auto restored = std::make_shared<TransportState>();
    restored->identity = original->identity;
    auto state = std::make_shared<FactoryState>();
    state->transports = {original, nullptr, restored};
    auto factory = std::make_shared<RecordingFactory>(state);
    AdtSessionOptions options;
    options.client_certificate_path = "certificate.pem";
    options.client_key_path = "key.pem";
    {
        AdtSession session("sap.example.test", 443, true, "", "", SapClient::Create("001").Value(), options, factory);
        session.SetStateful(true);
        REQUIRE(session.Get("/locked").IsOk());
        CHECK(session.RecoverForNextOperation());
        CHECK(session.Get("/write-preflight").IsErr());
        CHECK(original->requests.size() == 1);
        CHECK(session.RecoverForNextOperation());
        CHECK(session.IsStateful());
        REQUIRE(session.Get("/still-locked").IsOk());
        REQUIRE(original->requests.size() == 2);
        CHECK(original->requests.back().path == "/still-locked");
        CHECK(Header(original->requests.back(), "Cookie").find("owned") != std::string::npos);
        CHECK(Header(original->requests.back(), "Cookie").find("locked") != std::string::npos);
        CHECK(restored->requests.empty());
    }
    REQUIRE(original->requests.size() == 3);
    CHECK(original->requests.back().path == "/sap/public/bc/icf/logoff");
}

#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/config/deferred_credential_session.hpp>
#include <erpl_adt/config/session_factory.hpp>

#include "../mocks/mock_adt_session.hpp"

#include <chrono>
#include <memory>
#include <optional>
#include <string>

using namespace erpl_adt;
using erpl_adt::testing::MockAdtSession;

namespace {
Error MissingVariable() {
    Error error;
    error.category = ErrorCategory::Validation;
    error.message = "Password environment variable is not set: ADT_PASSWORD";
    return error;
}
} // namespace

TEST_CASE("DeferredCredentialSession: a missing credential is the error of each request", "[config][deferred]") {
    int attempts = 0;
    DeferredCredentialSession session([&attempts]() {
        ++attempts;
        return Result<std::unique_ptr<IAdtSession>, Error>::Err(MissingCredentialError(MissingVariable()));
    }, "DEVELOPER");

    auto first = session.Get("/sap/bc/adt/discovery", {});
    REQUIRE(first.IsErr());
    CHECK(first.Error().category == ErrorCategory::Authentication);
    CHECK(first.Error().message.find("ADT_PASSWORD") != std::string::npos);
    REQUIRE(first.Error().hint.has_value());
    CHECK(first.Error().hint->find("setup mcp --named-profile") != std::string::npos);

    auto second = session.Post("/x", "", "text/plain", {});
    REQUIRE(second.IsErr());
    CHECK(attempts == 2);  // tried again, so an unlocked store is picked up
    CHECK(session.LogonUserName() == "DEVELOPER");  // BW log filters need it before any request
    CHECK(session.FetchCsrfToken().IsErr());
    CHECK(session.PollUntilComplete("/x", std::chrono::seconds(1)).IsErr());
    CHECK(session.LoadSession("unused").IsErr());
    CHECK_FALSE(session.RecoverForNextOperation());
    CHECK(session.SaveSession("unused").IsErr());
}

TEST_CASE("DeferredCredentialSession: once resolved, requests go to the real session", "[config][deferred]") {
    bool available = false;
    MockAdtSession* created = nullptr;
    int attempts = 0;
    DeferredCredentialSession session([&]() -> Result<std::unique_ptr<IAdtSession>, Error> {
        ++attempts;
        if (!available) return Result<std::unique_ptr<IAdtSession>, Error>::Err(MissingVariable());
        auto mock = std::make_unique<MockAdtSession>();
        mock->EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<ok/>"}));
        mock->EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<again/>"}));
        mock->SetLogonUserName("FROM_SAP");
        created = mock.get();
        return Result<std::unique_ptr<IAdtSession>, Error>::Ok(std::move(mock));
    }, "DEVELOPER");

    session.SetStateful(true);
    REQUIRE(session.Get("/a", {}).IsErr());
    CHECK(session.IsStateful());

    available = true;
    auto response = session.Get("/a", {});
    REQUIRE(response.IsOk());
    CHECK(response.Value().body == "<ok/>");
    REQUIRE(created != nullptr);
    CHECK(created->IsStateful());  // the stateful request made before is applied
    CHECK(created->GetCallCount() == 1);
    CHECK(session.LogonUserName() == "FROM_SAP");
    session.SetStateful(false);
    CHECK_FALSE(created->IsStateful());
    REQUIRE(session.Get("/b", {}).IsOk());
    CHECK(attempts == 2);  // created once, then reused
}

TEST_CASE("MissingCredentialError: the hint follows the cause", "[config][deferred]") {
    Error locked;
    locked.message = "Native credential locked; unlock the OS credential store.";
    REQUIRE(ClassifyCredentialGap(locked) == CredentialGap::StoreLocked);
    const auto unlocked_hint = MissingCredentialError(locked).hint.value_or("");
    CHECK(unlocked_hint.find("no restart") != std::string::npos);
    CHECK(unlocked_hint.find("--named-profile") == std::string::npos);

    Error unavailable;
    unavailable.message =
        "Native credential storage is unavailable; check the OS credential store or supply explicit credentials.";
    REQUIRE(ClassifyCredentialGap(unavailable) == CredentialGap::StoreUnavailable);
    CHECK(MissingCredentialError(unavailable).hint.value_or("").find("DBUS_SESSION_BUS_ADDRESS") != std::string::npos);

    REQUIRE(ClassifyCredentialGap(MissingVariable()) == CredentialGap::VariableNotSet);
    Error mismatch;
    mismatch.message = "Named profile credentials cannot be reused after changing the destination or identity; "
                       "supply an explicit matching credential source.";
    CHECK(ClassifyCredentialGap(mismatch) == CredentialGap::None);
}

TEST_CASE("DeferredCredentialSession: other failures pass unchanged", "[config][deferred]") {
    Error certificate;
    certificate.operation = "TLS";
    certificate.category = ErrorCategory::Connection;
    certificate.message = "Cannot read client certificate";
    DeferredCredentialSession session(
        [&]() { return Result<std::unique_ptr<IAdtSession>, Error>::Err(certificate); }, "DEVELOPER");
    auto response = session.Get("/a", {});
    REQUIRE(response.IsErr());
    CHECK(response.Error().operation == "TLS");
    CHECK(response.Error().category == ErrorCategory::Connection);
}

namespace {
ConnectionConfig Destination(const std::string& host, const std::string& user) {
    ConnectionConfig connection;
    connection.host = host;
    connection.port = 50000;
    connection.user = user;
    connection.client = SapClient::Create("001").Value();
    return connection;
}
SessionConfiguration Configured(const std::string& host, const std::string& user) {
    SessionConfiguration configuration;
    configuration.connection = Destination(host, user);
    return configuration;
}
} // namespace

TEST_CASE("PinnedSessionFactory keeps the destination the server started with", "[config][deferred]") {
    std::optional<SessionConfiguration> next;
    Error cause = MissingVariable();
    int created = 0;
    auto factory = PinnedSessionFactory(Destination("sap.example", "DEVELOPER"),
        [&]() {
            if (!next) return Result<SessionConfiguration, Error>::Err(cause);
            return Result<SessionConfiguration, Error>::Ok(*next);
        },
        [&](const SessionConfiguration&) {
            ++created;
            return Result<std::unique_ptr<IAdtSession>, Error>::Ok(std::make_unique<MockAdtSession>());
        });

    auto missing = factory();
    REQUIRE(missing.IsErr());
    CHECK(missing.Error().operation == "MCP credentials");
    CHECK(missing.Error().category == ErrorCategory::Authentication);

    cause.message = "Named profile credentials cannot be reused after changing the destination or identity; "
                    "supply an explicit matching credential source.";
    auto permanent = factory();
    REQUIRE(permanent.IsErr());
    CHECK(permanent.Error().message == cause.message);  // not dressed up as a missing credential

    next = Configured("other.example", "DEVELOPER");
    auto moved = factory();
    REQUIRE(moved.IsErr());
    CHECK(moved.Error().message.find("changed since the MCP server started") != std::string::npos);
    next = Configured("sap.example", "SOMEONE_ELSE");
    CHECK(factory().IsErr());
    CHECK(created == 0);

    next = Configured("sap.example", "DEVELOPER");
    REQUIRE(factory().IsOk());
    CHECK(created == 1);
}

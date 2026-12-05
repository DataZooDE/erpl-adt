#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/config/deferred_credential_session.hpp>

#include "../mocks/mock_adt_session.hpp"

#include <memory>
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
        return Result<std::unique_ptr<IAdtSession>, Error>::Err(MissingVariable());
    });

    auto first = session.Get("/sap/bc/adt/discovery", {});
    REQUIRE(first.IsErr());
    CHECK(first.Error().category == ErrorCategory::Authentication);
    CHECK(first.Error().message.find("ADT_PASSWORD") != std::string::npos);
    REQUIRE(first.Error().hint.has_value());
    CHECK(first.Error().hint->find("setup mcp --named-profile") != std::string::npos);

    auto second = session.Post("/x", "", "text/plain", {});
    REQUIRE(second.IsErr());
    CHECK(attempts == 2);  // tried again, so an unlocked store is picked up
    CHECK(session.LogonUserName().empty());
    CHECK_FALSE(session.RecoverForNextOperation());
    CHECK(session.SaveSession("unused").IsErr());
}

TEST_CASE("DeferredCredentialSession: once resolved, requests go to the real session", "[config][deferred]") {
    bool available = false;
    MockAdtSession* created = nullptr;
    DeferredCredentialSession session([&]() -> Result<std::unique_ptr<IAdtSession>, Error> {
        if (!available) return Result<std::unique_ptr<IAdtSession>, Error>::Err(MissingVariable());
        auto mock = std::make_unique<MockAdtSession>();
        mock->EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<ok/>"}));
        created = mock.get();
        return Result<std::unique_ptr<IAdtSession>, Error>::Ok(std::move(mock));
    });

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
}

#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/core/result.hpp>

#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <utility>

using namespace erpl_adt;

// ===========================================================================
// Compile-time copy/move semantics
//
// Result<T,E> is copy-constructible iff both T and E are copy-constructible.
// It is always move-constructible when T and E are move-constructible.
// These static_asserts document and enforce the contract.
// ===========================================================================

// Copyable T and E → Result is copyable.
static_assert(std::is_copy_constructible_v<Result<std::string, int>>,
              "Result<copyable, copyable> must be copy-constructible");
static_assert(std::is_copy_assignable_v<Result<std::string, int>>,
              "Result<copyable, copyable> must be copy-assignable");

// Move-only T → Result is NOT copyable, but IS movable.
static_assert(!std::is_copy_constructible_v<Result<std::unique_ptr<int>, std::string>>,
              "Result with move-only T must not be copy-constructible");
static_assert(!std::is_copy_assignable_v<Result<std::unique_ptr<int>, std::string>>,
              "Result with move-only T must not be copy-assignable");
static_assert(std::is_move_constructible_v<Result<std::unique_ptr<int>, std::string>>,
              "Result with move-only T must be move-constructible");
static_assert(std::is_move_assignable_v<Result<std::unique_ptr<int>, std::string>>,
              "Result with move-only T must be move-assignable");

// Result<void, E> is always copyable (no T to restrict it).
static_assert(std::is_copy_constructible_v<Result<void, std::string>>,
              "Result<void, copyable> must be copy-constructible");

// ===========================================================================
// Basic Ok / Err
// ===========================================================================

TEST_CASE("Result: Ok result holds value", "[result]") {
    auto r = Result<int, std::string>::Ok(42);
    REQUIRE(r.IsOk());
    REQUIRE_FALSE(r.IsErr());
    CHECK(static_cast<bool>(r));
    CHECK(r.Value() == 42);
}

TEST_CASE("Result: Err result holds error", "[result]") {
    auto r = Result<int, std::string>::Err("failure");
    REQUIRE(r.IsErr());
    REQUIRE_FALSE(r.IsOk());
    CHECK_FALSE(static_cast<bool>(r));
    CHECK(r.Error() == "failure");
}

// ===========================================================================
// ValueOr
// ===========================================================================

TEST_CASE("Result: ValueOr returns value on Ok", "[result]") {
    auto r = Result<int, std::string>::Ok(42);
    CHECK(r.ValueOr(0) == 42);
}

TEST_CASE("Result: ValueOr returns default on Err", "[result]") {
    auto r = Result<int, std::string>::Err("fail");
    CHECK(r.ValueOr(99) == 99);
}

// ===========================================================================
// AndThen
// ===========================================================================

TEST_CASE("Result: AndThen chains on Ok", "[result]") {
    auto r = Result<int, std::string>::Ok(10);
    auto r2 = r.AndThen([](int v) -> Result<std::string, std::string> {
        return Result<std::string, std::string>::Ok(std::to_string(v * 2));
    });
    REQUIRE(r2.IsOk());
    CHECK(r2.Value() == "20");
}

TEST_CASE("Result: AndThen short-circuits on Err", "[result]") {
    auto r = Result<int, std::string>::Err("bad");
    bool called = false;
    auto r2 = r.AndThen([&called](int v) -> Result<std::string, std::string> {
        called = true;
        return Result<std::string, std::string>::Ok(std::to_string(v));
    });
    CHECK_FALSE(called);
    REQUIRE(r2.IsErr());
    CHECK(r2.Error() == "bad");
}

TEST_CASE("Result: AndThen chains multiple", "[result]") {
    auto r = Result<int, std::string>::Ok(5)
        .AndThen([](int v) -> Result<int, std::string> {
            return Result<int, std::string>::Ok(v + 10);
        })
        .AndThen([](int v) -> Result<int, std::string> {
            return Result<int, std::string>::Ok(v * 2);
        });
    REQUIRE(r.IsOk());
    CHECK(r.Value() == 30);
}

TEST_CASE("Result: AndThen chain stops at first Err", "[result]") {
    auto r = Result<int, std::string>::Ok(5)
        .AndThen([](int) -> Result<int, std::string> {
            return Result<int, std::string>::Err("stop here");
        })
        .AndThen([](int v) -> Result<int, std::string> {
            return Result<int, std::string>::Ok(v * 100);
        });
    REQUIRE(r.IsErr());
    CHECK(r.Error() == "stop here");
}

// ===========================================================================
// Map
// ===========================================================================

TEST_CASE("Result: Map transforms value on Ok", "[result]") {
    auto r = Result<int, std::string>::Ok(7);
    auto r2 = r.Map([](int v) { return v * 3; });
    REQUIRE(r2.IsOk());
    CHECK(r2.Value() == 21);
}

TEST_CASE("Result: Map passes through Err", "[result]") {
    auto r = Result<int, std::string>::Err("nope");
    bool called = false;
    auto r2 = r.Map([&called](int v) {
        called = true;
        return v * 3;
    });
    CHECK_FALSE(called);
    REQUIRE(r2.IsErr());
    CHECK(r2.Error() == "nope");
}

TEST_CASE("Result: Map changes type", "[result]") {
    auto r = Result<int, std::string>::Ok(42);
    auto r2 = r.Map([](int v) -> std::string { return std::to_string(v); });
    REQUIRE(r2.IsOk());
    CHECK(r2.Value() == "42");
}

// ===========================================================================
// Copy semantics
// ===========================================================================

TEST_CASE("Result: copy Ok", "[result]") {
    auto r1 = Result<std::string, int>::Ok("hello");
    auto r2 = r1;
    REQUIRE(r1.IsOk());
    REQUIRE(r2.IsOk());
    CHECK(r1.Value() == "hello");
    CHECK(r2.Value() == "hello");
}

TEST_CASE("Result: copy Err", "[result]") {
    auto r1 = Result<std::string, int>::Err(404);
    auto r2 = r1;
    REQUIRE(r1.IsErr());
    REQUIRE(r2.IsErr());
    CHECK(r1.Error() == 404);
    CHECK(r2.Error() == 404);
}

// ===========================================================================
// Move semantics
// ===========================================================================

TEST_CASE("Result: move Ok value out", "[result]") {
    auto r = Result<std::string, int>::Ok("moveable");
    auto val = std::move(r).Value();
    CHECK(val == "moveable");
}

TEST_CASE("Result: move Err value out", "[result]") {
    auto r = Result<int, std::string>::Err("moved error");
    auto err = std::move(r).Error();
    CHECK(err == "moved error");
}

TEST_CASE("Result: move construct", "[result]") {
    auto r1 = Result<std::string, int>::Ok("data");
    auto r2 = std::move(r1);
    REQUIRE(r2.IsOk());
    CHECK(r2.Value() == "data");
}

TEST_CASE("Result: move-only type in Ok", "[result]") {
    auto r = Result<std::unique_ptr<int>, std::string>::Ok(std::make_unique<int>(42));
    REQUIRE(r.IsOk());
    auto ptr = std::move(r).Value();
    REQUIRE(ptr != nullptr);
    CHECK(*ptr == 42);
}

TEST_CASE("Result: ValueOr with move-only rvalue", "[result]") {
    auto r = Result<std::string, int>::Ok("original");
    auto val = std::move(r).ValueOr("default");
    CHECK(val == "original");
}

TEST_CASE("Result: ValueOr rvalue returns default on Err", "[result]") {
    auto r = Result<std::string, int>::Err(1);
    auto val = std::move(r).ValueOr("default");
    CHECK(val == "default");
}

// ===========================================================================
// Error struct
// ===========================================================================

TEST_CASE("Error: ToString with all fields", "[error]") {
    Error e{"Clone", "/sap/bc/adt/abapgit/repos", 500, "Internal Server Error",
            "ABAP runtime error"};
    auto s = e.ToString();
    CHECK(s.find("Clone") != std::string::npos);
    CHECK(s.find("/sap/bc/adt/abapgit/repos") != std::string::npos);
    CHECK(s.find("HTTP 500") != std::string::npos);
    CHECK(s.find("Internal Server Error") != std::string::npos);
    CHECK(s.find("ABAP runtime error") != std::string::npos);
}

TEST_CASE("Error: ToString without optional fields", "[error]") {
    Error e{"Connect", "", std::nullopt, "timeout", std::nullopt};
    auto s = e.ToString();
    CHECK(s.find("Connect") != std::string::npos);
    CHECK(s.find("timeout") != std::string::npos);
    CHECK(s.find("HTTP") == std::string::npos);
    CHECK(s.find("SAP") == std::string::npos);
}

TEST_CASE("Error: equality", "[error]") {
    Error e1{"Op", "/ep", 200, "ok", std::nullopt};
    Error e2{"Op", "/ep", 200, "ok", std::nullopt};
    Error e3{"Op", "/ep", 201, "ok", std::nullopt};
    CHECK(e1 == e2);
    CHECK(e1 != e3);
}

TEST_CASE("Result with Error type", "[result][error]") {
    auto r = Result<std::string, Error>::Err(
        Error{"Fetch", "/sap/bc/adt/discovery", 401, "Unauthorized", std::nullopt});
    REQUIRE(r.IsErr());
    CHECK(r.Error().http_status == 401);
    CHECK(r.Error().operation == "Fetch");
}

// ===========================================================================
// ErrorCategory & ExitCode
// ===========================================================================

TEST_CASE("Error: default category is Internal", "[error]") {
    Error e{"Op", "", std::nullopt, "msg", std::nullopt};
    CHECK(e.category == ErrorCategory::Internal);
    CHECK(e.ExitCode() == 99);
}

TEST_CASE("Error: ExitCode mapping", "[error]") {
    CHECK(Error{"", "", std::nullopt, "", std::nullopt, ErrorCategory::Connection}.ExitCode() == 1);
    CHECK(Error{"", "", std::nullopt, "", std::nullopt, ErrorCategory::Authentication}.ExitCode() == 1);
    CHECK(Error{"", "", std::nullopt, "", std::nullopt, ErrorCategory::CsrfToken}.ExitCode() == 1);
    CHECK(Error{"", "", std::nullopt, "", std::nullopt, ErrorCategory::NotFound}.ExitCode() == 2);
    CHECK(Error{"", "", std::nullopt, "", std::nullopt, ErrorCategory::PackageError}.ExitCode() == 2);
    CHECK(Error{"", "", std::nullopt, "", std::nullopt, ErrorCategory::CloneError}.ExitCode() == 3);
    CHECK(Error{"", "", std::nullopt, "", std::nullopt, ErrorCategory::PullError}.ExitCode() == 4);
    CHECK(Error{"", "", std::nullopt, "", std::nullopt, ErrorCategory::ActivationError}.ExitCode() == 5);
    CHECK(Error{"", "", std::nullopt, "", std::nullopt, ErrorCategory::LockConflict}.ExitCode() == 6);
    CHECK(Error{"", "", std::nullopt, "", std::nullopt, ErrorCategory::TestFailure}.ExitCode() == 7);
    CHECK(Error{"", "", std::nullopt, "", std::nullopt, ErrorCategory::CheckError}.ExitCode() == 8);
    CHECK(Error{"", "", std::nullopt, "", std::nullopt, ErrorCategory::TransportError}.ExitCode() == 9);
    CHECK(Error{"", "", std::nullopt, "", std::nullopt, ErrorCategory::Timeout}.ExitCode() == 10);
    CHECK(Error{"", "", std::nullopt, "", std::nullopt, ErrorCategory::Internal}.ExitCode() == 99);
}

TEST_CASE("Error: CategoryName", "[error]") {
    CHECK(Error{"", "", std::nullopt, "", std::nullopt, ErrorCategory::Connection}.CategoryName() == "connection");
    CHECK(Error{"", "", std::nullopt, "", std::nullopt, ErrorCategory::Timeout}.CategoryName() == "timeout");
    CHECK(Error{"", "", std::nullopt, "", std::nullopt, ErrorCategory::Internal}.CategoryName() == "internal");
}

TEST_CASE("Error: ToJson contains required fields", "[error]") {
    Error e{"Clone", "/sap/bc/adt/repos", 500, "failed", "ABAP dump",
            ErrorCategory::CloneError};
    auto json = e.ToJson();
    CHECK(json.find("\"category\":\"clone\"") != std::string::npos);
    CHECK(json.find("\"operation\":\"Clone\"") != std::string::npos);
    CHECK(json.find("\"endpoint\":\"/sap/bc/adt/repos\"") != std::string::npos);
    CHECK(json.find("\"http_status\":500") != std::string::npos);
    CHECK(json.find("\"message\":\"failed\"") != std::string::npos);
    CHECK(json.find("\"sap_error\":\"ABAP dump\"") != std::string::npos);
    CHECK(json.find("\"exit_code\":3") != std::string::npos);
}

TEST_CASE("Error: ToJson without optional fields", "[error]") {
    Error e{"Connect", "", std::nullopt, "timeout", std::nullopt};
    auto json = e.ToJson();
    CHECK(json.find("\"category\":\"internal\"") != std::string::npos);
    CHECK(json.find("\"endpoint\"") == std::string::npos);
    CHECK(json.find("\"http_status\"") == std::string::npos);
    CHECK(json.find("\"sap_error\"") == std::string::npos);
}

TEST_CASE("Error: ToJson escapes special characters", "[error]") {
    Error e{
        "Op\"Quoted\"",
        "/path",
        500,
        "line1\nline2\t\"quoted\"",
        std::string("backslash\\value"),
        ErrorCategory::Internal};
    auto json = e.ToJson();
    CHECK(json.find("\\n") != std::string::npos);
    CHECK(json.find("\\t") != std::string::npos);
    CHECK(json.find("\\\"quoted\\\"") != std::string::npos);
    CHECK(json.find("backslash\\\\value") != std::string::npos);
}

TEST_CASE("Error: equality includes category", "[error]") {
    Error e1{"Op", "", std::nullopt, "msg", std::nullopt, ErrorCategory::Connection};
    Error e2{"Op", "", std::nullopt, "msg", std::nullopt, ErrorCategory::Connection};
    Error e3{"Op", "", std::nullopt, "msg", std::nullopt, ErrorCategory::Timeout};
    CHECK(e1 == e2);
    CHECK(e1 != e3);
}

// ===========================================================================
// Error::FromHttpStatus
// ===========================================================================

TEST_CASE("FromHttpStatus: 401 maps to Authentication", "[error]") {
    auto e = Error::FromHttpStatus("Search", "/endpoint", 401);
    CHECK(e.category == ErrorCategory::Authentication);
    CHECK(e.http_status.value() == 401);
    CHECK(e.operation == "Search");
    CHECK(e.endpoint == "/endpoint");
    CHECK(e.message.find("login") != std::string::npos);
}

// ---------------------------------------------------------------------------
// 403 classification.
//
// A bare 403 is the shape of a genuine CSRF token expiry. A 403 that carries a
// SAP application error is not a token problem at all, and labelling it
// "csrf_token" sent callers chasing the wrong cause — a lock conflict and an
// unactivated service both reported themselves as CSRF failures.
// ---------------------------------------------------------------------------

TEST_CASE("FromHttpStatus: bare 403 maps to CsrfToken", "[error]") {
    auto e = Error::FromHttpStatus("Op", "/ep", 403);
    CHECK(e.category == ErrorCategory::CsrfToken);
    CHECK(e.message.find("Forbidden") != std::string::npos);
}

TEST_CASE("FromHttpStatus: 403 with a SAP error is not a CSRF problem", "[error]") {
    std::string body = R"(<exc:exception><exc:message>Package $DEMO_SOI_DRAFT does not exist</exc:message></exc:exception>)";
    auto e = Error::FromHttpStatus("Lock", "/ep", 403, body);
    CHECK(e.category == ErrorCategory::Authorization);
    CHECK(e.ExitCode() == 1);
    CHECK(e.message.find("Package $DEMO_SOI_DRAFT does not exist") != std::string::npos);
    REQUIRE(e.sap_error.has_value());
    CHECK(e.sap_error.value() == "Package $DEMO_SOI_DRAFT does not exist");
}

TEST_CASE("FromHttpStatus: 403 'currently editing' is a lock conflict", "[error]") {
    std::string body = R"(<exc:exception><exc:message>User DEVELOPER is currently editing ZCL_FOO</exc:message></exc:exception>)";
    auto e = Error::FromHttpStatus("ActivateObject", "/ep", 403, body);
    CHECK(e.category == ErrorCategory::LockConflict);
    CHECK(e.ExitCode() == 6);
    CHECK(e.message.find("currently editing") != std::string::npos);
}

TEST_CASE("FromHttpStatus: 403 'locked by' is a lock conflict", "[error]") {
    std::string body = R"(<exc:exception><exc:message>Object is locked by user SMITH</exc:message></exc:exception>)";
    auto e = Error::FromHttpStatus("LockObject", "/ep", 403, body);
    CHECK(e.category == ErrorCategory::LockConflict);
    CHECK(e.ExitCode() == 6);
}

TEST_CASE("FromHttpStatus: lock phrase match is case-insensitive", "[error]") {
    std::string body = R"(<exc:exception><exc:message>USER DEVELOPER IS CURRENTLY EDITING ZCL_FOO</exc:message></exc:exception>)";
    auto e = Error::FromHttpStatus("ActivateObject", "/ep", 403, body);
    CHECK(e.category == ErrorCategory::LockConflict);
}

TEST_CASE("FromHttpStatus: 403 on a CSRF fetch is never a token problem", "[error]") {
    // We were fetching the token — there was no token to be invalid. This is
    // the shape an unactivated ICF service returns.
    auto e = Error::FromHttpStatus("FetchCsrfToken", "/sap/bw/modeling/discovery", 403);
    CHECK(e.category == ErrorCategory::Authorization);
    CHECK(e.ExitCode() == 1);
    CHECK(e.message.find("CSRF token may be invalid") == std::string::npos);
}

TEST_CASE("Authorization category serializes and maps to exit 1", "[error]") {
    Error e{"Op", "/ep", 403, "Forbidden", std::nullopt,
            ErrorCategory::Authorization};
    CHECK(e.ExitCode() == 1);
    CHECK(e.CategoryName() == "authorization");
}

TEST_CASE("FromHttpStatus: 400 includes SAP message when available", "[error]") {
    std::string body = R"(<exc:exception><exc:message>Malformed XML payload</exc:message></exc:exception>)";
    auto e = Error::FromHttpStatus("Op", "/ep", 400, body);
    CHECK(e.category == ErrorCategory::Internal);
    CHECK(e.message.find("Malformed XML payload") != std::string::npos);
}

TEST_CASE("FromHttpStatus: SAP session refusal preserves diagnosis", "[error]") {
    const std::string body =
        "<html><head><title>Service cannot be reached</title></head>"
        "<body>Session not found</body></html>";
    auto e = Error::FromHttpStatus("LockObject", "/ep", 400, body);
    CHECK(e.category == ErrorCategory::Connection);
    REQUIRE(e.sap_error.has_value());
    CHECK(e.sap_error->find("Session not found") != std::string::npos);
    CHECK(e.message.find("Service cannot be reached") != std::string::npos);
    REQUIRE(e.hint.has_value());
    CHECK(e.hint->find("SM05") != std::string::npos);
    CHECK(e.hint->find("starting") == std::string::npos);
    CHECK(e.IsSessionFailure());
}

TEST_CASE("FromHttpStatus: HTML diagnostic preserves body and excludes styling", "[error]") {
    auto e = Error::FromHttpStatus("LockObject", "/ep", 400,
        "<html><title>Service cannot be reached</title><body>"
        "<style>not a diagnosis</style><script>not a diagnosis</script>"
        "<p>400 <span>Session not found</span></p></body></html>");
    CHECK(e.IsSessionFailure());
    CHECK(e.sap_error == "Service cannot be reached: 400 Session not found");
    auto unrelated = Error::FromHttpStatus("LockObject", "/ep", 400,
        "<html><title>Service cannot be reached</title><body>"
        "<p>Dispatcher starting</p></body></html>");
    CHECK_FALSE(unrelated.IsSessionFailure());
    CHECK(unrelated.message.find("Dispatcher starting") != std::string::npos);
    CHECK(Error::FromHttpStatus("Op", "/ep", 429).IsSessionFailure());
}

TEST_CASE("FromHttpStatus: 404 maps to NotFound", "[error]") {
    auto e = Error::FromHttpStatus("Op", "/ep", 404);
    CHECK(e.category == ErrorCategory::NotFound);
    CHECK(e.message.find("Not found") != std::string::npos);
}

namespace {
std::string AdtException(const std::string& id, const std::string& no, const std::string& key,
                         const std::string& value) {
    return "<exc:exception><type id=\"ExceptionResourceNotFound\"/>"
           "<message lang=\"DE\">Ressource nicht vorhanden</message><properties>"
           "<entry key=\"T100KEY-ID\">" + id + "</entry><entry key=\"T100KEY-NO\">" + no +
           "</entry><entry key=\"" + key + "\">" + value + "</entry></properties></exc:exception>";
}
}  // namespace

// Measured on S/4 2025 (GitHub #133). The same T100 key stands for a missing
// class, so only the path tells the two apart.
TEST_CASE("404: a missing ADT route is not a missing object", "[error]") {
    const auto route = AdtException("SADT_RESOURCE", "002", "T100KEY-V2", "/sap/bc/adt/ddic/nosuch/x");
    CHECK(FindMissingAdtRoute(route) == "/sap/bc/adt/ddic/nosuch/x");
    for (const auto& e : {Error::FromHttpStatus("Op", "/ep", 404, route),
                          Error::NotFound("Op", "/ep", "Thing not found", route)}) {
        CHECK(e.category == ErrorCategory::NotFound);  // exit code 2 stays
        CHECK(e.message.find("does not offer") != std::string::npos);
        CHECK(e.message.find("/sap/bc/adt/ddic/nosuch/x") != std::string::npos);
        CHECK(e.hint.has_value());
        CHECK(e.not_found == NotFoundKind::RouteMissing);
        CHECK(e.ToJson().find(R"("not_found":"route_missing")") != std::string::npos);
    }
    auto ambiguous = Error::FromHttpStatus("Op", "/ep", 500);
    CHECK(ambiguous.ToJson().find("not_found") == std::string::npos);
    ambiguous.candidates = {"/a", "/b"};
    CHECK(ambiguous.ToJson().find(R"("candidates":["/a","/b"])") != std::string::npos);
    CHECK(Error::FromHttpStatus("Op", "/ep", 404,
                                AdtException("SADT_RESOURCE", "002", "T100KEY-V2", "/AIF/CL_X"))
              .not_found == NotFoundKind::ObjectMissing);
    CHECK(Error::FromHttpStatus("Op", "/ep", 404, "<html>404</html>").not_found ==
          NotFoundKind::Unknown);

    for (const auto& body : {AdtException("SADT_RESOURCE", "002", "T100KEY-V1", "CLASS"),
                             AdtException("SWB_TOOL", "025", "T100KEY-V1", "ZFOO"),
                             std::string("Not Found"), std::string()}) {
        CHECK_FALSE(FindMissingAdtRoute(body).has_value());
        CHECK(Error::NotFound("Op", "/ep", "Thing not found", body).message == "Thing not found");
        CHECK(Error::FromHttpStatus("Op", "/ep", 404, body).message == "Not found");
        // An answer that proves nothing says so; a proven absence needs no hint.
        const bool proven = body.find("T100KEY-ID") != std::string::npos;
        CHECK(Error::NotFound("Op", "/ep", "Thing not found", body).hint.has_value() != proven);
    }
}

TEST_CASE("FromHttpStatus: 409 maps to LockConflict", "[error]") {
    auto e = Error::FromHttpStatus("Op", "/ep", 409);
    CHECK(e.category == ErrorCategory::LockConflict);
    CHECK(e.message.find("locked") != std::string::npos);
}

TEST_CASE("FromHttpStatus: 423 maps to LockConflict", "[error]") {
    auto e = Error::FromHttpStatus("Op", "/ep", 423);
    CHECK(e.category == ErrorCategory::LockConflict);
    CHECK(e.message.find("locked") != std::string::npos);
}

TEST_CASE("FromHttpStatus: 500 maps to Internal", "[error]") {
    auto e = Error::FromHttpStatus("Op", "/ep", 500);
    CHECK(e.category == ErrorCategory::Internal);
    CHECK(e.message.find("internal error") != std::string::npos);
}

TEST_CASE("FromHttpStatus: 408 maps to Timeout", "[error]") {
    auto e = Error::FromHttpStatus("Op", "/ep", 408);
    CHECK(e.category == ErrorCategory::Timeout);
}

TEST_CASE("FromHttpStatus: 429 maps to Timeout", "[error]") {
    auto e = Error::FromHttpStatus("Op", "/ep", 429);
    CHECK(e.category == ErrorCategory::Timeout);
}

TEST_CASE("FromHttpStatus: 500 includes SAP error in message", "[error]") {
    std::string body = R"(<exc:exception><exc:message>BW Search is not activated</exc:message></exc:exception>)";
    auto e = Error::FromHttpStatus("Op", "/ep", 500, body);
    CHECK(e.category == ErrorCategory::Internal);
    CHECK(e.message.find("BW Search is not activated") != std::string::npos);
    REQUIRE(e.sap_error.has_value());
    CHECK(e.sap_error.value() == "BW Search is not activated");
}

TEST_CASE("FromHttpStatus: 502/503/504 map to Connection", "[error]") {
    for (int code : {502, 503, 504}) {
        auto e = Error::FromHttpStatus("Op", "/ep", code);
        CHECK(e.category == ErrorCategory::Connection);
        CHECK(e.message.find("unavailable") != std::string::npos);
    }
}

TEST_CASE("FromHttpStatus: unknown code maps to Internal", "[error]") {
    auto e = Error::FromHttpStatus("Op", "/ep", 418);
    CHECK(e.category == ErrorCategory::Internal);
    CHECK(e.message.find("418") != std::string::npos);
}

TEST_CASE("FromHttpStatus: extracts SAP message from XML body", "[error]") {
    std::string body = R"(<?xml version="1.0"?><error><message>User DEVELOPER is locked</message></error>)";
    auto e = Error::FromHttpStatus("Op", "/ep", 401, body);
    REQUIRE(e.sap_error.has_value());
    CHECK(e.sap_error.value() == "User DEVELOPER is locked");
}

TEST_CASE("FromHttpStatus: extracts exc:message from XML body", "[error]") {
    std::string body = R"(<exc:exception><exc:message>Object ZCL_FOO not found</exc:message></exc:exception>)";
    auto e = Error::FromHttpStatus("Op", "/ep", 404, body);
    REQUIRE(e.sap_error.has_value());
    CHECK(e.sap_error.value() == "Object ZCL_FOO not found");
}

TEST_CASE("FromHttpStatus: extracts message with lang attribute", "[error]") {
    // Real SAP communicationframework body uses <message lang="EN">...</message>
    std::string body =
        R"(<?xml version="1.0" encoding="utf-8"?>)"
        R"(<exc:exception xmlns:exc="http://www.sap.com/abapxml/types/communicationframework">)"
        R"(<message lang="EN">Object cannot be modified in this namespace</message>)"
        R"(<localizedMessage lang="EN">Object cannot be modified in this namespace</localizedMessage>)"
        R"(</exc:exception>)";
    auto e = Error::FromHttpStatus("WriteSource", "/ep", 500, body);
    REQUIRE(e.sap_error.has_value());
    CHECK(e.sap_error.value() == "Object cannot be modified in this namespace");
}

TEST_CASE("FromHttpStatus: extracts localizedMessage when message absent", "[error]") {
    std::string body =
        R"(<response><localizedMessage lang="EN">Lock handle has expired</localizedMessage></response>)";
    auto e = Error::FromHttpStatus("WriteSource", "/ep", 500, body);
    REQUIRE(e.sap_error.has_value());
    CHECK(e.sap_error.value() == "Lock handle has expired");
}

TEST_CASE("FromHttpStatus: message tag does not match messages tag", "[error]") {
    // <messages> must not be mistaken for <message>
    std::string body = R"(<messages><entry>ignored</entry></messages>)";
    auto e = Error::FromHttpStatus("Op", "/ep", 500, body);
    CHECK_FALSE(e.sap_error.has_value());
}

TEST_CASE("FromHttpStatus: empty body yields no sap_error", "[error]") {
    auto e = Error::FromHttpStatus("Op", "/ep", 500, "");
    CHECK_FALSE(e.sap_error.has_value());
}

TEST_CASE("FromHttpStatus: HTML status text is retained even without a title", "[error]") {
    std::string body = "<html><body><h1>500 Internal Server Error</h1></body></html>";
    auto e = Error::FromHttpStatus("Op", "/ep", 500, body);
    CHECK(e.sap_error == "500 Internal Server Error");
}

// ===========================================================================
// Hint field
// ===========================================================================

TEST_CASE("Error: ToString includes hint when present", "[error]") {
    Error e;
    e.operation = "BwSearch";
    e.message = "Server error";
    e.hint = "Activate BW Search in transaction RSOSM";
    auto s = e.ToString();
    CHECK(s.find("Hint: Activate BW Search") != std::string::npos);
}

TEST_CASE("Error: ToString omits hint when absent", "[error]") {
    Error e;
    e.operation = "Search";
    e.message = "Not found";
    auto s = e.ToString();
    CHECK(s.find("Hint") == std::string::npos);
}

TEST_CASE("Error: ToJson includes hint field when present", "[error]") {
    Error e;
    e.operation = "BwSearch";
    e.endpoint = "/bw";
    e.message = "err";
    e.hint = "Use RSOSM";
    auto json = e.ToJson();
    CHECK(json.find("\"hint\":\"Use RSOSM\"") != std::string::npos);
}

TEST_CASE("Error: ToJson omits hint field when absent", "[error]") {
    Error e;
    e.operation = "Search";
    e.message = "err";
    auto json = e.ToJson();
    CHECK(json.find("hint") == std::string::npos);
}

TEST_CASE("Error: equality includes hint", "[error]") {
    Error e1;
    e1.operation = "Op";
    e1.message = "msg";
    e1.hint = "some hint";

    Error e2;
    e2.operation = "Op";
    e2.message = "msg";
    e2.hint = "some hint";

    Error e3;
    e3.operation = "Op";
    e3.message = "msg";
    e3.hint = "different hint";

    Error e4;
    e4.operation = "Op";
    e4.message = "msg";

    CHECK(e1 == e2);
    CHECK(e1 != e3);
    CHECK(e1 != e4);
}

// ===========================================================================
// Transport Organizer errors answered by ADT writes are classified by their
// T100 message class, not by HTTP status or (translated) text. Writing a
// function module's source with ?corrNr= answered HTTP 500 for both bodies
// below (captured on A4H), and both read as "internal" (exit 99) - #72.
// ===========================================================================

namespace {
std::string LoadErrorFixture(const std::string& name) {
    std::string here = __FILE__;
    here = here.substr(0, here.find_last_of("/\\"));            // test/core
    const auto root = here.substr(0, here.find_last_of("/\\"));  // test
    std::ifstream in(root + "/testdata/errors/" + name);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}
}  // namespace

TEST_CASE("FromHttpStatus: a request that does not exist is a transport error",
          "[error]") {
    // T100 TR 807: "Task/request A4HK999999 does not exist in system A4H".
    const auto body = LoadErrorFixture("adt_request_does_not_exist.xml");
    REQUIRE_FALSE(body.empty());
    auto e = Error::FromHttpStatus("WriteSource", "/sap/bc/adt/x", 500, body);
    CHECK(e.category == ErrorCategory::TransportError);
    CHECK(e.ExitCode() == 9);
    CHECK(e.message.find("A4HK999999 does not exist") != std::string::npos);
}

TEST_CASE("FromHttpStatus: an object locked in another request is a transport error",
          "[error]") {
    // T100 CTS_WBO_API 020: "Object LIMU FUNC ... is already locked in request
    // A4HK900236 of user DEVELOPER". A CTS conflict, not an edit lock - the
    // documented exit code is 9, as for the engine's TK/TR messages.
    const auto body = LoadErrorFixture("adt_object_locked_in_other_request.xml");
    REQUIRE_FALSE(body.empty());
    auto e = Error::FromHttpStatus("WriteSource", "/sap/bc/adt/x", 500, body);
    CHECK(e.category == ErrorCategory::TransportError);
    CHECK(e.ExitCode() == 9);
    CHECK(e.message.find("already locked in request A4HK900236") != std::string::npos);
}

TEST_CASE("FromHttpStatus: other T100 classes keep their HTTP classification",
          "[error]") {
    const std::string body =
        R"(<exc:exception xmlns:exc="http://www.sap.com/abapxml/types/communicationframework">)"
        R"(<message lang="EN">Something else</message><properties>)"
        R"(<entry key="T100KEY-ID">SEO</entry><entry key="T100KEY-NO">001</entry>)"
        R"(</properties></exc:exception>)";
    auto e = Error::FromHttpStatus("Op", "/ep", 500, body);
    CHECK(e.category == ErrorCategory::Internal);
}

// #84: invalid input is its own category - still exit 99 (owner decision:
// no breaking change), but "validation" in the JSON, so a script can tell a
// wrong argument from an internal error.
TEST_CASE("Error: validation keeps exit 99 and says validation", "[error]") {
    Error e{"Validation", "", std::nullopt, "bad --version", std::nullopt,
            ErrorCategory::Validation};
    CHECK(e.ExitCode() == 99);
    CHECK(e.ToJson().find("\"category\":\"validation\"") != std::string::npos);
}

#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_hints.hpp>

using namespace erpl_adt;

// ===========================================================================
// 406 on BW endpoint -> content type version mismatch hint
// ===========================================================================

TEST_CASE("AddBwHint: 406 on BW endpoint adds content type hint", "[bw_hints]") {
    auto error = Error::FromHttpStatus(
        "BwReadObject", "/sap/bw/modeling/iobj/0CALMONTH/a", 406,
        "Content type version mismatch");
    AddBwHint(error);
    REQUIRE(error.hint.has_value());
    CHECK(error.hint->find("Content type") != std::string::npos);
    CHECK(error.hint->find("bw discover") != std::string::npos);
}

TEST_CASE("AddBwHint: 406 on non-BW endpoint adds no hint", "[bw_hints]") {
    auto error = Error::FromHttpStatus(
        "Search", "/sap/bc/adt/repository/informationsystem/search", 406);
    AddBwHint(error);
    CHECK_FALSE(error.hint.has_value());
}

// ===========================================================================
// 404 on BW endpoint -> SICF hint
// ===========================================================================

TEST_CASE("AddBwHint: 404 on BW endpoint adds SICF hint", "[bw_hints]") {
    auto error = Error::FromHttpStatus(
        "BwDiscover", "/sap/bw/modeling/discovery", 404);
    AddBwHint(error);
    REQUIRE(error.hint.has_value());
    CHECK(error.hint->find("SICF") != std::string::npos);
    CHECK(error.hint->find("/sap/bw/modeling/") != std::string::npos);
}

TEST_CASE("AddBwHint: 404 on BW search endpoint adds SICF hint", "[bw_hints]") {
    auto error = Error::FromHttpStatus(
        "BwSearchObjects", "/sap/bw/modeling/repo/is/bwsearch?searchTerm=*", 404);
    AddBwHint(error);
    REQUIRE(error.hint.has_value());
    CHECK(error.hint->find("SICF") != std::string::npos);
}

// ===========================================================================
// 404 on non-BW endpoint -> no hint
// ===========================================================================

TEST_CASE("AddBwHint: 404 on non-BW endpoint adds no BW hint", "[bw_hints]") {
    auto error = Error::FromHttpStatus(
        "Search", "/sap/bc/adt/repository/informationsystem/search", 404);
    const auto before = error.hint;
    AddBwHint(error);
    CHECK(error.hint == before);
    CHECK((!before || before->find("SICF") == std::string::npos));
}

// ===========================================================================
// 500 + "not activated" on bwsearch -> RSOSM/Search hint
// ===========================================================================

TEST_CASE("AddBwHint: 500 not activated on bwsearch adds Search hint", "[bw_hints]") {
    std::string body = R"(<exc:exception><exc:message>BW Search is not activated</exc:message></exc:exception>)";
    auto error = Error::FromHttpStatus(
        "BwSearchObjects", "/sap/bw/modeling/repo/is/bwsearch?searchTerm=*", 500, body);
    AddBwHint(error);
    REQUIRE(error.hint.has_value());
    CHECK(error.hint->find("BW Search") != std::string::npos);
    CHECK(error.hint->find("RSOSM") != std::string::npos);
}

// ===========================================================================
// 500 + "not activated" on CTO -> RSOSM/CTO hint
// ===========================================================================

TEST_CASE("AddBwHint: 500 not activated on CTO adds CTO hint", "[bw_hints]") {
    std::string body = R"(<exc:exception><exc:message>CTO service is not activated</exc:message></exc:exception>)";
    auto error = Error::FromHttpStatus(
        "BwTransportCheck", "/sap/bw/modeling/cto?rddetails=all", 500, body);
    AddBwHint(error);
    REQUIRE(error.hint.has_value());
    CHECK(error.hint->find("CTO") != std::string::npos);
    CHECK(error.hint->find("RSOSM") != std::string::npos);
}

TEST_CASE("AddBwHint: 500 not activated on /cto/ path adds CTO hint", "[bw_hints]") {
    std::string body = R"(<exc:exception><exc:message>Feature not activated</exc:message></exc:exception>)";
    auto error = Error::FromHttpStatus(
        "BwTransportWrite", "/sap/bw/modeling/cto/write", 500, body);
    AddBwHint(error);
    REQUIRE(error.hint.has_value());
    CHECK(error.hint->find("CTO") != std::string::npos);
    CHECK(error.hint->find("RSOSM") != std::string::npos);
}

// ===========================================================================
// 500 + "not activated" on other BW endpoint -> generic RSOSM hint
// ===========================================================================

TEST_CASE("AddBwHint: 500 not activated on other BW endpoint adds generic RSOSM hint", "[bw_hints]") {
    std::string body = R"(<exc:exception><exc:message>Service not activated</exc:message></exc:exception>)";
    auto error = Error::FromHttpStatus(
        "BwActivateObjects", "/sap/bw/modeling/activation?mode=activate", 500, body);
    AddBwHint(error);
    REQUIRE(error.hint.has_value());
    CHECK(error.hint->find("RSOSM") != std::string::npos);
}

// ===========================================================================
// 500 + "not implemented" also triggers hint
// ===========================================================================

TEST_CASE("AddBwHint: 500 not implemented on bwsearch adds Search hint", "[bw_hints]") {
    std::string body = R"(<exc:exception><exc:message>BW Search is NOT IMPLEMENTED</exc:message></exc:exception>)";
    auto error = Error::FromHttpStatus(
        "BwSearchObjects", "/sap/bw/modeling/repo/is/bwsearch?searchTerm=*", 500, body);
    AddBwHint(error);
    REQUIRE(error.hint.has_value());
    CHECK(error.hint->find("BW Search") != std::string::npos);
    CHECK(error.hint->find("RSOSM") != std::string::npos);
}

// ===========================================================================
// 500 without "not activated" -> no hint
// ===========================================================================

TEST_CASE("AddBwHint: 500 on bwsearch without activation message adds type hint", "[bw_hints]") {
    std::string body = R"(<exc:exception><exc:message>Internal processing error</exc:message></exc:exception>)";
    auto error = Error::FromHttpStatus(
        "BwSearchObjects", "/sap/bw/modeling/repo/is/bwsearch?searchTerm=*", 500, body);
    AddBwHint(error);
    REQUIRE(error.hint.has_value());
    CHECK(error.hint->find("--type") != std::string::npos);
    CHECK(error.hint->find("IOBJ") != std::string::npos);
    CHECK(error.hint->find("ADSO") != std::string::npos);
}

TEST_CASE("AddBwHint: 500 on non-search BW endpoint without activation adds no hint", "[bw_hints]") {
    std::string body = R"(<exc:exception><exc:message>Internal processing error</exc:message></exc:exception>)";
    auto error = Error::FromHttpStatus(
        "BwReadObject", "/sap/bw/modeling/iobj/0calday/a", 500, body);
    AddBwHint(error);
    CHECK_FALSE(error.hint.has_value());
}

// ===========================================================================
// 403 on BW endpoint -> SICF activation hint
// ===========================================================================

TEST_CASE("AddBwHint: 403 on BW endpoint adds SICF activation hint", "[bw_hints]") {
    auto error = Error::FromHttpStatus(
        "FetchCsrfToken", "/sap/bw/modeling/discovery", 403);
    AddBwHint(error);
    REQUIRE(error.hint.has_value());
    CHECK(error.hint->find("SICF") != std::string::npos);
    CHECK(error.hint->find("/sap/bw/modeling/") != std::string::npos);
}

TEST_CASE("AddBwHint: 403 on BW adso endpoint adds SICF hint", "[bw_hints]") {
    auto error = Error::FromHttpStatus(
        "BwReadAdso", "/sap/bw/modeling/adso/zdnwa01/a", 403);
    AddBwHint(error);
    REQUIRE(error.hint.has_value());
    CHECK(error.hint->find("SICF") != std::string::npos);
}

TEST_CASE("AddBwHint: 403 on non-BW endpoint adds no hint", "[bw_hints]") {
    auto error = Error::FromHttpStatus(
        "GetObject", "/sap/bc/adt/oo/classes/zcl_test", 403);
    AddBwHint(error);
    CHECK_FALSE(error.hint.has_value());
}

// ===========================================================================
// Non-HTTP error -> no hint
// ===========================================================================

TEST_CASE("AddBwHint: non-HTTP error on BW endpoint adds no hint", "[bw_hints]") {
    Error error;
    error.operation = "BwSearchObjects";
    error.endpoint = "/sap/bw/modeling/repo/is/bwsearch";
    error.message = "Connection refused";
    error.category = ErrorCategory::Connection;
    AddBwHint(error);
    CHECK_FALSE(error.hint.has_value());
}

// ===========================================================================
// Case insensitivity
// ===========================================================================

TEST_CASE("AddBwHint: case-insensitive matching on error text", "[bw_hints]") {
    std::string body = R"(<exc:exception><exc:message>BW SEARCH IS NOT ACTIVATED</exc:message></exc:exception>)";
    auto error = Error::FromHttpStatus(
        "BwSearchObjects", "/sap/bw/modeling/repo/is/bwsearch?searchTerm=*", 500, body);
    AddBwHint(error);
    REQUIRE(error.hint.has_value());
    CHECK(error.hint->find("BW Search") != std::string::npos);
}


// ---------------------------------------------------------------------------
// A 404 that carries a SAP message came from a service that is plainly
// running — blaming SICF sends the caller after the wrong cause (issue #41).
// ---------------------------------------------------------------------------
TEST_CASE("AddBwHint: 404 with a SAP message gets no SICF hint", "[bw_hints]") {
    auto error = Error::FromHttpStatus(
        "BwReadObject", "/sap/bw/modeling/adso/zfoo/m", 404,
        "<exc:exception xmlns:exc=\"http://www.sap.com/abapxml/types/"
        "communicationframework\"><message lang=\"EN\">Version 'M' of DataStore "
        "object 'ZFOO' does not exist or cannot be loaded</message>"
        "</exc:exception>");
    REQUIRE(error.sap_error.has_value());
    AddBwHint(error);
    CHECK(!error.hint.has_value());
}

TEST_CASE("AddBwHint: 415 on BW endpoint reports a content type mismatch",
          "[bw_hints]") {
    auto error = Error::FromHttpStatus(
        "BwCreateObject", "/sap/bw/modeling/adso/zfoo", 415);
    AddBwHint(error);
    REQUIRE(error.hint.has_value());
    CHECK(error.hint->find("bw discover") != std::string::npos);
}

TEST_CASE("AddBwHint: 403 with a SAP message gets no SICF hint", "[bw_hints]") {
    auto error = Error::FromHttpStatus(
        "BwLockObject", "/sap/bw/modeling/adso/zfoo", 403,
        "<exc:exception xmlns:exc=\"http://www.sap.com/abapxml/types/"
        "communicationframework\"><message lang=\"EN\">InfoProvider ZFOO is "
        "locked by user DEVELOPER</message></exc:exception>");
    REQUIRE(error.sap_error.has_value());
    CHECK(error.category == ErrorCategory::LockConflict);
    AddBwHint(error);
    CHECK(!error.hint.has_value());
}

#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/source.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <fstream>
#include <sstream>
#include <string>

using namespace erpl_adt;
using namespace erpl_adt::testing;

namespace {

std::string TestDataPath(const std::string& filename) {
    std::string this_file = __FILE__;
    auto last_slash = this_file.find_last_of("/\\");
    auto test_dir = this_file.substr(0, last_slash);
    auto test_root = test_dir.substr(0, test_dir.find_last_of("/\\"));
    return test_root + "/testdata/" + filename;
}

std::string LoadFixture(const std::string& filename) {
    std::ifstream in(TestDataPath(filename));
    REQUIRE(in.good());
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

} // anonymous namespace

// ===========================================================================
// ReadSource
// ===========================================================================

TEST_CASE("ReadSource: returns plain text source", "[adt][source]") {
    MockAdtSession mock;
    std::string source = "CLASS zcl_test DEFINITION PUBLIC.\nENDCLASS.\n";
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, source}));

    auto result = ReadSource(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main");
    REQUIRE(result.IsOk());
    CHECK(result.Value() == source);
}

TEST_CASE("ReadSource: sends GET with text/plain accept", "[adt][source]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "source code"}));

    auto result = ReadSource(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main");
    REQUIRE(result.IsOk());

    REQUIRE(mock.GetCallCount() == 1);
    auto& call = mock.GetCalls()[0];
    CHECK(call.path.find("version=active") != std::string::npos);
    CHECK(call.headers.at("Accept") == "text/plain");
}

TEST_CASE("ReadSource: custom version parameter", "[adt][source]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "inactive source"}));

    auto result = ReadSource(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main", "inactive");
    REQUIRE(result.IsOk());

    CHECK(mock.GetCalls()[0].path.find("version=inactive") != std::string::npos);
}

TEST_CASE("ReadSource: 404 returns NotFound error", "[adt][source]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, ""}));

    auto result = ReadSource(mock, "/sap/bc/adt/oo/classes/zcl_missing/source/main");
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status.value() == 404);
    CHECK(result.Error().category == ErrorCategory::NotFound);
}

TEST_CASE("ReadSource: HTTP error propagated", "[adt][source]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Err(
        Error{"Get", "", std::nullopt, "timeout", std::nullopt}));

    auto result = ReadSource(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main");
    REQUIRE(result.IsErr());
}

TEST_CASE("ReadSource: URI with existing query string uses & separator", "[adt][source]") {
    // Bug fix: ReadSource must not append ?version= if URI already has ? from caller.
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "source"}));

    const std::string uri_with_query =
        "/sap/bc/adt/oo/classes/zcl_test/source/main?other=foo";
    auto result = ReadSource(mock, uri_with_query, "active");
    REQUIRE(result.IsOk());

    const auto& path = mock.GetCalls()[0].path;
    // Must use & not ? for the version parameter.
    CHECK(path.find("&version=active") != std::string::npos);
    CHECK(path.find("?version=active") == std::string::npos);
    // Original query param must still be present.
    CHECK(path.find("other=foo") != std::string::npos);
}

TEST_CASE("ReadSource: URI without existing query string uses ? separator", "[adt][source]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "source"}));

    auto result = ReadSource(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main", "active");
    REQUIRE(result.IsOk());

    const auto& path = mock.GetCalls()[0].path;
    CHECK(path.find("?version=active") != std::string::npos);
}

// ===========================================================================
// WriteSource
// ===========================================================================

TEST_CASE("WriteSource: sends PUT with source and lock handle", "[adt][source]") {
    MockAdtSession mock;
    auto handle = LockHandle::Create("lock123").Value();
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok({200, {}, ""}));

    auto result = WriteSource(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main",
                              "CLASS zcl_test DEFINITION.\nENDCLASS.\n", handle);
    REQUIRE(result.IsOk());

    REQUIRE(mock.PutCallCount() == 1);
    auto& call = mock.PutCalls()[0];
    CHECK(call.path.find("lockHandle=lock123") != std::string::npos);
    CHECK(call.body == "CLASS zcl_test DEFINITION.\nENDCLASS.\n");
    CHECK(call.content_type == "text/plain; charset=utf-8");
}

TEST_CASE("WriteSource: includes transport number", "[adt][source]") {
    MockAdtSession mock;
    auto handle = LockHandle::Create("h").Value();
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok({204, {}, ""}));

    auto result = WriteSource(mock, "/sap/bc/adt/programs/programs/ztest/source/main",
                              "REPORT ztest.\n", handle, "NPLK900001");
    REQUIRE(result.IsOk());

    CHECK(mock.PutCalls()[0].path.find("corrNr=NPLK900001") != std::string::npos);
}

TEST_CASE("WriteSource: HTTP error propagated", "[adt][source]") {
    MockAdtSession mock;
    auto handle = LockHandle::Create("h").Value();
    mock.EnqueuePut(Result<HttpResponse, Error>::Err(
        Error{"Put", "", std::nullopt, "connection refused", std::nullopt}));

    auto result = WriteSource(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main",
                              "source", handle);
    REQUIRE(result.IsErr());
}

TEST_CASE("WriteSource: unexpected status returns error", "[adt][source]") {
    MockAdtSession mock;
    auto handle = LockHandle::Create("h").Value();
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok({500, {}, ""}));

    auto result = WriteSource(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main",
                              "source", handle);
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status.value() == 500);
}

// ===========================================================================
// CheckSyntax
// ===========================================================================

TEST_CASE("CheckSyntax: clean result returns empty messages", "[adt][source]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    auto xml = LoadFixture("source/check_clean.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = CheckSyntax(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main");
    REQUIRE(result.IsOk());
    CHECK(result.Value().empty());
}

TEST_CASE("CheckSyntax: parses error messages", "[adt][source]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    auto xml = LoadFixture("source/check_errors.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = CheckSyntax(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main");
    REQUIRE(result.IsOk());

    auto& msgs = result.Value();
    REQUIRE(msgs.size() == 3);

    CHECK(msgs[0].type == "E");
    CHECK(msgs[0].text == "Variable LV_UNDEFINED is not defined");
    CHECK(msgs[0].line == 10);
    CHECK(msgs[0].offset == 5);

    CHECK(msgs[1].type == "W");
    CHECK(msgs[1].text == "Variable LV_UNUSED is never used");
    CHECK(msgs[1].line == 25);

    CHECK(msgs[2].type == "I");
    CHECK(msgs[2].text == "Consider using inline declaration");
}

TEST_CASE("CheckSyntax: sends POST to checkruns endpoint", "[adt][source]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("source/check_processed_clean.xml")}));

    auto result = CheckSyntax(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main");
    REQUIRE(result.IsOk());

    REQUIRE(mock.PostCallCount() == 1);
    auto& call = mock.PostCalls()[0];
    CHECK(call.path == "/sap/bc/adt/checkruns?reporters=abapCheckRun");
    CHECK(call.body.find("zcl_test/source/main") != std::string::npos);
}

TEST_CASE("CheckSyntax: checks the active version by default", "[adt][source]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("source/check_processed_clean.xml")}));

    auto result = CheckSyntax(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main");
    REQUIRE(result.IsOk());
    REQUIRE(mock.PostCallCount() == 1);
    CHECK(mock.PostCalls()[0].body.find("chkrun:version=\"active\"") != std::string::npos);
}

// #75: code that was just written and not activated yet lives only in the
// inactive version; checking "active" reports the old, clean code.
TEST_CASE("CheckSyntax: checks the inactive version when asked", "[adt][source]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    // Captured from A4H: an undeclared variable written, not activated.
    auto xml = LoadFixture("source/check_errors_inactive.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = CheckSyntax(mock, "/sap/bc/adt/oo/classes/ztest_prb_17726/source/main",
                              "inactive");
    REQUIRE(result.IsOk());
    REQUIRE(mock.PostCallCount() == 1);
    CHECK(mock.PostCalls()[0].body.find("chkrun:version=\"inactive\"") != std::string::npos);

    auto& msgs = result.Value();
    REQUIRE(msgs.size() == 1);
    CHECK(msgs[0].type == "E");
    CHECK(msgs[0].text == "Field \"LV_UNDECLARED_X\" is unknown.");
    CHECK(msgs[0].line == 7);
    CHECK(msgs[0].offset == 16);
}

TEST_CASE("CheckSyntax: an unknown version is refused before any request",
          "[adt][source]") {
    MockAdtSession mock;
    auto result = CheckSyntax(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main",
                              "latest");
    REQUIRE(result.IsErr());
    CHECK(result.Error().message.find("active") != std::string::npos);
    CHECK(result.Error().message.find("inactive") != std::string::npos);
    CHECK(result.Error().category == ErrorCategory::Validation);  // #84
    CHECK(result.Error().ExitCode() == 99);
    CHECK(mock.GetCallCount() == 0);
    CHECK(mock.PostCallCount() == 0);
}

TEST_CASE("CheckSyntax: HTTP error propagated", "[adt][source]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Err(
        Error{"Post", "", std::nullopt, "timeout", std::nullopt}));

    auto result = CheckSyntax(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main");
    REQUIRE(result.IsErr());
}

TEST_CASE("WriteSource: 400 Session not found adds actionable hint", "[adt][source]") {
    MockAdtSession mock;
    auto handle = LockHandle::Create("h").Value();
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok(
        {400, {}, "<html><body>Session not found</body></html>"}));

    auto result = WriteSource(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main",
                              "CLASS zcl_test DEFINITION.", handle, std::nullopt);
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status == 400);
    REQUIRE(result.Error().hint.has_value());
    CHECK(result.Error().hint->find("SM05") != std::string::npos);
}

TEST_CASE("WriteSource: HTML session refusal retains the shared diagnosis", "[adt][source]") {
    MockAdtSession mock;
    auto handle = LockHandle::Create("h").Value();
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok(
        {400, {}, "<html><head><title>Service cannot be reached</title></head>"
                   "<body>Session not found</body></html>"}));

    auto result = WriteSource(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main",
                              "CLASS zcl_test DEFINITION.", handle, std::nullopt);
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::Connection);
    CHECK(result.Error().message.find("Service cannot be reached") != std::string::npos);
    REQUIRE(result.Error().hint.has_value());
    CHECK(result.Error().hint->find("--session-file") == std::string::npos);
}

TEST_CASE("WriteSource: 423 invalid lock handle hints at stateful session enhancement", "[adt][source]") {
    MockAdtSession mock;
    auto handle = LockHandle::Create("h").Value();
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok(
        {423, {}, "Resource CLASS ZCL_TEST is not locked (invalid lock handle: ABCD)"}));

    auto result = WriteSource(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main",
                              "CLASS zcl_test DEFINITION.", handle, std::nullopt);
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status == 423);
    REQUIRE(result.Error().hint.has_value());
    CHECK(result.Error().hint->find("abapfs_extensions") != std::string::npos);
}

// ---------------------------------------------------------------------------
// WriteSourceOptimistic
// ---------------------------------------------------------------------------
TEST_CASE("WriteSourceOptimistic: succeeds on 200 without lock handle", "[adt][source]") {
    MockAdtSession mock;
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok({200, {}, ""}));

    auto result = WriteSourceOptimistic(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main",
                                        "CLASS zcl_test DEFINITION.", std::nullopt);
    REQUIRE(result.IsOk());
    REQUIRE(mock.PutCallCount() == 1);
    CHECK(mock.PutCalls()[0].path.find("lockHandle") == std::string::npos);
}

TEST_CASE("WriteSourceOptimistic: succeeds on 204", "[adt][source]") {
    MockAdtSession mock;
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok({204, {}, ""}));

    auto result = WriteSourceOptimistic(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main",
                                        "CLASS zcl_test DEFINITION.", std::nullopt);
    REQUIRE(result.IsOk());
}

TEST_CASE("WriteSourceOptimistic: includes transport in URL", "[adt][source]") {
    MockAdtSession mock;
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok({200, {}, ""}));

    auto result = WriteSourceOptimistic(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main",
                                        "source", "NPLK900001");
    REQUIRE(result.IsOk());
    CHECK(mock.PutCalls()[0].path.find("corrNr=NPLK900001") != std::string::npos);
}

TEST_CASE("WriteSourceOptimistic: returns error on 423 without hint", "[adt][source]") {
    MockAdtSession mock;
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok(
        {423, {}, "Object is locked by another user"}));

    auto result = WriteSourceOptimistic(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main",
                                        "source", std::nullopt);
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status == 423);
}

TEST_CASE("WriteSourceOptimistic: returns error on 400", "[adt][source]") {
    MockAdtSession mock;
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok({400, {}, "Lock handle required"}));

    auto result = WriteSourceOptimistic(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main",
                                        "source", std::nullopt);
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status == 400);
}

// ===========================================================================
// DeriveObjectUriFromSourceUri — pure helper, no session/mock needed.
//
// Regression coverage for issue #18: writing a class test-include (a
// `/includes/...` section URI) must derive the owning object URI so the
// auto-lock flow can lock the class. The original logic only recognized a
// `/source/` segment and rejected `/includes/...` URIs outright.
// ===========================================================================

TEST_CASE("DeriveObjectUriFromSourceUri: strips /source/ segment", "[adt][source][uri]") {
    auto obj = DeriveObjectUriFromSourceUri(
        "/sap/bc/adt/oo/classes/zcl_test/source/main");
    REQUIRE(obj.has_value());
    CHECK(*obj == "/sap/bc/adt/oo/classes/zcl_test");
}

TEST_CASE("DeriveObjectUriFromSourceUri: strips /includes/ segment (class test include)",
          "[adt][source][uri]") {
    auto obj = DeriveObjectUriFromSourceUri(
        "/sap/bc/adt/oo/classes/zcl_test_class/includes/testclasses");
    REQUIRE(obj.has_value());
    CHECK(*obj == "/sap/bc/adt/oo/classes/zcl_test_class");
}

TEST_CASE("DeriveObjectUriFromSourceUri: other class includes (definitions/implementations/macros)",
          "[adt][source][uri]") {
    for (const auto* section : {"definitions", "implementations", "macros"}) {
        auto obj = DeriveObjectUriFromSourceUri(
            std::string("/sap/bc/adt/oo/classes/zcl_x/includes/") + section);
        REQUIRE(obj.has_value());
        CHECK(*obj == "/sap/bc/adt/oo/classes/zcl_x");
    }
}

TEST_CASE("DeriveObjectUriFromSourceUri: program include prefers /source/ over /includes/",
          "[adt][source][uri]") {
    // For program includes the `/includes/` token is part of the object path
    // and `/source/main` is the section — stripping must happen at /source/.
    auto obj = DeriveObjectUriFromSourceUri(
        "/sap/bc/adt/programs/includes/zincl_test/source/main");
    REQUIRE(obj.has_value());
    CHECK(*obj == "/sap/bc/adt/programs/includes/zincl_test");
}

// #133: below programs and function groups `/includes/<name>` is the object
// itself, not a section of its parent. Cut there, `source write` locked
// /sap/bc/adt/programs or the whole function group.
TEST_CASE("DeriveObjectUriFromSourceUri: program and function group includes are objects",
          "[adt][source][uri]") {
    for (const char* uri : {"/sap/bc/adt/programs/includes/zincl_test",
                            "/sap/bc/adt/functions/groups/zfg/includes/lzfgf01",
                            "/sap/bc/adt/programs/programs/zfoo/includes/testclasses",
                            "/sap/bc/adt/oo/classes/includes"}) {
        CAPTURE(uri);
        CHECK_FALSE(DeriveObjectUriFromSourceUri(uri).has_value());
    }
    CHECK(DeriveObjectUriFromSourceUri(
              "/sap/bc/adt/functions/groups/zfg/includes/lzfgf01/source/main") ==
          std::optional<std::string>("/sap/bc/adt/functions/groups/zfg/includes/lzfgf01"));
    CHECK(DeriveObjectUriFromSourceUri(
              "/sap/bc/adt/oo/classes/%2fdmo%2fcl_x/includes/testclasses") ==
          std::optional<std::string>("/sap/bc/adt/oo/classes/%2fdmo%2fcl_x"));
}

TEST_CASE("WriteSource: a program include is never created as a class include",
          "[adt][source]") {
    MockAdtSession mock;
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok(
        {500, {}, "ZINCL does not have any inactive version"}));
    auto handle = LockHandle::Create("lh");
    REQUIRE(handle.IsOk());
    auto written = WriteSource(mock, "/sap/bc/adt/programs/includes/zincl/source/main", "* x\n",
                               handle.Value(), std::nullopt);
    REQUIRE(written.IsErr());
    CHECK(mock.PostCallCount() == 0);
}

TEST_CASE("DeriveObjectUriFromSourceUri: returns nullopt without a section segment",
          "[adt][source][uri]") {
    auto obj = DeriveObjectUriFromSourceUri("/sap/bc/adt/oo/classes/zcl_test");
    CHECK_FALSE(obj.has_value());
}


// A check run against an object that is not there answered with an empty
// message list — "no syntax errors" for something that does not exist.
TEST_CASE("CheckSyntax: a missing object is not reported as clean",
          "[adt][source]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {},
        "<entry key=\"T100KEY-ID\">SADT_RESOURCE</entry><entry key=\"T100KEY-NO\">002</entry>"
        "<entry key=\"T100KEY-V1\">CLASS</entry>"}));

    auto result = CheckSyntax(mock, "/sap/bc/adt/oo/classes/zzz_nope/source/main");
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::NotFound);
    CHECK(mock.PostCallCount() == 0);
    // The probe asks about the object, not the source sub-resource.
    REQUIRE(mock.GetCallCount() == 1);
    CHECK(mock.GetCalls()[0].path == "/sap/bc/adt/oo/classes/zzz_nope");
}

// #84: E, A and X are errors; W and I are not.
TEST_CASE("SyntaxHasError: errors, aborts and exceptions", "[adt][source]") {
    std::vector<SyntaxMessage> msgs;
    CHECK_FALSE(SyntaxHasError(msgs));
    SyntaxMessage w;
    w.type = "W";
    msgs.push_back(w);
    CHECK_FALSE(SyntaxHasError(msgs));
    for (const char* type : {"E", "A", "X"}) {
        auto with = msgs;
        SyntaxMessage e;
        e.type = type;
        with.push_back(e);
        CHECK(SyntaxHasError(with));
    }
}

// #133: "no messages" means clean only when SAP says it checked the object.
TEST_CASE("CheckSyntax: an object SAP did not check is not clean", "[adt][source]") {
    // Captured on A4H: an include of a function group, which has no main
    // program of its own.
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("source/check_not_processed.xml")}));
    auto result = CheckSyntax(mock, "/sap/bc/adt/programs/includes/lsusrtop/source/main");
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::CheckError);
    CHECK(result.Error().message.find("Select a master program for include LSUSRTOP") !=
          std::string::npos);
}

TEST_CASE("CheckSyntax: an answer without a check report is not clean", "[adt][source]") {
    for (const char* body :
         {"<chkrun:checkRunReports xmlns:chkrun=\"http://www.sap.com/adt/checkrun\"/>",
          "<html><body>Logon</body></html>"}) {
        MockAdtSession mock;
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, body}));
        CHECK(CheckSyntax(mock, "/sap/bc/adt/oo/classes/zcl_test/source/main").IsErr());
    }
}

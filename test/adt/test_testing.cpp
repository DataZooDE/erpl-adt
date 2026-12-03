#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/testing.hpp>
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
// RunTests
// ===========================================================================

TEST_CASE("RunTests: all passing", "[adt][testing]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    auto xml = LoadFixture("testing/test_pass.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = RunTests(mock, "/sap/bc/adt/oo/classes/zcl_test");
    REQUIRE(result.IsOk());

    auto& run = result.Value();
    CHECK(run.AllPassed());
    CHECK(run.TotalMethods() == 2);
    CHECK(run.TotalFailed() == 0);

    REQUIRE(run.classes.size() == 1);
    CHECK(run.classes[0].name == "LTC_TEST");
    CHECK(run.classes[0].risk_level == "harmless");
    CHECK(run.classes[0].duration_category == "short");

    REQUIRE(run.classes[0].methods.size() == 2);
    CHECK(run.classes[0].methods[0].name == "test_add");
    CHECK(run.classes[0].methods[0].execution_time_ms == 5);
    CHECK(run.classes[0].methods[0].Passed());
    CHECK(run.classes[0].methods[1].name == "test_subtract");
    CHECK(run.classes[0].methods[1].Passed());
}

TEST_CASE("RunTests: with failures", "[adt][testing]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    auto xml = LoadFixture("testing/test_failures.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = RunTests(mock, "/sap/bc/adt/oo/classes/zcl_test");
    REQUIRE(result.IsOk());

    auto& run = result.Value();
    CHECK_FALSE(run.AllPassed());
    CHECK(run.TotalMethods() == 3);
    CHECK(run.TotalFailed() == 2);

    REQUIRE(run.classes.size() == 2);

    // First class: LTC_MATH — 1 pass, 1 fail
    auto& math = run.classes[0];
    CHECK(math.name == "LTC_MATH");
    CHECK(math.FailedCount() == 1);
    CHECK(math.methods[0].Passed());      // test_add
    CHECK_FALSE(math.methods[1].Passed()); // test_divide

    auto& alert = math.methods[1].alerts[0];
    CHECK(alert.kind == "failedAssertion");
    CHECK(alert.severity == "critical");
    CHECK(alert.title == "Assertion failed");
    CHECK(alert.detail == "Expected 5 but got 0");

    // Second class: LTC_STRING — 1 fail
    auto& str = run.classes[1];
    CHECK(str.name == "LTC_STRING");
    CHECK(str.FailedCount() == 1);
}

TEST_CASE("RunTests: sends POST to testruns endpoint", "[adt][testing]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {}, "<aunit:runResult xmlns:aunit=\"http://www.sap.com/adt/aunit\"/>"}));

    auto result = RunTests(mock, "/sap/bc/adt/oo/classes/zcl_test");
    REQUIRE(result.IsOk());

    REQUIRE(mock.PostCallCount() == 1);
    auto& call = mock.PostCalls()[0];
    CHECK(call.path == "/sap/bc/adt/abapunit/testruns");
    CHECK(call.body.find("zcl_test") != std::string::npos);
}

TEST_CASE("RunTests: HTTP error propagated", "[adt][testing]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Err(
        Error{"Post", "", std::nullopt, "timeout", std::nullopt}));

    auto result = RunTests(mock, "/sap/bc/adt/oo/classes/zcl_test");
    REQUIRE(result.IsErr());
}

TEST_CASE("RunTests: unexpected status returns error", "[adt][testing]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({500, {}, ""}));

    auto result = RunTests(mock, "/sap/bc/adt/oo/classes/zcl_test");
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status.value() == 500);
}

TEST_CASE("RunTests: class-level alerts parsed when no test methods", "[adt][testing]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    auto xml = LoadFixture("testing/test_skipped_risk.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = RunTests(mock, "/sap/bc/adt/programs/programs/zactivate_bw");
    REQUIRE(result.IsOk());

    auto& run = result.Value();
    CHECK(run.TotalMethods() == 0);
    CHECK(run.TotalFailed() == 0);
    CHECK(run.TotalSkipped() == 1);

    REQUIRE(run.classes.size() == 1);
    auto& cls = run.classes[0];
    CHECK(cls.name == "LCL_ICF_ACTIVATOR");
    CHECK(cls.risk_level == "dangerous");
    CHECK(cls.Skipped());
    CHECK(cls.methods.empty());

    REQUIRE(cls.alerts.size() == 1);
    CHECK(cls.alerts[0].kind == "warning");
    CHECK(cls.alerts[0].severity == "tolerable");
    CHECK(cls.alerts[0].title == "No execution, risk level of test class exceeds upper limit");
    CHECK(cls.alerts[0].detail == "You can find further information in document");
}

TEST_CASE("RunTests: mixed skipped and executed classes", "[adt][testing]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    auto xml = LoadFixture("testing/test_mixed_skip.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = RunTests(mock, "/sap/bc/adt/oo/classes/zcl_test");
    REQUIRE(result.IsOk());

    auto& run = result.Value();
    CHECK(run.TotalMethods() == 1);
    CHECK(run.TotalFailed() == 0);
    CHECK(run.TotalSkipped() == 1);

    REQUIRE(run.classes.size() == 2);

    // First class: executed normally
    CHECK(run.classes[0].name == "LTC_SAFE");
    CHECK_FALSE(run.classes[0].Skipped());
    CHECK(run.classes[0].methods.size() == 1);
    CHECK(run.classes[0].alerts.empty());

    // Second class: skipped due to risk level
    CHECK(run.classes[1].name == "LTC_RISKY");
    CHECK(run.classes[1].Skipped());
    CHECK(run.classes[1].methods.empty());
    REQUIRE(run.classes[1].alerts.size() == 1);
    CHECK(run.classes[1].alerts[0].title == "No execution, risk level of test class exceeds upper limit");
}


// A test run against a missing object answered "no test methods found" with
// all_passed = true — a green run for an object that does not exist.
TEST_CASE("RunTests: a missing object is not reported as passing",
          "[adt][testing]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, "not found"}));

    auto result = RunTests(mock, "/sap/bc/adt/oo/classes/zzz_nope");
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::NotFound);
    CHECK(mock.PostCallCount() == 0);
}

// ---------------------------------------------------------------------------
// #133: alerts outside a test method decide the verdict too. Captured on A4H.
// ---------------------------------------------------------------------------

namespace {
Result<TestRunResult, Error> RunWith(const std::string& body) {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, body}));
    return RunTests(mock, "/sap/bc/adt/oo/classes/zt133_c2");
}
}  // namespace

TEST_CASE("RunTests: a class that does not compile has not passed", "[adt][testing]") {
    auto result = RunWith(LoadFixture("testing/test_syntax_error.xml"));
    REQUIRE(result.IsOk());
    const auto& run = result.Value();
    CHECK(run.TotalMethods() == 0);
    CHECK_FALSE(run.AllPassed());
    REQUIRE(run.alerts.size() == 1);
    CHECK(run.alerts[0].severity == "critical");
    CHECK(run.alerts[0].title.find("ZT133_C2 has syntax errors") == 0);
    CHECK(run.alerts[0].detail.find("Method \"ADD\" is unknown") == 0);
}

TEST_CASE("RunTests: a failed class_setup is a failure, not a skipped class", "[adt][testing]") {
    auto result = RunWith(LoadFixture("testing/test_class_setup_failed.xml"));
    REQUIRE(result.IsOk());
    const auto& run = result.Value();
    CHECK_FALSE(run.AllPassed());
    CHECK(run.TotalSkipped() == 0);
    REQUIRE(run.classes.size() == 1);
    CHECK_FALSE(run.classes[0].Skipped());
    REQUIRE(run.classes[0].alerts.size() == 1);
    // Every detail line: the last one says where the test failed.
    CHECK(run.classes[0].alerts[0].detail ==
          "some detail\n"
          "Test 'LTC_SETUP' in Main Program 'ZT133_C3======================CP'\n"
          "Test failed in CLASS_SETUP or CLASS_CONSTRUCTOR");
}

TEST_CASE("RunTests: a failed class_teardown fails a class whose methods passed",
          "[adt][testing]") {
    auto xml = LoadFixture("testing/test_class_teardown_failed.xml");
    // Only the class with the failed teardown: its one method has no alert.
    const auto first = xml.find("<testClass ");
    const auto start = xml.find("<testClass ", first + 1);
    const auto end = xml.find("</testClass>", start) + std::string("</testClass>").size();
    xml = xml.substr(0, first) + xml.substr(start, end - start) + "</testClasses></program></aunit:runResult>";
    auto result = RunWith(xml);
    REQUIRE(result.IsOk());
    REQUIRE(result.Value().classes.size() == 1);
    CHECK(result.Value().classes[0].name == "LTC_TEARDOWN");
    CHECK(result.Value().TotalMethods() == 1);
    CHECK(result.Value().TotalFailed() == 0);
    CHECK_FALSE(result.Value().AllPassed());
}

TEST_CASE("RunTests: an alert of the run itself counts", "[adt][testing]") {  // hand-made
    auto result = RunWith(
        "<aunit:runResult xmlns:aunit=\"http://www.sap.com/adt/aunit\"><alerts>"
        "<alert kind=\"error\" severity=\"fatal\"><title>Run aborted</title></alert>"
        "</alerts></aunit:runResult>");
    REQUIRE(result.IsOk());
    CHECK_FALSE(result.Value().AllPassed());
    REQUIRE(result.Value().alerts.size() == 1);
}

TEST_CASE("RunTests: an object without tests still passes", "[adt][testing]") {
    // What A4H answers for a class without a test class.
    auto result = RunWith("<?xml version=\"1.0\" encoding=\"utf-8\"?>"
                          "<aunit:runResult xmlns:aunit=\"http://www.sap.com/adt/aunit\"/>");
    REQUIRE(result.IsOk());
    CHECK(result.Value().AllPassed());
    CHECK(result.Value().alerts.empty());
}

TEST_CASE("RunTests: another document is an error, not a run without tests", "[adt][testing]") {
    CHECK(RunWith("<html><body>Logon</body></html>").IsErr());
}

// SAP answered 406 for a source URI, so `test <source URI>` never worked (#133).
TEST_CASE("RunTests: a source URI runs the tests of its object", "[adt][testing]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<class/>"}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, ""}));
    const auto result = RunTests(mock, "/sap/bc/adt/oo/classes/zcl_x/includes/testclasses");
    (void)result;  // only the requests matter
    REQUIRE(mock.GetCallCount() == 1);
    CHECK(mock.GetCalls()[0].path == "/sap/bc/adt/oo/classes/zcl_x");
    REQUIRE(mock.PostCallCount() == 1);
    CHECK(mock.PostCalls()[0].body.find("zcl_x/includes") == std::string::npos);
}

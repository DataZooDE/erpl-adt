#include <erpl_adt/adt/testing.hpp>
#include <erpl_adt/adt/object_exists.hpp>
#include <erpl_adt/adt/source.hpp>
#include "adt_utils.hpp"
#include "atom_parser.hpp"

#include <tinyxml2.h>

#include <cstdlib>
#include <string>

namespace erpl_adt {

namespace {

std::string BuildTestRunXml(const std::string& uri) {
    return
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<aunit:runConfiguration xmlns:aunit=\"http://www.sap.com/adt/aunit\">\n"
        "  <external>\n"
        "    <coverage active=\"false\"/>\n"
        "  </external>\n"
        "  <options>\n"
        "    <uriType value=\"semantic\"/>\n"
        "    <testDeterminationStrategy sameProgram=\"true\" assignedTests=\"false\"/>\n"
        "    <testRiskLevels harmless=\"true\" dangerous=\"true\" critical=\"true\"/>\n"
        "    <testDurations short=\"true\" medium=\"true\" long=\"true\"/>\n"
        "    <withNavigationUri enabled=\"true\"/>\n"
        "  </options>\n"
        "  <adtcore:objectSets xmlns:adtcore=\"http://www.sap.com/adt/core\">\n"
        "    <objectSet kind=\"inclusive\">\n"
        "      <adtcore:objectReferences>\n"
        "        <adtcore:objectReference adtcore:uri=\"" + adt_utils::XmlEscape(uri) + "\"/>\n"
        "      </adtcore:objectReferences>\n"
        "    </objectSet>\n"
        "  </adtcore:objectSets>\n"
        "</aunit:runConfiguration>\n";
}

// Get attribute trying namespaced then plain name.
const char* GetAttr(const tinyxml2::XMLElement* el,
                    const char* ns_name, const char* plain_name = nullptr) {
    const char* val = el->Attribute(ns_name);
    if (!val && plain_name) val = el->Attribute(plain_name);
    return val ? val : "";
}

// Parse <alerts> element into a vector of TestAlert.
std::vector<TestAlert> ParseAlerts(const tinyxml2::XMLElement* parent) {
    std::vector<TestAlert> alerts;
    auto* alerts_el = parent->FirstChildElement("alerts");
    if (!alerts_el) return alerts;

    for (auto* alert = alerts_el->FirstChildElement("alert"); alert;
         alert = alert->NextSiblingElement("alert")) {
        TestAlert ta;
        ta.kind = GetAttr(alert, "kind");
        ta.severity = GetAttr(alert, "severity");

        auto* title = alert->FirstChildElement("title");
        if (title && title->GetText()) {
            ta.title = title->GetText();
        }

        auto* details = alert->FirstChildElement("details");
        if (details) {
            for (auto* detail = details->FirstChildElement("detail"); detail;
                 detail = detail->NextSiblingElement("detail")) {
                const char* text = detail->Attribute("text");
                if (!text) continue;
                if (!ta.detail.empty()) ta.detail += "\n";
                ta.detail += text;
            }
        }

        alerts.push_back(std::move(ta));
    }
    return alerts;
}

Result<TestRunResult, Error> ParseTestRunResult(
    std::string_view xml) {
    tinyxml2::XMLDocument doc;
    if (auto parse_error = adt_utils::ParseXmlOrError(
            doc, xml, "RunTests", "",
            "Failed to parse test run response XML",
            ErrorCategory::TestFailure)) {
        return Result<TestRunResult, Error>::Err(std::move(*parse_error));
    }

    TestRunResult result;
    auto* root = doc.RootElement();
    if (!atom_parser::HasLocalName(root, "runResult")) {
        return Result<TestRunResult, Error>::Err(Error{
            "RunTests", "", std::nullopt,
            "The answer is not an ABAP Unit result; it is unknown whether the tests passed",
            std::nullopt, ErrorCategory::TestFailure});
    }

    result.alerts = ParseAlerts(root);

    // Navigate: runResult > program > testClasses > testClass
    for (auto* program = root->FirstChildElement(); program;
         program = program->NextSiblingElement()) {
        for (auto& alert : ParseAlerts(program)) {
            result.alerts.push_back(std::move(alert));
        }
        auto* test_classes = program->FirstChildElement("testClasses");
        if (!test_classes) continue;

        for (auto* tc = test_classes->FirstChildElement("testClass"); tc;
             tc = tc->NextSiblingElement("testClass")) {
            TestClassResult cls;
            cls.name = GetAttr(tc, "adtcore:name", "name");
            cls.uri = GetAttr(tc, "adtcore:uri", "uri");
            cls.risk_level = GetAttr(tc, "riskLevel");
            cls.duration_category = GetAttr(tc, "durationCategory");

            // Parse class-level alerts (e.g. risk level exceeded).
            cls.alerts = ParseAlerts(tc);

            auto* methods = tc->FirstChildElement("testMethods");
            if (methods) {
                for (auto* tm = methods->FirstChildElement("testMethod"); tm;
                     tm = tm->NextSiblingElement("testMethod")) {
                    TestMethodResult method;
                    method.name = GetAttr(tm, "adtcore:name", "name");

                    const char* exec_time = tm->Attribute("executionTime");
                    if (exec_time) {
                        method.execution_time_ms = std::atoi(exec_time);
                    }

                    method.alerts = ParseAlerts(tm);
                    cls.methods.push_back(std::move(method));
                }
            }

            result.classes.push_back(std::move(cls));
        }
    }

    return Result<TestRunResult, Error>::Ok(std::move(result));
}

} // anonymous namespace

// ---------------------------------------------------------------------------
// RunTests
// ---------------------------------------------------------------------------
Result<TestRunResult, Error> RunTests(
    IAdtSession& session,
    const std::string& given_uri) {
    // SAP runs on objects; a source URI (".../source/main") is answered with 406.
    const auto uri = DeriveObjectUriFromSourceUri(given_uri).value_or(given_uri);
    // A test run against a URI that does not exist answers "no test methods
    // found" with all_passed = true. Establish that the object is there, so a
    // mistyped URI is not reported as a green run.
    if (auto missing = EnsureObjectExists(session, uri, "RunTests", "Object " + uri);
        missing.IsErr()) {
        return Result<TestRunResult, Error>::Err(std::move(missing).Error());
    }

    auto body = BuildTestRunXml(uri);

    HttpHeaders headers;
    headers["Accept"] = "application/*";

    auto response = session.Post(
        "/sap/bc/adt/abapunit/testruns", body, "application/*", headers);
    if (response.IsErr()) {
        return Result<TestRunResult, Error>::Err(std::move(response).Error());
    }

    const auto& http = response.Value();
    if (http.status_code != 200) {
        return Result<TestRunResult, Error>::Err(
            Error::FromHttpStatus("RunTests", uri, http.status_code, http.body));
    }

    return ParseTestRunResult(http.body);
}

} // namespace erpl_adt

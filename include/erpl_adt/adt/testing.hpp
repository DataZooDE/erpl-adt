#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <string>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// TestAlert — a single test assertion failure or warning.
// ---------------------------------------------------------------------------
struct TestAlert {
    std::string kind;       // "failedAssertion", etc.
    std::string severity;   // "critical", "warning", etc.
    std::string title;
    std::string detail;     // every detail line, joined with "\n"

    // Outside a test method an alert is a failure unless it is a mild warning
    // such as "No execution, risk level exceeds upper limit". Measured on A4H:
    // a class that does not compile is kind "warning" with severity
    // "critical", a failed class_setup is "failedAssertion"/"critical".
    [[nodiscard]] bool IsFailure() const {
        return kind != "warning" || severity == "critical" || severity == "fatal";
    }
};

[[nodiscard]] inline bool HasFailure(const std::vector<TestAlert>& alerts) {
    for (const auto& a : alerts) {
        if (a.IsFailure()) return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// TestMethodResult — result of a single test method execution.
// ---------------------------------------------------------------------------
struct TestMethodResult {
    std::string name;
    int execution_time_ms = 0;
    std::vector<TestAlert> alerts;

    [[nodiscard]] bool Passed() const { return alerts.empty(); }
};

// ---------------------------------------------------------------------------
// TestClassResult — results for a test class.
// ---------------------------------------------------------------------------
struct TestClassResult {
    std::string name;
    std::string uri;
    std::string risk_level;
    std::string duration_category;
    std::vector<TestMethodResult> methods;
    // Class-level alerts: risk level exceeded, class_setup or class_teardown failed.
    std::vector<TestAlert> alerts;

    [[nodiscard]] int FailedCount() const {
        int count = 0;
        for (const auto& m : methods) {
            if (!m.Passed()) ++count;
        }
        return count;
    }

    [[nodiscard]] bool Skipped() const {
        return methods.empty() && !alerts.empty() && !HasFailure(alerts);
    }
};

// ---------------------------------------------------------------------------
// TestRunResult — aggregate results from a test run.
// ---------------------------------------------------------------------------
struct TestRunResult {
    std::vector<TestClassResult> classes;
    // Alerts of the run and of its programs (objects): a class whose test code
    // does not compile answers with one of these and no test class at all.
    std::vector<TestAlert> alerts;

    [[nodiscard]] int TotalMethods() const {
        int count = 0;
        for (const auto& c : classes) {
            count += static_cast<int>(c.methods.size());
        }
        return count;
    }

    [[nodiscard]] int TotalFailed() const {
        int count = 0;
        for (const auto& c : classes) {
            count += c.FailedCount();
        }
        return count;
    }

    // The outcome rule: no test method failed, and no alert of the run, a
    // program or a test class is a failure. The CLI exits 7 otherwise, MCP
    // reports passed=false.
    [[nodiscard]] bool AllPassed() const {
        for (const auto& c : classes) {
            if (HasFailure(c.alerts)) return false;
        }
        return TotalFailed() == 0 && !HasFailure(alerts);
    }

    [[nodiscard]] int TotalSkipped() const {
        int count = 0;
        for (const auto& c : classes) {
            if (c.Skipped()) ++count;
        }
        return count;
    }
};

// ---------------------------------------------------------------------------
// RunTests — execute ABAP Unit tests for an object or package.
//
// Endpoint: POST /sap/bc/adt/abapunit/testruns
// The uri can be an object URI or package URI.
// ---------------------------------------------------------------------------
[[nodiscard]] Result<TestRunResult, Error> RunTests(
    IAdtSession& session,
    const std::string& uri);

} // namespace erpl_adt

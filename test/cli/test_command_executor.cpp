#include "../helpers/unit_isolation.hpp"

#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/catalog_ids.hpp>
#include <erpl_adt/cli/command_executor.hpp>
#include <erpl_adt/cli/command_router.hpp>
#include <erpl_adt/storage/duckdb_catalog_store.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <iostream>
#include <sstream>
#include <set>
#include <string>
#include <utility>
#include <vector>

using namespace erpl_adt;

namespace {

struct DispatchResult {
    int exit_code{0};
    std::string stderr_text;
    std::string stdout_text;
};

DispatchResult DispatchWithStderrCapture(CommandRouter& router,
                                         int argc,
                                         const char* const argv[]) {
    const erpl_adt::test::UnreachableDestination unreachable;
    std::ostringstream err;
    auto* old = std::cerr.rdbuf(err.rdbuf());
    const int code = router.Dispatch(argc, argv);
    std::cerr.rdbuf(old);
    return DispatchResult{code, err.str(), {}};
}

DispatchResult DispatchCaptureBoth(CommandRouter& router,
                                   int argc,
                                   const char* const argv[]) {
    const erpl_adt::test::UnreachableDestination unreachable;
    std::ostringstream err;
    std::ostringstream out;
    auto* old_err = std::cerr.rdbuf(err.rdbuf());
    auto* old_out = std::cout.rdbuf(out.rdbuf());
    const int code = router.Dispatch(argc, argv);
    std::cerr.rdbuf(old_err);
    std::cout.rdbuf(old_out);
    return DispatchResult{code, err.str(), out.str()};
}

}  // namespace

// ===========================================================================
// IsNewStyleCommand
// ===========================================================================

TEST_CASE("IsNewStyleCommand: search group recognized",
          "[cli][executor]") {
    const char* argv[] = {"erpl-adt", "search", "query", "CL_*"};
    CHECK(IsNewStyleCommand(4, argv));
}

TEST_CASE("IsNewStyleCommand: object group recognized",
          "[cli][executor]") {
    const char* argv[] = {"erpl-adt", "object", "read", "/sap/bc/adt/foo"};
    CHECK(IsNewStyleCommand(4, argv));
}

TEST_CASE("IsNewStyleCommand: flags before group are skipped",
          "[cli][executor]") {
    // --json is a boolean flag and does not consume the next arg.
    const char* argv[] = {"erpl-adt", "--host", "myhost", "--json", "search", "query", "X"};
    CHECK(IsNewStyleCommand(7, argv));
}

TEST_CASE("IsNewStyleCommand: legacy deploy is NOT new-style",
          "[cli][executor]") {
    const char* argv[] = {"erpl-adt", "deploy", "--config", "x.yaml"};
    CHECK_FALSE(IsNewStyleCommand(4, argv));
}

TEST_CASE("IsNewStyleCommand: no args returns false",
          "[cli][executor]") {
    const char* argv[] = {"erpl-adt"};
    CHECK_FALSE(IsNewStyleCommand(1, argv));
}

TEST_CASE("IsNewStyleCommand: flag-only args returns false",
          "[cli][executor]") {
    const char* argv[] = {"erpl-adt", "--version"};
    CHECK_FALSE(IsNewStyleCommand(2, argv));
}

TEST_CASE("IsNewStyleCommand: discover group recognized",
          "[cli][executor]") {
    const char* argv[] = {"erpl-adt", "--host", "x", "discover", "services"};
    CHECK(IsNewStyleCommand(5, argv));
}

// ===========================================================================
// RegisterAllCommands populates router
// ===========================================================================

TEST_CASE("RegisterAllCommands registers all expected groups",
          "[cli][executor]") {
    CommandRouter router;
    RegisterAllCommands(router);
    auto groups = router.Groups();

    CHECK(groups.size() == 20);

    // Verify all groups present (sorted).
    std::set<std::string> expected = {
        "abapgit", "activate", "bw", "catalog", "check", "ddic", "discover", "doctor", "dump", "landscape", "object",
        "package", "profile", "screen", "search", "service", "setup", "source", "test", "transport"
    };
    std::set<std::string> actual(groups.begin(), groups.end());
    CHECK(actual == expected);
}

TEST_CASE("RegisterAllCommands: object group has 6 actions",
          "[cli][executor]") {
    CommandRouter router;
    RegisterAllCommands(router);
    auto cmds = router.CommandsForGroup("object");
    CHECK(cmds.size() == 6);
}

// ===========================================================================
// Validation: missing positional args return exit code 99
// ===========================================================================

TEST_CASE("search query: missing pattern returns 99",
          "[cli][executor]") {
    CommandRouter router;
    RegisterAllCommands(router);
    // No positional arg after "search query"
    const char* argv[] = {"erpl-adt", "search", "query"};
    CHECK(router.Dispatch(3, argv) == 99);
}

TEST_CASE("search short form: missing pattern returns 99",
          "[cli][executor]") {
    CommandRouter router;
    RegisterAllCommands(router);
    // "erpl-adt search" with no pattern -> group help (exit 0), not handler
    // This shows group help because Parse returns "Missing action" error.
    const char* argv[] = {"erpl-adt", "search"};
    CHECK(router.Dispatch(2, argv) == 0);
}

TEST_CASE("package group has 3 actions (list, tree, exists)",
          "[cli][executor]") {
    CommandRouter router;
    RegisterAllCommands(router);
    auto cmds = router.CommandsForGroup("package");
    CHECK(cmds.size() == 3);
}

TEST_CASE("package tree: missing name returns 99",
          "[cli][executor]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "package", "tree"};
    CHECK(router.Dispatch(3, argv) == 99);
}

TEST_CASE("object lock: missing URI returns 99",
          "[cli][executor]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "object", "lock"};
    CHECK(router.Dispatch(3, argv) == 99);
}

TEST_CASE("source write: missing --file returns 99",
          "[cli][executor]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "source", "write",
                          "/sap/bc/adt/oo/classes/foo/source/main",
                          "--handle", "abc123"};
    // Has URI and handle but no --file -> 99
    CHECK(router.Dispatch(6, argv) == 99);
}

TEST_CASE("source write: --activate with --handle is rejected before writing",
          "[cli][executor]") {
    // SAP refuses to activate an object under an editing lock, so the
    // combination can never succeed. Rejecting it up front avoids writing the
    // source and then failing activation, which left the object inactive and
    // the lock still held.
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "source", "write",
                          "/sap/bc/adt/oo/classes/foo/source/main",
                          "--file", "/tmp/does-not-matter.abap",
                          "--handle", "abc123", "--activate"};
    const auto result = DispatchCaptureBoth(router, 9, argv);
    CHECK(result.exit_code == 99);
    const auto combined = result.stdout_text + result.stderr_text;
    CHECK(combined.find("--activate") != std::string::npos);
    CHECK(combined.find("--handle") != std::string::npos);
    // Points at the way out, not just the refusal.
    CHECK(combined.find("object unlock") != std::string::npos);
}

TEST_CASE("source write: --activate without --handle is accepted",
          "[cli][executor]") {
    // Auto-lock mode unlocks before activating, so the flag is fine there.
    // Missing --file is what stops this one, not the activate/handle rule.
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "source", "write",
                          "/sap/bc/adt/oo/classes/foo/source/main",
                          "--activate"};
    const auto result = DispatchCaptureBoth(router, 5, argv);
    CHECK(result.exit_code == 99);
    const auto combined = result.stdout_text + result.stderr_text;
    CHECK(combined.find("--file") != std::string::npos);
}

TEST_CASE("object delete: invalid URI returns 99",
          "[cli][executor]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "object", "delete", "not-a-uri"};
    CHECK(router.Dispatch(4, argv) == 99);
}

TEST_CASE("transport create: missing --desc returns 99",
          "[cli][executor]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "transport", "create",
                          "--package", "ZTEST"};
    CHECK(router.Dispatch(5, argv) == 99);
}

TEST_CASE("object create: missing --type returns 99",
          "[cli][executor]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "object", "create",
                          "--name", "ZCL_FOO", "--package", "ZTEST"};
    CHECK(router.Dispatch(7, argv) == 99);
}

TEST_CASE("bw read-query: invalid component type fails before session setup",
          "[cli][executor][bw]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "bw", "read-query", "foo", "ZQ_TEST"};
    const auto result = DispatchWithStderrCapture(router, 5, argv);
    CHECK(result.exit_code == 99);
    CHECK(result.stderr_text.find("Unsupported query component type") != std::string::npos);
}

TEST_CASE("bw read-query: invalid --format fails before session setup",
          "[cli][executor][bw]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "bw", "read-query", "ZQ_TEST", "--format=dot"};
    const auto result = DispatchWithStderrCapture(router, 5, argv);
    CHECK(result.exit_code == 99);
    CHECK(result.stderr_text.find("Invalid --format") != std::string::npos);
}

TEST_CASE("bw read-query: invalid --version fails before session setup",
          "[cli][executor][bw]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "bw", "read-query", "ZQ_TEST", "--version=x"};
    const auto result = DispatchWithStderrCapture(router, 5, argv);
    CHECK(result.exit_code == 99);
    CHECK(result.stderr_text.find("Invalid --version") != std::string::npos);
}

TEST_CASE("bw read-query: invalid --layout fails before session setup",
          "[cli][executor][bw]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "bw", "read-query", "ZQ_TEST", "--layout=wide"};
    const auto result = DispatchWithStderrCapture(router, 5, argv);
    CHECK(result.exit_code == 99);
    CHECK(result.stderr_text.find("Invalid --layout") != std::string::npos);
}

TEST_CASE("bw read-query: invalid --direction fails before session setup",
          "[cli][executor][bw]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "bw", "read-query", "ZQ_TEST", "--direction=BT"};
    const auto result = DispatchWithStderrCapture(router, 5, argv);
    CHECK(result.exit_code == 99);
    CHECK(result.stderr_text.find("Invalid --direction") != std::string::npos);
}

TEST_CASE("bw read-query: invalid --focus-role fails before session setup",
          "[cli][executor][bw]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "bw", "read-query", "ZQ_TEST", "--focus-role=everything"};
    const auto result = DispatchWithStderrCapture(router, 5, argv);
    CHECK(result.exit_code == 99);
    CHECK(result.stderr_text.find("Invalid --focus-role") != std::string::npos);
}

TEST_CASE("bw read-query: invalid --max-nodes-per-role fails before session setup",
          "[cli][executor][bw]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "bw", "read-query", "ZQ_TEST", "--max-nodes-per-role=0"};
    const auto result = DispatchWithStderrCapture(router, 5, argv);
    CHECK(result.exit_code == 99);
    CHECK(result.stderr_text.find("Invalid --max-nodes-per-role") != std::string::npos);
}

TEST_CASE("bw read-query: invalid --json-shape fails before session setup",
          "[cli][executor][bw]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "bw", "read-query", "ZQ_TEST", "--json-shape=flat"};
    const auto result = DispatchWithStderrCapture(router, 5, argv);
    CHECK(result.exit_code == 99);
    CHECK(result.stderr_text.find("Invalid --json-shape") != std::string::npos);
}

TEST_CASE("bw read-query: --upstream-dtp requires query component type",
          "[cli][executor][bw]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "bw", "read-query", "variable", "ZVAR_FY", "--upstream-dtp=DTP_ZSALES"};
    const auto result = DispatchWithStderrCapture(router, 6, argv);
    CHECK(result.exit_code == 99);
    CHECK(result.stderr_text.find("--upstream-dtp is only supported") != std::string::npos);
}

TEST_CASE("bw read-query: invalid --upstream mode fails before session setup",
          "[cli][executor][bw]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "bw", "read-query", "ZQ_TEST", "--upstream=smart"};
    const auto result = DispatchWithStderrCapture(router, 5, argv);
    CHECK(result.exit_code == 99);
    CHECK(result.stderr_text.find("Invalid --upstream") != std::string::npos);
}

TEST_CASE("bw read-query: --upstream=auto requires query component type",
          "[cli][executor][bw]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "bw", "read-query", "variable", "ZVAR_FY", "--upstream=auto"};
    const auto result = DispatchWithStderrCapture(router, 6, argv);
    CHECK(result.exit_code == 99);
    CHECK(result.stderr_text.find("--upstream=auto is only supported") != std::string::npos);
}

TEST_CASE("bw read-query: invalid --upstream-max-xref fails before session setup",
          "[cli][executor][bw]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "bw", "read-query", "ZQ_TEST", "--upstream-max-xref=0"};
    const auto result = DispatchWithStderrCapture(router, 5, argv);
    CHECK(result.exit_code == 99);
    CHECK(result.stderr_text.find("Invalid --upstream-max-xref") != std::string::npos);
}

TEST_CASE("bw read-query: invalid --lineage-max-steps fails before session setup",
          "[cli][executor][bw]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "bw", "read-query", "ZQ_TEST", "--lineage-max-steps=0"};
    const auto result = DispatchWithStderrCapture(router, 5, argv);
    CHECK(result.exit_code == 99);
    CHECK(result.stderr_text.find("Invalid --lineage-max-steps") != std::string::npos);
}

TEST_CASE("bw read-query: too many positional args fails with usage hint",
          "[cli][executor][bw]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "bw", "read-query", "query", "ZQ_TEST", "EXTRA"};
    const auto result = DispatchWithStderrCapture(router, 6, argv);
    CHECK(result.exit_code == 99);
    CHECK(result.stderr_text.find("Too many arguments") != std::string::npos);
}

// ===========================================================================
// source read — pre-session validation
// ===========================================================================

TEST_CASE("source read: missing arg returns 99",
          "[cli][executor][source]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "source", "read"};
    CHECK(router.Dispatch(3, argv) == 99);
}

TEST_CASE("source read: invalid --section value returns 99",
          "[cli][executor][source]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "source", "read",
                          "/sap/bc/adt/oo/classes/zcl_test/source/main",
                          "--section=bogus"};
    const auto result = DispatchWithStderrCapture(router, 5, argv);
    CHECK(result.exit_code == 99);
    CHECK(result.stderr_text.find("Invalid --section") != std::string::npos);
}

TEST_CASE("source read: valid --section values are accepted past validation",
          "[cli][executor][source]") {
    CommandRouter router;
    RegisterAllCommands(router);
    // These should NOT return 99 for the section validation check.
    // They will fail later at session setup (exit 99 for missing credentials)
    // but we verify the section name itself is accepted by checking the
    // error message does NOT mention "Invalid --section".
    for (const auto* sec : {"main", "localdefinitions", "localimplementations",
                             "testclasses", "all"}) {
        std::string section_flag = std::string("--section=") + sec;
        const char* argv[] = {"erpl-adt", "source", "read",
                               "/sap/bc/adt/oo/classes/zcl_test/source/main",
                               section_flag.c_str()};
        const auto result = DispatchWithStderrCapture(router, 5, argv);
        // Must not complain about the section value itself.
        CHECK(result.stderr_text.find("Invalid --section") == std::string::npos);
    }
}

// ===========================================================================
// source read --editor and --color — flag parsing tests
// ===========================================================================

TEST_CASE("source read: --editor is a boolean flag (does not consume next arg)",
          "[cli][executor][source]") {
    // If --editor consumed "ZCL_MY_CLASS" as its value the positional would be
    // empty and we'd get exit 99 with "Missing source URI".
    // But with section validation passing (valid URI provided as first positional)
    // the handler must get past section validation, proving the flag parsed correctly.
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "source", "read",
                          "/sap/bc/adt/oo/classes/zcl_test/source/main",
                          "--editor"};
    const auto result = DispatchWithStderrCapture(router, 5, argv);
    // Should NOT complain about missing URI or invalid section — those validations
    // pass. It will fail at session creation (no SAP system), but that's fine.
    CHECK(result.stderr_text.find("Missing source URI") == std::string::npos);
    CHECK(result.stderr_text.find("Invalid --section") == std::string::npos);
}

TEST_CASE("source read: --color is a boolean flag (does not consume next arg)",
          "[cli][executor][source]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "source", "read",
                          "/sap/bc/adt/oo/classes/zcl_test/source/main",
                          "--color"};
    const auto result = DispatchWithStderrCapture(router, 5, argv);
    CHECK(result.stderr_text.find("Missing source URI") == std::string::npos);
    CHECK(result.stderr_text.find("Invalid --section") == std::string::npos);
}

TEST_CASE("source read: --no-color is a boolean flag (does not consume next arg)",
          "[cli][executor][source]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "source", "read",
                          "/sap/bc/adt/oo/classes/zcl_test/source/main",
                          "--no-color"};
    const auto result = DispatchWithStderrCapture(router, 5, argv);
    CHECK(result.stderr_text.find("Missing source URI") == std::string::npos);
    CHECK(result.stderr_text.find("Invalid --section") == std::string::npos);
}

// ===========================================================================
// --section all routing (liy)
// ===========================================================================

TEST_CASE("source read: --section all is a valid section value (liy)",
          "[cli][executor][source]") {
    // Validates that --section all dispatches correctly without a "Invalid --section" error.
    // Error propagation of non-NotFound secondary-section failures is verified by integration tests
    // (test_06_source.py) since it requires a live mock session.
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "source", "read",
                          "/sap/bc/adt/oo/classes/zcl_test/source/main",
                          "--section", "all"};
    const auto result = DispatchWithStderrCapture(router, 6, argv);
    CHECK(result.stderr_text.find("Invalid --section") == std::string::npos);
}

// ===========================================================================
// IsNewStyleCommand: --no-xref-edges is a boolean flag (5lu)
// ===========================================================================

TEST_CASE("IsNewStyleCommand: --no-xref-edges does not consume positional arg",
          "[cli][executor]") {
    const char* argv[] = {"erpl-adt", "--no-xref-edges", "bw", "export-query"};
    // --no-xref-edges is a global boolean flag — must not consume "bw" as its value
    CHECK(IsNewStyleCommand(4, argv));
}

// ===========================================================================
// bw export-area usage string (y20)
// ===========================================================================

TEST_CASE("bw export-area: missing infoarea prints export-area usage hint",
          "[cli][executor][bw]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "bw", "export-area"};
    const auto result = DispatchWithStderrCapture(router, 3, argv);
    CHECK(result.exit_code == 99);
    // Error must reference "export-area", not the stale "export".
    CHECK(result.stderr_text.find("export-area") != std::string::npos);
}

// ===========================================================================
// activate: missing positional arg (y21)
// ===========================================================================

TEST_CASE("activate run: missing object name returns 99",
          "[cli][executor]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "activate", "run"};
    const auto result = DispatchWithStderrCapture(router, 3, argv);
    CHECK(result.exit_code == 99);
    CHECK(result.stderr_text.find("Missing object") != std::string::npos);
}

// ===========================================================================
// Help text: object create mentions TABL/DT annotations (Task 5)
// ===========================================================================

TEST_CASE("object create --help mentions TABL/DT annotation requirement",
          "[cli][executor][help]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "object", "create", "--help"};
    const auto result = DispatchCaptureBoth(router, 4, argv);
    CHECK(result.exit_code == 0);
    const auto& combined = result.stdout_text + result.stderr_text;
    CHECK(combined.find("TABL/DT") != std::string::npos);
}

// ===========================================================================
// Help text: source write mentions TABL/DT and mandt rule (Task 5)
// ===========================================================================

TEST_CASE("source write --help mentions TABL/DT annotations and ABAP Cloud mandt rule",
          "[cli][executor][help]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "source", "write", "--help"};
    const auto result = DispatchCaptureBoth(router, 4, argv);
    CHECK(result.exit_code == 0);
    const auto& combined = result.stdout_text + result.stderr_text;
    CHECK(combined.find("TABL/DT") != std::string::npos);
    CHECK(combined.find("mandt") != std::string::npos);
}

// ===========================================================================
// Outcome reporters
// ===========================================================================

// ---------------------------------------------------------------------------
// ReportActivationOutcome
// ---------------------------------------------------------------------------

TEST_CASE("ReportActivationOutcome: total==0 prints nothing-to-activate and returns 0",
          "[cli][executor][outcome]") {
    std::ostringstream out;
    std::ostringstream err;
    OutputFormatter fmt(/*json=*/false, /*color=*/false, out, err);
    ActivationResult act;
    act.total = 0;
    const int code = ReportActivationOutcome(act, fmt, "ZCL_FOO", err);
    CHECK(code == 0);
    CHECK(out.str().find("Nothing to activate") != std::string::npos);
    CHECK(err.str().empty());
}

TEST_CASE("ReportActivationOutcome: failed>0 writes error counts to err and returns 5",
          "[cli][executor][outcome]") {
    std::ostringstream out;
    std::ostringstream err;
    OutputFormatter fmt(/*json=*/false, /*color=*/false, out, err);
    ActivationResult act;
    act.total = 1;
    act.failed = 1;
    act.error_messages = {"Syntax error in line 42"};
    const int code = ReportActivationOutcome(act, fmt, "ZCL_FOO", err);
    CHECK(code == 5);
    CHECK(err.str().find("1 error") != std::string::npos);
    CHECK(err.str().find("Syntax error in line 42") != std::string::npos);
}

// #90: text mode names the place, compiler style: object include:line:column.
TEST_CASE("ReportActivationOutcome: an error names object, include and line",
          "[cli][executor][outcome]") {
    std::ostringstream out;
    std::ostringstream err;
    OutputFormatter fmt(/*json=*/false, /*color=*/false, out, err);
    ActivationResult act;
    act.total = 2;
    act.failed = 1;
    act.error_messages = {"Activation was cancelled.", "Type \"ZCL_PRCX\" is unknown."};
    act.messages = {ActivationMessageFrom("W", "Activation was cancelled.", "", ""),
                    ActivationMessageFrom("E", "Type \"ZCL_PRCX\" is unknown.",
                                          "/sap/bc/adt/oo/classes/zcl_prc/includes/testclasses#start=9,23", "")};
    CHECK(ReportActivationOutcome(act, fmt, "ZCL_PRC", err) == 5);
    CHECK(err.str().find("  Activation was cancelled.\n") != std::string::npos);
    CHECK(err.str().find("  ZCL_PRC testclasses:9:23: Type \"ZCL_PRCX\" is unknown.") !=
          std::string::npos);
}

// #90: the JSON CLI and MCP share - the text list stays, messages add the place.
TEST_CASE("ActivationResultToJson: messages carry the place", "[cli][executor][outcome]") {
    ActivationResult act;
    act.activated = 1;
    act.failed = 1;
    act.error_messages = {"Activation was cancelled.", "boom"};
    act.messages = {ActivationMessageFrom("W", "Activation was cancelled.", "", ""),
                    ActivationMessageFrom("E", "boom",
                                          "/sap/bc/adt/oo/classes/zcl_prc/source/main#start=7,16", "Class ZCL_PRC")};
    const auto j = ActivationResultToJson(act);
    CHECK(j["activated"] == 1);
    CHECK(j["failed"] == 1);
    CHECK(j["error_messages"] == nlohmann::json::array({"Activation was cancelled.", "boom"}));
    REQUIRE(j["messages"].size() == 2);
    CHECK(j["messages"][0] == nlohmann::json{{"type", "W"}, {"text", "Activation was cancelled."}});
    CHECK(j["messages"][1] == nlohmann::json{{"type", "E"},
                                             {"text", "boom"},
                                             {"description", "Class ZCL_PRC"},
                                             {"object", "ZCL_PRC"},
                                             {"include", "main"},
                                             {"uri", "/sap/bc/adt/oo/classes/zcl_prc/source/main"},
                                             {"line", 7},
                                             {"column", 16}});
}

TEST_CASE("ReportActivationOutcome: success prints Activated label and returns 0",
          "[cli][executor][outcome]") {
    std::ostringstream out;
    std::ostringstream err;
    OutputFormatter fmt(/*json=*/false, /*color=*/false, out, err);
    ActivationResult act;
    act.total = 1;
    act.activated = 1;
    act.failed = 0;
    const int code = ReportActivationOutcome(act, fmt, "/sap/bc/adt/oo/classes/zcl_foo", err);
    CHECK(code == 0);
    CHECK(out.str().find("Activated") != std::string::npos);
    CHECK(out.str().find("zcl_foo") != std::string::npos);
    CHECK(err.str().empty());
}

// #133: warnings of a successful activation were in the JSON only.
TEST_CASE("ReportActivationOutcome: success shows SAP's warnings with their place",
          "[cli][executor][outcome]") {
    std::ostringstream out;
    std::ostringstream err;
    OutputFormatter fmt(/*json=*/false, /*color=*/false, out, err);
    ActivationResult act;
    act.total = 1;
    act.activated = 1;
    act.messages = {ActivationMessageFrom(
        "W", "Message W1", "/sap/bc/adt/oo/classes/zcl_prc/source/main#start=7,16", "")};
    act.error_messages = {"Message W1"};
    CHECK(ReportActivationOutcome(act, fmt, "ZCL_PRC", err) == 0);
    CHECK(out.str() == "Activated: ZCL_PRC\n");
    CHECK(err.str().find("ZCL_PRC main:7:16: Message W1") != std::string::npos);
}

// ---------------------------------------------------------------------------
// Outcome exit codes (#75): the same code in text and JSON mode, so an agent
// gating on $? sees a failed activation, test or check without parsing JSON.
// ---------------------------------------------------------------------------

TEST_CASE("ActivationExitCode: 5 when any object failed, else 0",
          "[cli][executor][outcome]") {
    ActivationResult act;
    act.total = 1;
    act.activated = 1;
    CHECK(ActivationExitCode(act) == 0);
    // A4H answers a broken class with activated=1 and failed=1 together:
    // the failure decides.
    act.failed = 1;
    CHECK(ActivationExitCode(act) == 5);
    const ActivationResult nothing;
    CHECK(ActivationExitCode(nothing) == 0);
}

TEST_CASE("TestRunExitCode: 7 when a method failed, else 0",
          "[cli][executor][outcome]") {
    TestMethodResult passed;
    passed.name = "OK";
    TestMethodResult failed;
    failed.name = "KO";
    TestAlert alert;
    alert.kind = "failedAssertion";
    alert.severity = "critical";
    failed.alerts.push_back(alert);

    TestClassResult cls;
    cls.name = "ZCL_FOO";
    cls.methods.push_back(passed);
    TestRunResult run;
    run.classes.push_back(cls);
    CHECK(TestRunExitCode(run) == 0);

    run.classes[0].methods.push_back(failed);
    CHECK(TestRunExitCode(run) == 7);

    // No test methods is not a failure — the JSON carries a note instead.
    const TestRunResult empty;
    CHECK(TestRunExitCode(empty) == 0);
}

// #133: the text output had only the alert titles, class alerts only without
// methods, and nothing at all when there was no test.
TEST_CASE("PrintTestRun: text shows what the JSON has", "[cli][executor][outcome]") {
    std::ostringstream empty;
    PrintTestRun(TestRunResult{}, empty);
    CHECK(empty.str().find("No test methods found") != std::string::npos);

    const auto alert = [](const std::string& title, const std::string& detail) {
        TestAlert a;
        a.kind = "failedAssertion";
        a.severity = "critical";
        a.title = title;
        a.detail = detail;
        return a;
    };
    TestMethodResult method;
    method.name = "PRICE";
    method.alerts.push_back(alert("Wrong price", "Expected [10]\nActual [9]"));
    TestClassResult tests;
    tests.name = "LTC_PRICE";
    tests.methods.push_back(method);
    tests.alerts.push_back(alert("Class teardown failed", "division by zero"));
    TestClassResult skipped;
    skipped.name = "LTC_DANGEROUS";
    skipped.alerts.push_back(alert("Risk level exceeded", ""));
    skipped.alerts[0].kind = "warning";
    skipped.alerts[0].severity = "tolerable";
    TestRunResult run;
    run.alerts.push_back(alert("Syntax error in test code", "Line 3"));
    run.classes = {tests, skipped};
    std::ostringstream out;
    PrintTestRun(run, out);
    CHECK(out.str() ==
          "Test results: 1 methods, 1 failed\n"
          "  [FAIL] Syntax error in test code\n"
          "    Line 3\n"
          "  [FAIL] LTC_PRICE\n"
          "    critical: Class teardown failed\n"
          "      division by zero\n"
          "  [FAIL] LTC_PRICE->PRICE\n"
          "    critical: Wrong price\n"
          "      Expected [10]\n"
          "      Actual [9]\n"
          "  [SKIP] LTC_DANGEROUS\n"
          "    tolerable: Risk level exceeded\n");
}

TEST_CASE("AtcExitCode: 8 on a priority-1 finding, warnings pass",
          "[cli][executor][outcome]") {
    AtcResult atc;
    CHECK(AtcExitCode(atc) == 0);
    AtcFinding warning;
    warning.priority = 2;
    atc.findings.push_back(warning);
    AtcFinding info;
    info.priority = 3;
    atc.findings.push_back(info);
    CHECK(AtcExitCode(atc) == 0);
    AtcFinding error;
    error.priority = 1;
    atc.findings.push_back(error);
    CHECK(AtcExitCode(atc) == 8);
}

TEST_CASE("SyntaxCheckExitCode: 8 on an error message, warnings pass",
          "[cli][executor][outcome]") {
    std::vector<SyntaxMessage> msgs;
    CHECK(SyntaxCheckExitCode(msgs) == 0);
    SyntaxMessage w;
    w.type = "W";
    msgs.push_back(w);
    CHECK(SyntaxCheckExitCode(msgs) == 0);
    for (const char* type : {"E", "A", "X"}) {
        std::vector<SyntaxMessage> with_error = msgs;
        SyntaxMessage e;
        e.type = type;
        with_error.push_back(e);
        CHECK(SyntaxCheckExitCode(with_error) == 8);
    }
}

// ---------------------------------------------------------------------------
// ResolveActivationObjects (#82, crew F6): `activate a b` is one request,
// URIs carry type and name, and an argument that does not resolve stops it.
// ---------------------------------------------------------------------------

TEST_CASE("ResolveActivationObjects: URIs are typed, in order", "[cli][executor][activate]") {
    erpl_adt::testing::MockAdtSession mock;
    auto result = ResolveActivationObjects(
        mock, {"/sap/bc/adt/functions/groups/zerpl_fx_fg/source/main",
               "/sap/bc/adt/functions/groups/zerpl_fx_fg"});
    REQUIRE(result.IsOk());
    const auto& objects = result.Value();
    REQUIRE(objects.size() == 2);
    CHECK(objects[0].type == "FUGR/I");
    CHECK(objects[0].name == "SAPLZERPL_FX_FG");
    CHECK(objects[0].parent_uri == "/sap/bc/adt/functions/groups/zerpl_fx_fg");
    CHECK(objects[1].type == "FUGR/F");
    CHECK(objects[1].name == "ZERPL_FX_FG");
    CHECK(mock.GetCallCount() == 0);  // URIs need no search
}

namespace {

// Search answers in the shape A4H sends them: type, uri.
std::string SearchXml(const std::string& name,
                      const std::vector<std::pair<std::string, std::string>>& hits) {
    std::string xml = "<adtcore:objectReferences xmlns:adtcore=\"http://www.sap.com/adt/core\">";
    for (const auto& [type, uri] : hits) {
        xml += "<adtcore:objectReference adtcore:uri=\"" + uri + "\" adtcore:type=\"" + type +
               "\" adtcore:name=\"" + name + "\"/>";
    }
    return xml + "</adtcore:objectReferences>";
}

}  // namespace

// #133: the first hit won, so a command could work on the wrong object.
TEST_CASE("ResolveActivationObjects: a name with several objects stops with their URIs",
          "[cli][executor][activate]") {
    erpl_adt::testing::MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, SearchXml("ZI_TRAVEL", {{"BDEF/BDO", "/sap/bc/adt/bo/behaviordefinitions/zi_travel"},
                                          {"DDLS/DF", "/sap/bc/adt/ddic/ddl/sources/zi_travel"}})}));
    auto result = ResolveActivationObjects(mock, {"ZI_TRAVEL"});
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::Validation);
    const auto& message = result.Error().message;
    CHECK(message.find("BDEF/BDO /sap/bc/adt/bo/behaviordefinitions/zi_travel") != std::string::npos);
    CHECK(message.find("DDLS/DF /sap/bc/adt/ddic/ddl/sources/zi_travel") != std::string::npos);
}

// What is not ambiguous (all captured from A4H): objects ADT only links to SAP
// GUI for, the CDS entity inside its own DDL source, and what the command
// cannot mean.
TEST_CASE("ResolveActivationObjects: namesakes that cannot be meant are no ambiguity",
          "[cli][executor][activate]") {
    struct Case {
        std::vector<std::pair<std::string, std::string>> hits;
        std::string type;
    };
    const std::vector<Case> cases = {
        {{{"SHLP/DH", "/sap/bc/adt/vit/wb/object_type/shlpdh/object_name/ZX"},
          {"TABL/DT", "/sap/bc/adt/ddic/tables/zx"}}, "TABL/DT"},
        {{{"STOB/DO", "/sap/bc/adt/ddic/ddl/sources/zx/source/main#name=zx"},
          {"DDLS/DF", "/sap/bc/adt/ddic/ddl/sources/zx"}}, "DDLS/DF"},
        {{{"DEVC/K", "/sap/bc/adt/packages/zx"},
          {"FUGR/F", "/sap/bc/adt/functions/groups/zx"}}, "FUGR/F"},
        {{{"TRAN/T", "/sap/bc/adt/vit/wb/object_type/trant/object_name/ZX"}}, "TRAN/T"},
    };
    for (const auto& c : cases) {
        CAPTURE(c.type);
        erpl_adt::testing::MockAdtSession mock;
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, SearchXml("ZX", c.hits)}));
        auto result = ResolveActivationObjects(mock, {"ZX"});
        REQUIRE(result.IsOk());
        CHECK(result.Value()[0].type == c.type);
    }
}

// #133: `source write <uri>/source/main --section testclasses` ignored the flag
// and overwrote the main source with the test code.
TEST_CASE("ResolveSourceTarget: --section decides, else the URI's own section",
          "[cli][executor][source]") {
    const std::string cls = "/sap/bc/adt/oo/classes/zcl_x";
    const std::string incl = "/sap/bc/adt/programs/includes/zincl";
    const std::string fincl = "/sap/bc/adt/functions/groups/zfg/includes/lzfgf01";
    struct Case {
        std::string arg;
        std::optional<std::string> section;
        std::string object_uri;
        std::string source_uri;
    };
    const std::vector<Case> cases = {
        {cls, std::nullopt, cls, cls + "/source/main"},
        {cls, "testclasses", cls, cls + "/includes/testclasses"},
        {cls + "/source/main", std::nullopt, cls, cls + "/source/main"},
        {cls + "/source/main", "testclasses", cls, cls + "/includes/testclasses"},
        {cls + "/includes/testclasses", std::nullopt, cls, cls + "/includes/testclasses"},
        {cls + "/includes/testclasses", "main", cls, cls + "/source/main"},
        {cls + "/includes/testclasses", "localdefinitions", cls, cls + "/includes/definitions"},
        {cls + "/includes/macros", std::nullopt, cls, cls + "/includes/macros"},
        {incl, std::nullopt, incl, incl + "/source/main"},
        {incl + "/source/main", std::nullopt, incl, incl + "/source/main"},
        {fincl, std::nullopt, fincl, fincl + "/source/main"},
    };
    for (const auto& c : cases) {
        CAPTURE(c.arg, c.section.value_or("-"));
        erpl_adt::testing::MockAdtSession mock;
        auto target = ResolveSourceTarget(mock, c.arg, c.section);
        REQUIRE(target.IsOk());
        CHECK(target.Value().object_uri == c.object_uri);
        CHECK(target.Value().source_uri == c.source_uri);
        CHECK(mock.GetCallCount() == 0);
    }
}

TEST_CASE("ResolveSourceTarget: a name means the object that has a source",
          "[cli][executor][source]") {
    struct Case {
        std::vector<std::pair<std::string, std::string>> hits;
        std::string source_uri;  // empty: ambiguous
    };
    // Hits as A4H sends them for /DMO/FLIGHT, SUSR, STATUS_UPDATE, SAPLSUSR,
    // I_CURRENCY and /DMO/I_TRAVEL_U, names shortened.
    const std::vector<Case> cases = {
        {{{"TABL/DT", "/sap/bc/adt/ddic/tables/zx"}, {"DEVC/K", "/sap/bc/adt/packages/zx"}},
         "/sap/bc/adt/ddic/tables/zx/source/main"},
        {{{"DEVC/K", "/sap/bc/adt/packages/zx"}, {"FUGR/F", "/sap/bc/adt/functions/groups/zx"}},
         "/sap/bc/adt/functions/groups/zx/source/main"},
        {{{"ENHS/XS", "/sap/bc/adt/enhancements/enhsxs/zx"},
          {"FUGR/FF", "/sap/bc/adt/functions/groups/zg/fmodules/zx"}},
         "/sap/bc/adt/functions/groups/zg/fmodules/zx/source/main"},
        {{{"FUGR/I", "/sap/bc/adt/functions/groups/zg/source/main"}},
         "/sap/bc/adt/functions/groups/zg/source/main"},
        {{{"DDLS/DF", "/sap/bc/adt/ddic/ddl/sources/zx"},
          {"STOB/DO", "/sap/bc/adt/ddic/ddl/sources/zx/source/main#name=zx"}},
         "/sap/bc/adt/ddic/ddl/sources/zx/source/main"},
        {{{"STOB/DO", "/sap/bc/adt/ddic/ddl/sources/zother/source/main#name=zx"}},
         "/sap/bc/adt/ddic/ddl/sources/zother/source/main"},
        {{{"BDEF/BDO", "/sap/bc/adt/bo/behaviordefinitions/zx"},
          {"DDLS/DF", "/sap/bc/adt/ddic/ddl/sources/zx"},
          {"STOB/DO", "/sap/bc/adt/ddic/ddl/sources/zx/source/main#name=zx"}},
         ""},
        // Neither has a source: say so, do not let one of them win.
        {{{"DTEL/DE", "/sap/bc/adt/ddic/dataelements/zx"}, {"DOMA/DD", "/sap/bc/adt/ddic/domains/zx"}},
         ""},
    };
    for (const auto& c : cases) {
        CAPTURE(c.source_uri);
        erpl_adt::testing::MockAdtSession mock;
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, SearchXml("ZX", c.hits)}));
        auto target = ResolveSourceTarget(mock, "zx", std::nullopt, "");
        REQUIRE(target.IsOk() == !c.source_uri.empty());
        if (target.IsOk()) {
            CHECK(target.Value().source_uri == c.source_uri);
        } else {
            CHECK(target.Error().message.find("is the name of 2 objects") != std::string::npos);
        }
    }
    erpl_adt::testing::MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, SearchXml("ZX", {{"DDLS/DF", "/sap/bc/adt/ddic/ddl/sources/zx"}})}));
    REQUIRE(ResolveSourceTarget(mock, "ZX", std::nullopt, "DDLS").IsOk());
    CHECK(mock.GetCalls()[0].path.find("objectType=DDLS") != std::string::npos);
}

TEST_CASE("ResolveActivationObjects: an unknown name is the error, nothing resolved after it",
          "[cli][executor][activate]") {
    erpl_adt::testing::MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, "<adtcore:objectReferences xmlns:adtcore=\"http://www.sap.com/adt/core\"/>"}));
    auto result = ResolveActivationObjects(
        mock, {"/sap/bc/adt/oo/classes/zcl_a", "ZZZ_DOES_NOT_EXIST", "ZCL_LATER"});
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::NotFound);
    CHECK(mock.GetCallCount() == 1);  // ZCL_LATER was not looked up
}

// ---------------------------------------------------------------------------
// service publish / unpublish (#104)
// ---------------------------------------------------------------------------

namespace {
ServicePublishResult MakePublishResult(const std::string& severity) {
    ServicePublishResult r;
    r.binding = "ZUI_ERPL_O2";
    r.service_version = "0001";
    r.odata = ODataVersion::V2;
    r.action = ServicePublishAction::Publish;
    r.severity = severity;
    r.short_text = severity == "OK"
        ? "Local Service Endpoint of service ZUI_ERPL_O2 is activated locally"
        : "Service binding ZUI_ERPL_O2 is not active";
    r.long_text = severity == "OK" ? "" : "Activate the service binding first.";
    return r;
}
}  // namespace

TEST_CASE("service group has publish and unpublish", "[cli][executor][service]") {
    CommandRouter router;
    RegisterAllCommands(router);
    auto cmds = router.CommandsForGroup("service");
    CHECK(cmds.size() == 2);
}

TEST_CASE("service publish: missing binding returns 99", "[cli][executor][service]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "service", "publish"};
    CHECK(router.Dispatch(3, argv) == 99);
    const char* argv2[] = {"erpl-adt", "service", "unpublish"};
    CHECK(router.Dispatch(3, argv2) == 99);
}

TEST_CASE("service publish: unknown --odata returns 99 before connecting",
          "[cli][executor][service]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "service", "publish", "ZUI_ERPL_O2", "--odata", "v3"};
    CHECK(router.Dispatch(6, argv) == 99);
    const char* argv2[] = {"erpl-adt", "service", "unpublish", "ZUI_ERPL_O2", "--odata=v1"};
    CHECK(router.Dispatch(5, argv2) == 99);
}

TEST_CASE("service publish: --odata and --service-version take values",
          "[cli][executor][service]") {
    const char* argv[] = {"erpl-adt", "service", "publish", "--odata", "v4",
                          "--service-version", "0002", "ZUI_ERPL_O4"};
    auto parsed = CommandRouter::Parse(8, argv);
    REQUIRE(parsed.IsOk());
    const auto& args = parsed.Value();
    REQUIRE(args.positional.size() == 1);
    CHECK(args.positional[0] == "ZUI_ERPL_O4");
    CHECK(args.flags.at("odata") == "v4");
    CHECK(args.flags.at("service-version") == "0002");
}

TEST_CASE("IsNewStyleCommand: service is a command group", "[cli][executor][service]") {
    const char* argv[] = {"erpl-adt", "service", "publish", "ZUI_ERPL_O2"};
    CHECK(IsNewStyleCommand(4, argv));
}

TEST_CASE("ReportServicePublishOutcome: OK in text mode exits 0", "[cli][executor][service]") {
    std::ostringstream out;
    std::ostringstream err;
    OutputFormatter fmt(/*json=*/false, /*color=*/false, out, err);
    const int code = ReportServicePublishOutcome(MakePublishResult("OK"), fmt, out, err);
    CHECK(code == 0);
    CHECK(out.str().find("Published: ZUI_ERPL_O2 (OData v2, version 0001)") != std::string::npos);
    CHECK(out.str().find("is activated locally") != std::string::npos);
    CHECK(err.str().empty());
}

TEST_CASE("ReportServicePublishOutcome: unpublish OK says Unpublished", "[cli][executor][service]") {
    std::ostringstream out;
    std::ostringstream err;
    OutputFormatter fmt(/*json=*/false, /*color=*/false, out, err);
    auto r = MakePublishResult("OK");
    r.action = ServicePublishAction::Unpublish;
    r.odata = ODataVersion::V4;
    CHECK(ReportServicePublishOutcome(r, fmt, out, err) == 0);
    CHECK(out.str().find("Unpublished: ZUI_ERPL_O2 (OData v4, version 0001)") != std::string::npos);
}

TEST_CASE("ReportServicePublishOutcome: ERROR in text mode exits 5 with SAP's texts",
          "[cli][executor][service]") {
    std::ostringstream out;
    std::ostringstream err;
    OutputFormatter fmt(/*json=*/false, /*color=*/false, out, err);
    const int code = ReportServicePublishOutcome(MakePublishResult("ERROR"), fmt, out, err);
    CHECK(code == 5);
    CHECK(err.str().find("Publish of ZUI_ERPL_O2 (OData v2, version 0001) failed (severity ERROR)") !=
          std::string::npos);
    CHECK(err.str().find("Service binding ZUI_ERPL_O2 is not active") != std::string::npos);
    CHECK(err.str().find("Activate the service binding first.") != std::string::npos);
}

TEST_CASE("ReportServicePublishOutcome: JSON keeps severity and texts; exit code follows severity",
          "[cli][executor][service]") {
    {
        std::ostringstream out;
        std::ostringstream err;
        OutputFormatter fmt(/*json=*/true, /*color=*/false, out, err);
        CHECK(ReportServicePublishOutcome(MakePublishResult("OK"), fmt, out, err) == 0);
        auto j = nlohmann::json::parse(out.str());
        CHECK(j["ok"] == true);
        CHECK(j["severity"] == "OK");
        CHECK(j["binding"] == "ZUI_ERPL_O2");
        CHECK(j["odata"] == "v2");
        CHECK(j["action"] == "publish");
        CHECK(j["service_version"] == "0001");
        CHECK(j["long_text"] == "");
    }
    {
        std::ostringstream out;
        std::ostringstream err;
        OutputFormatter fmt(/*json=*/true, /*color=*/false, out, err);
        CHECK(ReportServicePublishOutcome(MakePublishResult("ERROR"), fmt, out, err) == 5);
        auto j = nlohmann::json::parse(out.str());
        CHECK(j["ok"] == false);
        CHECK(j["severity"] == "ERROR");
        CHECK(j["short_text"] == "Service binding ZUI_ERPL_O2 is not active");
        CHECK(j["long_text"] == "Activate the service binding first.");
    }
}

// ---------------------------------------------------------------------------
// ReportClassRunOutcome
// ---------------------------------------------------------------------------

TEST_CASE("ReportClassRunOutcome: Error: prefix causes PrintError and returns 99",
          "[cli][executor][outcome]") {
    std::ostringstream out;
    std::ostringstream err;
    OutputFormatter fmt(/*json=*/false, /*color=*/false, out, err);
    ClassRunResult cr;
    cr.class_name = "ZCL_MY_CLASS";
    cr.output = "Error: Something went wrong";
    const int code = ReportClassRunOutcome(cr, fmt, out);
    CHECK(code == 99);
    CHECK(out.str().empty());
    CHECK(err.str().find("Something went wrong") != std::string::npos);
}

TEST_CASE("ReportClassRunOutcome: normal output is written to out stream and returns 0",
          "[cli][executor][outcome]") {
    std::ostringstream out;
    std::ostringstream err;
    OutputFormatter fmt(/*json=*/false, /*color=*/false, out, err);
    ClassRunResult cr;
    cr.class_name = "ZCL_MY_CLASS";
    cr.output = "Hello from ABAP console\n";
    const int code = ReportClassRunOutcome(cr, fmt, out);
    CHECK(code == 0);
    CHECK(out.str() == "Hello from ABAP console\n");
    CHECK(err.str().empty());
}

TEST_CASE("ReportClassRunOutcome: JSON mode emits JSON and returns 0",
          "[cli][executor][outcome]") {
    std::ostringstream out;
    std::ostringstream err;
    OutputFormatter fmt(/*json=*/true, /*color=*/false, out, err);
    ClassRunResult cr;
    cr.class_name = "ZCL_MY_CLASS";
    cr.output = "Error: this is ignored in JSON mode";
    const int code = ReportClassRunOutcome(cr, fmt, out);
    CHECK(code == 0);
    // JSON output must contain both the class name and output fields.
    const auto& text = out.str();
    CHECK(text.find("ZCL_MY_CLASS") != std::string::npos);
    CHECK(text.find("Error: this is ignored in JSON mode") != std::string::npos);
}

// ---------------------------------------------------------------------------
// PrintTableAnnotationHintIfNeeded
// ---------------------------------------------------------------------------

TEST_CASE("PrintTableAnnotationHintIfNeeded: ddic/tables URI + can't save -> hint printed",
          "[cli][executor][outcome]") {
    std::ostringstream err;
    Error e;
    e.message = "Can't save due to errors in source; execute check for details";
    PrintTableAnnotationHintIfNeeded(e, "/sap/bc/adt/ddic/tables/ztbl_foo/source/main", err);
    CHECK(err.str().find("enhancement.category") != std::string::npos);
    CHECK(err.str().find("@AbapCatalog.tableCategory") != std::string::npos);
    CHECK(err.str().find("TABL/DT") != std::string::npos);
}

TEST_CASE("PrintTableAnnotationHintIfNeeded: non-table URI -> no hint printed",
          "[cli][executor][outcome]") {
    std::ostringstream err;
    Error e;
    e.message = "Can't save due to errors in source";
    PrintTableAnnotationHintIfNeeded(e, "/sap/bc/adt/oo/classes/zcl_foo/source/main", err);
    CHECK(err.str().empty());
}

TEST_CASE("PrintTableAnnotationHintIfNeeded: ddic/tables URI + other error -> no hint printed",
          "[cli][executor][outcome]") {
    std::ostringstream err;
    Error e;
    e.message = "Object not found";
    PrintTableAnnotationHintIfNeeded(e, "/sap/bc/adt/ddic/tables/ztbl_foo/source/main", err);
    CHECK(err.str().empty());
}

// ===========================================================================
// Name-or-URI support: object read, source write, source check
// ===========================================================================

TEST_CASE("object read: plain name fails at session (not URI parse)",
          "[cli][executor][name-resolution]") {
    CommandRouter router;
    RegisterAllCommands(router);
    // Pass a plain name with --host invalid.local — connection will fail,
    // but the error must NOT be "Invalid URI".
    const char* argv[] = {"erpl-adt", "--host", "invalid.local",
                          "object", "read", "ZCL_TEST"};
    std::ostringstream err;
    auto* old_err = std::cerr.rdbuf(err.rdbuf());
    const int code = router.Dispatch(6, argv);
    std::cerr.rdbuf(old_err);
    CHECK(code != 0);
    CHECK(err.str().find("Invalid URI") == std::string::npos);
}

TEST_CASE("source write: plain name fails at session (not /source/ segment error)",
          "[cli][executor][name-resolution]") {
    CommandRouter router;
    RegisterAllCommands(router);
    // Need a real (but missing) file so we get past file-read validation.
    // Use /dev/null as a zero-byte "file".
    const char* argv[] = {"erpl-adt", "--host", "invalid.local",
                          "source", "write", "ZCL_TEST",
                          "--file", "/dev/null"};
    std::ostringstream err;
    auto* old_err = std::cerr.rdbuf(err.rdbuf());
    const int code = router.Dispatch(8, argv);
    std::cerr.rdbuf(old_err);
    CHECK(code != 0);
    CHECK(err.str().find("expected /source/ segment") == std::string::npos);
}

TEST_CASE("source check: plain name fails at session (not Invalid URI error)",
          "[cli][executor][name-resolution]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "--host", "invalid.local",
                          "source", "check", "ZCL_TEST"};
    std::ostringstream err;
    auto* old_err = std::cerr.rdbuf(err.rdbuf());
    const int code = router.Dispatch(6, argv);
    std::cerr.rdbuf(old_err);
    CHECK(code != 0);
    CHECK(err.str().find("Invalid URI") == std::string::npos);
}

TEST_CASE("source write: --section invalid value returns 99 before session",
          "[cli][executor][name-resolution]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "source", "write", "ZCL_TEST",
                          "--file", "/dev/null", "--section", "badvalue"};
    CHECK(router.Dispatch(8, argv) == 99);
}

// ===========================================================================
// abapgit: strict flag validation (a typo in a safety flag must not run)
// ===========================================================================

TEST_CASE("abapgit delete: misspelled --dryrun is refused with a hint",
          "[cli][executor][abapgit]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "--host", "invalid.local", "abapgit", "delete",
                          "./no-such-repo", "--package", "$TMP", "--dryrun"};
    auto r = DispatchCaptureBoth(router, 9, argv);
    CHECK(r.exit_code == 99);
    CHECK(r.stderr_text.find("--dryrun") != std::string::npos);
    CHECK(r.stderr_text.find("did you mean --dry-run?") != std::string::npos);
}

TEST_CASE("abapgit deploy: misspelled --dry_run is refused with a hint",
          "[cli][executor][abapgit]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "abapgit", "deploy", "./no-such-repo",
                          "--package", "$TMP", "--dry_run"};
    auto r = DispatchCaptureBoth(router, 7, argv);
    CHECK(r.exit_code == 99);
    CHECK(r.stderr_text.find("did you mean --dry-run?") != std::string::npos);
}

TEST_CASE("abapgit deploy: global connection flags are accepted",
          "[cli][executor][abapgit]") {
    CommandRouter router;
    RegisterAllCommands(router);
    // Valid flags only: fails later on the missing path (exit 2), not on flags.
    const char* argv[] = {"erpl-adt", "--host", "h", "--port", "1", "--user", "U",
                          "--client", "001", "--password-env", "X", "--timeout", "5",
                          "abapgit", "deploy", "./no-such-repo", "--package", "$TMP",
                          "--dry-run", "--force", "--json"};
    auto r = DispatchCaptureBoth(router, 21, argv);
    CHECK(r.exit_code == 2);
    CHECK(r.stderr_text.find("Unknown flag") == std::string::npos);
}

TEST_CASE("abapgit export: --transport is not an export flag",
          "[cli][executor][abapgit]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "abapgit", "export", "./x", "--package", "$TMP",
                          "--objekt", "PROG:Z"};
    auto r = DispatchCaptureBoth(router, 8, argv);
    CHECK(r.exit_code == 99);
    CHECK(r.stderr_text.find("did you mean --object?") != std::string::npos);
}

TEST_CASE("abapgit deploy: an invalid --transport is refused before anything runs",
          "[cli][executor][abapgit]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "abapgit", "deploy", "./no-such-repo", "--package",
                          "ZDEMO", "--transport", "A4HK9' OR '1"};
    auto r = DispatchCaptureBoth(router, 8, argv);
    CHECK(r.exit_code == 99);
    CHECK(r.stderr_text.find("--transport") != std::string::npos);
}

// ===========================================================================
// Unknown flags in every group: warn, or refuse where a typo is dangerous
// ===========================================================================

TEST_CASE("source write: a misspelled --activate warns and the command continues",
          "[cli][executor][flags]") {
    CommandRouter router;
    RegisterAllCommands(router);
    // --section badvalue makes the handler stop with 99 before any session,
    // which proves it ran despite the unknown flag.
    const char* argv[] = {"erpl-adt", "source", "write", "ZCL_TEST", "--file", "/dev/null",
                          "--section", "badvalue", "--activte"};
    auto r = DispatchCaptureBoth(router, 9, argv);
    CHECK(r.exit_code == 99);
    CHECK(r.stderr_text.find(
              "warning: unknown flag --activte for 'source write' (did you mean --activate?)") !=
          std::string::npos);
    CHECK(r.stderr_text.find("section") != std::string::npos);
}

TEST_CASE("Destructive commands refuse unknown flags before doing anything",
          "[cli][executor][flags]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const std::vector<std::pair<std::string, std::string>> destructive = {
        {"object", "delete"},   {"transport", "release"}, {"bw", "delete"},
        {"screen", "delete"},   {"bw", "activate"},       {"bw", "transport"},
        {"bw", "locks"},        {"bw", "job"},            {"bw", "favorites"},
        {"source", "edit"},     {"abapgit", "deploy"},    {"abapgit", "delete"},
        {"abapgit", "status"},  {"abapgit", "export"},    {"abapgit", "cleanup"},
    };
    for (const auto& [group, action] : destructive) {
        INFO(group << " " << action);
        CHECK(router.IsStrictFlags(group, action));
        const char* argv[] = {"erpl-adt", "--host", "invalid.local", group.c_str(),
                              action.c_str(), "X", "--zz-not-a-flag"};
        auto r = DispatchCaptureBoth(router, 7, argv);
        CHECK(r.exit_code == 99);
        CHECK(r.stderr_text.find("Unknown flag --zz-not-a-flag") != std::string::npos);
        CHECK(r.stderr_text.find("Nothing was done") != std::string::npos);
    }
}

TEST_CASE("object delete: a misspelled --transport is refused with a hint",
          "[cli][executor][flags]") {
    CommandRouter router;
    RegisterAllCommands(router);
    const char* argv[] = {"erpl-adt", "object", "delete", "/sap/bc/adt/oo/classes/zcl_x",
                          "--transprt", "A4HK900001"};
    auto r = DispatchCaptureBoth(router, 6, argv);
    CHECK(r.exit_code == 99);
    CHECK(r.stderr_text.find("did you mean --transport?") != std::string::npos);
}

TEST_CASE("Non-destructive commands only warn on unknown flags", "[cli][executor][flags]") {
    CommandRouter router;
    RegisterAllCommands(router);
    for (const auto& [group, action] : std::vector<std::pair<std::string, std::string>>{
             {"source", "write"}, {"search", "query"}, {"object", "read"}, {"bw", "read"},
             {"transport", "list"}, {"object", "create"}}) {
        INFO(group << " " << action);
        CHECK_FALSE(router.IsStrictFlags(group, action));
    }
}

// ===========================================================================
// catalog annotate (#133)
// ===========================================================================

TEST_CASE("catalog annotate: a value that was not written fails the command",
          "[cli][executor][catalog]") {
    const auto path = (std::filesystem::temp_directory_path() /
                       "erpl_adt_test_annotate.duckdb").string();
    std::filesystem::remove(path);
    const auto id = DeriveEntityId("A4H", CatalogDomain::Ddic, "TABL/DT", "ZTAB");
    {
        auto store = DuckDbCatalogStore::Open(path);
        REQUIRE(store.IsOk());
        CatalogEntity entity(id);
        entity.system_sid = "A4H";
        entity.object_type = "TABL/DT";
        entity.technical_name = "ZTAB";
        entity.extracted_at = "2026-07-19T10:00:00Z";
        CatalogFeed feed;
        feed.entities.push_back(entity);
        REQUIRE(store.Value()->WriteFeed(feed).IsOk());
    }
    CommandRouter router;
    RegisterAllCommands(router);
    const auto annotate = [&](const char* json, const char* definition) {
        const char* argv[] = {"erpl-adt", json, "catalog", "annotate", path.c_str(), "--id",
                              id.Value().c_str(), "--definition", definition};
        return DispatchCaptureBoth(router, 9, argv);
    };

    // Latin-1 from an old terminal: the store accepts UTF-8 only.
    const char* not_utf8 = "Gr\xF6\xDF" "e";
    auto result = annotate("--json=false", not_utf8);
    CHECK(result.exit_code == 99);
    CHECK(result.stdout_text.find("Errors: 1") != std::string::npos);
    result = annotate("--json=true", not_utf8);
    CHECK(result.exit_code == 99);
    const auto json = nlohmann::json::parse(result.stdout_text);
    CHECK(json["applied"] == 0);
    CHECK(json["write_errors"].size() == 1);

    CHECK(annotate("--json=true", "Size").exit_code == 0);
    std::filesystem::remove(path);
}

TEST_CASE("catalog sync: the hint after an interrupted run repeats no options",
          "[cli][executor][catalog]") {
    const auto path = (std::filesystem::temp_directory_path() /
                       "erpl_adt_test_sync_hint.duckdb").string();
    std::filesystem::remove(path);
    CommandRouter router;
    RegisterAllCommands(router);
    // Nothing listens on port 1.
    const char* argv[] = {"erpl-adt", "--host=127.0.0.1", "--port=1", "--user=x", "--password=x",
                          "--json=true", "catalog", "sync", path.c_str(), "--sid", "A4H",
                          "--package", "$TMP", "--resolve-ddic-types"};
    const auto result = DispatchCaptureBoth(router, 14, argv);
    CHECK(result.exit_code == 1);
    CHECK(result.stderr_text.find("Repeat the same command with --resume") != std::string::npos);
    CHECK(result.stderr_text.find("catalog sync /") == std::string::npos);
    std::filesystem::remove(path);
}

TEST_CASE("catalog get: text mode prints scalar bw sections and leaves the definitions out",
          "[cli][executor][catalog]") {
    const auto path = std::filesystem::temp_directory_path() / "erpl_adt_catalog_get_text.duckdb";
    std::filesystem::remove(path);
    const auto id = DeriveEntityId("A4H", CatalogDomain::Bw, "ADSO", "ZADSO");
    {
        auto store = DuckDbCatalogStore::Open(path.string());
        REQUIRE(store.IsOk());
        CatalogEntity entity(id);
        entity.domain = CatalogDomain::Bw;
        entity.object_type = "ADSO";
        entity.technical_name = "ZADSO";
        entity.extracted_at = "2026-12-24T00:00:00Z";
        entity.bw = CatalogBwDetail{};
        entity.bw->rows.push_back({"bw_adso_settings",
                                   {{"model_type", "standard"},
                                    {"definition", {{"marker", "IN_DEFINITION"}}}}});
        entity.bw->rows.push_back(
            {"bw_unknown_parts", {{"ordinal", 0}, {"path", "newThing"}, {"total", 1}}});
        REQUIRE(store.Value()->UpsertEntitiesAndFields({entity}, {}).IsOk());
    }

    CommandRouter router;
    RegisterAllCommands(router);
    const auto file = path.string();
    const std::string key = id.Value();
    const char* argv[] = {"erpl-adt", "catalog", "get", file.c_str(), key.c_str()};
    const auto result = DispatchCaptureBoth(router, 5, argv);
    std::filesystem::remove(path);

    INFO(result.stdout_text);
    CHECK(result.exit_code == 0);
    CHECK(result.stdout_text.find("bw.schema_complete: false") != std::string::npos);
    CHECK(result.stdout_text.find("bw.unknown_parts_total: 1") != std::string::npos);
    CHECK(result.stdout_text.find("newThing") != std::string::npos);
    CHECK(result.stdout_text.find("standard") != std::string::npos);
    CHECK(result.stdout_text.find("IN_DEFINITION") == std::string::npos);
    CHECK(result.stdout_text.find("--json") != std::string::npos);
}

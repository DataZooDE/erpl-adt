// A misused command line exits 2, and in --json mode the process exit code is
// the one the JSON error carries.
#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/cli/command_executor.hpp>
#include <erpl_adt/cli/command_router.hpp>
#include <erpl_adt/core/result.hpp>

#include <nlohmann/json.hpp>

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace erpl_adt;

namespace {

struct Run {
    int exit_code;
    std::string err;
};

Run Dispatch(std::vector<const char*> argv) {
    CommandRouter router;
    RegisterAllCommands(router);
    argv.insert(argv.begin(), "erpl-adt");
    std::ostringstream err;
    std::ostringstream out;
    auto* old_err = std::cerr.rdbuf(err.rdbuf());
    auto* old_out = std::cout.rdbuf(out.rdbuf());
    const int code = router.Dispatch(static_cast<int>(argv.size()), argv.data());
    std::cerr.rdbuf(old_err);
    std::cout.rdbuf(old_out);
    return {code, err.str()};
}

}  // namespace

TEST_CASE("usage errors exit 2 and --json says the same", "[cli][exit]") {
    const std::vector<std::vector<const char*>> cases = {
        {"--json", "activate"},
        {"--json", "search"},
        {"--json", "search", "Z*", "--max=abc"},
        {"--json", "object", "read"},
        {"--json", "object", "frobnicate"},
        {"--json"},
    };
    for (const auto& argv : cases) {
        std::string line;
        for (const auto* a : argv) line += std::string(a) + " ";
        INFO(line);
        const auto run = Dispatch(argv);
        CHECK(run.exit_code == 2);
        REQUIRE_FALSE(run.err.empty());
        const auto j = nlohmann::json::parse(run.err);
        CHECK(j["error"]["category"] == "validation");
        CHECK(j["error"]["exit_code"] == 2);
    }
}

TEST_CASE("validation errors exit 2", "[cli][exit]") {
    Error error;
    error.category = ErrorCategory::Validation;
    CHECK(error.ExitCode() == 2);
}

TEST_CASE("object lock without --session-file is refused", "[cli][exit]") {
    // The lock ends with the session, which ends with the command.
    const auto run = Dispatch({"--json", "object", "lock", "/sap/bc/adt/oo/classes/zcl_x"});
    CHECK(run.exit_code == 2);
    const auto j = nlohmann::json::parse(run.err);
    CHECK(j["error"]["category"] == "validation");
    CHECK(j["error"]["message"].get<std::string>().find("--session-file") != std::string::npos);
}

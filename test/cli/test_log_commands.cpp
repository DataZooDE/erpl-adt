#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/cli/log_commands.hpp>

#include "../../test/mocks/mock_adt_session.hpp"

#include <nlohmann/json.hpp>

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace erpl_adt;
using namespace erpl_adt::testing;

namespace {

std::string Fixture(const std::string& name) {
    std::string here = __FILE__;
    here = here.substr(0, here.find_last_of("/\\"));
    std::ifstream in(here.substr(0, here.find_last_of("/\\")) + "/testdata/logs/" + name);
    REQUIRE(in.good());
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

Result<HttpResponse, Error> Http(int status, const std::string& body) {
    return Result<HttpResponse, Error>::Ok(HttpResponse{status, {}, body});
}

struct Ran {
    int code;
    std::string out;
    std::string err;
    int sessions;
};

Ran Run(std::unique_ptr<MockAdtSession> mock, const std::string& action,
        std::map<std::string, std::string> flags, std::vector<std::string> positional = {}) {
    std::ostringstream out;
    std::ostringstream err;
    int sessions = 0;
    CommandRouter router;
    RegisterLogCommands(
        router, LogCommandContext{
                    [&](const CommandArgs&) {
                        ++sessions;
                        return Result<std::unique_ptr<IAdtSession>, Error>::Ok(std::move(mock));
                    },
                    [] { return std::chrono::system_clock::time_point(
                             std::chrono::seconds(1798718400)); },
                    out, err});
    std::vector<std::string> words = {"erpl-adt", "log", action, "--no-color"};
    for (const auto& [key, value] : flags) words.push_back("--" + key + "=" + value);
    words.insert(words.end(), positional.begin(), positional.end());
    std::vector<const char*> argv;
    for (const auto& word : words) argv.push_back(word.c_str());
    const int code = router.Dispatch(static_cast<int>(argv.size()), argv.data());
    return {code, out.str(), err.str(), sessions};
}

}  // namespace

TEST_CASE("log app: a table, and what to do next on stderr", "[cli][logs]") {
    auto mock = std::make_unique<MockAdtSession>();
    mock->EnqueuePost(Http(200, Fixture("balhdr_errors.xml")));
    const auto ran = Run(std::move(mock), "app", {});
    CHECK(ran.code == 0);
    INFO(ran.out);
    CHECK(ran.out.find("2026-12-31 09:17:39") != std::string::npos);
    CHECK(ran.out.find("28537") != std::string::npos);
    CHECK(ran.out.find("00028537") == std::string::npos);
    CHECK(ran.err.find("erpl-adt log show 28537") != std::string::npos);
    std::istringstream lines(ran.out);
    for (std::string line; std::getline(lines, line);) CHECK(line.size() <= 105);
}

TEST_CASE("log app: wrong values are named before SAP is asked", "[cli][logs]") {
    const std::vector<std::pair<std::map<std::string, std::string>, std::string>> cases = {
        {{{"severity", "fatal"}}, "--severity 'fatal' is not known; use error, warning or all"},
        {{{"max", "5000"}}, "--max '5000'"},
        {{{"since", "soon"}}, "--since 'soon'"},
        {{{"since", "1h"}, {"until", "2h"}}, "is before --since"},
        {{{"owner", ""}}, "--owner has no value"},
    };
    for (const auto& [flags, message] : cases) {
        const auto ran = Run(std::make_unique<MockAdtSession>(), "app", flags);
        INFO(ran.err);
        CHECK(ran.code != 0);
        CHECK(ran.err.find(message) != std::string::npos);
        CHECK(ran.out.empty());
        CHECK(ran.sessions == 0);
    }
}

TEST_CASE("log show: messages, and never a partial log that looks whole", "[cli][logs]") {
    // The header page has two rows; the first is the log.
    auto mock = std::make_unique<MockAdtSession>();
    mock->EnqueuePost(Http(200, Fixture("balhdr_errors.xml")));
    mock->EnqueueGet(Http(200, Fixture("messages.xml")));
    const auto whole = Run(std::move(mock), "show", {{"json", "true"}}, {"28537"});
    CHECK(whole.code == 0);
    const auto json = nlohmann::json::parse(whole.out);
    CHECK(json["messages_status"] == "complete");
    CHECK(json["messages"].size() == 2);
    CHECK(whole.err.empty());

    mock = std::make_unique<MockAdtSession>();
    mock->EnqueuePost(Http(200, Fixture("balhdr_errors.xml")));
    mock->EnqueueGet(Http(200, Fixture("messages_unknown.xml")));
    const auto less = Run(std::move(mock), "show", {}, {"28537"});
    CHECK(less.err.find("SAP sent 0 messages, the log counts 2") != std::string::npos);

    mock = std::make_unique<MockAdtSession>();
    mock->EnqueuePost(Http(200, Fixture("balhdr_errors.xml")));
    mock->EnqueueGet(Http(404, "<html>inactive</html>"));
    const auto none = Run(std::move(mock), "show", {{"json", "true"}}, {"28537"});
    CHECK(none.code != 0);
    CHECK(nlohmann::json::parse(none.out)["messages_status"] == "unavailable");
    CHECK_FALSE(none.err.empty());
}

#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/cli/log_commands.hpp>

#include "../../test/mocks/mock_adt_session.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <csignal>
#include <filesystem>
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
                    out, err, [](std::chrono::seconds, const std::function<bool()>&) {},
                    [](const CommandArgs&) { return std::string("host:50000/001"); }});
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

namespace {

// `log tail --source app --no-messages`; after `rounds` waits the user presses
// Ctrl-C. Returns the waits in seconds.
struct TailRun {
    int code = -1;
    std::string out;
    std::string err;
    std::vector<long> waits;
    int logons = 0;
};

Result<HttpResponse, Error> NoLogs() {
    return Http(200, "<p:tableData xmlns:p=\"x\"><p:totalRows>0</p:totalRows></p:tableData>");
}

// The captured page as the whole answer: SAP had more rows then.
std::string TwoLogs() {
    auto page = Fixture("balhdr_errors.xml");
    const auto from = page.find("totalRows>") + 10;
    return page.replace(from, page.find('<', from) - from, "2");
}

TailRun Tail(std::vector<std::unique_ptr<MockAdtSession>> sessions, std::size_t rounds,
             std::vector<std::string> more = {}, bool since = true) {
    TailRun run;
    std::ostringstream out;
    std::ostringstream err;
    CommandRouter router;
    RegisterLogCommands(
        router,
        LogCommandContext{
            [&](const CommandArgs&) {
                auto session = std::move(sessions.at(static_cast<std::size_t>(run.logons++)));
                return Result<std::unique_ptr<IAdtSession>, Error>::Ok(std::move(session));
            },
            [] { return std::chrono::system_clock::time_point(std::chrono::seconds(1798718400)); },
            out, err,
            [&](std::chrono::seconds time, const std::function<bool()>&) {
                run.waits.push_back(static_cast<long>(time.count()));
                if (run.waits.size() < rounds) return;
                std::raise(SIGINT);
                std::raise(SIGINT);  // as `timeout` does
            },
            [](const CommandArgs&) { return std::string("host:50000/001"); }});
    std::vector<std::string> words = {"erpl-adt", "log", "tail", "--no-color", "--source=app",
                                      "--no-messages"};
    if (since) words.push_back("--since=1d");
    words.insert(words.end(), more.begin(), more.end());
    std::vector<const char*> argv;
    for (const auto& word : words) argv.push_back(word.c_str());
    run.code = router.Dispatch(static_cast<int>(argv.size()), argv.data());
    run.out = out.str();
    run.err = err.str();
    return run;
}

std::unique_ptr<MockAdtSession> System() {
    auto mock = std::make_unique<MockAdtSession>();
    mock->EnqueueGet(Http(200, R"({"systemID":"A4H","client":"001"})"));
    return mock;
}

template <typename... Sessions>
std::vector<std::unique_ptr<MockAdtSession>> List(Sessions... sessions) {
    std::vector<std::unique_ptr<MockAdtSession>> list;
    (list.push_back(std::move(sessions)), ...);
    return list;
}

}  // namespace

TEST_CASE("log tail: prints each event once and ends with Ctrl-C", "[cli][logs]") {
    auto mock = System();
    mock->EnqueuePost(Http(200, TwoLogs()));
    mock->EnqueuePost(Http(200, TwoLogs()));
    const auto run = Tail(List(std::move(mock)), 2);
    CHECK(run.code == 0);
    INFO(run.out << run.err);
    CHECK(std::count(run.out.begin(), run.out.end(), '\n') == 2);
    CHECK(run.out.find("2026-12-31 09:17:39  error        DEVELOPER     app:28537:2  2 messages") !=
          std::string::npos);
    CHECK(run.waits == std::vector<long>{10, 10});
    CHECK(run.err == "Watching app on A4H/001 every 10 s. Ctrl-C ends.\n");
}

TEST_CASE("log tail: a lost connection is told once and tried again", "[cli][logs]") {
    auto mock = System();
    const auto down = [] {
        return Result<HttpResponse, Error>::Err(Error{"Get", "", std::nullopt, "refused",
                                                      std::nullopt, ErrorCategory::Connection});
    };
    for (int i = 0; i < 5; ++i) mock->EnqueuePost(down());
    mock->EnqueuePost(Http(200, TwoLogs()));
    const auto run = Tail(List(std::move(mock)), 6);
    CHECK(run.code == 0);
    CHECK(run.waits == std::vector<long>{10, 20, 40, 60, 60, 10});
    CHECK(run.err.find("No answer from SAP") == run.err.rfind("No answer from SAP"));
    CHECK(run.err.find("SAP answers again") != std::string::npos);
    CHECK(std::count(run.out.begin(), run.out.end(), '\n') == 2);
}

TEST_CASE("log tail: one new logon after a 401, not more", "[cli][logs]") {
    auto first = System();
    first->EnqueuePost(Http(401, ""));
    auto second = std::make_unique<MockAdtSession>();
    second->EnqueuePost(Http(401, ""));
    const auto run = Tail(List(std::move(first), std::move(second)), 9);
    CHECK(run.logons == 2);
    CHECK(run.code == 1);
    CHECK(run.waits.empty());
}

TEST_CASE("log tail: without any source left it ends with the error", "[cli][logs]") {
    auto mock = System();
    mock->EnqueuePost(Http(403, ""));
    const auto run = Tail(List(std::move(mock)), 9);
    CHECK(run.code == 1);
    CHECK(run.waits.empty());
    CHECK(run.err.find("The source app is not watched any more") != std::string::npos);
}

TEST_CASE("log tail: --interval", "[cli][logs]") {
    for (const auto* bad : {"--interval=1s", "--interval=10", "--interval=fast", "--interval=0m"}) {
        const auto run = Tail({}, 1, {bad});
        INFO(bad);
        CHECK(run.code == 2);
        CHECK(run.logons == 0);
    }
    auto mock = System();
    mock->EnqueuePost(NoLogs());
    CHECK(Tail(List(std::move(mock)), 1, {"--interval=1m"}).waits == std::vector<long>{60});
}

TEST_CASE("log tail: starts with what comes next, whatever the clocks say", "[cli][logs]") {
    auto mock = System();
    mock->EnqueuePost(Http(200, TwoLogs()));  // what there is
    mock->EnqueuePost(Http(200, TwoLogs()));
    // A log that was stamped before the start and committed after it.
    auto late = TwoLogs();
    late.replace(late.find("00000000000000028537"), 20, "00000000000000028538");
    mock->EnqueuePost(Http(200, late));
    const auto run = Tail(List(std::move(mock)), 2, {}, false);
    INFO(run.out << run.err);
    CHECK(std::count(run.out.begin(), run.out.end(), '\n') == 1);
    CHECK(run.out.find("app:28538:2") != std::string::npos);
}

TEST_CASE("log tail: a source that worked before is not given up", "[cli][logs]") {
    auto mock = System();
    mock->EnqueuePost(NoLogs());
    mock->EnqueuePost(Http(404, "<html>restarting</html>"));
    mock->EnqueuePost(Http(404, "<html>restarting</html>"));
    mock->EnqueuePost(Http(200, TwoLogs()));
    const auto run = Tail(List(std::move(mock)), 4);
    INFO(run.out << run.err);
    CHECK(run.code == 0);
    CHECK(run.err.find("not watched any more") == std::string::npos);
    CHECK(std::count(run.out.begin(), run.out.end(), '\n') == 2);
}

TEST_CASE("log export: a failed source counts more than an incomplete one", "[cli][logs]") {
    const auto out = std::filesystem::temp_directory_path() /
                     ("erpl_log_export_" + std::to_string(std::rand()) + ".jsonl");
    auto mock = System();
    mock->EnqueuePost(Http(200, TwoLogs()));
    mock->EnqueueGet(Http(500, "dump"));  // the messages of both logs
    mock->EnqueueGet(Http(500, "dump"));
    mock->EnqueueGet(Http(403, "no authorization"));  // the Gateway errors
    const auto ran = Run(std::move(mock), "export",
                         {{"out", out.string()}, {"source", "app,gateway"}, {"since", "1d"}});
    std::filesystem::remove(out);
    std::filesystem::remove(out.string() + ".lock");
    INFO(ran.out << ran.err);
    CHECK(ran.err.find("Hint: Nothing is lost") != std::string::npos);
    CHECK(ran.code == 1);
}

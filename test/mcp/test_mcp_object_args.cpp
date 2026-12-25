// The adt_* tools take what the CLI takes - an object name or an ADT URI - and
// refuse arguments they do not know.
#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/object.hpp>
#include <erpl_adt/mcp/mcp_tool_handlers.hpp>
#include <erpl_adt/mcp/tool_metadata.hpp>
#include <erpl_adt/mcp/tool_registry.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <string>

using namespace erpl_adt;
using namespace erpl_adt::testing;

namespace {

constexpr const char* kClassUri = "/sap/bc/adt/oo/classes/zcl_x";

Result<HttpResponse, Error> Ok(std::string body) {
    return Result<HttpResponse, Error>::Ok({200, {}, std::move(body)});
}

std::string SearchHit(const std::string& name, const std::string& uri) {
    return "<?xml version=\"1.0\"?><adtcore:objectReferences "
           "xmlns:adtcore=\"http://www.sap.com/adt/core\">"
           "<adtcore:objectReference adtcore:uri=\"" + uri +
           "\" adtcore:type=\"CLAS/OC\" adtcore:name=\"" + name +
           "\"/></adtcore:objectReferences>";
}

const char* const kNoHit =
    "<?xml version=\"1.0\"?><adtcore:objectReferences "
    "xmlns:adtcore=\"http://www.sap.com/adt/core\"></adtcore:objectReferences>";

ToolResult Call(MockAdtSession& mock, const std::string& tool, const nlohmann::json& args) {
    ToolRegistry registry;
    RegisterAdtTools(registry, mock);
    return registry.Execute(tool, args);
}

std::string Text(const ToolResult& r) { return r.content[0]["text"].get<std::string>(); }

}  // namespace

TEST_CASE("adt_read_source: a name is resolved like the CLI does", "[mcp][args]") {
    MockAdtSession mock;
    mock.EnqueueGet(Ok(SearchHit("ZCL_X", kClassUri)));
    mock.EnqueueGet(Ok("CLASS zcl_x."));
    auto r = Call(mock, "adt_read_source", {{"uri", "zcl_x"}});
    INFO(Text(r));
    REQUIRE_FALSE(r.is_error);
    REQUIRE(mock.GetCallCount() == 2);
    CHECK(mock.GetCalls()[1].path.find(std::string(kClassUri) + "/source/main") == 0);
}

TEST_CASE("adt_read_source: an object URI reads /source/main", "[mcp][args]") {
    MockAdtSession mock;
    mock.EnqueueGet(Ok("CLASS zcl_x."));
    auto r = Call(mock, "adt_read_source", {{"uri", kClassUri}});
    REQUIRE_FALSE(r.is_error);
    CHECK(mock.GetCalls()[0].path.find(std::string(kClassUri) + "/source/main") == 0);
}

TEST_CASE("adt_write_source: an object URI is locked and its main source written", "[mcp][args]") {
    MockAdtSession mock;
    auto r = Call(mock, "adt_write_source", {{"uri", kClassUri}, {"source", "x"}});
    // The mock has no lock answer: what matters is that the lock was asked for.
    REQUIRE(mock.PostCallCount() == 1);
    CHECK(mock.PostCalls()[0].path.find(std::string(kClassUri) + "?_action=LOCK") == 0);
}

TEST_CASE("adt_* tools: names are resolved", "[mcp][args]") {
    for (const std::string tool : {"adt_read_object", "adt_check_syntax", "adt_run_tests",
                                   "adt_run_atc", "adt_activate"}) {
        INFO(tool);
        MockAdtSession mock;
        mock.EnqueueGet(Ok(kNoHit));
        auto r = Call(mock, tool, {{"uri", "ZCL_NOPE"}});
        REQUIRE(r.is_error);
        CHECK(Text(r).find("\"category\":\"not_found\"") != std::string::npos);
        CHECK(Text(r).find("ZCL_NOPE") != std::string::npos);
        CHECK(mock.PostCallCount() == 0);
    }
}

TEST_CASE("adt_activate: a name activates the object it resolves to", "[mcp][args]") {
    MockAdtSession mock;
    mock.EnqueueGet(Ok(SearchHit("ZCL_X", kClassUri)));
    mock.EnqueueCsrfToken(Result<std::string, Error>::Ok("token"));
    mock.EnqueuePost(Ok(""));
    auto r = Call(mock, "adt_activate", {{"uri", "ZCL_X"}});
    REQUIRE(mock.PostCallCount() == 1);
    CHECK(mock.PostCalls()[0].body.find(kClassUri) != std::string::npos);
}

TEST_CASE("adt_* tools: a malformed URI is a validation error", "[mcp][args]") {
    for (const std::string bad : {"http://host/sap/bc/adt/oo/classes/x", "sap/bc/adt/oo/classes/x",
                                  "/sap/bc/bsp/x"}) {
        for (const std::string tool : {"adt_read_source", "adt_run_tests", "adt_activate",
                                       "adt_lock", "adt_delete_object"}) {
            INFO(tool << " " << bad);
            MockAdtSession mock;
            auto r = Call(mock, tool, {{"uri", bad}});
            REQUIRE(r.is_error);
            CHECK(Text(r).find("validation") != std::string::npos);
            CHECK(Text(r).find("\"hint\":") != std::string::npos);
            CHECK(Text(r).find("/sap/bc/adt/") != std::string::npos);
            CHECK(mock.GetCallCount() == 0);
            CHECK(mock.PostCallCount() == 0);
        }
    }
}

TEST_CASE("adt_list_transports: defaults to the logon user", "[mcp][args]") {
    MockAdtSession mock;
    mock.SetLogonUserName("JSMITH");
    Call(mock, "adt_list_transports", nlohmann::json::object());
    REQUIRE(mock.GetCallCount() >= 1);
    bool asked_developer = false;
    for (const auto& c : mock.GetCalls()) {
        asked_developer = asked_developer || c.path.find("DEVELOPER") != std::string::npos;
    }
    CHECK_FALSE(asked_developer);
}

TEST_CASE("adt_run_class is destructive, unpublishing too", "[mcp][args]") {
    for (const auto& entry : ToolMetadataTable()) {
        const std::string name = entry.name;
        if (name == "adt_run_class" || name == "adt_unpublish_service") {
            INFO(name);
            CHECK(entry.annotations.destructive);
            CHECK_FALSE(entry.annotations.read_only);
        }
    }
}

TEST_CASE("adt_* tools: unknown arguments and wrong types are refused", "[mcp][args]") {
    const std::vector<nlohmann::json> bad = {
        {{"query", "Z*"}, {"maxResults", 5}},
        {{"query", "Z*"}, {"max_results", "5"}},
        {{"query", "Z*"}, {"max_results", -1}},
        {{"query", "Z*"}, {"max_results", 1.5}},
    };
    for (const auto& args : bad) {
        INFO(args.dump());
        MockAdtSession mock;
        auto r = Call(mock, "adt_search", args);
        REQUIRE(r.is_error);
        CHECK(Text(r).find("max_results") != std::string::npos);
        CHECK(Text(r).find("object_type") != std::string::npos);  // lists the valid ones
        CHECK(mock.GetCallCount() == 0);
    }
    MockAdtSession mock;
    auto r = Call(mock, "adt_read_source", {{"uri", kClassUri}, {"version", "draft"}});
    REQUIRE(r.is_error);
    CHECK(Text(r).find("inactive") != std::string::npos);
    CHECK(mock.GetCallCount() == 0);
    // null stands for "not given"; some clients send it for every optional one.
    mock.EnqueueGet(Ok(kNoHit));
    CHECK_FALSE(Call(mock, "adt_search", {{"query", "Z*"}, {"object_type", nullptr}}).is_error);
}

TEST_CASE("object create: CLAS means CLAS/OC", "[mcp][args]") {
    CHECK(NormalizeCreateObjectType("CLAS") == "CLAS/OC");
    CHECK(NormalizeCreateObjectType("INTF") == "INTF/OI");
    CHECK(NormalizeCreateObjectType("PROG") == "PROG/P");
    CHECK(NormalizeCreateObjectType("PROG/I") == "PROG/I");
    CHECK(NormalizeCreateObjectType("NOPE") == "NOPE");
}

// -- found live on A4H -------------------------------------------------------

namespace {

std::string ActivationAnswer(bool executed, const std::string& messages = "") {
    return std::string("<?xml version=\"1.0\"?><chkl:messages xmlns:chkl=\"http://www.sap.com/"
                       "abapxml/checklist\"><chkl:properties checkExecuted=\"true\" "
                       "activationExecuted=\"") +
           (executed ? "true" : "false") + "\"/>" + messages + "</chkl:messages>";
}

nlohmann::json Activate(const std::string& answer) {
    MockAdtSession mock;
    mock.EnqueueCsrfToken(Result<std::string, Error>::Ok("token"));
    mock.EnqueuePost(Ok(answer));
    auto r = Call(mock, "adt_activate", {{"uri", kClassUri}});
    REQUIRE_FALSE(r.is_error);
    return r.structured;
}

}  // namespace

TEST_CASE("adt_activate: activated counts objects, not messages", "[mcp][live]") {
    const auto ok = Activate(ActivationAnswer(true));
    CHECK(ok["activated"] == 1);
    CHECK(ok["failed"] == 0);
    CHECK(ok["passed"] == true);

    const auto failed = Activate(ActivationAnswer(
        false,
        "<msg type=\"W\"><shortText><txt>Activation was cancelled.</txt></shortText></msg>"
        "<msg type=\"E\"><shortText><txt>Field X is unknown.</txt></shortText></msg>"));
    CHECK(failed["activated"] == 0);
    CHECK(failed["failed"] == 1);
    CHECK(failed["passed"] == false);
}

TEST_CASE("adt_run_class: a class without the classrun interface is an error", "[mcp][live]") {
    MockAdtSession mock;
    mock.EnqueueGet(Ok("<x/>"));
    mock.EnqueuePost(Ok(
        "\nFor console output, a class must implement IF_OO_ADT_CLASSRUN \neither directly or by "
        "inheriting from an appropriate class such as \nCL_XCO_CP_ADT_SIMPLE_CLASSRUN (ABAP "
        "Cloud), CL_XCO_ADT_CR_SIMPLE_ABSTR (Standard ABAP), \nor CL_DEMO_CLASSRUN (ABAP Cloud "
        "and Standard ABAP)."));
    auto r = Call(mock, "adt_run_class", {{"class_name", "ZCL_X"}});
    REQUIRE(r.is_error);
    CHECK(Text(r).find("\"category\":\"validation\"") != std::string::npos);
}

TEST_CASE("adt_run_tests: no test at all is not all_passed", "[mcp][live]") {
    MockAdtSession mock;
    mock.EnqueueGet(Ok("<x/>"));
    mock.EnqueueCsrfToken(Result<std::string, Error>::Ok("token"));
    mock.EnqueuePost(Ok("<?xml version=\"1.0\"?><aunit:runResult "
                        "xmlns:aunit=\"http://www.sap.com/adt/aunit\"/>"));
    auto r = Call(mock, "adt_run_tests", {{"uri", kClassUri}});
    INFO(Text(r));
    REQUIRE_FALSE(r.is_error);
    CHECK(r.structured["all_passed"] == false);
    CHECK(r.structured["passed"] == true);  // the CLI's exit rule: nothing failed
    CHECK(r.structured.contains("note"));
}

TEST_CASE("object create: an existing object is not an internal error", "[mcp][live]") {
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {400, {}, "<?xml version=\"1.0\"?><exc:exception "
                  "xmlns:exc=\"http://www.sap.com/abapxml/types/communicationframework\">"
                  "<type id=\"ExceptionResourceAlreadyExists\"/><message lang=\"EN\">Resource "
                  "CLASS ZCL_X does already exist.</message></exc:exception>"}));
    auto r = Call(mock, "adt_create_object",
                  {{"object_type", "CLAS/OC"}, {"name", "ZCL_X"}, {"package_name", "$TMP"}});
    REQUIRE(r.is_error);
    CHECK(Text(r).find("\"category\":\"validation\"") != std::string::npos);
}

TEST_CASE("adt_run_atc: waits 120 s unless told otherwise", "[mcp][live]") {
    for (const auto& [args, seconds] :
         {std::pair<nlohmann::json, int>{{{"uri", kClassUri}}, 120},
          std::pair<nlohmann::json, int>{{{"uri", kClassUri}, {"timeout_seconds", 7}}, 7}}) {
        MockAdtSession mock;
        Call(mock, "adt_run_atc", args);
        REQUIRE(mock.ReadTimeouts().size() == 2);  // set, then back to the default
        CHECK(mock.ReadTimeouts()[0] == std::chrono::seconds(seconds));
        CHECK_FALSE(mock.ReadTimeouts()[1].has_value());
    }
}

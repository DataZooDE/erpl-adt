#include <catch2/catch_test_macros.hpp>
#include <erpl_adt/adt/transport.hpp>
#include <erpl_adt/adt/dumps.hpp>

#include <algorithm>

#include <erpl_adt/mcp/mcp_server.hpp>
#include <erpl_adt/mcp/mcp_tool_handlers.hpp>
#include <erpl_adt/mcp/tool_metadata.hpp>
#include <erpl_adt/mcp/tool_registry.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <fstream>
#include <set>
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

// Helper: make a registry with all tools registered against a mock session.
ToolRegistry MakeRegistry(MockAdtSession& mock) {
    ToolRegistry registry;
    RegisterAdtTools(registry, mock);
    return registry;
}

// Helper: execute a tool by name with given arguments.
ToolResult CallTool(ToolRegistry& registry, const std::string& name,
                    const nlohmann::json& args) {
    return registry.Execute(name, args);
}

// Helper: parse the text content from a successful ToolResult.
nlohmann::json ParseContent(const ToolResult& result) {
    REQUIRE_FALSE(result.is_error);
    REQUIRE(result.content.size() == 1);
    return nlohmann::json::parse(result.content[0]["text"].get<std::string>());
}

// Helper: recursively assert that no JSON null appears anywhere in a schema
// tree. A null member (e.g. `properties: null` from the `MakeSchema({}, {})`
// nlohmann trap) is exactly what strict MCP clients like OpenCode reject, so
// this guards against the bug reappearing nested anywhere — not just at the
// top-level properties/required keys.
void CheckNoNullMembers(const nlohmann::json& node, const std::string& path) {
    INFO("null json member at: " << path);
    CHECK_FALSE(node.is_null());
    if (node.is_object()) {
        for (auto it = node.begin(); it != node.end(); ++it) {
            CheckNoNullMembers(it.value(), path + "/" + it.key());
        }
    } else if (node.is_array()) {
        for (std::size_t i = 0; i < node.size(); ++i) {
            CheckNoNullMembers(node[i], path + "/" + std::to_string(i));
        }
    }
}

// Every tool registered with MakeSchema({}, {}) — i.e. takes no arguments and
// must expose empty (but non-null) properties/required. Kept complete so the
// empty-schema assertion actually pins each no-arg tool.
// bw_query_properties left this list once it was measured against a live
// system: the route needs an InfoProvider, and answered "Operation could not
// be carried out for" when called with none.
const std::set<std::string>& NoArgTools() {
    static const std::set<std::string> tools = {
        "bw_adturi",        "bw_changeability", "bw_clear_favorites",
        "bw_dbinfo",        "bw_discover",      "bw_list_favorites",
        "bw_move_requests", "bw_search_metadata", "bw_sysinfo"};
    return tools;
}

} // anonymous namespace

// ===========================================================================
// Registration
// ===========================================================================

TEST_CASE("RegisterAdtTools: registers all tools", "[mcp][handlers]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);
    CHECK(registry.Tools().size() == 75);
}

TEST_CASE("RegisterAdtTools: all tools have schemas", "[mcp][handlers]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    for (const auto& tool : registry.Tools()) {
        INFO("tool: " << tool.name);
        CHECK_FALSE(tool.name.empty());
        CHECK_FALSE(tool.description.empty());
        CHECK(tool.input_schema.contains("type"));
        CHECK(tool.input_schema["type"] == "object");
        REQUIRE(tool.input_schema.contains("properties"));
        REQUIRE(tool.input_schema.contains("required"));
        CHECK(tool.input_schema["properties"].is_object());
        CHECK(tool.input_schema["required"].is_array());

        // No null anywhere in the schema tree (the strict-client bug class).
        CheckNoNullMembers(tool.input_schema, tool.name);

        for (const auto& required : tool.input_schema["required"]) {
            REQUIRE(required.is_string());
            CHECK(tool.input_schema["properties"].contains(
                required.get<std::string>()));
        }

        if (NoArgTools().count(tool.name) == 1) {
            CHECK(tool.input_schema["properties"].empty());
            CHECK(tool.input_schema["required"].empty());
        }
    }
}

// ===========================================================================
// adt_search
// ===========================================================================

TEST_CASE("adt_search: happy path", "[mcp][handlers][search]") {
    MockAdtSession mock;
    auto xml = LoadFixture("search/search_results.xml");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_search", {{"query", "ZCL_*"}});
    auto j = ParseContent(result);

    REQUIRE(j.is_array());
    REQUIRE(j.size() == 3);
    CHECK(j[0]["name"] == "ZCL_EXAMPLE");
    CHECK(j[0]["type"] == "CLAS/OC");
    CHECK(j[0]["uri"] == "/sap/bc/adt/oo/classes/zcl_example");
    CHECK(j[0]["package"] == "ZTEST_PKG");
}

TEST_CASE("adt_search: empty results", "[mcp][handlers][search]") {
    MockAdtSession mock;
    auto xml = LoadFixture("search/search_empty.xml");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_search", {{"query", "NONEXISTENT"}});
    auto j = ParseContent(result);
    CHECK(j.is_array());
    CHECK(j.empty());
}

TEST_CASE("adt_search: missing query param", "[mcp][handlers][search]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_search", nlohmann::json::object());
    CHECK(result.is_error);
}

TEST_CASE("adt_search: ADT error propagates", "[mcp][handlers][search]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Err(
        Error{"Get", "/sap/bc/adt/repository/informationsystem/search",
              401, "Unauthorized", std::nullopt, ErrorCategory::Authentication}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_search", {{"query", "ZCL_*"}});
    CHECK(result.is_error);
}

// ===========================================================================
// adt_read_object
// ===========================================================================

TEST_CASE("adt_read_object: happy path", "[mcp][handlers][object]") {
    MockAdtSession mock;
    auto xml = LoadFixture("object/class_metadata.xml");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_read_object",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_example"}});
    auto j = ParseContent(result);

    CHECK(j["name"] == "ZCL_EXAMPLE");
    CHECK(j["type"] == "CLAS/OC");
    CHECK(j["description"] == "Example class");
    CHECK(j["version"] == "active");
    CHECK(j["includes"].is_array());
    CHECK(j["includes"].size() == 2);
}

TEST_CASE("adt_read_object: missing uri param", "[mcp][handlers][object]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_read_object",
                           nlohmann::json::object());
    CHECK(result.is_error);
}

TEST_CASE("adt_read_object: invalid URI", "[mcp][handlers][object]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_read_object",
                           {{"uri", "not-a-valid-uri"}});
    CHECK(result.is_error);
}

// ===========================================================================
// adt_read_source
// ===========================================================================

TEST_CASE("adt_read_source: happy path", "[mcp][handlers][source]") {
    MockAdtSession mock;
    std::string source = "CLASS zcl_test DEFINITION.\nENDCLASS.";
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, source}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_read_source",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_test/source/main"}});
    auto j = ParseContent(result);
    CHECK(j["source"] == source);
}

TEST_CASE("adt_read_source: missing uri param", "[mcp][handlers][source]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_read_source",
                           nlohmann::json::object());
    CHECK(result.is_error);
}

// ===========================================================================
// adt_check_syntax
// ===========================================================================

TEST_CASE("adt_check_syntax: clean code", "[mcp][handlers][source]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    auto xml = LoadFixture("source/check_clean.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_check_syntax",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_test/source/main"}});
    auto j = ParseContent(result);
    CHECK(j.is_array());
}

TEST_CASE("adt_check_syntax: with errors", "[mcp][handlers][source]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    auto xml = LoadFixture("source/check_errors.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_check_syntax",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_test/source/main"}});
    auto j = ParseContent(result);
    CHECK(j.is_array());
    REQUIRE(j.size() > 0);
    CHECK(j[0].contains("type"));
    CHECK(j[0].contains("text"));
    CHECK(j[0].contains("line"));
}

TEST_CASE("adt_check_syntax: checks the inactive version when asked",
          "[mcp][handlers][source]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    auto xml = LoadFixture("source/check_errors_inactive.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_check_syntax",
                           {{"uri", "/sap/bc/adt/oo/classes/ztest_prb_17726/source/main"},
                            {"version", "inactive"}});
    CHECK_FALSE(result.is_error);
    REQUIRE(mock.PostCallCount() == 1);
    CHECK(mock.PostCalls()[0].body.find("chkrun:version=\"inactive\"") != std::string::npos);
    auto j = ParseContent(result);
    REQUIRE(j.is_array());
    REQUIRE(j.size() == 1);
    CHECK(j[0]["type"] == "E");
}

TEST_CASE("adt_check_syntax: missing uri param", "[mcp][handlers][source]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_check_syntax",
                           nlohmann::json::object());
    CHECK(result.is_error);
}

// ===========================================================================
// adt_run_tests
// ===========================================================================

TEST_CASE("adt_run_tests: all passing", "[mcp][handlers][testing]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    auto xml = LoadFixture("testing/test_pass.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_run_tests",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_test"}});
    auto j = ParseContent(result);

    CHECK(j["all_passed"] == true);
    CHECK(j["total_failed"] == 0);
    CHECK(j["total_methods"].get<int>() > 0);
    CHECK(j["classes"].is_array());
}

TEST_CASE("adt_run_tests: with failures", "[mcp][handlers][testing]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    auto xml = LoadFixture("testing/test_failures.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_run_tests",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_test"}});
    auto j = ParseContent(result);

    CHECK(j["all_passed"] == false);
    CHECK(j["total_failed"].get<int>() > 0);
}

TEST_CASE("adt_run_tests: missing uri param", "[mcp][handlers][testing]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_run_tests",
                           nlohmann::json::object());
    CHECK(result.is_error);
}

// ===========================================================================
// adt_run_atc
// ===========================================================================

TEST_CASE("adt_run_atc: with findings", "[mcp][handlers][checks]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    // No check_variant: the system variant from the customizing, checked to exist.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("checks/atc_customizing.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<chkv:checkvariant/>"}));
    // ATC workflow: POST create worklist (returns ID in body), POST run, GET results.
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, "wl_001"}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, ""}));
    auto worklist_xml = LoadFixture("checks/atc_worklist.xml");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, worklist_xml}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_run_atc",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_test"}});
    auto j = ParseContent(result);

    CHECK(j.contains("findings"));
    CHECK(j["findings"].is_array());
    CHECK(j["worklist_id"] == "wl_001");
    CHECK(j["variant"] == "ZABAP_CLOUD_DEVELOPMENT");
    CHECK(mock.PostCalls()[0].path.find("checkVariant=ZABAP_CLOUD_DEVELOPMENT") !=
          std::string::npos);
}

TEST_CASE("adt_run_atc: missing uri param", "[mcp][handlers][checks]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_run_atc",
                           nlohmann::json::object());
    CHECK(result.is_error);
}

// ===========================================================================
// adt_list_transports
// ===========================================================================

TEST_CASE("adt_list_transports: happy path", "[mcp][handlers][transport]") {
    MockAdtSession mock;
    // ListTransports performs two GETs: search-configurations, then the tree.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("transport/search_configurations.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("transport/transport_list.xml")}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_list_transports",
                           nlohmann::json::object());
    auto j = ParseContent(result);

    REQUIRE(j.is_array());
    REQUIRE(j.size() == 3);
    CHECK(j[0]["number"] == "NPLK900001");
    CHECK(j[0]["description"] == "Implement feature X");
}

TEST_CASE("adt_show_transport: request with its task", "[mcp][handlers][transport]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("transport/transport_show_objects.xml")}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_show_transport",
                           {{"transport_number", "A4HK900260"}});
    CHECK_FALSE(result.is_error);
    auto j = ParseContent(result);
    CHECK(j["number"] == "A4HK900260");
    CHECK(j["status"] == "released");
    REQUIRE(j["tasks"].size() == 1);
    CHECK(j["tasks"][0]["number"] == "A4HK900261");
    REQUIRE(j["tasks"][0]["objects"].size() == 8);
    CHECK(j["tasks"][0]["objects"][0]["type"] == "DOMA");
    CHECK(j["objects"][0]["type"] == "RELE");
}

TEST_CASE("adt_show_transport: returns exactly TransportDetailToJson", "[mcp][handlers][transport]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("transport/transport_show_objects.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("transport/transport_show_objects.xml")}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_show_transport",
                           {{"transport_number", "A4HK900260"}});
    auto detail = GetTransport(mock, "A4HK900260");
    REQUIRE(detail.IsOk());
    CHECK(ParseContent(result) == TransportDetailToJson(detail.Value()));
}

TEST_CASE("adt_show_transport: is read-only", "[mcp][handlers][transport]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);
    const auto& tools = registry.Tools();
    const auto it = std::find_if(tools.begin(), tools.end(), [](const auto& t) {
        return t.name == "adt_show_transport";
    });
    REQUIRE(it != tools.end());
    CHECK(it->annotations.read_only);
    CHECK_FALSE(it->annotations.destructive);
}

TEST_CASE("adt_list_transports: with user param", "[mcp][handlers][transport]") {
    MockAdtSession mock;
    // No saved configuration → fallback to legacy ?user=USER query.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("transport/search_configurations_empty.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("transport/transport_list.xml")}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_list_transports",
                           {{"user", "ADMIN"}});
    auto j = ParseContent(result);
    CHECK(j.is_array());
    REQUIRE(mock.GetCallCount() == 2);
    CHECK(mock.GetCalls()[1].path.find("ADMIN") != std::string::npos);
}

// ===========================================================================
// adt_read_table
// ===========================================================================

TEST_CASE("adt_read_table: happy path", "[mcp][handlers][ddic]") {
    MockAdtSession mock;
    auto xml = LoadFixture("ddic/table_sflight.xml");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_read_table",
                           {{"table_name", "SFLIGHT"}});
    auto j = ParseContent(result);

    CHECK(j.contains("name"));
    CHECK(j.contains("fields"));
    CHECK(j["fields"].is_array());

    bool found_price = false;
    for (const auto& f : j["fields"]) {
        if (f["name"] == "PRICE") {
            CHECK(f.contains("length"));
            CHECK(f["length"] == 15);
            CHECK(f.contains("decimals"));
            CHECK(f["decimals"] == 2);
            found_price = true;
            break;
        }
    }
    CHECK(found_price);
}

TEST_CASE("catalog_build: happy path", "[mcp][handlers][catalog]") {
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("ddic/package_contents.xml")}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {}, "<asx:abap xmlns:asx=\"http://www.sap.com/abapxml\">"
                  "<asx:values><DATA><TREE_CONTENT></TREE_CONTENT></DATA></asx:values></asx:abap>"}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "catalog_build",
                           {{"sid", "A4H"}, {"package", "ZTEST"}});
    auto j = ParseContent(result);

    CHECK(j["contract"] == "catalog.feed.v1");
    CHECK(j["entities"].size() == 2);
}

TEST_CASE("catalog_build: missing sid", "[mcp][handlers][catalog]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "catalog_build", {{"package", "ZTEST"}});
    CHECK(result.is_error);
}

TEST_CASE("catalog_export: mermaid format", "[mcp][handlers][catalog]") {
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("ddic/package_contents.xml")}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {}, "<asx:abap xmlns:asx=\"http://www.sap.com/abapxml\">"
                  "<asx:values><DATA><TREE_CONTENT></TREE_CONTENT></DATA></asx:values></asx:abap>"}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "catalog_export",
                           {{"sid", "A4H"}, {"package", "ZTEST"}, {"format", "mermaid"}});
    auto j = ParseContent(result);
    CHECK(j["mermaid"].get<std::string>().find("graph") != std::string::npos);
}

TEST_CASE("catalog_export: every format says what is missing", "[mcp][handlers][catalog]") {
    for (const auto* format : {"json", "openmetadata", "mermaid"}) {
        INFO(format);
        MockAdtSession mock;
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok({500, {}, ""}));
        auto registry = MakeRegistry(mock);
        auto j = ParseContent(CallTool(
            registry, "catalog_export",
            {{"sid", "A4H"}, {"package", "ZTEST"}, {"format", format}}));
        REQUIRE(j["warnings"].size() == 1);
        CHECK(j["warnings"][0].get<std::string>().find("ZTEST") != std::string::npos);
    }
}

TEST_CASE("adt_read_table: missing table_name", "[mcp][handlers][ddic]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_read_table",
                           nlohmann::json::object());
    CHECK(result.is_error);
}

// ===========================================================================
// adt_read_cds
// ===========================================================================

TEST_CASE("adt_read_cds: happy path", "[mcp][handlers][ddic]") {
    MockAdtSession mock;
    std::string cds_source = "@AbapCatalog.sqlViewName: 'ZVIEW'\ndefine view zcds_view as select from sflight { * }";
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, cds_source}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_read_cds",
                           {{"cds_name", "ZCDS_VIEW"}});
    auto j = ParseContent(result);
    CHECK(j["source"] == cds_source);
}

TEST_CASE("adt_read_cds: missing cds_name", "[mcp][handlers][ddic]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_read_cds",
                           nlohmann::json::object());
    CHECK(result.is_error);
}

// ===========================================================================
// adt_list_package
// ===========================================================================

TEST_CASE("adt_list_package: happy path", "[mcp][handlers][package]") {
    MockAdtSession mock;
    auto xml = LoadFixture("ddic/package_contents.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_list_package",
                           {{"package_name", "ZTEST"}});
    auto j = ParseContent(result);
    CHECK(j.is_array());
}

TEST_CASE("adt_list_package: missing package_name", "[mcp][handlers][package]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_list_package",
                           nlohmann::json::object());
    CHECK(result.is_error);
}

// ===========================================================================
// adt_package_tree
// ===========================================================================

TEST_CASE("adt_package_tree: happy path", "[mcp][handlers][package]") {
    MockAdtSession mock;
    auto xml = LoadFixture("ddic/package_contents.xml");
    // Root package has a DEVC/K sub-package, so BFS traverses it.
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    // Sub-package returns empty (terminates BFS).
    std::string empty_xml =
        "<asx:abap xmlns:asx=\"http://www.sap.com/abapxml\">"
        "<asx:values><DATA><TREE_CONTENT/></DATA></asx:values></asx:abap>";
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, empty_xml}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_package_tree",
                           {{"root_package", "ZTEST"}});
    auto j = ParseContent(result);
    CHECK(j.is_array());
    CHECK(j.size() == 2);  // ZCL_EXAMPLE + ZTEST_REPORT (DEVC/K filtered out).
}

TEST_CASE("adt_package_tree: missing root_package", "[mcp][handlers][package]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_package_tree",
                           nlohmann::json::object());
    CHECK(result.is_error);
}

// ===========================================================================
// adt_lock
// ===========================================================================

TEST_CASE("adt_lock: happy path", "[mcp][handlers][locking]") {
    MockAdtSession mock;
    mock.EnqueueCsrfToken(Result<std::string, Error>::Ok("token123"));
    auto xml = LoadFixture("object/lock_response.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_lock",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_test"}});
    auto j = ParseContent(result);

    CHECK(j["handle"] == "lock_handle_abc123");
    CHECK(j["transport_number"] == "NPLK900001");
    CHECK(mock.IsStateful());
}

TEST_CASE("adt_lock: missing uri", "[mcp][handlers][locking]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_lock",
                           nlohmann::json::object());
    CHECK(result.is_error);
}

TEST_CASE("adt_lock: invalid URI", "[mcp][handlers][locking]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_lock",
                           {{"uri", "invalid"}});
    CHECK(result.is_error);
}

TEST_CASE("adt_lock: ADT error resets stateful", "[mcp][handlers][locking]") {
    MockAdtSession mock;
    mock.EnqueueCsrfToken(Result<std::string, Error>::Ok("token123"));
    mock.EnqueuePost(Result<HttpResponse, Error>::Err(
        Error{"LockObject", "/sap/bc/adt/oo/classes/zcl_test",
              423, "Object locked by another user", std::nullopt,
              ErrorCategory::LockConflict}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_lock",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_test"}});
    CHECK(result.is_error);
    CHECK_FALSE(mock.IsStateful());
}

// ===========================================================================
// adt_unlock
// ===========================================================================

TEST_CASE("adt_unlock: happy path", "[mcp][handlers][locking]") {
    MockAdtSession mock;
    mock.EnqueueCsrfToken(Result<std::string, Error>::Ok("token123"));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, ""}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_unlock",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_test"},
                            {"lock_handle", "lock_handle_abc123"}});
    auto j = ParseContent(result);
    CHECK(j["unlocked"] == true);
    CHECK_FALSE(mock.IsStateful());
}

TEST_CASE("adt_unlock: missing handle", "[mcp][handlers][locking]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_unlock",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_test"}});
    CHECK(result.is_error);
}

TEST_CASE("adt_unlock: missing uri", "[mcp][handlers][locking]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_unlock",
                           {{"lock_handle", "some_handle"}});
    CHECK(result.is_error);
}

// ===========================================================================
// adt_write_source (auto-lock mode)
// ===========================================================================

TEST_CASE("adt_write_source: auto-lock mode", "[mcp][handlers][source]") {
    MockAdtSession mock;
    // 1. CSRF fetch for lock
    mock.EnqueueCsrfToken(Result<std::string, Error>::Ok("token123"));
    // 2. Lock POST
    auto lock_xml = LoadFixture("object/lock_response.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, lock_xml}));
    // 3. Write PUT
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok({200, {}, ""}));
    // 4. CSRF fetch for unlock
    mock.EnqueueCsrfToken(Result<std::string, Error>::Ok("token456"));
    // 5. Unlock POST
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, ""}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_write_source",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_test/source/main"},
                            {"source", "CLASS zcl_test DEFINITION.\nENDCLASS."}});
    auto j = ParseContent(result);

    CHECK(j["written"] == true);
    CHECK(j["uri"] == "/sap/bc/adt/oo/classes/zcl_test/source/main");
    // Session should be non-stateful after auto-lock cycle.
    CHECK_FALSE(mock.IsStateful());
}

// #133: the unlock result was thrown away. The write stays a success - an error
// would make an agent write again - but the lock left behind is named.
TEST_CASE("adt_write_source: a failed unlock is a warning beside written:true",
          "[mcp][handlers][source]") {
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, LoadFixture("object/lock_response.xml")}));
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok({200, {}, ""}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({500, {}, "enqueue server gone"}));
    auto registry = MakeRegistry(mock);
    auto result = CallTool(registry, "adt_write_source",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_test/source/main"},
                            {"source", "CLASS zcl_test DEFINITION.\nENDCLASS."}});
    CHECK_FALSE(result.is_error);
    auto j = ParseContent(result);
    CHECK(j["written"] == true);
    REQUIRE(j.contains("warnings"));
    REQUIRE(j["warnings"].size() == 1);
    const auto warning = j["warnings"][0].get<std::string>();
    CHECK(warning.find("/sap/bc/adt/oo/classes/zcl_test") != std::string::npos);
    CHECK(warning.find("500") != std::string::npos);
    CHECK_FALSE(mock.IsStateful());
}

TEST_CASE("adt_write_source: a failed write names the lock it left behind",
          "[mcp][handlers][source]") {
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, LoadFixture("object/lock_response.xml")}));
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok({400, {}, "bad source"}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({500, {}, "enqueue server gone"}));
    auto registry = MakeRegistry(mock);
    auto result = CallTool(registry, "adt_write_source",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_test/source/main"},
                            {"source", "x"}});
    REQUIRE(result.is_error);
    const auto text = result.content.at(0).at("text").get<std::string>();
    CHECK(text.find("\"http_status\":400") != std::string::npos);
    CHECK(text.find("lock") != std::string::npos);
}

TEST_CASE("adt_delete_object: a failed unlock is a warning beside deleted:true",
          "[mcp][handlers][object]") {
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, LoadFixture("object/lock_response.xml")}));
    mock.EnqueueDelete(Result<HttpResponse, Error>::Ok({200, {}, ""}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({500, {}, "enqueue server gone"}));
    auto registry = MakeRegistry(mock);
    auto result = CallTool(registry, "adt_delete_object",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_old"}});
    CHECK_FALSE(result.is_error);
    auto j = ParseContent(result);
    CHECK(j["deleted"] == true);
    REQUIRE(j.contains("warnings"));
    CHECK(j["warnings"][0].get<std::string>().find("zcl_old") != std::string::npos);
}

TEST_CASE("adt_write_source: with explicit handle", "[mcp][handlers][source]") {
    MockAdtSession mock;
    // Only the write PUT.
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok({200, {}, ""}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_write_source",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_test/source/main"},
                            {"source", "CLASS zcl_test DEFINITION.\nENDCLASS."},
                            {"lock_handle", "lock_handle_abc123"}});
    auto j = ParseContent(result);
    CHECK(j["written"] == true);
    // No lock/unlock calls.
    CHECK(mock.PostCallCount() == 0);
}

TEST_CASE("adt_write_source: missing source param", "[mcp][handlers][source]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_write_source",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_test/source/main"}});
    CHECK(result.is_error);
}

TEST_CASE("adt_write_source: missing uri param", "[mcp][handlers][source]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_write_source",
                           {{"source", "some code"}});
    CHECK(result.is_error);
}

TEST_CASE("adt_write_source: URI without /source/ segment", "[mcp][handlers][source]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_write_source",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_test"},
                            {"source", "some code"}});
    CHECK(result.is_error);
}

// ===========================================================================
// adt_create_object
// ===========================================================================

TEST_CASE("adt_create_object: happy path", "[mcp][handlers][object]") {
    MockAdtSession mock;
    auto xml = LoadFixture("object/create_class_response.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {201,
         {{"Location", "/sap/bc/adt/oo/classes/zcl_new"}},
         xml}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_create_object",
                           {{"object_type", "CLAS/OC"},
                            {"name", "ZCL_NEW"},
                            {"package_name", "ZTEST"}});
    auto j = ParseContent(result);
    CHECK(j.contains("uri"));
}

TEST_CASE("adt_create_object: forwards RAP binding metadata", "[mcp][handlers][object][rap]") {
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({201, {}, ""}));
    auto registry = MakeRegistry(mock);
    auto result = CallTool(registry, "adt_create_object",
                           {{"object_type", "SRVB/SVB"},
                            {"name", "Z_BINDING"},
                            {"package_name", "$TMP"},
                            {"binding_type", "ODATA"},
                            {"binding_version", "V2"},
                            {"binding_category", "1"},
                            {"service_definition", "Z_SERVICE"}});
    const auto j = ParseContent(result);
    CHECK(j.at("uri") == "/sap/bc/adt/businessservices/bindings/z_binding");
    REQUIRE(mock.PostCallCount() == 1);
    const auto& body = mock.PostCalls().front().body;
    CHECK(body.find("srvb:version=\"V2\"") != std::string::npos);
    CHECK(body.find("srvb:category=\"1\"") != std::string::npos);
    CHECK(body.find("adtcore:name=\"Z_SERVICE\"") != std::string::npos);
}

TEST_CASE("adt_create_object: missing required params", "[mcp][handlers][object]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    // Missing name.
    auto result = CallTool(registry, "adt_create_object",
                           {{"object_type", "CLAS/OC"},
                            {"package_name", "ZTEST"}});
    CHECK(result.is_error);

    // Missing object_type.
    result = CallTool(registry, "adt_create_object",
                      {{"name", "ZCL_NEW"},
                       {"package_name", "ZTEST"}});
    CHECK(result.is_error);

    // Missing package_name.
    result = CallTool(registry, "adt_create_object",
                      {{"object_type", "CLAS/OC"},
                       {"name", "ZCL_NEW"}});
    CHECK(result.is_error);
}

// ===========================================================================
// adt_delete_object (auto-lock mode)
// ===========================================================================

TEST_CASE("adt_delete_object: auto-lock mode", "[mcp][handlers][object]") {
    MockAdtSession mock;
    // 1. CSRF for lock
    mock.EnqueueCsrfToken(Result<std::string, Error>::Ok("token123"));
    // 2. Lock
    auto lock_xml = LoadFixture("object/lock_response.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, lock_xml}));
    // 3. Delete
    mock.EnqueueDelete(Result<HttpResponse, Error>::Ok({200, {}, ""}));
    // 4. CSRF for unlock
    mock.EnqueueCsrfToken(Result<std::string, Error>::Ok("token456"));
    // 5. Unlock
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, ""}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_delete_object",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_old"}});
    auto j = ParseContent(result);

    CHECK(j["deleted"] == true);
    CHECK(j["uri"] == "/sap/bc/adt/oo/classes/zcl_old");
}

TEST_CASE("adt_delete_object: missing uri", "[mcp][handlers][object]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_delete_object",
                           nlohmann::json::object());
    CHECK(result.is_error);
}

// ===========================================================================
// adt_create_transport
// ===========================================================================

TEST_CASE("adt_create_transport: happy path", "[mcp][handlers][transport]") {
    MockAdtSession mock;
    mock.EnqueueCsrfToken(Result<std::string, Error>::Ok("token123"));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {}, "<RESULT><REQ_HEADER TRKORR=\"NPLK900099\"/></RESULT>"}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_create_transport",
                           {{"description", "Feature X"},
                            {"target_package", "ZTEST"}});
    auto j = ParseContent(result);
    CHECK(j.contains("transport_number"));
}

TEST_CASE("adt_create_transport: missing params", "[mcp][handlers][transport]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_create_transport",
                           {{"description", "Feature X"}});
    CHECK(result.is_error);

    result = CallTool(registry, "adt_create_transport",
                      {{"target_package", "ZTEST"}});
    CHECK(result.is_error);
}

// ===========================================================================
// adt_release_transport
// ===========================================================================

TEST_CASE("adt_release_transport: happy path", "[mcp][handlers][transport]") {
    MockAdtSession mock;
    mock.SetLogonUserName("DEVELOPER");
    // Captured from A4H: request A4HK900220 with the user's open task
    // A4HK900221 (holding a package), released first, then the request.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("transport/transport_show_locked.xml")}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("transport/release_task_released.xml")}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("transport/release_task_released.xml")}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_release_transport",
                           {{"transport_number", "A4HK900220"}});
    CHECK_FALSE(result.is_error);
    auto j = ParseContent(result);
    CHECK(j["released"] == true);
    CHECK(j["transport_number"] == "A4HK900220");
    REQUIRE(j["released_tasks"].size() == 1);
    CHECK(j["released_tasks"][0] == "A4HK900221");
}

TEST_CASE("adt_release_transport: missing transport_number", "[mcp][handlers][transport]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_release_transport",
                           nlohmann::json::object());
    CHECK(result.is_error);
}

// ===========================================================================
// adt_activate
// ===========================================================================

TEST_CASE("adt_activate: happy path", "[mcp][handlers][activation]") {
    MockAdtSession mock;
    mock.EnqueueCsrfToken(Result<std::string, Error>::Ok("token123"));
    auto xml = LoadFixture("activation_response.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_activate",
                           {{"uri", "/sap/bc/adt/oo/classes/zcl_test_flight"}});
    auto j = ParseContent(result);

    CHECK(j.contains("activated"));
    CHECK(j.contains("failed"));
    CHECK(j.contains("error_messages"));
    CHECK(j["error_messages"].is_array());
}

// Crew review F4: SAP activates some objects only together (#82) - an MCP
// agent must be able to send them in one request, as `erpl-adt activate a b`.
TEST_CASE("adt_activate: uris go into one activation request, typed from the URI",
          "[mcp][handlers][activation]") {
    MockAdtSession mock;
    mock.EnqueueCsrfToken(Result<std::string, Error>::Ok(std::string("tok")));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {},
         "<chkl:messages xmlns:chkl=\"http://www.sap.com/abapxml/checklist\">"
         "<chkl:properties checkExecuted=\"true\" activationExecuted=\"true\" "
         "generationExecuted=\"true\"/></chkl:messages>"}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_activate",
                           {{"uris", {"/sap/bc/adt/functions/groups/zerpl_fx_fg/source/main",
                                      "/sap/bc/adt/functions/groups/zerpl_fx_fg"}}});
    CHECK_FALSE(result.is_error);
    REQUIRE(mock.PostCallCount() == 1);
    const auto& body = mock.PostCalls()[0].body;
    CHECK(body.find("adtcore:type=\"FUGR/I\" adtcore:name=\"SAPLZERPL_FX_FG\"") !=
          std::string::npos);
    CHECK(body.find("adtcore:type=\"FUGR/F\" adtcore:name=\"ZERPL_FX_FG\"") != std::string::npos);
}

// #84: MCP results carry the verdict the CLI turns into an exit code -
// "passed" - from the same rule on the result type; isError stays for real
// tool errors.
TEST_CASE("adt_activate: passed says whether the activation worked",
          "[mcp][handlers][activation][passed]") {
    for (const auto& [fixture, expected] :
         {std::pair<const char*, bool>{"activation_failed_response.xml", false},
          std::pair<const char*, bool>{"activation_response.xml", true}}) {
        INFO(fixture);
        MockAdtSession mock;
        mock.EnqueueCsrfToken(Result<std::string, Error>::Ok("tok"));
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, LoadFixture(fixture)}));
        auto registry = MakeRegistry(mock);
        auto result = CallTool(registry, "adt_activate",
                               {{"uri", "/sap/bc/adt/oo/classes/zcl_x"}});
        CHECK_FALSE(result.is_error);
        CHECK(ParseContent(result)["passed"] == expected);
    }
}

TEST_CASE("adt_run_tests: passed says whether every test method passed",
          "[mcp][handlers][testing][passed]") {
    for (const auto& [fixture, expected] :
         {std::pair<const char*, bool>{"testing/test_failures.xml", false},
          std::pair<const char*, bool>{"testing/test_pass.xml", true}}) {
        INFO(fixture);
        MockAdtSession mock;
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, LoadFixture(fixture)}));
        auto registry = MakeRegistry(mock);
        auto result = CallTool(registry, "adt_run_tests",
                               {{"uri", "/sap/bc/adt/oo/classes/zcl_test"}});
        CHECK_FALSE(result.is_error);
        CHECK(ParseContent(result)["passed"] == expected);
    }
}

TEST_CASE("adt_run_atc: passed is false on a priority-1 finding",
          "[mcp][handlers][checks][passed]") {
    for (const auto& [fixture, expected] :
         {std::pair<const char*, bool>{"checks/atc_worklist.xml", false},
          std::pair<const char*, bool>{"checks/atc_worklist_clean.xml", true}}) {
        INFO(fixture);
        MockAdtSession mock;
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<chkv:checkvariant/>"}));
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, "wl"}));
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, ""}));
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, LoadFixture(fixture)}));
        auto registry = MakeRegistry(mock);
        auto result = CallTool(registry, "adt_run_atc",
                               {{"uri", "/sap/bc/adt/oo/classes/zcl_x"},
                                {"check_variant", "ZABAP_CLOUD_DEVELOPMENT"}});
        CHECK_FALSE(result.is_error);
        CHECK(ParseContent(result)["passed"] == expected);
    }
}

TEST_CASE("adt_check_syntax: passed is false on an error; the text block stays the list",
          "[mcp][handlers][source][passed]") {
    for (const auto& [fixture, expected] :
         {std::pair<const char*, bool>{"source/check_errors_inactive.xml", false},
          std::pair<const char*, bool>{"source/check_clean.xml", true}}) {
        INFO(fixture);
        MockAdtSession mock;
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, LoadFixture(fixture)}));
        auto registry = MakeRegistry(mock);
        auto result = CallTool(registry, "adt_check_syntax",
                               {{"uri", "/sap/bc/adt/oo/classes/zcl_x/source/main"}});
        CHECK_FALSE(result.is_error);
        CHECK(ParseContent(result).is_array());  // unchanged for existing clients
        REQUIRE(result.structured.is_object());
        CHECK(result.structured["passed"] == expected);
        CHECK(result.structured["result"].is_array());
    }
}

// #90: adt_activate names the broken place of a multi-object activation.
TEST_CASE("adt_activate: messages name class, include and line", "[mcp][handlers][activation]") {
    MockAdtSession mock;
    mock.EnqueueCsrfToken(Result<std::string, Error>::Ok("tok"));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("activation_failed_testclasses.xml")}));
    auto registry = MakeRegistry(mock);
    auto result = CallTool(registry, "adt_activate",
                           {{"uris", nlohmann::json::array({"/sap/bc/adt/oo/classes/zcl_erpl_ord_11111",
                                                            "/sap/bc/adt/oo/classes/zcl_erpl_prc_11111"})}});
    auto j = ParseContent(result);
    CHECK(j["passed"] == false);
    CHECK(j["error_messages"].size() == 2);
    REQUIRE(j["messages"].size() == 2);
    CHECK(j["messages"][1]["object"] == "ZCL_ERPL_PRC_11111");
    CHECK(j["messages"][1]["include"] == "testclasses");
    CHECK(j["messages"][1]["line"] == 9);
}

// #104: publish / unpublish an OData service binding.
TEST_CASE("adt_publish_service: OK answer and request shape", "[mcp][handlers][service]") {
    MockAdtSession mock;
    mock.EnqueueCsrfToken(Result<std::string, Error>::Ok("tok"));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {},
         R"(<?xml version="1.0" encoding="utf-8"?><asx:abap xmlns:asx="http://www.sap.com/abapxml" version="1.0">)"
         R"(<asx:values><DATA><SEVERITY>OK</SEVERITY>)"
         R"(<SHORT_TEXT>Local Service Endpoint of service ZUI_ERPL_O2 is activated locally</SHORT_TEXT>)"
         R"(<LONG_TEXT/></DATA></asx:values></asx:abap>)"}));
    auto registry = MakeRegistry(mock);
    auto result = CallTool(registry, "adt_publish_service", {{"binding", "ZUI_ERPL_O2"}});
    auto j = ParseContent(result);
    CHECK(j["ok"] == true);
    CHECK(j["severity"] == "OK");
    CHECK(j["binding"] == "ZUI_ERPL_O2");
    CHECK(j["odata"] == "v2");
    CHECK(j["service_version"] == "0001");
    CHECK(j["action"] == "publish");
    CHECK(result.structured == j);
    REQUIRE(mock.PostCallCount() == 1);
    CHECK(mock.PostCalls()[0].path ==
          "/sap/bc/adt/businessservices/odatav2/publishjobs?servicename=ZUI_ERPL_O2&serviceversion=0001");
}

TEST_CASE("adt_unpublish_service: v4 and version; ERROR keeps the texts with ok=false",
          "[mcp][handlers][service]") {
    MockAdtSession mock;
    mock.EnqueueCsrfToken(Result<std::string, Error>::Ok("tok"));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {},
         R"(<asx:abap xmlns:asx="http://www.sap.com/abapxml" version="1.0"><asx:values><DATA>)"
         R"(<SEVERITY>ERROR</SEVERITY><SHORT_TEXT>Service ZUI_ERPL_O4 is not published</SHORT_TEXT>)"
         R"(<LONG_TEXT>Nothing to unpublish.</LONG_TEXT></DATA></asx:values></asx:abap>)"}));
    auto registry = MakeRegistry(mock);
    auto result = CallTool(registry, "adt_unpublish_service",
                           {{"binding", "ZUI_ERPL_O4"}, {"odata", "v4"}, {"service_version", "0002"}});
    auto j = ParseContent(result);
    CHECK(j["ok"] == false);
    CHECK(j["severity"] == "ERROR");
    CHECK(j["short_text"] == "Service ZUI_ERPL_O4 is not published");
    CHECK(j["long_text"] == "Nothing to unpublish.");
    CHECK(j["action"] == "unpublish");
    CHECK(j["odata"] == "v4");
    REQUIRE(mock.PostCallCount() == 1);
    CHECK(mock.PostCalls()[0].path ==
          "/sap/bc/adt/businessservices/odatav4/unpublishjobs?servicename=ZUI_ERPL_O4&serviceversion=0002");
}

TEST_CASE("adt_publish_service: parameter and HTTP errors", "[mcp][handlers][service]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto missing = CallTool(registry, "adt_publish_service", nlohmann::json::object());
    CHECK(missing.is_error);
    auto bad_odata = CallTool(registry, "adt_publish_service",
                              {{"binding", "ZUI_ERPL_O2"}, {"odata", "v3"}});
    CHECK(bad_odata.is_error);
    CHECK(mock.PostCallCount() == 0);

    mock.EnqueueCsrfToken(Result<std::string, Error>::Ok("tok"));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({404, {}, ""}));
    auto not_found = CallTool(registry, "adt_publish_service", {{"binding", "ZUI_NOPE"}});
    REQUIRE(not_found.is_error);
    const auto text = not_found.content[0]["text"].get<std::string>();
    CHECK(text.find("PublishServiceBinding") != std::string::npos);
}

// #89: the agent's way to a short dump.
TEST_CASE("adt_list_dumps and adt_show_dump: read the captured dump", "[mcp][handlers][dumps]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, LoadFixture("dumps/dump_feed.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, LoadFixture("dumps/dump_detail.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, LoadFixture("dumps/dump_unformatted.txt")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, LoadFixture("dumps/dump_formatted.txt")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, LoadFixture("dumps/dump_summary.html")}));
    auto registry = MakeRegistry(mock);

    auto listed = CallTool(registry, "adt_list_dumps", {{"owner", "DEVELOPER"}});
    REQUIRE_FALSE(listed.is_error);
    auto dumps = ParseContent(listed);
    REQUIRE(dumps.size() == 2);
    CHECK(dumps[0]["error"] == "COMPUTE_INT_ZERODIVIDE");

    auto shown = CallTool(registry, "adt_show_dump", {{"id", dumps[0]["id"]}});
    REQUIRE_FALSE(shown.is_error);
    auto d = ParseContent(shown);
    CHECK(d["line"] == 9);
    CHECK(d["uri"] == "/sap/bc/adt/oo/classes/zcl_erpl_dump_probe/source/main");
    CHECK(d["include_line"] == 3);
    CHECK_FALSE(d.contains("text"));
}

TEST_CASE("adt_run_class: a short dump is named in the error", "[mcp][handlers][dumps]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));  // exists
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({500, {}, "Application Server Error"}));
    // The newest dump of the logon user; the fixture's are from 2026, so
    // only a "since" before them matches - the feed answer stands in for
    // the one the server would give for "since the run started".
    auto feed = LoadFixture("dumps/dump_feed.xml");
    const auto now = DumpTime(std::chrono::system_clock::now());
    for (const char* t : {"2026-11-21T16:12:14Z", "2026-11-21T16:11:07Z"}) {
        const auto at = feed.find(t);
        REQUIRE(at != std::string::npos);
        feed.replace(at, std::string(t).size(), now);
    }
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, feed}));
    auto registry = MakeRegistry(mock);
    auto result = CallTool(registry, "adt_run_class", {{"class_name", "ZCL_ERPL_DUMP_PROBE"}});
    REQUIRE(result.is_error);
    const auto text = result.content[0]["text"].get<std::string>();
    CHECK(text.find("\"category\":\"runtime_dump\"") != std::string::npos);
    CHECK(text.find("COMPUTE_INT_ZERODIVIDE") != std::string::npos);
    CHECK(text.find("dump show") != std::string::npos);
}

TEST_CASE("adt_activate: missing uri", "[mcp][handlers][activation]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_activate",
                           nlohmann::json::object());
    CHECK(result.is_error);
}

// ===========================================================================
// adt_discover
// ===========================================================================

TEST_CASE("adt_discover: happy path", "[mcp][handlers][discover]") {
    MockAdtSession mock;
    auto xml = LoadFixture("discovery_response.xml");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_discover",
                           nlohmann::json::object());
    auto j = ParseContent(result);

    CHECK(j.contains("workspaces"));
    CHECK(j["workspaces"].is_array());
    CHECK(j["workspaces"].size() == 5);
    CHECK(j["workspaces"][0]["title"] == "Discovery");
    CHECK(j["workspaces"][0]["services"].is_array());
    CHECK(j.contains("has_abapgit"));
    CHECK(j.contains("has_packages"));
    CHECK(j.contains("has_activation"));
}

TEST_CASE("adt_discover: workspace filter", "[mcp][handlers][discover]") {
    MockAdtSession mock;
    auto xml = LoadFixture("discovery_response.xml");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "adt_discover",
                           {{"workspace", "Sources"}});
    auto j = ParseContent(result);

    CHECK(j["workspaces"].size() == 1);
    CHECK(j["workspaces"][0]["title"] == "Sources");
    CHECK(j["workspaces"][0]["services"].size() == 4);
}

// ===========================================================================
// BW utility tools
// ===========================================================================

TEST_CASE("bw_search_metadata: happy path", "[mcp][handlers][bw]") {
    MockAdtSession mock;
    std::string xml = R"(
        <feed xmlns="http://www.w3.org/2005/Atom">
            <entry>
                <title>Object Type</title>
                <content type="application/xml">
                    <properties name="objectType" value="ADSO" category="basic"/>
                </content>
            </entry>
        </feed>
    )";
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "bw_search_metadata", nlohmann::json::object());
    auto j = ParseContent(result);
    REQUIRE(j.is_array());
    REQUIRE(j.size() == 1);
    CHECK(j[0]["name"] == "objectType");
    CHECK(j[0]["value"] == "ADSO");
}

TEST_CASE("bw_nodepath: requires object_uri", "[mcp][handlers][bw]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "bw_nodepath", nlohmann::json::object());
    CHECK(result.is_error);
}

TEST_CASE("bw_validate: happy path", "[mcp][handlers][bw]") {
    MockAdtSession mock;
    std::string xml = R"(
        <feed xmlns="http://www.w3.org/2005/Atom">
            <entry>
                <title>Validation warning</title>
                <content type="application/xml">
                    <properties severity="W" objectType="ADSO" objectName="ZSALES" code="BW123"/>
                </content>
            </entry>
        </feed>
    )";
    // The validation resource implements post() only.
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "bw_validate",
                           {{"object_type", "ADSO"},
                            {"object_name", "ZSALES"}});
    auto j = ParseContent(result);
    REQUIRE(j.is_array());
    REQUIRE(j.size() == 1);
    CHECK(j[0]["severity"] == "W");
    CHECK(j[0]["code"] == "BW123");
}

// The BW move endpoint executes moves and never listed anything — a GET
// answered HTTP 405 on every system, so the tool now explains that instead of
// forwarding a protocol error.
TEST_CASE("bw_move_requests: reports that the endpoint has no listing",
          "[mcp][handlers][bw]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "bw_move_requests", nlohmann::json::object());
    CHECK(result.is_error);
    CHECK(mock.GetCallCount() == 0);
    REQUIRE(result.content.size() == 1);
    CHECK(result.content[0]["text"].get<std::string>().find("no listing") !=
          std::string::npos);
}

TEST_CASE("bw_lineage_graph: returns canonical graph payload", "[mcp][handlers][bw]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_dtp.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_trfn.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_xref.xml")}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "bw_lineage_graph",
                           {{"dtp_name", "ZDTP_SALES"},
                            {"trfn_name", "ZTRFN_SALES"}});
    auto j = ParseContent(result);
    CHECK(j["schema_version"] == "1.0");
    CHECK(j["root"]["type"] == "DTPA");
    CHECK(j["root"]["name"] == "ZDTP_SALES");
    CHECK(j["nodes"].is_array());
    CHECK(j["edges"].is_array());
    CHECK(j["provenance"].is_array());
    CHECK(j["warnings"].is_array());
}

TEST_CASE("bw_read_transformation: exposes grouped step details", "[mcp][handlers][bw]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_discovery.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_trfn_complex.xml")}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "bw_read_transformation",
                           {{"name", "ZTRFN_COMPLEX"}});
    auto j = ParseContent(result);
    CHECK(j["name"] == "ZTRFN_COMPLEX");
    CHECK(j["hana_runtime"] == true);
    CHECK(j["rules"].is_array());
    REQUIRE(j["rules"].size() == 6);
    CHECK(j["rules"][0]["group_id"] == "10");
    CHECK(j["rules"][2]["rule_type"] == "StepFormula");
    CHECK(j["rules"][4]["step_attributes"]["classNameM"] == "ZCL_TRFN_ROUTINE");
}

TEST_CASE("bw_read_dtp: exposes filter and execution details", "[mcp][handlers][bw]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_discovery.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_dtp_complex.xml")}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "bw_read_dtp",
                           {{"name", "ZDTP_COMPLEX"}});
    auto j = ParseContent(result);
    CHECK(j["name"] == "ZDTP_COMPLEX");
    CHECK(j["type"] == "FLEXIBLE");
    CHECK(j["request_selection_mode"] == "DELTA");
    CHECK(j["extraction_settings"]["packageSize"] == "50000");
    CHECK(j["filter_fields"].is_array());
    REQUIRE(j["filter_fields"].size() == 2);
    CHECK(j["program_flow"].is_array());
    REQUIRE(j["program_flow"].size() == 3);
    CHECK(j["dtp_execution"]["simulation"] == "true");
}

TEST_CASE("bw_read_query_component: returns query family references", "[mcp][handlers][bw]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_discovery.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_query.xml")}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "bw_read_query_component",
                           {{"component_type", "query"},
                            {"name", "ZQ_SALES"}});
    auto j = ParseContent(result);
    CHECK(j["name"] == "ZQ_SALES");
    CHECK(j["component_type"] == "QUERY");
    CHECK(j["schema_version"] == "1.0");
    CHECK(j["root_node_id"] == "N_QUERY_ZQ_SALES");
    CHECK(j["nodes"].is_array());
    CHECK(j["edges"].is_array());
    REQUIRE(j["nodes"].size() == 6);
    REQUIRE(j["edges"].size() == 5);
    CHECK(j["metadata"]["info_provider"] == "ZCP_SALES");
    CHECK(j["references"].is_array());
    REQUIRE(j["references"].size() == 5);
}

TEST_CASE("bw_read_dataflow: returns dmod topology", "[mcp][handlers][bw]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_discovery.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_dmod.xml")}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "bw_read_dataflow",
                           {{"name", "ZDMOD_SALES"}});
    auto j = ParseContent(result);
    CHECK(j["name"] == "ZDMOD_SALES");
    CHECK(j["nodes"].is_array());
    CHECK(j["connections"].is_array());
    REQUIRE(j["connections"].size() == 3);
}

TEST_CASE("bw typed read tools: pass on what SAP's answer lacked", "[mcp][handlers][bw]") {
    const struct {
        const char* tool;
        nlohmann::json args;
        const char* body;
        bool discovers;
    } cases[] = {
        {"bw_read_adso", {{"name", "ZA"}}, "<a:dataStore xmlns:a=\"x\"/>", true},
        {"bw_read_transformation", {{"name", "ZT"}}, "<a:transformation xmlns:a=\"x\"/>", true},
        {"bw_read_dtp", {{"name", "ZD"}}, "<a:dataTransferProcess xmlns:a=\"x\"/>", true},
        {"bw_read_rsds", {{"name", "ZS"}, {"source_system", "L"}},
         "<a:dataSource xmlns:a=\"x\"/>", false},
    };
    for (const auto& c : cases) {
        MockAdtSession mock;
        if (c.discovers) {
            mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
                {200, {}, LoadFixture("bw/bw_discovery.xml")}));
        }
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, c.body}));
        auto registry = MakeRegistry(mock);
        auto j = ParseContent(CallTool(registry, c.tool, c.args));
        INFO(c.tool);
        REQUIRE(j["warnings"].is_array());
        CHECK_FALSE(j["warnings"].empty());
    }
}

TEST_CASE("bw_read_rsds: parses fields", "[mcp][handlers][bw]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_rsds.xml")}));
    auto registry = MakeRegistry(mock);

    auto result = CallTool(registry, "bw_read_rsds",
                           {{"name", "ZSRC_SALES"},
                            {"source_system", "ECLCLNT100"}});
    auto j = ParseContent(result);
    CHECK(j["name"] == "ZSRC_SALES");
    CHECK(j["source_system"] == "ECLCLNT100");
    CHECK(j["fields"].is_array());
    REQUIRE(j["fields"].size() == 3);
}

// ===========================================================================
// Integration: McpServer + tool handlers end-to-end
// ===========================================================================

TEST_CASE("MCP end-to-end: tools/list returns all ADT tools", "[mcp][handlers][e2e]") {
    MockAdtSession mock;
    // The call probes that the object exists before acting.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<obj/>"}));
    ToolRegistry registry;
    RegisterAdtTools(registry, mock);

    // Use McpServer to handle tools/list.
    std::istringstream in;
    std::ostringstream out;
    McpServer server(std::move(registry), in, out);

    nlohmann::json msg = {
        {"jsonrpc", "2.0"},
        {"id", 1},
        {"method", "tools/list"}
    };

    auto response = server.HandleMessage(msg);
    REQUIRE(response.has_value());

    auto& tools = (*response)["result"]["tools"];
    CHECK(tools.size() == 75);

    // Verify expected tool names are present.
    std::set<std::string> names;
    for (const auto& t : tools) {
        names.insert(t["name"].get<std::string>());
        INFO("tool: " << t["name"].get<std::string>());
        REQUIRE(t.contains("inputSchema"));
        const auto& schema = t["inputSchema"];
        CHECK(schema["properties"].is_object());
        CHECK(schema["required"].is_array());
        CheckNoNullMembers(schema, t["name"].get<std::string>());
    }
    CHECK(names.count("adt_search") == 1);
    CHECK(names.count("catalog_build") == 1);
    CHECK(names.count("catalog_export") == 1);
    CHECK(names.count("adt_read_source") == 1);
    CHECK(names.count("adt_write_source") == 1);
    CHECK(names.count("adt_run_tests") == 1);
    CHECK(names.count("adt_run_class") == 1);
    CHECK(names.count("adt_lock") == 1);
    CHECK(names.count("adt_unlock") == 1);
    CHECK(names.count("adt_discover") == 1);
    CHECK(names.count("bw_search_metadata") == 1);
    CHECK(names.count("bw_validate") == 1);
    CHECK(names.count("bw_move_requests") == 1);
    CHECK(names.count("bw_create_object") == 1);
    CHECK(names.count("bw_valuehelp") == 1);
    CHECK(names.count("bw_reporting") == 1);
    CHECK(names.count("bw_read_rsds") == 1);
    CHECK(names.count("bw_read_query_component") == 1);
    CHECK(names.count("bw_read_dataflow") == 1);
    CHECK(names.count("bw_lineage_graph") == 1);
}

TEST_CASE("MCP end-to-end: tools/call adt_search", "[mcp][handlers][e2e]") {
    MockAdtSession mock;
    auto xml = LoadFixture("search/search_results.xml");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    ToolRegistry registry;
    RegisterAdtTools(registry, mock);

    std::istringstream in;
    std::ostringstream out;
    McpServer server(std::move(registry), in, out);

    nlohmann::json msg = {
        {"jsonrpc", "2.0"},
        {"id", 2},
        {"method", "tools/call"},
        {"params", {
            {"name", "adt_search"},
            {"arguments", {{"query", "ZCL_*"}}}
        }}
    };

    auto response = server.HandleMessage(msg);
    REQUIRE(response.has_value());

    auto& content = (*response)["result"]["content"];
    REQUIRE(content.size() == 1);
    CHECK(content[0]["type"] == "text");

    auto results = nlohmann::json::parse(content[0]["text"].get<std::string>());
    CHECK(results.size() == 3);
    CHECK(results[0]["name"] == "ZCL_EXAMPLE");
    const auto& structured = (*response)["result"]["structuredContent"];
    REQUIRE(structured.is_object());
    CHECK(structured["result"] == results);
}

// ===========================================================================
// Tool metadata (issue #15 of the MCP backlog)
//
// A host decides how much ceremony a call deserves from these hints — a
// confirmation in front of adt_delete_object, none in front of adt_search.
// The classification is a human judgement kept in mcp/tool_metadata.cpp;
// these tests make sure a new tool cannot ship without one.
// ===========================================================================

TEST_CASE("Every registered tool is classified in the metadata table",
          "[mcp][tools][metadata]") {
    MockAdtSession session;
    ToolRegistry registry;
    RegisterAdtTools(registry, session);

    std::set<std::string> classified;
    for (const auto& entry : ToolMetadataTable()) {
        classified.insert(entry.name);
    }

    std::vector<std::string> unclassified;
    for (const auto& tool : registry.Tools()) {
        if (classified.count(tool.name) == 0) {
            unclassified.push_back(tool.name);
        }
    }

    INFO("Unclassified tools: " << [&] {
        std::string names;
        for (const auto& n : unclassified) names += n + " ";
        return names;
    }());
    CHECK(unclassified.empty());
}

TEST_CASE("Every registered tool carries a title", "[mcp][tools][metadata]") {
    MockAdtSession session;
    ToolRegistry registry;
    RegisterAdtTools(registry, session);

    for (const auto& tool : registry.Tools()) {
        INFO("tool: " << tool.name);
        CHECK(!tool.title.empty());
    }
}

TEST_CASE("The destructive tools are exactly the reviewed set",
          "[mcp][tools][metadata]") {
    // Spelled out rather than derived from a name prefix: this is the list a
    // human signed off on, and it should change only deliberately.
    const std::set<std::string> expected = {
        "adt_write_source",   "adt_delete_object", "adt_release_transport",
        "bw_save_object",     "bw_delete_object",  "bw_delete_lock",
        "bw_clear_favorites", "bw_move_requests",
        "adt_run_class",      "adt_unpublish_service",
        "abapgit_deploy",     "abapgit_export",    "abapgit_delete",
    };

    std::set<std::string> actual;
    for (const auto& entry : ToolMetadataTable()) {
        if (entry.annotations.destructive) {
            actual.insert(entry.name);
        }
    }
    CHECK(actual == expected);
}

TEST_CASE("Read-only tools are marked read-only and never destructive",
          "[mcp][tools][metadata]") {
    MockAdtSession session;
    ToolRegistry registry;
    RegisterAdtTools(registry, session);

    for (const auto& tool : registry.Tools()) {
        INFO("tool: " << tool.name);
        if (tool.annotations.read_only) {
            CHECK(!tool.annotations.destructive);
        }
    }

    // Spot-check both ends of the spectrum reach the registry, not just the
    // table.
    for (const auto& tool : registry.Tools()) {
        if (tool.name == "adt_search") {
            CHECK(tool.annotations.read_only);
            CHECK(!tool.annotations.destructive);
        }
        if (tool.name == "adt_delete_object") {
            CHECK(!tool.annotations.read_only);
            CHECK(tool.annotations.destructive);
        }
    }
}

TEST_CASE("The most-parsed tools declare an outputSchema",
          "[mcp][tools][metadata]") {
    MockAdtSession session;
    ToolRegistry registry;
    RegisterAdtTools(registry, session);

    const std::set<std::string> want_schema = {
        "adt_run_tests", "adt_run_atc", "adt_check_syntax", "adt_read_table", "adt_activate"};

    size_t found = 0;
    for (const auto& tool : registry.Tools()) {
        if (want_schema.count(tool.name) == 0) continue;
        INFO("tool: " << tool.name);
        REQUIRE(!tool.output_schema.is_null());
        CHECK(tool.output_schema.value("type", "") == "object");
        if (tool.name == "adt_check_syntax") {
            CHECK(tool.output_schema["properties"]["result"]["type"] == "array");
        }
        ++found;
    }
    CHECK(found == want_schema.size());
}

TEST_CASE("MCP tools refuse an integer that does not fit before any request", "[mcp][tools]") {
    MockAdtSession mock;
    auto registry = MakeRegistry(mock);
    const std::vector<std::pair<std::string, nlohmann::json>> calls = {
        {"adt_search", {{"query", "Z*"}, {"max_results", 4294967297LL}}},
        {"adt_run_atc", {{"name", "ZCL_X"}, {"timeout_seconds", 4294967296LL}}},
        {"bw_valuehelp", {{"domain", "infoobjects"}, {"max_rows", 2147483648LL}}},
        {"bw_reporting", {{"compid", "ZQ"}, {"from_row", 18446744073709551615ULL}}},
        {"bw_reporting", {{"compid", "ZQ"}, {"to_row", -2147483649LL}}}};
    for (const auto& [tool, arguments] : calls) {
        INFO(tool << " " << arguments.dump());
        REQUIRE(registry.HasTool(tool));
        const auto result = CallTool(registry, tool, arguments);
        REQUIRE(result.is_error);
        const auto text = result.content[0]["text"].get<std::string>();
        CHECK(text.find("\"category\":\"validation\"") != std::string::npos);
    }
    CHECK(mock.GetCallCount() == 0);
    CHECK(mock.PostCallCount() == 0);
}

#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/mcp/mcp_tool_handlers.hpp>
#include <erpl_adt/mcp/tool_registry.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <fstream>
#include <sstream>
#include <string>

using namespace erpl_adt;
using namespace erpl_adt::testing;

namespace {

std::string LoadFixture(const std::string& name) {
    const std::string this_file = __FILE__;
    const auto dir = this_file.substr(0, this_file.find_last_of("/\\"));
    std::ifstream in(dir + "/../testdata/bw/" + name, std::ios::binary);
    REQUIRE(in.good());
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// Every tool here first reads discovery, then the object.
nlohmann::json Call(const std::string& tool, const nlohmann::json& args,
                    const std::string& fixture) {
    MockAdtSession mock;
    mock.EnableDiscoveryCache();  // as real sessions do
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, LoadFixture("bw_discovery.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, LoadFixture(fixture)}));
    ToolRegistry registry;
    RegisterAdtTools(registry, mock);
    const auto result = registry.Execute(tool, args);
    REQUIRE_FALSE(result.is_error);
    return nlohmann::json::parse(result.content[0]["text"].get<std::string>());
}

nlohmann::json OutputSchema(const std::string& tool) {
    MockAdtSession mock;
    ToolRegistry registry;
    RegisterAdtTools(registry, mock);
    for (const auto& definition : registry.Tools()) {
        if (definition.name == tool && definition.output_schema.is_object()) {
            return definition.output_schema;
        }
    }
    return nlohmann::json::object();
}

}  // namespace

TEST_CASE("bw_read_iobj: returns the InfoObject definition", "[mcp][handlers][bw]") {
    const auto j = Call("bw_read_iobj", {{"name", "0D_FC_N_STK"}},
                        "live_iobj_0D_FC_N_STK.xml");
    CHECK(j.at("name") == "0D_FC_N_STK");
    CHECK(j.at("inflow") == "0D_FC_K_IN");
    CHECK(j.at("exception_aggregation").at("type") == "LAS");
    CHECK(j.contains("media_type"));
    CHECK(j.at("warnings").empty());
}

TEST_CASE("bw_read_iobj: declares every InfoObject it points at",
          "[mcp][handlers][bw][valuechange]") {
    const auto j = Call("bw_read_iobj", {{"name", "0D_FC_N_ACC"}},
                        "live_iobj_0D_FC_N_ACC.xml");
    CHECK(j.value("value_change", "") == "0D_FC_K_DLT");
    const auto properties = OutputSchema("bw_read_iobj")["properties"];
    for (const char* key : {"value_change", "reference_iobj", "stock_coverage"}) {
        INFO(key);
        CHECK(properties.contains(key));
    }
}

TEST_CASE("bw_read_adso: returns roles, keys and settings", "[mcp][handlers][bw]") {
    const auto j = Call("bw_read_adso", {{"name", "ZT133E1"}}, "live_adso_ZT133E1.xml");
    CHECK(j.at("model_type") == "standard");
    CHECK(j.at("fields")[2].at("role") == "key_figure");
    CHECK(j.contains("media_type"));
}

TEST_CASE("bw_read_object: an InfoObject carries its structured definition",
          "[mcp][handlers][bw]") {
    const auto j = Call("bw_read_object", {{"object_type", "iobj"}, {"object_name", "0D_FC_PRICE"}},
                        "live_iobj_0D_FC_PRICE.xml");
    CHECK(j.at("name") == "0D_FC_PRICE");
    CHECK(j.at("infoobject").at("exception_aggregation").at("ref_characteristic") == "0CALDAY");
    CHECK(j.contains("media_type"));
}

TEST_CASE("BW read tools declare the structured fields they return", "[mcp][handlers][bw]") {
    CHECK(OutputSchema("bw_read_iobj")["properties"].contains("exception_aggregation"));
    CHECK(OutputSchema("bw_read_adso")["properties"].contains("model_type"));
    CHECK(OutputSchema("bw_read_object")["properties"].contains("infoobject"));
}

TEST_CASE("bw_read_hcpr: returns nodes, mappings and fields", "[mcp][handlers][bw][hcpr]") {
    const auto j = Call("bw_read_hcpr", {{"name", "ZSDC01"}}, "live_hcpr_ZSDC01.xml");
    CHECK(j.at("nodes")[0].at("type") == "union");
    CHECK(j.at("nodes")[0].at("inputs").size() == 2);
    CHECK(j.at("fields").size() == 27);
    CHECK(j.contains("media_type"));
    CHECK(OutputSchema("bw_read_hcpr")["properties"].contains("nodes"));
}

TEST_CASE("bw_read_object: a CompositeProvider carries its structured definition",
          "[mcp][handlers][bw][hcpr]") {
    const auto j = Call("bw_read_object", {{"object_type", "HCPR"}, {"object_name", "ZSDC01"}},
                        "live_hcpr_ZSDC01.xml");
    CHECK(j.at("hcpr").at("default_node") == "U1");
    CHECK(j.at("hcpr").at("fields").size() == 27);
    CHECK(OutputSchema("bw_read_object")["properties"].contains("hcpr"));
}

TEST_CASE("bw_read_query_component: structured behaviour and media type",
          "[mcp][handlers][bw][query]") {
    const auto j = Call("bw_read_query_component", {{"component_type", "ckf"}, {"name", "ZK"}},
                        "bw_object_query_rkf.xml");
    CHECK(j.at("definition").at("exception_aggregation").at("type") == "CNT");
    CHECK(j.at("components")[0].at("key_figure") == "0TCTLPROOCC");
    CHECK(j.contains("media_type"));
}

TEST_CASE("BW TRFN, DTP and RSDS tools report the media type", "[mcp][handlers][bw]") {
    CHECK(Call("bw_read_transformation", {{"name", "ZT"}}, "bw_object_trfn.xml")
              .contains("media_type"));
    CHECK(Call("bw_read_dtp", {{"name", "ZD"}}, "bw_object_dtp.xml").contains("media_type"));
    CHECK(Call("bw_read_rsds", {{"name", "ZR"}, {"source_system", "ECLCLNT100"}},
               "bw_object_rsds.xml")
              .contains("media_type"));
}

TEST_CASE("bw_read_transformation: typed steps and routines", "[mcp][handlers][bw][trfn]") {
    const auto j = Call("bw_read_transformation", {{"name", "ZTRFN_COMPLEX"}},
                        "bw_object_trfn_complex.xml");
    CHECK(j.at("rules")[5].at("step").at("kind") == "read");
    CHECK(j.at("routines")[0].at("method") == "START_FORM");
    CHECK_FALSE(j.at("routines")[0].contains("source"));
    CHECK(j.at("settings").at("abapProgram") == "GPZTRFN");
    CHECK(OutputSchema("bw_read_transformation")["properties"].contains("routines"));
}

TEST_CASE("bw_read_transformation: with_routine_source fetches the ABAP",
          "[mcp][handlers][bw][trfn]") {
    MockAdtSession mock;
    mock.EnableDiscoveryCache();
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, LoadFixture("bw_discovery.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw_object_trfn_complex.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, "METHOD start_form.\nENDMETHOD.\nMETHOD end_form.\nENDMETHOD.\n"
                  "METHOD expert_form.\nENDMETHOD.\nMETHOD map_field.\nENDMETHOD.\n"}));
    ToolRegistry registry;
    RegisterAdtTools(registry, mock);
    const auto result = registry.Execute("bw_read_transformation",
                                         {{"name", "ZTRFN_COMPLEX"},
                                          {"with_routine_source", true}});
    REQUIRE_FALSE(result.is_error);
    const auto j = nlohmann::json::parse(result.content[0]["text"].get<std::string>());
    CHECK(j.at("routines")[3].at("source") == "METHOD map_field.\nENDMETHOD.\n");
    CHECK(mock.GetCallCount() == 3);
}

TEST_CASE("bw_read_dtp and bw_read_rsds: the new metadata", "[mcp][handlers][bw][dtp][rsds]") {
    const auto dtp = Call("bw_read_dtp", {{"name", "ZD"}}, "bw_object_dtp_complex.xml");
    CHECK(dtp.at("request_selection").at("getAllNewDataRequestByRequest") == "true");
    CHECK(OutputSchema("bw_read_dtp")["properties"].contains("request_selection"));
    const auto rsds = Call("bw_read_rsds", {{"name", "ZR"}, {"source_system", "ECLCLNT100"}},
                           "bw_object_rsds.xml");
    CHECK(rsds.at("delta_process") == "AIMD");
    CHECK(rsds.at("fields")[0].at("position") == 1);
    CHECK(OutputSchema("bw_read_rsds")["properties"].contains("segments"));
}

TEST_CASE("bw_read_object: TRFN, DTPA and RSDS carry their structured definition",
          "[mcp][handlers][bw][trfn][dtp][rsds]") {
    const auto trfn = Call("bw_read_object",
                           {{"object_type", "TRFN"}, {"object_name", "ZTRFN_COMPLEX"}},
                           "bw_object_trfn_complex.xml");
    CHECK(trfn.at("trfn").at("rules").size() == 6);
    const auto dtp = Call("bw_read_object",
                          {{"object_type", "dtpa"}, {"object_name", "ZDTP_COMPLEX"}},
                          "bw_object_dtp_complex.xml");
    CHECK(dtp.at("dtp").at("request_selection_mode") == "DELTA");
    const auto rsds = Call("bw_read_object",
                           {{"object_type", "RSDS"}, {"object_name", "ZSRC_SALES"},
                            {"source_system", "ECLCLNT100"}},
                           "bw_object_rsds.xml");
    CHECK(rsds.at("rsds").at("source_system") == "ECLCLNT100");
    CHECK(rsds.at("rsds").at("segments")[0].at("language_field") == "SPRAS");
    for (const char* key : {"trfn", "dtp", "rsds"}) {
        CHECK(OutputSchema("bw_read_object")["properties"].contains(key));
    }
}

namespace {

nlohmann::json ReadObject(const std::vector<std::string>& bodies, const nlohmann::json& args) {
    MockAdtSession mock;
    mock.EnableDiscoveryCache();
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, LoadFixture("bw_discovery.xml")}));
    for (const auto& body : bodies) {
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, body}));
    }
    ToolRegistry registry;
    RegisterAdtTools(registry, mock);
    const auto result = registry.Execute("bw_read_object", args);
    REQUIRE_FALSE(result.is_error);
    return nlohmann::json::parse(result.content[0]["text"].get<std::string>());
}

}  // namespace

TEST_CASE("bw_read_object: a definition that cannot be parsed is a warning",
          "[mcp][handlers][bw][structured]") {
    for (const char* type : {"IOBJ", "HCPR"}) {
        INFO(type);
        const auto j = ReadObject({R"(<x:other xmlns:x="x" name="ZX"/>)"},
                                  {{"object_type", type}, {"object_name", "ZX"}});
        CHECK_FALSE(j.contains("infoobject"));
        CHECK_FALSE(j.contains("hcpr"));
        REQUIRE(j.contains("warnings"));
        CHECK(j.at("warnings")[0].get<std::string>().find("ZX") != std::string::npos);
    }
    CHECK(OutputSchema("bw_read_object")["properties"].contains("warnings"));
}

TEST_CASE("bw_read_object: routine source on request, as bw_read_transformation",
          "[mcp][handlers][bw][structured]") {
    const auto j = ReadObject(
        {LoadFixture("bw_object_trfn_complex.xml"),
         "CLASS zcl_trfn_routine IMPLEMENTATION.\n  METHOD start_form.\n  ENDMETHOD.\n"
         "ENDCLASS.\n"},
        {{"object_type", "trfn"}, {"object_name", "ZTRFN_COMPLEX"}, {"with_routine_source", true}});
    CHECK(j.at("trfn").at("routines")[0].value("source", "").find("METHOD start_form") !=
          std::string::npos);
    const auto properties = OutputSchema("bw_read_object")["properties"];
    for (const char* key : {"trfn", "dtp", "rsds"}) {
        INFO(key);
        CHECK(properties.contains(key));
    }
}

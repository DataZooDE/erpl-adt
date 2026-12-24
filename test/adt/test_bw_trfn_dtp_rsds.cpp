#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_json.hpp>
#include <erpl_adt/adt/bw_lineage.hpp>
#include <erpl_adt/adt/bw_rsds.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <algorithm>
#include <fstream>
#include <regex>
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

void Ok(MockAdtSession& mock, const std::string& body) {
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, body}));
}

BwTransformationDetail Trfn(const std::string& xml) {
    auto result = ParseBwTransformation(xml, "ZTRFN_COMPLEX");
    REQUIRE(result.IsOk());
    return std::move(result).Value();
}

BwTransformationDetail Complex() { return Trfn(LoadFixture("bw_object_trfn_complex.xml")); }

const char* kRoutineClass =
    "CLASS zcl_trfn_routine DEFINITION PUBLIC.\n"
    "ENDCLASS.\n"
    "CLASS zcl_trfn_routine IMPLEMENTATION.\n"
    "  METHOD start_form.\n"
    "    DELETE source_package WHERE matnr IS INITIAL.\n"
    "  ENDMETHOD.\n"
    "  METHOD END_FORM .\n"
    "  ENDMETHOD.\n"
    "  method expert_form.\n"
    "  endmethod.\n"
    "  METHOD map_field.\n"
    "    result = source_fields-matnr.\n"
    "  ENDMETHOD.\n"
    "ENDCLASS.\n";

BwTrfnRoutine Wanted(const char* kind, const char* class_name, const char* method) {
    BwTrfnRoutine routine;
    routine.kind = kind;
    routine.class_name = class_name;
    routine.method = method;
    return routine;
}

const BwTrfnRoutine& Routine(const BwTransformationDetail& d, const std::string& kind) {
    for (const auto& routine : d.routines) {
        if (routine.kind == kind) return routine;
    }
    FAIL("no routine " << kind);
    return d.routines.front();
}

}  // namespace

// ---------------------------------------------------------------------------
// TRFN
// ---------------------------------------------------------------------------

TEST_CASE("BwTrfn: root flags and ordered settings", "[adt][bw][trfn]") {
    const auto d = Complex();
    CHECK(d.hana_runtime);
    CHECK(d.abap_program == "GPZTRFN");
    CHECK(d.class_name_a == "ZCL_TRFN_GEN");
    CHECK(d.class_name_m == "ZCL_TRFN_ROUTINE");
    REQUIRE(d.settings.size() >= 10);
    CHECK(d.settings.front().first == "description");
    const auto setting = [&d](const std::string& name) {
        for (const auto& [key, value] : d.settings) {
            if (key == name) return value;
        }
        return std::string("<absent>");
    };
    CHECK(setting("sapHANAExecutionPossible") == "MUST_NOT");
    CHECK(setting("checkUnitsForConsistency") == "true");
    CHECK(setting("enableErrorHandlingInRoutines") == "false");
    CHECK(setting("initializeNullValues") == "true");
    CHECK(setting("newerFlag") == "7");
    CHECK(setting("name") == "<absent>");
    CHECK(setting("xmlns:trfn") == "<absent>");
}

TEST_CASE("BwTrfn: element extras", "[adt][bw][trfn]") {
    const auto d = Complex();
    const auto& matnr = d.source_fields.at(0);
    CHECK(matnr.posit == 1);
    CHECK(matnr.element.perform_master_data_check == true);
    CHECK(matnr.element.master_data_check_object_name == "0MATERIAL");
    CHECK(matnr.element.transfer_routine == "CONV");
    CHECK(matnr.extra.at("newAttr") == "n");
    CHECK(d.source_fields.at(2).default_aggregation == "MAX");
}

TEST_CASE("BwTrfn: typed rule steps", "[adt][bw][trfn]") {
    const auto d = Complex();
    REQUIRE(d.rules.size() == 6);
    CHECK(d.rules[0].step.kind == "direct");
    CHECK(d.rules[1].step.kind == "conversion");
    CHECK(d.rules[1].step.conversion_type == "CONVERSION_EXIT_ALPHA");
    CHECK(d.rules[1].step.conversion_tlogo == "UNIT");
    CHECK(d.rules[2].step.kind == "formula");
    CHECK(d.rules[2].step.formula == "SOURCE_FIELDS-AMOUNT * 1.19");
    CHECK(d.rules[3].step.kind == "constant");
    CHECK(d.rules[3].step.constant == "X");
    CHECK(d.rules[4].step.kind == "routine");
    CHECK(d.rules[4].step.routine_class == "ZCL_TRFN_ROUTINE");
    CHECK(d.rules[4].step.routine_method == "MAP_FIELD");
    CHECK(d.rules[5].step.kind == "read");
    CHECK(d.rules[5].step.lookup_object == "0MATERIAL");
    CHECK(d.rules[5].step.lookup_type == "IOBJ");
    CHECK(d.rules[5].rule_type == "StepRead");  // as before

    auto xml = LoadFixture("bw_object_trfn_complex.xml");
    for (const auto& [from, to] : {std::pair<const char*, const char*>{"StepDirect", "StepTime"},
                                   {"StepFormula", "StepNoUpdate"},
                                   {"StepConstant", "StepInitial"},
                                   {"StepRead", "StepSomethingNew"}}) {
        xml = std::regex_replace(xml, std::regex(from), to);
    }
    const auto other = Trfn(xml);
    CHECK(other.rules[0].step.kind == "time");
    CHECK(other.rules[2].step.kind == "noupdate");
    CHECK(other.rules[3].step.kind == "initial");
    CHECK(other.rules[5].step.kind == "somethingnew");
}

TEST_CASE("BwTrfn: routines are listed as class and method", "[adt][bw][trfn]") {
    const auto d = Complex();
    REQUIRE(d.routines.size() == 4);
    CHECK(Routine(d, "start").class_name == "ZCL_TRFN_ROUTINE");
    CHECK(Routine(d, "start").method == "START_FORM");
    CHECK(Routine(d, "end").method == "END_FORM");
    CHECK(Routine(d, "expert").method == "EXPERT_FORM");
    CHECK(Routine(d, "field").method == "MAP_FIELD");
    CHECK(Routine(d, "field").field == "MATERIAL");
    CHECK(Routine(d, "field").source.empty());
}

TEST_CASE("BwReadTrfnRoutineSources: method bodies from one class read once",
          "[adt][bw][trfn][routine]") {
    MockAdtSession mock;
    Ok(mock, kRoutineClass);
    auto d = Complex();
    BwReadTrfnRoutineSources(mock, d);
    CHECK(d.warnings.empty());
    CHECK(mock.GetCallCount() == 1);
    CHECK(mock.GetCalls()[0].path ==
          "/sap/bc/adt/oo/classes/zcl_trfn_routine/source/main?version=active");
    CHECK(Routine(d, "start").source ==
          "  METHOD start_form.\n"
          "    DELETE source_package WHERE matnr IS INITIAL.\n"
          "  ENDMETHOD.\n");
    CHECK(Routine(d, "end").source.find("METHOD END_FORM") != std::string::npos);
    CHECK(Routine(d, "expert").source.find("endmethod") != std::string::npos);
    CHECK(Routine(d, "field").source.find("source_fields-matnr") != std::string::npos);
}

TEST_CASE("BwReadTrfnRoutineSources: local implementations, missing method and missing class",
          "[adt][bw][trfn][routine]") {
    auto d = Complex();
    d.routines = {Wanted("start", "/BIC/ZCL_A", "START_ROUTINE"),
                  Wanted("end", "/BIC/ZCL_A", "NOT_THERE"),
                  Wanted("expert", "ZCL_GONE", "EXPERT")};
    MockAdtSession mock;
    Ok(mock, "CLASS /bic/zcl_a IMPLEMENTATION.\nENDCLASS.\n");
    Ok(mock, "METHOD start_routine.\n  x = 1.\nENDMETHOD.\n");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, ""}));
    BwReadTrfnRoutineSources(mock, d);
    REQUIRE(mock.GetCallCount() == 3);
    CHECK(mock.GetCalls()[0].path ==
          "/sap/bc/adt/oo/classes/%2Fbic%2Fzcl_a/source/main?version=active");
    CHECK(mock.GetCalls()[1].path ==
          "/sap/bc/adt/oo/classes/%2Fbic%2Fzcl_a/includes/implementations?version=active");
    CHECK(d.routines[0].source == "METHOD start_routine.\n  x = 1.\nENDMETHOD.\n");
    // Not found by name: the whole class is kept, and it is said.
    CHECK_FALSE(d.routines[1].source.empty());
    CHECK_FALSE(d.routines[1].extracted);
    CHECK(d.routines[2].source.empty());
    REQUIRE(d.warnings.size() >= 2);
    CHECK(d.warnings[0].find("NOT_THERE") != std::string::npos);
    CHECK(d.warnings.back().find("ZCL_GONE") != std::string::npos);
}

TEST_CASE("BwReadTrfnRoutineSources: a program, and code held in the document",
          "[adt][bw][trfn][routine]") {
    auto xml = LoadFixture("bw_object_trfn_complex.xml");
    xml = std::regex_replace(xml, std::regex("classNameA=\"ZCL_TRFN_GEN\""), "");
    xml = std::regex_replace(xml, std::regex("classNameM=\"ZCL_TRFN_ROUTINE\" *\n?"), "");
    // the field routine keeps its own class
    xml = std::regex_replace(xml, std::regex("<step xsi:type=\"trfn:StepRoutine\"[^>]*/>"),
                             "<step xsi:type=\"trfn:StepRoutine\"/>");
    xml = std::regex_replace(xml, std::regex("startRoutine=\"START_FORM\""),
                             "startRoutine=\"DELETE source_package.\"");
    auto d = Trfn(xml);
    CHECK(Routine(d, "start").source == "DELETE source_package.");
    MockAdtSession mock;
    Ok(mock, "FORM end_form.\n  y = 2.\nENDFORM.\nFORM expert_form.\nENDFORM.\n"
             "FORM compute_material.\nENDFORM.\n");
    BwReadTrfnRoutineSources(mock, d);
    CHECK(mock.GetCallCount() == 1);
    CHECK(mock.GetCalls()[0].path ==
          "/sap/bc/adt/programs/programs/gpztrfn/source/main?version=active");
    CHECK(Routine(d, "end").source == "FORM end_form.\n  y = 2.\nENDFORM.\n");
    CHECK(Routine(d, "start").source == "DELETE source_package.");
}

TEST_CASE("BwTransformationToJson and lines", "[adt][bw][trfn][json]") {
    auto d = Complex();
    MockAdtSession mock;
    Ok(mock, kRoutineClass);
    BwReadTrfnRoutineSources(mock, d);
    const auto j = BwTransformationToJson(d);
    CHECK(j.at("start_routine") == "START_FORM");
    CHECK(j.at("hana_runtime") == true);
    CHECK(j.at("abap_program") == "GPZTRFN");
    CHECK(j.at("class_name_a") == "ZCL_TRFN_GEN");
    CHECK(j.at("settings").at("initializeNullValues") == "true");
    CHECK(j.at("source_fields")[0].at("posit") == 1);
    CHECK(j.at("rules")[5].at("step").at("kind") == "read");
    CHECK(j.at("rules")[5].at("step").at("lookup_object") == "0MATERIAL");
    CHECK(j.at("rules")[0].at("formula") == "");
    CHECK(j.at("routines")[0].at("kind") == "start");
    CHECK(j.at("routines")[0].at("class") == "ZCL_TRFN_ROUTINE");
    CHECK(j.at("routines")[0].contains("source"));
    const auto lines = BwTransformationLines(d);
    const auto has = [&lines](const std::string& label) {
        return std::any_of(lines.begin(), lines.end(),
                           [&label](const auto& line) { return line.first == label; });
    };
    CHECK(has("Rule 6"));
    CHECK(has("start routine"));
    CHECK(has("initializeNullValues"));
}

// ---------------------------------------------------------------------------
// DTP
// ---------------------------------------------------------------------------

TEST_CASE("BwDtp: request selection, filter routines and unknown attributes",
          "[adt][bw][dtp]") {
    const auto xml = LoadFixture("bw_object_dtp_complex.xml");
    const auto check = [](const std::string& document) {
        auto result = ParseBwDtp(document, "ZDTP_COMPLEX");
        REQUIRE(result.IsOk());
        const auto& d = result.Value();
        CHECK(d.request_selection_mode == "DELTA");
        CHECK(d.request_selection.at("onlyLastRequest") == "false");
        CHECK(d.request_selection.at("getAllNewDataRequestByRequest") == "true");
        CHECK(d.settings.at("newerFlag") == "7");
        CHECK(d.source_name == "ZRSDS_ERP");
        CHECK(d.extraction_settings.at("packageSize") == "50000");
        CHECK(d.semantic_group_fields.size() == 2);
        REQUIRE(d.filter_fields.size() == 2);
        CHECK(d.filter_fields[0].routine == "l_t_range-low = sy-datum.");
        CHECK(d.filter_fields[0].selections.size() == 1);
        CHECK(d.program_flow.size() == 3);
        const auto j = BwDtpToJson(d);
        CHECK(j.at("request_selection").at("getAllNewDataRequestByRequest") == "true");
        CHECK(j.at("filter_fields")[0].at("routine") == "l_t_range-low = sy-datum.");
        CHECK(j.at("settings").at("newerFlag") == "7");
        CHECK_FALSE(BwDtpLines(d).empty());
    };
    check(xml);
    check(std::regex_replace(xml, std::regex("<(/?)(?!dtpa:|\\?|!)([A-Za-z]+)([ />])"),
                             "<$1dtpa:$2$3"));
}

// ---------------------------------------------------------------------------
// RSDS
// ---------------------------------------------------------------------------

TEST_CASE("BwRsds: source system, type, delta, segment fields and field properties",
          "[adt][bw][rsds]") {
    auto result = ParseBwRsds(LoadFixture("bw_object_rsds.xml"), "ZSRC_SALES", "ECLCLNT100");
    REQUIRE(result.IsOk());
    const auto& d = result.Value();
    CHECK(d.source_system_name == "ECLCLNT100");
    CHECK(d.type == "TRAN");
    CHECK(d.application_component == "SD");
    CHECK(d.delta_process == "AIMD");
    REQUIRE(d.delta_properties);
    CHECK(d.delta_properties->real_time == std::optional<bool>{false});
    REQUIRE(d.generic_delta_properties);
    CHECK(d.generic_delta_properties->gen_delta_type == "D");
    REQUIRE(d.conversion_properties);
    CHECK(d.conversion_properties->decimal_character == ".");
    REQUIRE(d.segments[0].technical_segment_info);
    CHECK(d.segments[0].technical_segment_info->psa_version == "001");
    REQUIRE(d.adapter);
    CHECK(d.adapter->kind == "OdpAdapter");
    CHECK(d.adapter->name == "ODP");
    CHECK(d.adapter->semantics == "F");
    CHECK(d.adapter->currently_used == std::optional<bool>{true});
    REQUIRE(d.adapter->generic_property.size() == 1);
    CHECK(d.adapter->generic_property[0].attribute == "CONTEXT");
    CHECK(d.adapter->generic_property[0].value == "SAPI");
    REQUIRE(d.segments.size() == 1);
    CHECK(d.segments[0].id == "0001");
    CHECK(d.segments[0].language_field == "SPRAS");
    CHECK(d.segments[0].date_from_field == "DATEFROM");
    CHECK(d.segments[0].date_to_field == "/BIC/ZTO");
    REQUIRE(d.fields.size() == 3);
    CHECK(d.fields[0].position == 1);
    CHECK(d.fields[0].output_length == 18);
    CHECK(d.fields[0].transfer == std::optional<bool>{true});
    CHECK(d.fields[0].conversion_routine == "MATN1");
    CHECK(d.fields[0].properties.at("conversionExitSource") == "ALPHA");
    CHECK(d.fields[0].properties.at("selectionType") == "P");
    CHECK(d.fields[1].transfer == std::optional<bool>{false});
    CHECK(d.fields[1].properties.at("transferNotAllowed") == "true");

    const auto j = BwRsdsToJson(d);
    CHECK(j.at("source_system") == "ECLCLNT100");
    CHECK(j.at("source_system_name") == "ECLCLNT100");
    CHECK(j.at("type") == "TRAN");
    CHECK(j.at("delta_process") == "AIMD");
    CHECK(j.at("segments")[0].at("language_field") == "SPRAS");
    CHECK(j.at("fields")[0].at("position") == 1);
    CHECK(j.at("fields")[0].at("transfer") == true);
    std::string lines;
    for (const auto& [label, value] : BwRsdsLines(d)) lines += label + ": " + value + "\n";
    CHECK(lines.find("conversion exit=ALPHA") != std::string::npos);
    CHECK(lines.find("selection type=P") != std::string::npos);
    CHECK(lines.find("transfer not allowed") != std::string::npos);
    CHECK(BwRsdsFieldTable(d).rows.size() == 3);
}

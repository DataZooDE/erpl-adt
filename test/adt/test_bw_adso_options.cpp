#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_json.hpp>
#include <erpl_adt/adt/bw_lineage.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <string>

using namespace erpl_adt;
using namespace erpl_adt::testing;
using nlohmann::json;

namespace {

BwAdsoDetail ReadAdso(const std::string& attributes, const std::string& children) {
    const auto xml =
        "<adso:dataStore xmlns:adso=\"http://www.sap.com/bw/modeling/adso.ecore\" "
        "xmlns:adtcore=\"http://www.sap.com/adt/core\" name=\"ZADSO\" " +
        attributes + ">" + children + "<element name=\"F1\"/></adso:dataStore>";
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto d = BwReadAdsoDetail(mock, "ZADSO");
    REQUIRE(d.IsOk());
    return std::move(d).Value();
}

std::string Lines(const BwAdsoDetail& d) {
    std::string text;
    for (const auto& [label, value] : BwAdsoLines(d)) text += label + ": " + value + "\n";
    return text;
}

bool Says(const BwAdsoDetail& d, const std::string& line) {
    return Lines(d).find(line + "\n") != std::string::npos;
}

}  // namespace

TEST_CASE("BwReadAdsoDetail: the flags of the DataStore object are typed", "[adt][bw][adso]") {
    const auto d = ReadAdso(
        R"(activateData="true" writeChangelog="false" ncumtim="0CALDAY" expectedRowCount="1000"
           temperatureSchema="HO" planningMode="soon")",
        R"(<descriptions label="Long"/>
           <tlogoProperties adtcore:changedBy="DEV" adtcore:createdBy="DEV">
             <infoArea>ZAREA</infoArea></tlogoProperties>)");
    const auto j = BwAdsoDetailToJson(d);
    CHECK(j.at("activate_data") == true);
    CHECK(j.at("write_changelog") == false);
    CHECK(j.at("ncum_time") == "0CALDAY");
    CHECK(j.at("expected_row_count") == 1000);
    CHECK(j.at("temperature_schema") == "HO");
    CHECK(j.at("descriptions").at("label") == "Long");
    CHECK(j.at("tlogo_properties").at("info_area") == "ZAREA");
    CHECK(j.at("settings").at("activateData") == "true");
    CHECK_FALSE(j.contains("planning_mode"));
    CHECK(d.extra.at("@planningMode") == "soon");
    CHECK(Says(d, "InfoArea: ZAREA"));
    CHECK(Says(d, "Changed By: DEV"));
}

TEST_CASE("BwReadAdsoDetail: tables, dimensions, indexes and partitions", "[adt][bw][adso]") {
    const auto d = ReadAdso("", R"(
        <tables tableName="/BIC/AZ1" tableType="AQ" ddicStatus="A"/>
        <dimension name="D1"><child>#///F1</child></dimension>
        <dataStoreIndex tableType="AQ"/>
        <index name="I1" unique="true"><element>F1</element></index>
        <partitioningCriteria field="F1" rangeLow="1" rangeHigh="9" partitionNumber="2"/>
        <validityElements>F1</validityElements>)");
    const auto j = BwAdsoDetailToJson(d);
    CHECK(j.at("tables").at(0).at("table_name") == "/BIC/AZ1");
    CHECK(j.at("tables").at(0).at("ddic_status") == "A");
    CHECK(j.at("dimension").at(0).at("child").at(0) == "#///F1");
    CHECK(j.at("data_store_index").at(0).at("table_type") == "AQ");
    CHECK(j.at("index").at(0).at("element").at(0) == "F1");
    CHECK(j.at("partitioning_criteria").at(0).at("partition_number") == 2);
    CHECK(j.at("validity_elements").at(0) == "F1");
    CHECK(Says(d, "Tables: /BIC/AZ1 (AQ)"));
    CHECK(Says(d, "Partitions: F1 1..9"));
    CHECK(Says(d, "Dimensions: D1"));
}

TEST_CASE("BwReadAdsoDetail: semantic groups, template and initialisation", "[adt][bw][adso]") {
    const auto d = ReadAdso("", R"(
        <semanticGroup groupName="G" groupField="F1"/>
        <referencedSemanticGroup name="RG"/>
        <template objectName="ZTPL" tlogo="ADSO"/>
        <elementInitialization elementName="F1" mode="replace" remodelingVersion="3"
            elementIsInfoObject="true"/>
        <chaConst field="F1" options="EQ" rangeLow="A"/>
        <pushURI URI="/push" method="POST"/>
        <anonymizationRule name="R" ruleType="FORMULA"/>
        <unknownThing a="1"/>)");
    const auto j = BwAdsoDetailToJson(d);
    CHECK(j.at("semantic_group").at(0).at("group_field") == "F1");
    CHECK(j.at("referenced_semantic_group").at(0).at("name") == "RG");
    CHECK(j.at("template").at("object_name") == "ZTPL");
    CHECK(j.at("element_initialization").at(0).at("remodeling_version") == 3);
    CHECK(j.at("cha_const").at(0).at("range_low") == "A");
    CHECK(j.at("push_uri").at(0).at("uri") == "/push");
    CHECK(j.at("anonymization_rule").at(0).at("rule_type") == "FORMULA");
    CHECK(d.extra.size() == 1);
    CHECK(Says(d, "Semantic Groups: G (F1)"));
    CHECK(Says(d, "Template: ZTPL"));
}

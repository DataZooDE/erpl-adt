#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_hcpr.hpp>
#include <erpl_adt/adt/bw_json.hpp>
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

BwHcprDetail Parse(const std::string& xml, const std::string& name) {
    auto result = ParseBwCompositeProvider(xml, name);
    REQUIRE(result.IsOk());
    return std::move(result).Value();
}

BwHcprDetail Sales() { return Parse(LoadFixture("live_hcpr_ZSDC01.xml"), "ZSDC01"); }
BwHcprDetail Joined() {
    return Parse(LoadFixture("bw_object_hcpr_join_spec.xml"), "ZJOIN");
}

const BwElementDetail& Field(const BwHcprDetail& d, const char* name) {
    for (const auto& field : d.fields) {
        if (field.name == name) return field;
    }
    FAIL("no field " << name);
    return d.fields.front();
}

std::string Setting(const BwHcprDetail& d, const std::string& name) {
    for (const auto& [key, value] : d.settings) {
        if (key == name) return value;
    }
    return "<absent>";
}

}  // namespace

TEST_CASE("BwReadCompositeProviderDetail: requests HCPR v1_13_0", "[adt][bw][hcpr]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("live_hcpr_ZSDC01.xml")}));
    auto result = BwReadCompositeProviderDetail(mock, "ZSDC01");
    REQUIRE(result.IsOk());
    REQUIRE(mock.GetCallCount() == 1);
    CHECK(mock.GetCalls()[0].path == "/sap/bw/modeling/hcpr/zsdc01/a");
    CHECK(mock.GetCalls()[0].headers.at("Accept") ==
          "application/vnd.sap.bw.modeling.hcpr-v1_13_0+xml");
    CHECK(result.Value().media_type == "application/vnd.sap.bw.modeling.hcpr-v1_13_0+xml");
}

TEST_CASE("BwHcpr: header and root settings of a union", "[adt][bw][hcpr]") {
    const auto d = Sales();
    CHECK(d.name == "ZSDC01");
    CHECK(d.description == "Sales: orders and billing");
    CHECK(d.package_name == "$TMP");
    CHECK(d.info_area == "ZPN_SD");
    CHECK(d.default_node == "U1");
    CHECK(Setting(d, "schemaVersion") == "1.13");
    CHECK(Setting(d, "temporalJoin") == "false");
    CHECK(Setting(d, "leftOuterOnCondition") == "false");
    CHECK(Setting(d, "stackable") == "false");
    CHECK(Setting(d, "clientDependent") == "false");
    CHECK(Setting(d, "mproCompatibilityMode") == "false");
    CHECK(Setting(d, "name") == "<absent>");
    CHECK(d.settings.front().first == "schemaVersion");
    CHECK(d.warnings.empty());
}

TEST_CASE("BwHcpr: inputs and mappings of the union", "[adt][bw][hcpr]") {
    const auto d = Sales();
    REQUIRE(d.nodes.size() == 1);
    const auto& node = d.nodes[0];
    CHECK(node.name == "U1");
    CHECK(node.type == "union");
    CHECK(node.joins.empty());
    REQUIRE(node.inputs.size() == 2);
    const auto& orders = node.inputs[0];
    CHECK(orders.name == "ZSDR01");
    CHECK(orders.alias == "U1.ADSO.1");
    CHECK(orders.provider == "ZSDR01");
    CHECK(orders.provider_type == "ADSO");
    CHECK(orders.select_all == false);
    CHECK(node.inputs[1].provider == "ZSDR02");
    CHECK(orders.mappings.size() + node.inputs[1].mappings.size() == 43);
    CHECK(orders.mappings[0].target == "0CALDAY");
    CHECK(orders.mappings[0].source == "0CALDAY");
    CHECK_FALSE(orders.mappings[0].constant.has_value());
}

TEST_CASE("BwHcpr: fields of the default node", "[adt][bw][hcpr]") {
    const auto d = Sales();
    CHECK(d.fields.size() == 27);
    CHECK(d.fields.size() == d.nodes[0].elements.size());
    const auto& value = Field(d, "ZORDVAL");
    CHECK(value.role == "key_figure");
    CHECK(value.aggregation == "SUM");
    CHECK(value.unit_element == "0CURRENCY");
    CHECK(value.precision == 17);
    CHECK(value.description == "Order value");
    CHECK(Field(d, "ZBILUSD").fixed_currency == "USD");
    const auto& customer = Field(d, "ZCUSTSALE");
    CHECK(customer.compounding ==
          std::vector<std::string>{"ZSALESORG", "ZDISTRCH", "ZDIVISION"});
    REQUIRE(customer.nav_attributes.size() == 3);
    CHECK(customer.nav_attributes[0].info_object == "ZCUSTGRP");
    CHECK(customer.nav_attributes[0].alias == "ZCUSTSALE__ZCUSTGRP");
    CHECK(customer.nav_attributes[0].description ==
          "Customer in sales area: Customer group");
}

TEST_CASE("BwHcpr: join conditions, constants and node inputs (hand-written shape)",
          "[adt][bw][hcpr]") {
    const auto d = Joined();
    REQUIRE(d.nodes.size() == 2);
    const auto& join = d.nodes[0];
    CHECK(join.type == "join");
    REQUIRE(join.joins.size() == 1);
    CHECK(join.joins[0].properties.at("joinType") == "leftOuter");
    CHECK(join.joins[0].left_fields == std::vector<std::string>{"ZCUSTOMER"});
    CHECK(join.joins[0].right_fields == std::vector<std::string>{"ZCUSTOMER"});
    CHECK(join.inputs[1].provider_type == "IOBJ");

    const auto& merged = d.nodes[1].inputs[0];
    CHECK(merged.provider == "J1");
    CHECK(merged.provider_type == "NODE");
    REQUIRE(merged.mappings.size() == 4);
    CHECK(merged.mappings[1].constant == std::optional<std::string>{"JOIN"});
    CHECK(merged.mappings[1].source.empty());
    CHECK(merged.mappings[2].is_null);
    CHECK_FALSE(merged.mappings[1].is_null);
    CHECK(d.fields.size() == 2);
    CHECK(Field(d, "ZSOURCE").description == "Source");
}

TEST_CASE("BwHcpr: a mapping that is not understood is reported", "[adt][bw][hcpr]") {
    const auto d = Joined();
    CHECK(d.nodes[1].inputs[0].mappings[3].extra.at("expression") == "x");
    REQUIRE(d.warnings.size() == 1);
    CHECK(d.warnings[0].find("SomethingNewMapping") != std::string::npos);
}

TEST_CASE("BwHcpr: other prefixes of a newer release", "[adt][bw][hcpr][mediatype]") {
    auto xml = LoadFixture("live_hcpr_ZSDC01.xml");
    xml = std::regex_replace(xml, std::regex("Composite:"), "Newer:");
    xml = std::regex_replace(xml, std::regex("xmlns:Composite="), "xmlns:Newer=");
    xml = std::regex_replace(xml, std::regex("xsi:"), "i:");
    xml = std::regex_replace(xml, std::regex("<viewNode "), "<viewNode brandNew=\"1\" ");
    const auto d = Parse(xml, "ZSDC01");
    REQUIRE(d.nodes.size() == 1);
    CHECK(d.nodes[0].type == "union");
    CHECK(d.nodes[0].properties.at("brandNew") == "1");
    CHECK(d.nodes[0].inputs.size() == 2);
    CHECK(d.fields.size() == 27);
}

TEST_CASE("BwHcpr: another document is refused; an active one without nodes warns",
          "[adt][bw][hcpr]") {
    CHECK(ParseBwCompositeProvider("<other/>", "ZX").IsErr());
    const auto d = Parse("<compositeView/>", "ZX");
    CHECK(d.warnings.size() == 1);
}

TEST_CASE("BwHcprToJson and the text form", "[adt][bw][hcpr][json]") {
    const auto d = Sales();
    const auto j = BwHcprToJson(d);
    CHECK(j.at("name") == "ZSDC01");
    CHECK(j.at("package") == "$TMP");
    CHECK(j.at("settings").at("temporalJoin") == "false");
    CHECK(j.at("default_node") == "U1");
    REQUIRE(j.at("nodes").size() == 1);
    CHECK(j.at("nodes")[0].at("type") == "union");
    CHECK(j.at("nodes")[0].at("inputs")[0].at("provider") == "ZSDR01");
    CHECK(j.at("nodes")[0].at("inputs")[0].at("mappings")[0].at("target") == "0CALDAY");
    CHECK(j.at("nodes")[0].at("elements").size() == 27);
    CHECK(j.at("fields").size() == 27);
    CHECK(j.at("fields")[0].at("name") == "0CALDAY");

    const auto lines = BwHcprLines(d);
    CHECK(std::any_of(lines.begin(), lines.end(), [](const auto& line) {
        return line.first == "U1 (union) input ZSDR01" &&
               line.second.find("ADSO, ") == 0;
    }));
    const auto joined = BwHcprToJson(Joined());
    CHECK(joined.at("nodes")[0].at("joins")[0].at("left_fields")[0] == "ZCUSTOMER");
    CHECK(joined.at("nodes")[1].at("inputs")[0].at("mappings")[1].at("constant") == "JOIN");
    CHECK(joined.at("nodes")[1].at("inputs")[0].at("mappings")[2].at("null") == true);
    CHECK(BwHcprMappingTable(Joined()).rows.back().size() == 4);

    CHECK(BwHcprFieldTable(d).rows.size() == 27);
    CHECK(BwHcprMappingTable(d).rows.size() == 43);
}

TEST_CASE("HCPR: temporal join parts, dimensions and runtime properties are not lost",
          "[adt][bw][hcpr][temporal]") {
    const auto d = Parse(R"(<Composite:compositeView name="ZTEMP"
        xmlns:Composite="http://www.sap.com/bw/modeling/Composite.ecore"
        xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance">
      <temporalFieldObject name="DATEFROM" kind="from"/>
      <temporalJoinProvider><entity>ZADSO.composite#/</entity></temporalJoinProvider>
      <temporalOperand><temporalArgument>KEYDATE</temporalArgument></temporalOperand>
      <dimension name="CUSTOMER_DIM"/>
      <somethingNew flag="1"/>
      <viewNode xsi:type="View:Union" name="U1">
        <input alias="U1.ADSO.1" name="ZADSO">
          <entity>ZADSO.composite#/</entity>
          <partProviderRuntimeProperties readMode="H" hint="x"/>
        </input>
      </viewNode>
    </Composite:compositeView>)",
                         "ZTEMP");

    REQUIRE(d.temporal_field_objects.size() == 1);
    CHECK(d.temporal_field_objects[0].name == "DATEFROM");
    CHECK(d.temporal_operands[0].temporal_argument == "KEYDATE");
    CHECK(d.temporal_join_providers.size() == 1);
    CHECK(d.temporal_operands.size() == 1);
    CHECK(d.dimensions.size() == 1);
    CHECK_FALSE(d.extra.empty());
    REQUIRE(d.nodes.size() == 1);
    REQUIRE(d.nodes[0].inputs.size() == 1);
    REQUIRE(d.nodes[0].inputs[0].runtime_properties);
    CHECK(d.nodes[0].inputs[0].runtime_properties->read_mode == "H");
    CHECK(d.unknown_parts.count > 0);

    const auto j = BwHcprToJson(d);
    CHECK(j.at("temporal_field_objects").size() == 1);
    CHECK(j.at("temporal_join_providers").size() == 1);
    CHECK(j.at("temporal_operands").size() == 1);
    CHECK(j.at("dimensions").size() == 1);
    CHECK(j.contains("extra"));
    CHECK(j.at("nodes")[0].at("inputs")[0].contains("runtime_properties"));
}

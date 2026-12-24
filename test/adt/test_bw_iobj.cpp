#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_iobj.hpp>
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

BwInfoObjectDetail Read(const std::string& name) {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("live_iobj_" + name + ".xml")}));
    auto result = BwReadInfoObjectDetail(mock, name);
    REQUIRE(result.IsOk());
    CHECK(result.Value().warnings.empty());
    return std::move(result).Value();
}

}  // namespace

TEST_CASE("BwReadInfoObjectDetail: requests the active version as IOBJ v2_3_0",
          "[adt][bw][iobj]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("live_iobj_0CURRENCY.xml")}));
    REQUIRE(BwReadInfoObjectDetail(mock, "0CURRENCY").IsOk());
    REQUIRE(mock.GetCallCount() == 1);
    CHECK(mock.GetCalls()[0].path == "/sap/bw/modeling/iobj/0currency/a");
    CHECK(mock.GetCalls()[0].headers.at("Accept") ==
          "application/vnd.sap-bw-modeling.iobj-v2_3_0+xml");
}

TEST_CASE("BwReadInfoObjectDetail: exception aggregation and currency of a key figure",
          "[adt][bw][iobj]") {
    const auto d = Read("0D_FC_PRICE");
    CHECK(d.name == "0D_FC_PRICE");
    CHECK(d.iobj_type == "KYF");
    CHECK(d.subtype == "Keyfigure");
    CHECK(d.data_type == "CURR");
    CHECK(d.precision == 17);
    CHECK(d.scale == 2);
    CHECK(d.field_name == "D_FC_PRICE");
    CHECK(d.data_element == "/BI0/OID_FC_PRICE");
    CHECK(d.info_area == "NODESNOTCONNECTED");
    CHECK(d.changed_by == "BWDEVELOPER");
    CHECK(d.changed_at == "2017-07-13T09:37:15Z");
    CHECK(d.created_at == "2017-07-13T00:00:00Z");
    CHECK(d.description == "Price per Unit of Measure (Analytic Engine - Demo)");
    CHECK(d.short_description == "Price per UM");
    REQUIRE(d.texts.size() == 2);
    CHECK(d.texts[1].language == "E");
    CHECK(d.texts[1].short_text == "Price per UM");
    CHECK(d.texts[1].long_text == "Price per Unit of Measure (Analytic Engine - Demo)");
    CHECK(d.keyfigure_type == "AMO");
    CHECK(d.aggregation == "SUM");
    CHECK(d.exception_aggregation.type == "AV0");
    CHECK(d.exception_aggregation.ref_characteristic == "0CALDAY");
    CHECK(d.unit_iobj == "0CURRENCY");
    CHECK(d.fixed_unit.empty());
    CHECK(d.decimals == 2);
    CHECK(d.inventory_type == "0");
    CHECK(d.inventory == "cumulative");
    CHECK_FALSE(d.stock_coverage.has_value());
    // Attributes without a member of their own are not lost.
    CHECK(d.options.root.keyfigure_semantic == "_");
}

TEST_CASE("BwReadInfoObjectDetail: non-cumulative key figures", "[adt][bw][iobj]") {
    const auto stock = Read("0D_FC_N_STK");
    CHECK(stock.inventory == "noncumulative_inflow_outflow");
    CHECK(stock.inflow == "0D_FC_K_IN");
    CHECK(stock.outflow == "0D_FC_K_OUT");
    CHECK(stock.exception_aggregation.type == "LAS");
    CHECK(stock.exception_aggregation.ref_characteristic.empty());
    CHECK(stock.unit_iobj.empty());

    const auto account = Read("0D_FC_N_ACC");
    CHECK(account.inventory == "noncumulative_value_change");
    CHECK(account.exception_aggregation.type == "AV1");
    CHECK(account.value_change == "0D_FC_K_DLT");
    CHECK(account.inflow.empty());
}

TEST_CASE("BwReadInfoObjectDetail: stock coverage and fixed unit", "[adt][bw][iobj]") {
    const auto d = Read("0D_FC_STCV2");
    CHECK(d.fixed_unit == "MON");
    CHECK(d.exception_aggregation.type == "MIN");
    REQUIRE(d.stock_coverage.has_value());
    CHECK(d.stock_coverage->calculation_type == "B");
    CHECK(d.stock_coverage->periods == 10);
    CHECK(d.stock_coverage->stock_keyfigure == "0D_FC_STKF2");
    CHECK(d.stock_coverage->demand_keyfigure == "0D_FC_CNETS");
    CHECK(d.stock_coverage->time_granularity == "0CALMONTH");
}

TEST_CASE("BwReadInfoObjectDetail: master data, texts, hierarchies and attributes",
          "[adt][bw][iobj]") {
    const auto d = Read("0D_FC_CUST");
    CHECK(d.iobj_type == "CHA");
    CHECK(d.data_type == "CHAR");
    CHECK(d.length == 10);
    CHECK(d.output_length == 10);
    CHECK(d.conversion_routine == "ALPHA");
    CHECK(d.master_data.enabled);
    CHECK(d.master_data.tables.at("masterDataTable") == "/BI0/PD_FC_CUST");
    CHECK(d.text_properties.enabled);
    CHECK(d.text_properties.long_text);
    CHECK_FALSE(d.text_properties.language_dependent);
    CHECK(d.hierarchies.enabled);
    CHECK(d.hierarchies.version_dependent);
    CHECK(d.hierarchies.time_dependency == "TIME_DEPENDENT_STRUCTURE");
    CHECK(d.hierarchies.intervals);
    CHECK(d.hierarchies.reverse_sign);
    CHECK(d.master_data_access == "GEN");
    REQUIRE(d.attributes.size() == 2);
    CHECK(d.attributes[0].name == "0D_FC_INDUS");
    CHECK(d.attributes[0].type == "NAV");
    CHECK(d.attributes[0].time_dependent);
    CHECK(d.attributes[0].nav_name == "0D_FC_CUST__0D_FC_INDUS");
    CHECK(d.attributes[0].order == 1);
    CHECK_FALSE(d.attributes[1].time_dependent);
    CHECK(d.compounding.empty());
}

TEST_CASE("BwReadInfoObjectDetail: time and unit characteristics", "[adt][bw][iobj]") {
    const auto month = Read("0CALMONTH");
    CHECK(month.iobj_type == "TIM");
    CHECK(month.subtype == "TimeCharacteristic");
    CHECK(month.text_properties.language_dependent);
    CHECK(month.text_properties.medium_text);
    REQUIRE(month.attributes.size() == 6);
    CHECK(month.attributes[0].type == "DIS");
    CHECK(Read("0CURRENCY").iobj_type == "UNI");
    for (const char* name : {"0D_FC_NETSA", "0D_NW_NETV", "0TCTQUCOUNT"}) {
        CHECK(Read(name).iobj_type == "KYF");
    }
}

TEST_CASE("BwReadInfoObjectDetail: compoundParent of a compounded characteristic",
          "[adt][bw][iobj]") {
    CHECK(Read("0D_FC_DAREA").compounding == std::vector<std::string>{"0D_FC_DREG"});
    CHECK(Read("0D_FC_DREG").compounding.empty());
}

// Spelled as in docs/bw-protocol-spec.md 21.3; A4H sends compoundParent (above).
TEST_CASE("BwReadInfoObjectDetail: compounding and reference InfoObject", "[adt][bw][iobj]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {},
         "<iobj:infoObject xmlns:iobj=\"x\" name=\"ZC\" baseInfoObjectName=\"ZREF\">"
         "<infoObjectType>CHA</infoObjectType>"
         "<compoundInfoObject name=\"0D_FC_DREG\"/>"
         "<compoundInfoObjects>#///0COMPCODE</compoundInfoObjects>"
         "</iobj:infoObject>"}));
    auto result = BwReadInfoObjectDetail(mock, "ZC");
    REQUIRE(result.IsOk());
    CHECK(result.Value().compounding == std::vector<std::string>{"0D_FC_DREG", "0COMPCODE"});
    CHECK(result.Value().reference_iobj == "ZREF");
}

TEST_CASE("BwReadInfoObjectDetail: other prefixes and unknown additions of a newer release",
          "[adt][bw][iobj][mediatype]") {
    auto xml = LoadFixture("live_iobj_0D_FC_CUST.xml");
    xml = std::regex_replace(xml, std::regex("iobj:"), "newer:");
    xml = std::regex_replace(xml, std::regex("xmlns:iobj="), "xmlns:newer=");
    xml = std::regex_replace(xml, std::regex("xsi:"), "i:");
    xml = std::regex_replace(xml, std::regex("xmlns:xsi="), "xmlns:i=");
    xml = std::regex_replace(xml, std::regex(" fieldName="), " releasedIn=\"2023\" fieldName=");
    xml = std::regex_replace(xml, std::regex("<length>10</length>"),
                             "<somethingNew a=\"1\"/><length>10</length>");
    xml = std::regex_replace(xml, std::regex("f4HelpOrder=\"1\""),
                             "f4HelpOrder=\"1\" newFlag=\"X\"");
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto result = BwReadInfoObjectDetail(mock, "0D_FC_CUST");
    REQUIRE(result.IsOk());
    const auto& d = result.Value();
    const auto original = Read("0D_FC_CUST");
    CHECK(d.subtype == original.subtype);
    CHECK(d.length == original.length);
    CHECK(d.attributes.size() == original.attributes.size());
    CHECK(d.hierarchies.enabled);
    CHECK(d.extra.at("releasedIn") == "2023");
    CHECK(d.attributes[0].extra.at("newFlag") == "X");
}

TEST_CASE("BwReadInfoObjectDetail: an answer of another type is an error", "[adt][bw][iobj]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<html/>"}));
    CHECK(BwReadInfoObjectDetail(mock, "Z").IsErr());
}

TEST_CASE("BwReadInfoObjectDetail: the class that reads the master data", "[adt][bw][iobj]") {
    const auto d = Read("0CALMONTH");
    CHECK(d.master_data_access == "FIX");
    CHECK(d.master_data_read_class == "CL_RSMD_RS_0CALMONTH");
    const auto j = BwInfoObjectToJson(d);
    CHECK(j.value("master_data_read_class", "") == "CL_RSMD_RS_0CALMONTH");
    const auto lines = BwInfoObjectLines(d);
    CHECK(std::any_of(lines.begin(), lines.end(), [](const auto& line) {
        return line.second == "CL_RSMD_RS_0CALMONTH";
    }));
}

TEST_CASE("BwReadInfoObjectDetail: elements without a member are kept", "[adt][bw][iobj]") {
    const auto d = Read("0CALMONTH");
    REQUIRE(d.options.query_filter_value);
    CHECK(d.options.query_filter_value->for_query_execution == "Q");
    // One element per mapped source field: all of them, not only the first.
    REQUIRE(d.options.hana_attribute_mapping.size() == 9);
    CHECK(d.options.hana_attribute_mapping[2].source_field.at(0).name == "0CALMONTH2");
    CHECK(d.options.hana_attribute_mapping[8].type == "03");
    CHECK(d.extra.at("displayProperties.bexDescription") == "0");
    CHECK(d.extra.at("hierarchyProperties.hierarchyCharacteristic@name") == "0CALMONTH");
    // Links, and the names of generated tables, say nothing about the behaviour.
    for (const auto& [key, value] : d.extra) {
        INFO(key);
        CHECK(key.find("sidTable") == std::string::npos);
        CHECK(key.find("numberRangeObject") == std::string::npos);
        CHECK(key.find("Table@") == std::string::npos);
        CHECK(key.find("link") == std::string::npos);
    }
}

// 1CUDIM and other meta InfoObjects are generated on each read: SAP puts the
// time of the request there, and no user.
TEST_CASE("ParseBwInfoObject: change stamps without a user are not kept", "[adt][bw][iobj]") {
    const auto read = [](const std::string& users) {
        auto d = ParseBwInfoObject(
            "<infoObject><tlogoProperties " + users +
                " createdAt=\"2026-12-24T00:00:00Z\" changedAt=\"2026-12-24T09:48:37Z\"/>"
                "</infoObject>",
            "1CUDIM");
        REQUIRE(d.IsOk());
        return std::move(d).Value();
    };
    CHECK(read("").changed_at == "");
    CHECK(read("").created_at == "");
    CHECK(read("changedBy=\"SAP\"").changed_at == "2026-12-24T09:48:37Z");
    CHECK(read("createdBy=\"SAP\"").created_at == "2026-12-24T00:00:00Z");
}

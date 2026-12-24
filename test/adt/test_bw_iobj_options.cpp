#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_iobj.hpp>
#include <erpl_adt/adt/bw_json.hpp>

#include <string>

using namespace erpl_adt;
using nlohmann::json;

namespace {

std::string Lines(const BwInfoObjectDetail& d) {
    std::string text;
    for (const auto& [label, value] : BwInfoObjectLines(d)) text += label + ": " + value + "\n";
    return text;
}

bool Says(const BwInfoObjectDetail& d, const std::string& line) {
    return Lines(d).find(line + "\n") != std::string::npos;
}

BwInfoObjectDetail ParseIobj(const std::string& attributes, const std::string& children) {
    const auto xml =
        "<iobj:infoObject xmlns:iobj=\"http://www.sap.com/bw/modeling/BwIobj.ecore\" "
        "xmlns:adtcore=\"http://www.sap.com/adt/core\" "
        "xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" "
        "xsi:type=\"iobj:Characteristic\" " +
        attributes + "><infoObjectType>CHA</infoObjectType><dataType>CHAR</dataType>" + children +
        "</iobj:infoObject>";
    auto d = ParseBwInfoObject(xml, "ZCH");
    REQUIRE(d.IsOk());
    return std::move(d).Value();
}

}  // namespace

TEST_CASE("ParseBwInfoObject: root options are typed", "[adt][bw][iobj]") {
    const auto d = ParseIobj(
        R"(name="ZCH" attributeOnly="true" withLowerCaseLetters="false" applicationComponent="BW"
           authorizationField="ZAUTH" transferRoutineCodeId="ID1" withTransferRoutine="true"
           enhancedMasterDataUpdate="1")",
        R"(<constant>X</constant><authorizationRelevant>true</authorizationRelevant>
           <highCardinality>false</highCardinality>
           <dataElement name="/BI0/OIX" status="A" uri="/u"/>
           <referencedInfoObject name="ZREF" infoObjectType="CHA" shortDescription="Ref"/>
           <ralDomainBusinessArea domain="D1" businessArea="B1"/>
           <tlogoProperties adtcore:responsible="DEV" adtcore:createdBy="DEV"
               adtcore:changedBy="DEV" adtcore:masterLanguage="EN">
             <adtcore:packageRef adtcore:name="ZPKG" adtcore:uri="/p"/>
             <infoArea>ZAREA</infoArea><objectStatus>active</objectStatus>
           </tlogoProperties>)");
    const auto j = BwInfoObjectToJson(d);
    CHECK(j.at("document_name") == "ZCH");
    CHECK(j.at("attribute_only") == true);
    CHECK(j.at("with_lower_case_letters") == false);
    CHECK(j.at("application_component") == "BW");
    CHECK(j.at("authorization_field") == "ZAUTH");
    CHECK(j.at("with_transfer_routine") == true);
    CHECK(j.at("enhanced_master_data_update") == "1");
    CHECK(j.at("constant") == "X");
    CHECK(j.at("authorization_relevant") == true);
    CHECK(j.at("high_cardinality") == false);
    CHECK(j.at("data_element_status") == "A");
    CHECK(j.at("referenced_info_object").at("name") == "ZREF");
    CHECK(j.at("ral_domain_business_area").at("business_area") == "B1");
    CHECK(j.at("tlogo_properties").at("responsible") == "DEV");
    CHECK(j.at("tlogo_properties").at("package_ref").at("name") == "ZPKG");
    CHECK(j.at("tlogo_properties").at("object_status") == "active");
}

TEST_CASE("BwInfoObjectLines: the important root options", "[adt][bw][iobj]") {
    const auto d = ParseIobj(
        R"(applicationComponent="BW" withLowerCaseLetters="true" transferRoutineCodeId="ID1"
           withTransferRoutine="true")",
        R"(<authorizationRelevant>true</authorizationRelevant>)");
    CHECK(Says(d, "Application Component: BW"));
    CHECK(Says(d, "Lower Case Letters: yes"));
    CHECK(Says(d, "Authorization Relevant: yes"));
    CHECK(Says(d, "Transfer Routine: ID1"));
}

TEST_CASE("ParseBwInfoObject: text and master data properties", "[adt][bw][iobj]") {
    const auto d = ParseIobj("", R"(
        <masterDataProperties withMasterData="true">
          <withXXLAttributes>true</withXXLAttributes>
          <masterDataTable name="/BI0/PCH" status="A" uri="/t"/>
        </masterDataProperties>
        <textProperties withTexts="true" inputable="false" longTextXLAvailable="true">
          <textTable name="/BI0/TCH"/>
        </textProperties>
        <sidTable name="/BI0/SCH" status="A"/>)");
    const auto j = BwInfoObjectToJson(d);
    CHECK(j.at("master_data").at("with_xxl_attributes") == true);
    CHECK(j.at("master_data").at("master_data_table").at("name") == "/BI0/PCH");
    CHECK(j.at("master_data").at("master_data_table").at("status") == "A");
    CHECK(j.at("text_properties").at("long_text_xl") == true);
    CHECK(j.at("text_properties").at("inputable") == false);
    CHECK(j.at("text_properties").at("text_table").at("name") == "/BI0/TCH");
    CHECK(j.at("sid_table").at("name") == "/BI0/SCH");
    CHECK(Says(d, "Master Data Table: /BI0/PCH"));
    CHECK(Says(d, "Text Table: /BI0/TCH"));
    CHECK(Says(d, "SID Table: /BI0/SCH"));
}

TEST_CASE("ParseBwInfoObject: hierarchy and master data access options", "[adt][bw][iobj]") {
    const auto d = ParseIobj("", R"(
        <hierarchyProperties withHierarchies="true" hierarchyClass="ZCL_H" biaStatus="X"
            temporalHierarchyJoin="true">
          <hierarchyCharacteristic name="0CALMONTH"/>
          <hierarchyClassParameter name="P" value="1"/>
          <hierarchyTable name="/BI0/HCH"/>
        </hierarchyProperties>
        <masterDataAccess type="GEN" sapHanaView="v" sapHanaPackage="p">
          <readClassParameter name="K" value="V"/>
        </masterDataAccess>
        <masterDataRoutine programName="ZPROG" id="R1"/>)");
    const auto j = BwInfoObjectToJson(d);
    CHECK(j.at("hierarchies").at("hierarchy_class") == "ZCL_H");
    CHECK(j.at("hierarchies").at("temporal_hierarchy_join") == true);
    CHECK(j.at("hierarchies").at("hierarchy_characteristic").at(0).at("name") == "0CALMONTH");
    CHECK(j.at("hierarchies").at("hierarchy_class_parameter").at(0).at("value") == "1");
    CHECK(j.at("hierarchies").at("hierarchy_table").at("name") == "/BI0/HCH");
    CHECK(j.at("master_data_access_properties").at("sap_hana_view") == "v");
    CHECK(j.at("master_data_access_properties").at("read_class_parameter").at(0).at("name") ==
          "K");
    CHECK(j.at("master_data_routine").at("program_name") == "ZPROG");
    CHECK(Says(d, "Hierarchy Class: ZCL_H"));
    CHECK(Says(d, "Master Data Routine: ZPROG"));
}

TEST_CASE("ParseBwInfoObject: attribute options and parents", "[adt][bw][iobj]") {
    const auto d = ParseIobj("", R"(
        <attributeN xsi:type="iobj:Attribute" name="0A" type="NAV" displayInQuery="true"
            length="3" dataType="CHAR" partOfIndex="false">
          <compoundParent name="0P" length="4"/>
          <navigationParent name="0N"><referencedCharacteristic name="0R"/></navigationParent>
        </attributeN>
        <navigationParent name="0NAVP" infoObjectType="CHA"/>)");
    const auto j = BwInfoObjectToJson(d);
    const auto& a = j.at("attributes").at(0);
    CHECK(a.at("name") == "0A");
    CHECK(a.at("type") == "NAV");
    CHECK(a.at("display_in_query") == true);
    CHECK(a.at("part_of_index") == false);
    CHECK(a.at("length") == 3);
    CHECK(a.at("data_type") == "CHAR");
    CHECK(a.at("compound_parent").at(0).at("name") == "0P");
    CHECK(a.at("navigation_parent").at(0).at("referenced_characteristic").at(0).at("name") ==
          "0R");
    CHECK(j.at("navigation_parent").at(0).at("name") == "0NAVP");
}

TEST_CASE("ParseBwInfoObject: provider and query options", "[adt][bw][iobj]") {
    const auto d = ParseIobj("", R"(
        <runtimeProperties readMode="H" cacheMode="1" cacheDelay="5" generationLog="true"/>
        <queryFilterValue forQueryDefinition="M" forQueryExecution="Q"/>
        <bexMap geographicalType="1">
          <geographicalAttribute xsi:type="iobj:Attribute" name="0LAT"/>
          <geoTable name="/BI0/GEO"/>
        </bexMap>
        <hanaAttributeMapping type="01"><targetField>TF</targetField>
          <sourceField name="0SRC"/></hanaAttributeMapping>
        <elimination eliminationMode="OR"><eliminationEntry>
          <eliminationCharacteristic name="0E"/></eliminationEntry></elimination>
        <infoProviderNavigationAttribute navigationAttributeName="N__A">
          <characteristic name="0C"/><attribute name="0AT"/>
        </infoProviderNavigationAttribute>
        <externalSAPHANAView package="pk"><masterDataView enabled="true" id="v1"/>
        </externalSAPHANAView>)");
    const auto j = BwInfoObjectToJson(d);
    CHECK(j.at("runtime_properties").at("read_mode") == "H");
    CHECK(j.at("runtime_properties").at("cache_delay") == 5);
    CHECK(j.at("runtime_properties").at("generation_log") == true);
    CHECK(j.at("query_filter_value").at("for_query_execution") == "Q");
    CHECK(j.at("bex_map").at("geographical_attribute").at(0).at("kind") == "Attribute");
    CHECK(j.at("bex_map").at("geo_table").at("name") == "/BI0/GEO");
    CHECK(j.at("hana_attribute_mapping").at(0).at("source_field").at(0).at("name") == "0SRC");
    CHECK(j.at("elimination").at("elimination_entry").at(0).at("elimination_characteristic")
              .at("name") == "0E");
    CHECK(j.at("info_provider_navigation_attribute").at("attribute").at(0).at("name") == "0AT");
    CHECK(j.at("external_sap_hana_view").at("master_data_view").at("enabled") == true);
    CHECK(Says(d, "Query Read Mode: H"));
    CHECK(Says(d, "Cache Mode: 1"));
    CHECK(Says(d, "Elimination: OR"));
    CHECK(Says(d, "HANA View Package: pk"));
}

TEST_CASE("ParseBwInfoObject: key figure, unit and XXL options", "[adt][bw][iobj]") {
    const auto d = ParseIobj("", R"(
        <highPrecision>true</highPrecision><semantics>DEC</semantics>
        <unitCurrencyInfoObjectRef name="0CUR"/>
        <baseUnitOfMeasure name="0UNIT"/>
        <xxlAttribute name="0X" mimeType="text/plain"/>
        <numberRangeObject id="NR1" type="BIM"/>
        <displayProperties><displayType>1</displayType><decimalPlaces>2</decimalPlaces>
        </displayProperties>
        <anonymizationRule name="R" ruleType="FORMULA"/>
        <inventoryContext><inFlow>F</inFlow><inFlowRef name="0IN"/></inventoryContext>
        <stockCoverageProperties periods="3"/>
        <unknownThing a="1"/>)");
    const auto j = BwInfoObjectToJson(d);
    CHECK(j.at("high_precision") == true);
    CHECK(j.at("semantics") == "DEC");
    CHECK(j.at("unit_currency_info_object_ref").at("name") == "0CUR");
    CHECK(j.at("base_unit_of_measure").at("name") == "0UNIT");
    CHECK(j.at("xxl_attribute").at(0).at("mime_type") == "text/plain");
    CHECK(j.at("number_range_object").at(0).at("id") == "NR1");
    CHECK(j.at("display_properties").at("decimal_places") == 2);
    CHECK(j.at("anonymization_rule").at(0).at("rule_type") == "FORMULA");
    CHECK(j.at("inventory_context").at("in_flow_ref").at("name") == "0IN");
    CHECK(j.at("stock_coverage_properties").at("periods") == 3);
    // Known means typed: only what the schema does not know is left in `extra`.
    CHECK(j.at("extra").size() == 1);
    CHECK(j.at("extra").count("unknownThing@a") == 1);
    CHECK(Says(d, "Display Type: 1"));
    CHECK(Says(d, "XXL Attributes: 0X"));
    CHECK(Says(d, "Anonymization: R (FORMULA)"));
}

#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_json.hpp>
#include <erpl_adt/adt/bw_query.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <fstream>
#include <sstream>
#include <string>

// The typed main component and subcomponents of the query element documents
// (docs/bw-rich-metadata-concept.md §8.4).

using namespace erpl_adt;
using namespace erpl_adt::testing;
using nlohmann::json;

namespace {

std::string Fixture(const std::string& name) {
    const std::string this_file = __FILE__;
    std::ifstream in(this_file.substr(0, this_file.find_last_of("/\\")) + "/../testdata/bw/" + name,
                     std::ios::binary);
    REQUIRE(in.good());
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

BwQueryComponentDetail ReadComponent(const std::string& type, const std::string& xml) {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto result = BwReadQueryComponent(mock, type, "Z");
    REQUIRE(result.IsOk());
    return std::move(result).Value();
}

std::string Document(const std::string& main) {
    return "<Qry:queryResource xmlns:Qry=\"http://www.sap.com/bw/Query.ecore\" "
           "xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">"
           "<Qry:schemaVersion>1.0</Qry:schemaVersion>" +
           main + "</Qry:queryResource>";
}

std::string Lines(const BwQueryComponentDetail& d) {
    std::string text;
    for (const auto& [label, value] : BwQueryLines(d)) text += label + ": " + value + "\n";
    return text;
}

}  // namespace

TEST_CASE("BwQuery: the component header is typed", "[adt][bw][query]") {
    const auto d = ReadComponent("QUERY", Document(
        "<Qry:mainComponent xsi:type=\"Qry:Query\" technicalName=\"ZQ\" reusable=\"true\" "
        "componentVersion=\"12\" genUniID=\"007\" providerName=\"ZCP\">"
        "<Qry:zeroSuppression rows=\"true\" columns=\"false\" mode=\"allRows\"/>"
        "<Qry:entityProperties><Qry:infoArea>ZAREA</Qry:infoArea></Qry:entityProperties>"
        "</Qry:mainComponent>"));
    const auto j = BwQueryComponentToJson(d);
    CHECK(j.at("schema_version") == "1.0");
    const auto& main = j.at("main_component");
    CHECK(main.at("kind") == "Query");
    CHECK(main.at("reusable") == true);
    CHECK(main.at("component_version") == 12);
    CHECK(main.at("gen_uni_id") == "007");
    CHECK(main.at("zero_suppression") ==
          json({{"rows", true}, {"columns", false}, {"mode", "allRows"}}));
    CHECK(main.at("entity_properties").at("info_area") == "ZAREA");
    CHECK_FALSE(j.contains("unknown_parts"));
    CHECK(Lines(d).find("Zero Suppression: allRows") != std::string::npos);
}

TEST_CASE("BwQuery: captured documents stay completely understood", "[adt][bw][query]") {
    for (const auto* file :
         {"bw_object_query.xml", "live_query_0D_FC_NW_C01_Q0007.xml",
          "live_query_0D_FC_AE_CONDITION_Q0002.xml", "live_query_0D_FC_AE_VAR_Q01.xml",
          "live_query_0TCT_MC01_Q0201_trimmed.xml"}) {
        INFO(file);
        const auto d = ReadComponent("QUERY", Fixture(file));
        CHECK(d.unknown_parts.count == 0);
        // The older <query:query> shape has no main component.
        if (std::string(file) != "bw_object_query.xml") {
            CHECK(BwQueryComponentToJson(d).at("main_component").is_object());
        }
    }
}

TEST_CASE("BwQuery: the dimensions of the axes are typed", "[adt][bw][query]") {
    const auto d = ReadComponent("QUERY", Document(
        "<Qry:mainComponent xsi:type=\"Qry:Query\" technicalName=\"ZQ\">"
        "<Qry:rows xsi:type=\"Qry:Dimension\" infoObjectName=\"0CALDAY\" skip=\"2\"/>"
        "<Qry:columns xsi:type=\"Qry:CustomDimension\" technicalName=\"ZSTRUC\"/>"
        "<Qry:free xsi:type=\"Qry:Dimension\" infoObjectName=\"0MATERIAL\"/>"
        "<Qry:free xsi:type=\"Qry:Dimension\" infoObjectName=\"0PLANT\"/>"
        "</Qry:mainComponent>"));
    const auto main = BwQueryComponentToJson(d).at("main_component");
    REQUIRE(main.at("rows").is_array());
    CHECK(main.at("rows")[0].at("info_object_name") == "0CALDAY");
    CHECK(main.at("rows")[0].at("skip") == 2);
    CHECK(main.at("columns")[0].at("kind") == "CustomDimension");
    const auto text = Lines(d);
    CHECK(text.find("Rows: 0CALDAY\n") != std::string::npos);
    CHECK(text.find("Columns: ZSTRUC\n") != std::string::npos);
    CHECK(text.find("Free Characteristics: 0MATERIAL, 0PLANT\n") != std::string::npos);
}

TEST_CASE("BwQuery: members keep their formula, calculation and conversion", "[adt][bw][query]") {
    const auto d = ReadComponent("STRUCTURE", Document(
        "<Qry:mainComponent xsi:type=\"Qry:CustomDimension\" technicalName=\"ZS\">"
        "<Qry:members xsi:type=\"Qry:MemberFormula\" id=\"M1\">"
        "<Qry:formulaDefinition><Qry:formulaToken xsi:type=\"Qry:FormulaInfixOperator\" code=\"/\">"
        "<Qry:childToken xsi:type=\"Qry:FormulaIObjectOperand\" infoObject=\"0A\"/>"
        "<Qry:childToken xsi:type=\"Qry:FormulaConstant\" value=\"100\"/>"
        "</Qry:formulaToken></Qry:formulaDefinition>"
        "<Qry:calculation default=\"false\"><Qry:applyToResult>true</Qry:applyToResult>"
        "</Qry:calculation></Qry:members></Qry:mainComponent>"));
    const auto member = BwQueryComponentToJson(d).at("main_component").at("members").at(0);
    CHECK(member.at("kind") == "MemberFormula");
    const auto& token = member.at("formula_definition").at("formula_token");
    CHECK(token.at("code") == "/");
    REQUIRE(token.at("child_token").size() == 2);
    CHECK(token.at("child_token")[0].at("info_object") == "0A");
    CHECK(member.at("calculation").at("default") == false);
    CHECK(member.at("calculation").at("apply_to_result") == true);
}

TEST_CASE("BwQuery: cells, conditions and exceptions are typed", "[adt][bw][query]") {
    const auto d = ReadComponent("QUERY", Document(
        "<Qry:mainComponent xsi:type=\"Qry:Query\" technicalName=\"ZQ\">"
        "<Qry:gridCells xsi:type=\"Qry:FormulaCell\" id=\"C1\"/>"
        "<Qry:conditions id=\"K1\" active=\"true\"><Qry:description value=\"Top five\"/>"
        "</Qry:conditions>"
        "<Qry:exceptions id=\"E1\" active=\"false\" evaluateBeforeListCalc=\"true\">"
        "<Qry:description value=\"Low stock\"/></Qry:exceptions>"
        "</Qry:mainComponent>"));
    const auto main = BwQueryComponentToJson(d).at("main_component");
    CHECK(main.at("grid_cells").at(0).at("kind") == "FormulaCell");
    CHECK(main.at("conditions").at(0).at("active") == true);
    CHECK(main.at("exceptions").at(0).at("evaluate_before_list_calc") == true);
    const auto text = Lines(d);
    CHECK(text.find("Conditions: Top five\n") != std::string::npos);
    CHECK(text.find("Exceptions: Low stock (inactive)\n") != std::string::npos);
}

TEST_CASE("BwQuery: variables of a query are typed", "[adt][bw][query]") {
    const auto d = ReadComponent("QUERY", Document(
        "<Qry:subComponents xsi:type=\"Qry:Variable\" technicalName=\"ZVAR\" inputLength=\"4\">"
        "<Qry:procType>Manual</Qry:procType><Qry:inputType>Optional</Qry:inputType>"
        "</Qry:subComponents>"
        "<Qry:mainComponent xsi:type=\"Qry:Query\" technicalName=\"ZQ\"/>"));
    const auto j = BwQueryComponentToJson(d);
    REQUIRE(j.at("sub_components").size() == 1);
    CHECK(j.at("sub_components")[0].at("kind") == "Variable");
    CHECK(j.at("sub_components")[0].at("input_length") == 4);
    CHECK(j.at("sub_components")[0].at("proc_type") == "Manual");
    CHECK(Lines(d).find("Variables: ZVAR (Manual, Optional)\n") != std::string::npos);
}

TEST_CASE("BwQuery: the definition of a variable is typed", "[adt][bw][query]") {
    const auto d = ReadComponent("VARIABLE", Document(
        "<Qry:mainComponent xsi:type=\"Qry:VariableBRFplus\" technicalName=\"ZV\" "
        "infoObject=\"0CALDAY\"><Qry:procType>BRFplus</Qry:procType>"
        "<Qry:represents>SingleValue</Qry:represents>"
        "<Qry:brfPlusFunction name=\"ZFUNC\" id=\"F1\"/></Qry:mainComponent>"));
    const auto main = BwQueryComponentToJson(d).at("main_component");
    CHECK(main.at("brf_plus_function").at("name") == "ZFUNC");
    const auto text = Lines(d);
    CHECK(text.find("Characteristic: 0CALDAY\n") != std::string::npos);
    CHECK(text.find("Processing Type: BRFplus\n") != std::string::npos);
    CHECK(text.find("Represents: SingleValue\n") != std::string::npos);
    CHECK(text.find("BRFplus Function: ZFUNC\n") != std::string::npos);
}

TEST_CASE("BwQuery: filters and structures are typed", "[adt][bw][query]") {
    const auto d = ReadComponent("FILTER", Document(
        "<Qry:mainComponent xsi:type=\"Qry:Filter\" technicalName=\"ZF\">"
        "<Qry:selections xsi:type=\"Qry:FilterSelection\" infoObject=\"0PLANT\">"
        "<Qry:tokens xsi:type=\"Qry:SelectionRange\" exclude=\"true\" operator=\"Equal\">"
        "<Qry:fromValue><Qry:value>1000</Qry:value></Qry:fromValue></Qry:tokens>"
        "</Qry:selections></Qry:mainComponent>"));
    const auto selection = BwQueryComponentToJson(d).at("main_component").at("selections").at(0);
    CHECK(selection.at("tokens").at(0).at("exclude") == true);
    CHECK(selection.at("tokens").at(0).at("from_value").at("value") == "1000");
    CHECK(Lines(d).find("Filter Characteristics: 0PLANT\n") != std::string::npos);

    const auto s = ReadComponent("STRUCTURE", Document(
        "<Qry:mainComponent xsi:type=\"Qry:CustomDimension\" technicalName=\"ZS\">"
        "<Qry:visibility>Standard</Qry:visibility></Qry:mainComponent>"));
    CHECK(BwQueryComponentToJson(s).at("main_component").at("visibility") == "Standard");
}

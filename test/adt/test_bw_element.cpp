#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_json.hpp>
#include <erpl_adt/adt/bw_lineage.hpp>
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

BwInfoProviderDetail Cube(const std::string& xml) {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto result = BwReadInfoProviderDetail(mock, "0D_FC_C01");
    REQUIRE(result.IsOk());
    return std::move(result).Value();
}

BwAdsoDetail Adso(const std::string& xml) {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto result = BwReadAdsoDetail(mock, "ZT133E1");
    REQUIRE(result.IsOk());
    return std::move(result).Value();
}

template <typename Detail>
const BwElementDetail& Element(const Detail& detail, const char* name) {
    for (const auto& field : detail.fields) {
        if (field.name == name) return field.element;
    }
    FAIL("no field " << name);
    return detail.fields.front().element;
}

}  // namespace

TEST_CASE("BwElement: roles, keys and aggregation of a cube", "[adt][bw][element]") {
    const auto cube = Cube(LoadFixture("bw_object_infoprov_cube.xml"));
    CHECK(std::count_if(cube.fields.begin(), cube.fields.end(),
                        [](const auto& f) { return f.key && f.element.is_key; }) == 15);
    CHECK(Element(cube, "0D_FC_NETSA").role == "key_figure");
    CHECK(Element(cube, "0D_FC_NETSA").aggregation == "SUM");
    CHECK_FALSE(Element(cube, "0D_FC_NETSA").is_key);
    CHECK(Element(cube, "0CALMONTH").role == "time_characteristic");
    CHECK(Element(cube, "0CURRENCY").role == "unit");
    CHECK(Element(cube, "0D_FC_CUST").role == "characteristic");
    CHECK(Element(cube, "0REQUID").role == "technical");
    // SAP's "MTA" is a meta characteristic of the provider, no attribute.
    CHECK(Element(cube, "1CUDIM").role == "technical");
    // "X__Y" is the navigation attribute Y of X, whatever its objectType says.
    CHECK(Element(cube, "0D_FC_CUST__0D_FC_COUN").role == "navigation_attribute");
}

TEST_CASE("BwElement: units, compounding, navigation attributes and types",
          "[adt][bw][element]") {
    const auto cube = Cube(LoadFixture("bw_object_infoprov_cube.xml"));
    const auto& amount = Element(cube, "0D_FC_NETSA");
    CHECK(amount.unit_element == "0CURRENCY");
    CHECK(amount.data_type == "CURR");
    CHECK(amount.precision == 17);
    CHECK(amount.scale == 2);
    CHECK(amount.decimals == 2);

    const auto& month = Element(cube, "0CALMONTH");
    CHECK(month.fixed_unit == "MON");
    CHECK(month.conversion_routine == "PERI6");
    CHECK(month.dimension == "0D_FC_C01T\xC2\xA7");

    CHECK(Element(cube, "0D_FC_DAREA").compounding == std::vector<std::string>{"0D_FC_DREG"});

    const auto& customer = Element(cube, "0D_FC_CUST");
    CHECK(customer.time_dependent);
    CHECK(customer.info_object == "0D_FC_CUST");
    REQUIRE(customer.nav_attributes.size() == 2);
    CHECK(customer.nav_attributes[0].info_object == "0D_FC_COUN");
    CHECK(customer.nav_attributes[0].alias == "0D_FC_CUST__0D_FC_COUN");
    CHECK(customer.nav_attributes[0].display == "0");

    CHECK(Element(cube, "0D_FC_SEMP").base_iobj == "0D_FC_PERS");

    const auto field = std::find_if(cube.fields.begin(), cube.fields.end(),
                                    [](const auto& f) { return f.name == "0D_FC_NETSA"; });
    REQUIRE(field != cube.fields.end());
    CHECK(field->precision == 17);
    CHECK(field->decimals == 2);
    CHECK(field->length == 17);
    CHECK(cube.properties.at("withColumnView") == "true");
}

TEST_CASE("BwElement: ADSO fields, including plain fields without InfoObject",
          "[adt][bw][element][adso]") {
    const auto adso = Adso(LoadFixture("live_adso_ZT133E1.xml"));
    const auto& day = Element(adso, "0CALDAY");
    CHECK(day.role == "time_characteristic");
    // nonCumulative means something for key figures only; elsewhere it stays raw.
    CHECK_FALSE(day.non_cumulative);
    CHECK(day.consumption_view_properties->non_cumulative == true);
    CHECK(day.is_key);
    CHECK(day.base_iobj == "0DATE");
    CHECK(day.dimension == "GROUP1");
    CHECK(day.sid_determination_mode == "S");
    CHECK(Element(adso, "DOCNO").role == "characteristic");
    CHECK(Element(adso, "DOCNO").is_key);
    CHECK(Element(adso, "DOCNO").aggregation == "NONE");
    CHECK(Element(adso, "QTY").role == "key_figure");
    CHECK(Element(adso, "QTY").aggregation == "SUM");
    CHECK(Element(adso, "QTY").scale == 3);
}

TEST_CASE("BwElement: a non-cumulative key figure is marked", "[adt][bw][element]") {
    auto xml = LoadFixture("live_adso_ZT133E1.xml");
    // Two steps: a Windows checkout ends the lines of the fixture with CRLF.
    const auto label = xml.find("<descriptions label=\"Quantity pieces\"/>");
    REQUIRE(label != std::string::npos);
    const std::string end = "</localProperties>";
    const auto at = xml.find(end, label);
    REQUIRE(at != std::string::npos);
    xml.insert(at + end.size(), "<consumptionViewProperties nonCumulative=\"true\"/>");
    const auto adso = Adso(xml);
    CHECK(Element(adso, "QTY").non_cumulative);
    CHECK(Element(adso, "QTY").extra.count("nonCumulative") == 0);
}

TEST_CASE("BwReadAdsoDetail: settings and model type", "[adt][bw][element][adso]") {
    const auto xml = LoadFixture("live_adso_ZT133E1.xml");
    const auto standard = Adso(xml);
    CHECK(standard.settings.at("activateData") == "true");
    CHECK(standard.settings.at("writeChangelog") == "true");
    CHECK(standard.settings.at("isNcum") == "false");
    CHECK(standard.settings.count("xmlns:adso") == 0);
    CHECK(standard.model_type == "standard");

    const auto with = [&xml](const std::string& from, const std::string& to) {
        auto changed = xml;
        const auto at = changed.find(from);
        REQUIRE(at != std::string::npos);
        changed.replace(at, from.size(), to);
        return Adso(changed).model_type;
    };
    CHECK(with("directUpdate=\"false\"", "directUpdate=\"true\"") == "direct_update");
    CHECK(with("cubeDeltaOnly=\"false\"", "cubeDeltaOnly=\"true\"") == "data_mart");
    CHECK(with("activateData=\"true\"", "activateData=\"false\"") == "staging");
    CHECK(with("writeChangelog=\"true\"", "writeChangelog=\"false\"").empty());
}

TEST_CASE("BwElement: other prefixes and unknown additions of a newer release",
          "[adt][bw][element][mediatype]") {
    auto xml = LoadFixture("live_adso_ZT133E1.xml");
    xml = std::regex_replace(xml, std::regex("xsi:"), "i:");
    xml = std::regex_replace(xml, std::regex("xmlns:xsi="), "xmlns:i=");
    xml = std::regex_replace(xml, std::regex("<element "), "<adso:element newFlag=\"1\" ");
    xml = std::regex_replace(xml, std::regex("</element>"),
                             "<addedIn2023 x=\"y\"/></adso:element>");
    xml = std::regex_replace(xml, std::regex("keyElement>"), "adso:keyElement>");
    xml = std::regex_replace(xml, std::regex("<adso:keyElement>(.*)</adso:keyElement>"),
                             "<adso:keyElement>$1</adso:keyElement>");
    xml = std::regex_replace(xml, std::regex("isNcum="), "futureFlag=\"Q\" isNcum=");
    const auto adso = Adso(xml);
    REQUIRE(adso.fields.size() == 3);
    CHECK(Element(adso, "QTY").role == "key_figure");
    CHECK(Element(adso, "QTY").extra.at("newFlag") == "1");
    CHECK(Element(adso, "DOCNO").is_key);
    CHECK(adso.settings.at("futureFlag") == "Q");

    auto cube = LoadFixture("bw_object_infoprov_cube.xml");
    cube = std::regex_replace(cube, std::regex("<(/?)element([ >])"), "<$1c:element$2");
    cube = std::regex_replace(cube, std::regex("<(/?)endUserTexts([ >])"), "<$1c:endUserTexts$2");
    const auto provider = Cube(cube);
    CHECK(provider.fields.size() == 21);
    CHECK_FALSE(provider.description.empty());
}

TEST_CASE("BwElement: child elements without a member are kept", "[adt][bw][element]") {
    const auto cube = Cube(LoadFixture("bw_object_infoprov_cube.xml"));
    const auto& month = Element(cube, "0CALMONTH");
    CHECK(month.association_type == "1");
    CHECK(month.local_properties->filter_value_selection_mode == "Q");
    CHECK(month.local_properties->authorization_relevant == "N");
    CHECK(month.consumption_view_properties->sid_conversion_type == "V");
    CHECK(month.extra.count("consumptionViewProperties@objectType") == 0);
    CHECK(month.extra.count("localProperties@type") == 0);
    CHECK(Element(cube, "0D_FC_NETSA").extra.count("localProperties.decimalPlaces") == 0);
    for (const auto& field : cube.fields) {
        for (const auto& [key, value] : field.element.extra) {
            INFO(field.name << " " << key);
            CHECK(key.find("link") == std::string::npos);
            CHECK(key.find("inlineType") == std::string::npos);
            CHECK(key.find("navigationAttribute") == std::string::npos);
        }
    }
}

namespace {

// An ADSO with one field that holds `body`.
BwAdsoDetail OneField(const std::string& attributes, const std::string& body) {
    return Adso(R"(<?xml version="1.0"?><adso:dataStore xmlns:adso="http://www.sap.com/bw/modeling/BwAdso.ecore" xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" name="ZT133E1"><element name="F1" )" +
                attributes + ">" + body + "</element></adso:dataStore>");
}

std::string Lines(const BwAdsoDetail& detail) {
    std::string text;
    for (const auto& [label, value] : BwAdsoLines(detail)) text += label + ": " + value + "\n";
    return text;
}

}  // namespace

TEST_CASE("BwElement: inline type and texts are typed", "[adt][bw][element]") {
    const auto adso = OneField(
        R"(lowerCase="true" conversionType="I")",
        R"(<descriptions label="Long" quickInfo="Quick"/><inlineType name="CHAR" length="10" semanticType="email"><dataElementName>ZDE</dataElementName></inlineType>)");
    const auto& e = Element(adso, "F1");
    REQUIRE(e.inline_type.has_value());
    CHECK(e.inline_type->data_element_name == "ZDE");
    CHECK(e.inline_type->semantic_type == "email");
    CHECK(e.lower_case == true);
    REQUIRE(e.descriptions.has_value());
    CHECK(e.descriptions->quick_info == "Quick");
    CHECK(e.extra.empty());
    CHECK(Lines(adso).find("F1 options: data element=ZDE, semantic type=email, lower case") !=
          std::string::npos);
}

TEST_CASE("BwElement: a value of the wrong kind stays in extra", "[adt][bw][element]") {
    const auto adso = OneField(R"(lowerCase="maybe" outputLength="x")", "");
    const auto& e = Element(adso, "F1");
    CHECK_FALSE(e.lower_case.has_value());
    CHECK(e.extra.at("lowerCase") == "maybe");
    CHECK(e.extra.at("outputLength") == "x");
}

TEST_CASE("BwElement: local properties and navigation attributes are typed",
          "[adt][bw][element]") {
    const auto adso = OneField(
        R"(infoObjectName="0CUSTOMER")",
        R"(<localProperties xsi:type="BwCore:LocalCharacteristicProperties"><display>2</display><referentialIntegrity>true</referentialIntegrity><authorizationRelevant>C</authorizationRelevant></localProperties><navigationAttribute infoObjectName="0COUNTRY" infoObjectType="CHA"><alias>0CUSTOMER__0COUNTRY</alias><localProperties><filterValueSelectionMode>Q</filterValueSelectionMode></localProperties></navigationAttribute>)");
    const auto& e = Element(adso, "F1");
    REQUIRE(e.local_properties.has_value());
    CHECK(e.local_properties->kind == "LocalCharacteristicProperties");
    CHECK(e.local_properties->display == "2");
    CHECK(e.local_properties->referential_integrity == true);
    CHECK(e.local_properties->authorization_relevant == "C");
    REQUIRE(e.nav_attributes.size() == 1);
    CHECK(e.nav_attributes[0].info_object_type == "CHA");
    REQUIRE(e.nav_attributes[0].local_properties.has_value());
    CHECK(e.nav_attributes[0].local_properties->filter_value_selection_mode == "Q");
    CHECK(e.extra.empty());
    CHECK(Lines(adso).find("display=2, referential integrity, authorization relevant=C") !=
          std::string::npos);
}

TEST_CASE("BwElement: parameter, restriction and consumption view are typed",
          "[adt][bw][element]") {
    const auto adso = OneField(
        R"(infoObjectName="0CUSTOMER")",
        R"(<restriction element="#///F2"><valueFilter value="A"/><valueFilter value="B" valueInt="2"/></restriction><consumptionViewProperties objectType="CHA" odsOnly="false" sidConversionType="V" nonCumulative="true"/><Parameter mandatory="true" multipleSelections="false"><defaultValue>X</defaultValue><defaultExpression language="ABAP"><formula>SY-DATUM</formula></defaultExpression></Parameter><fieldProperties position="3" transfer="false"/>)");
    const auto& e = Element(adso, "F1");
    REQUIRE(e.restriction.has_value());
    CHECK(e.restriction->element == "#///F2");
    REQUIRE(e.restriction->value_filters.size() == 2);
    CHECK(e.restriction->value_filters[1].value_int == "2");
    REQUIRE(e.consumption_view_properties.has_value());
    CHECK(e.consumption_view_properties->sid_conversion_type == "V");
    CHECK(e.consumption_view_properties->ods_only == false);
    // Only a key figure is non-cumulative; what the view says is kept.
    CHECK(e.consumption_view_properties->non_cumulative == true);
    CHECK_FALSE(e.non_cumulative);
    REQUIRE(e.parameter.has_value());
    CHECK(e.parameter->mandatory == true);
    CHECK(e.parameter->default_value->value == "X");
    CHECK(e.parameter->default_expression->formula == "SY-DATUM");
    REQUIRE(e.field_properties.has_value());
    CHECK(e.field_properties->position == 3);
    CHECK(e.field_properties->transfer == false);
    CHECK(e.extra.empty());
    CHECK(Lines(adso).find("parameter=mandatory, default=X, default formula=SY-DATUM, restriction=A|B") !=
          std::string::npos);
}

#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_export.hpp>
#include <erpl_adt/adt/bw_json.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <algorithm>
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

BwInfoObjectDetail Iobj(const std::string& name) {
    auto result = ParseBwInfoObject(LoadFixture("live_iobj_" + name + ".xml"), name);
    REQUIRE(result.IsOk());
    return std::move(result).Value();
}

BwAdsoDetail Adso() {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("live_adso_ZT133E1.xml")}));
    auto result = BwReadAdsoDetail(mock, "ZT133E1");
    REQUIRE(result.IsOk());
    return std::move(result).Value();
}

std::string Value(const BwLines& lines, const std::string& label) {
    for (const auto& [key, value] : lines) {
        if (key == label) return value;
    }
    return "<missing>";
}

}  // namespace

TEST_CASE("BwInfoObjectToJson: behaviour of a key figure", "[adt][bw][json]") {
    const auto j = BwInfoObjectToJson(Iobj("0D_FC_PRICE"));
    CHECK(j.at("iobj_type") == "KYF");
    CHECK(j.at("data_type") == "CURR");
    CHECK(j.at("aggregation") == "SUM");
    CHECK(j.at("exception_aggregation").at("type") == "AV0");
    CHECK(j.at("exception_aggregation").at("ref_characteristic") == "0CALDAY");
    CHECK(j.at("unit_iobj") == "0CURRENCY");
    CHECK(j.at("decimals") == 2);
    CHECK(j.at("inventory") == "cumulative");
    CHECK(j.at("texts").size() == 2);
    CHECK_FALSE(j.contains("master_data"));
    CHECK(j.at("extra").at("keyFigureSemantic") == "_");

    const auto coverage = BwInfoObjectToJson(Iobj("0D_FC_STCV2")).at("stock_coverage");
    CHECK(coverage.at("periods") == 10);
    CHECK(coverage.at("demand_keyfigure") == "0D_FC_CNETS");
}

TEST_CASE("BwInfoObject: the delta key figure of a value change", "[adt][bw][json][valuechange]") {
    const auto account = Iobj("0D_FC_N_ACC");
    CHECK(BwInfoObjectToJson(account).value("value_change", "") == "0D_FC_K_DLT");
    CHECK(Value(BwInfoObjectLines(account), "Non-cumulative") == "value change 0D_FC_K_DLT");
    CHECK(Value(BwInfoObjectLines(Iobj("0D_FC_STCV2")), "Stock Coverage") ==
          "stock 0D_FC_STKF2, demand 0D_FC_CNETS, per 0CALMONTH");
}

TEST_CASE("BwInfoObjectToJson: a characteristic", "[adt][bw][json]") {
    const auto j = BwInfoObjectToJson(Iobj("0D_FC_CUST"));
    CHECK(j.at("master_data").at("enabled") == true);
    CHECK(j.at("text_properties").at("long_text") == true);
    CHECK(j.at("hierarchies").at("time_dependency") == "TIME_DEPENDENT_STRUCTURE");
    REQUIRE(j.at("attributes").size() == 2);
    CHECK(j.at("attributes")[0].at("type") == "NAV");
    CHECK(j.at("attributes")[0].at("nav_name") == "0D_FC_CUST__0D_FC_INDUS");
}

TEST_CASE("BwInfoObjectLines: the key facts in text form", "[adt][bw][json]") {
    const auto price = BwInfoObjectLines(Iobj("0D_FC_PRICE"));
    CHECK(Value(price, "Type") == "KYF");
    CHECK(Value(price, "Data Type") == "CURR(17,2)");
    CHECK(Value(price, "Aggregation") == "SUM");
    CHECK(Value(price, "Exception Aggregation") == "AV0 by 0CALDAY");
    CHECK(Value(price, "Unit") == "0CURRENCY");

    const auto stock = BwInfoObjectLines(Iobj("0D_FC_N_STK"));
    CHECK(Value(stock, "Non-cumulative") == "inflow 0D_FC_K_IN, outflow 0D_FC_K_OUT");
    CHECK(Value(BwInfoObjectLines(Iobj("0D_FC_STCV2")), "Fixed Unit") == "MON");

    const auto customer = BwInfoObjectLines(Iobj("0D_FC_CUST"));
    CHECK(Value(customer, "Attributes") == "0D_FC_INDUS (NAV), 0D_FC_COUN (NAV)");
    CHECK(Value(customer, "Master Data") == "yes");
    CHECK(Value(customer, "Texts") == "yes");
    CHECK(Value(customer, "Hierarchies") == "yes");

    auto compounded = Iobj("0D_FC_CUST");
    compounded.compounding = {"0D_FC_DREG", "0COMPCODE"};
    CHECK(Value(BwInfoObjectLines(compounded), "Compounding") == "0D_FC_DREG, 0COMPCODE");
}

TEST_CASE("BwAdsoDetailToJson: new field facts and settings", "[adt][bw][json]") {
    const auto j = BwAdsoDetailToJson(Adso());
    CHECK(j.at("name") == "ZT133E1");
    CHECK(j.at("package") == "$TMP");
    CHECK(j.at("model_type") == "standard");
    CHECK(j.at("settings").at("writeChangelog") == "true");
    CHECK(j.at("media_type") == "application/vnd.sap.bw.modeling.adso-v1_2_0+xml");
    REQUIRE(j.at("fields").size() == 3);
    const auto& qty = j.at("fields")[2];
    for (const char* key : {"name", "description", "info_object", "data_type", "length",
                            "decimals", "key"}) {
        CHECK(qty.contains(key));
    }
    CHECK(qty.at("decimals") == 3);  // the scale, as before
    CHECK(qty.at("role") == "key_figure");
    CHECK(qty.at("aggregation") == "SUM");
    CHECK(qty.at("precision") == 13);
    CHECK_FALSE(j.at("fields")[0].contains("non_cumulative"));
    CHECK(j.at("fields")[0].at("consumption_view_properties").at("non_cumulative") == true);
}

TEST_CASE("BwAdsoFieldTable and lines: the text form", "[adt][bw][json]") {
    auto adso = Adso();
    adso.fields[2].element.unit_element = "0UNIT";
    adso.fields[1].element.compounding = {"0COMPCODE"};
    erpl_adt::BwNavigationAttribute country;
    country.info_object = "0COUNTRY";
    country.alias = "DOCNO__0COUNTRY";
    country.display = "0";
    adso.fields[1].element.nav_attributes = {country};
    const auto table = BwAdsoFieldTable(adso);
    CHECK(table.headers == std::vector<std::string>{"Field", "Type", "Length", "Key",
                                                    "InfoObject", "Role", "Aggr", "Unit"});
    REQUIRE(table.rows.size() == 3);
    CHECK(table.rows[2] == std::vector<std::string>{"QTY", "DEC", "13", "", "", "key_figure",
                                                    "SUM", "0UNIT"});
    const auto lines = BwAdsoLines(adso);
    CHECK(Value(lines, "Model Type") == "standard");
    CHECK(Value(lines, "activateData") == "true");
    CHECK(Value(lines, "DOCNO compounded to") == "0COMPCODE");
    CHECK(Value(lines, "DOCNO navigation") == "DOCNO__0COUNTRY");
}

TEST_CASE("InfoArea export JSON: provider fields carry their element", "[adt][bw][json]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw_object_infoprov_cube.xml")}));
    const auto provider = BwReadInfoProviderDetail(mock, "0D_FC_C01");
    REQUIRE(provider.IsOk());
    const auto found = std::find_if(
        provider.Value().fields.begin(), provider.Value().fields.end(),
        [](const auto& f) { return f.name == "0D_FC_NETSA"; });
    REQUIRE(found != provider.Value().fields.end());

    BwInfoareaExport exp;
    BwExportedObject object;
    object.name = "0D_FC_C01";
    object.type = "CUBE";
    BwExportedField field;
    field.name = found->name;
    field.element = found->element;
    object.fields.push_back(field);
    exp.objects.push_back(object);

    const auto j = nlohmann::json::parse(BwRenderExportCatalogJson(exp));
    const auto& out = j.at("objects")[0].at("fields")[0];
    CHECK(out.at("role") == "key_figure");
    CHECK(out.at("unit_element") == "0CURRENCY");
    CHECK(out.at("key") == false);
}

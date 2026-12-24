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

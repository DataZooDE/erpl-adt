#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_lineage.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <fstream>
#include <sstream>
#include <string>

using namespace erpl_adt;
using namespace erpl_adt::testing;

namespace {

std::string TestDataPath(const std::string& filename) {
    std::string this_file = __FILE__;
    auto last_slash = this_file.find_last_of("/\\");
    auto test_dir = this_file.substr(0, last_slash);
    auto test_root = test_dir.substr(0, test_dir.find_last_of("/\\"));
    return test_root + "/testdata/" + filename;
}

std::string LoadFixture(const std::string& filename) {
    std::ifstream in(TestDataPath(filename));
    REQUIRE(in.good());
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

} // anonymous namespace

// ===========================================================================
// BwReadTransformation
// ===========================================================================

TEST_CASE("BwReadTransformation: parses source and target", "[adt][bw][lineage][trfn]") {
    MockAdtSession mock;
    auto xml = LoadFixture("bw/bw_object_trfn.xml");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = BwReadTransformation(mock, "ZTRFN_SALES");
    REQUIRE(result.IsOk());

    const auto& detail = result.Value();
    CHECK(detail.name == "ZTRFN_SALES");
    CHECK(detail.description == "Sales Transformation");
    CHECK(detail.source_name == "ZSRC_SALES");
    CHECK(detail.source_type == "RSDS");
    CHECK(detail.target_name == "ZSALES_DATA");
    CHECK(detail.target_type == "ADSO");
}

TEST_CASE("BwReadTransformation: parses source fields", "[adt][bw][lineage][trfn]") {
    MockAdtSession mock;
    auto xml = LoadFixture("bw/bw_object_trfn.xml");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = BwReadTransformation(mock, "ZTRFN_SALES");
    REQUIRE(result.IsOk());

    const auto& fields = result.Value().source_fields;
    REQUIRE(fields.size() == 4);
    CHECK(fields[0].name == "MATNR");
    CHECK(fields[0].type == "C");
    CHECK(fields[0].key == true);
    CHECK(fields[2].name == "QUANTITY");
    CHECK(fields[2].aggregation == "SUM");
    CHECK(fields[2].key == false);
}

TEST_CASE("BwReadTransformation: parses target fields", "[adt][bw][lineage][trfn]") {
    MockAdtSession mock;
    auto xml = LoadFixture("bw/bw_object_trfn.xml");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = BwReadTransformation(mock, "ZTRFN_SALES");
    REQUIRE(result.IsOk());

    const auto& fields = result.Value().target_fields;
    REQUIRE(fields.size() == 4);
    CHECK(fields[0].name == "MATERIAL");
    CHECK(fields[1].name == "PLANT");
}

TEST_CASE("BwReadTransformation: parses rules", "[adt][bw][lineage][trfn]") {
    MockAdtSession mock;
    auto xml = LoadFixture("bw/bw_object_trfn.xml");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = BwReadTransformation(mock, "ZTRFN_SALES");
    REQUIRE(result.IsOk());

    const auto& rules = result.Value().rules;
    REQUIRE(rules.size() == 4);
    CHECK(rules[0].source_field == "MATNR");
    CHECK(rules[0].target_field == "MATERIAL");
    CHECK(rules[0].rule_type == "StepDirect");
    CHECK(rules[3].target_field == "AMOUNT");
    CHECK(rules[3].rule_type == "StepFormula");
    CHECK(rules[3].formula.find("AMOUNT") != std::string::npos);
}

TEST_CASE("BwReadTransformation: parses grouped step semantics", "[adt][bw][lineage][trfn]") {
    MockAdtSession mock;
    auto xml = LoadFixture("bw/bw_object_trfn_complex.xml");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = BwReadTransformation(mock, "ZTRFN_COMPLEX");
    REQUIRE(result.IsOk());

    const auto& detail = result.Value();
    CHECK(detail.start_routine == "START_FORM");
    CHECK(detail.end_routine == "END_FORM");
    CHECK(detail.expert_routine == "EXPERT_FORM");
    CHECK(detail.hana_runtime == true);

    REQUIRE(detail.rules.size() == 6);
    CHECK(detail.rules[0].group_id == "10");
    CHECK(detail.rules[0].group_type == "STANDARD");
    CHECK(detail.rules[0].source_fields.size() == 1);
    CHECK(detail.rules[0].target_fields.size() == 1);
    CHECK(detail.rules[0].rule_type == "StepDirect");

    CHECK(detail.rules[2].rule_type == "StepFormula");
    CHECK(detail.rules[2].formula.find("SOURCE_FIELDS-AMOUNT") != std::string::npos);
    CHECK(detail.rules[2].source_fields.size() == 2);

    CHECK(detail.rules[3].rule_type == "StepConstant");
    CHECK(detail.rules[3].constant == "X");
    CHECK(detail.rules[3].target_field == "FIXED_FLAG");

    CHECK(detail.rules[4].rule_type == "StepRoutine");
    CHECK(detail.rules[4].step_attributes.at("classNameM") == "ZCL_TRFN_ROUTINE");
    CHECK(detail.rules[4].step_attributes.at("methodNameM") == "MAP_FIELD");

    CHECK(detail.rules[5].rule_type == "StepRead");
    CHECK(detail.rules[5].step_attributes.at("objectName") == "0MATERIAL");
    CHECK(detail.rules[5].step_attributes.at("objectType") == "IOBJ");
}

TEST_CASE("BwReadTransformation and BwReadDtpDetail: an unrecognised active object warns",
          "[adt][bw][lineage]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, "<t:transformation xmlns:t=\"x\"><other/></t:transformation>"}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, "<d:dataTransferProcess xmlns:d=\"x\"><other/></d:dataTransferProcess>"}));

    auto trfn = BwReadTransformation(mock, "ZT");
    REQUIRE(trfn.IsOk());
    CHECK(trfn.Value().warnings.size() == 2);
    auto dtp = BwReadDtpDetail(mock, "ZD");
    REQUIRE(dtp.IsOk());
    CHECK(dtp.Value().warnings.size() == 1);
}

TEST_CASE("BwReadTransformation: sends correct URL", "[adt][bw][lineage][trfn]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<trfn:transformation xmlns:trfn=\"x\"/>"}));

    auto result = BwReadTransformation(mock, "ZTRFN_SALES", "m");
    REQUIRE(result.IsOk());

    auto& path = mock.GetCalls()[0].path;
    CHECK(path.find("/sap/bw/modeling/trfn/ztrfn_sales/m") != std::string::npos);
}

TEST_CASE("BwReadTransformation: 404 returns NotFound error", "[adt][bw][lineage][trfn]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, "Not Found"}));
    for (int i = 0; i < 2; ++i) {  // no data preview either
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok({404, {}, ""}));
    }

    auto result = BwReadTransformation(mock, "NONEXISTENT");
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::NotFound);
}

TEST_CASE("BwReadTransformation: connection error propagated", "[adt][bw][lineage][trfn]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Err(Error{
        "Get", "/trfn/TEST", std::nullopt, "Connection refused", std::nullopt}));

    auto result = BwReadTransformation(mock, "TEST");
    REQUIRE(result.IsErr());
}

// ===========================================================================
// BwReadAdsoDetail
// ===========================================================================

TEST_CASE("BwReadAdsoDetail: reads an active ADSO as SAP sends it", "[adt][bw][lineage][adso]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/live_adso_ZT133E1.xml")}));

    auto result = BwReadAdsoDetail(mock, "ZT133E1");
    REQUIRE(result.IsOk());

    const auto& detail = result.Value();
    CHECK(detail.name == "ZT133E1");
    CHECK(detail.description == "erpl-adt field reader test");
    CHECK(detail.package_name == "$TMP");
    CHECK(detail.warnings.empty());

    const auto& fields = detail.fields;
    REQUIRE(fields.size() == 3);
    CHECK(fields[0].name == "0CALDAY");
    CHECK(fields[0].info_object == "0CALDAY");
    CHECK(fields[0].description == "Calendar Day");
    CHECK(fields[0].data_type == "DATS");
    CHECK(fields[0].length == 8);
    CHECK(fields[0].key);
    CHECK(fields[1].name == "DOCNO");
    CHECK(fields[1].info_object.empty());
    CHECK(fields[1].description == "Document number");
    CHECK(fields[1].data_type == "CHAR");
    CHECK(fields[1].length == 10);
    CHECK(fields[1].key);
    CHECK(fields[2].name == "QTY");
    CHECK(fields[2].data_type == "DEC");
    CHECK(fields[2].length == 13);
    CHECK(fields[2].decimals == 3);
    CHECK_FALSE(fields[2].key);
}

TEST_CASE("BwReadAdsoDetail: no fields is normal while inactive, suspicious when active",
          "[adt][bw][lineage][adso]") {
    const auto xml = LoadFixture("bw/live_adso_ZNEW_inactive.xml");
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto inactive = BwReadAdsoDetail(mock, "ZNEW", "m");
    REQUIRE(inactive.IsOk());
    CHECK(inactive.Value().description == "ZNEW");
    CHECK(inactive.Value().fields.empty());
    CHECK(inactive.Value().warnings.empty());

    auto active = BwReadAdsoDetail(mock, "ZNEW", "a");
    REQUIRE(active.IsOk());
    REQUIRE(active.Value().warnings.size() == 1);
    CHECK(active.Value().warnings[0].find("no fields recognised") != std::string::npos);
}

TEST_CASE("BW typed readers: an answer of another kind is an error, not an empty object",
          "[adt][bw][lineage]") {
    const std::string page = "<html><body>Logon</body></html>";
    MockAdtSession mock;
    for (int i = 0; i < 4; ++i) {
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, page}));
    }
    CHECK(BwReadAdsoDetail(mock, "Z").IsErr());
    CHECK(BwReadTransformation(mock, "Z").IsErr());
    CHECK(BwReadDtpDetail(mock, "Z").IsErr());
    CHECK(BwReadInfoProviderDetail(mock, "Z").IsErr());
}

// ===========================================================================
// BwReadInfoProviderDetail
// ===========================================================================

TEST_CASE("BwReadInfoProviderDetail: parses a real captured InfoProvider "
          "(CUBE) response",
          "[adt][bw][lineage][infoprov]") {
    MockAdtSession mock;
    auto xml = LoadFixture("bw/bw_object_infoprov_cube.xml");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = BwReadInfoProviderDetail(mock, "0D_FC_C01");
    REQUIRE(result.IsOk());

    const auto& detail = result.Value();
    CHECK(detail.description == "Analytic Engine Demo Cube 1");
    REQUIRE(detail.fields.size() == 21);

    const auto& f0 = detail.fields[0];
    CHECK(f0.name == "1CUDIM");
    CHECK(f0.info_object == "1CUDIM");
    CHECK(f0.description == "Currency/Unit");
    CHECK(f0.data_type == "CHAR");
    CHECK(f0.length == 5);

    const auto& f1 = detail.fields[1];
    CHECK(f1.name == "0REQUID");
    CHECK(f1.description == "Request ID");
    CHECK(f1.data_type == "CHAR");
    CHECK(f1.length == 30);
}

TEST_CASE("BwReadInfoProviderDetail: sends correct URL and Accept header",
          "[adt][bw][lineage][infoprov]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, "<Composite:infoprovider name=\"0D_FC_C01\" xmlns:Composite=\"x\"/>"}));

    auto result = BwReadInfoProviderDetail(mock, "0D_FC_C01", "a");
    REQUIRE(result.IsOk());

    REQUIRE(mock.GetCallCount() == 1);
    CHECK(mock.GetCalls()[0].path.find("/sap/bw/modeling/infoprov/0d_fc_c01/a") !=
          std::string::npos);
    CHECK(mock.GetCalls()[0].headers.at("Accept") ==
          "application/vnd.sap.bw.modeling.iprov-v1_13_0+xml");
}

TEST_CASE("BwReadInfoProviderDetail: a name that does not exist is NotFound",
          "[adt][bw][lineage][infoprov]") {
    // Captured: SAP answers 200 with an empty definition.
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {},
        "<Composite:infoprovider schemaVersion=\"1.13\" name=\"\" physicalSchemaName=\"\" "
        "xmlns:Composite=\"http://www.sap.com/bw/modeling/CompositeModel.ecore\" "
        "xmlns:adtcore=\"http://www.sap.com/adt/core\"><endUserTexts label=\"\"/>"
        "<tlogoProperties adtcore:name=\"\"><infoArea/><objectVersion/></tlogoProperties>"
        "</Composite:infoprovider>"}));

    auto result = BwReadInfoProviderDetail(mock, "ZNONSENSE9");
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::NotFound);
}

TEST_CASE("BwReadInfoProviderDetail: empty response is NotFound, not a crash",
          "[adt][bw][lineage][infoprov]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, ""}));

    auto result = BwReadInfoProviderDetail(mock, "0D_FC_C01");
    REQUIRE(result.IsErr());
}

TEST_CASE("BwReadAdsoDetail: sends correct URL", "[adt][bw][lineage][adso]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<adso:dataStore xmlns:adso=\"x\"/>"}));

    auto result = BwReadAdsoDetail(mock, "ZSALES_DATA", "a");
    REQUIRE(result.IsOk());

    auto& path = mock.GetCalls()[0].path;
    CHECK(path.find("/sap/bw/modeling/adso/zsales_data/a") != std::string::npos);
}

TEST_CASE("BwReadAdsoDetail: 404 returns NotFound", "[adt][bw][lineage][adso]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, "Not Found"}));

    auto result = BwReadAdsoDetail(mock, "NONEXISTENT");
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::NotFound);
}

TEST_CASE("BwReadAdsoDetail: 403 session error carries SICF hint", "[adt][bw][lineage][adso]") {
    // Simulates the error produced when AdtSession::Get() fails during the
    // CSRF retry because /sap/bw/modeling/ is not activated in SICF.
    MockAdtSession mock;
    auto csrf_403 = Error::FromHttpStatus(
        "FetchCsrfToken", "/sap/bw/modeling/discovery", 403);
    mock.EnqueueGet(Result<HttpResponse, Error>::Err(csrf_403));

    auto result = BwReadAdsoDetail(mock, "ZDNWA01");
    REQUIRE(result.IsErr());
    REQUIRE(result.Error().hint.has_value());
    CHECK(result.Error().hint->find("SICF") != std::string::npos);
}

// ===========================================================================
// BwReadDtpDetail
// ===========================================================================

TEST_CASE("BwReadDtpDetail: parses source and target", "[adt][bw][lineage][dtp]") {
    MockAdtSession mock;
    auto xml = LoadFixture("bw/bw_object_dtp.xml");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = BwReadDtpDetail(mock, "ZDTP_SALES");
    REQUIRE(result.IsOk());

    const auto& detail = result.Value();
    CHECK(detail.name == "ZDTP_SALES");
    CHECK(detail.description == "Sales Data Transfer");
    CHECK(detail.source_name == "ZSRC_SALES");
    CHECK(detail.source_type == "RSDS");
    CHECK(detail.target_name == "ZSALES_DATA");
    CHECK(detail.target_type == "ADSO");
    CHECK(detail.source_system == "ECLCLNT100");
}

TEST_CASE("BwReadDtpDetail: parses filter and execution sections", "[adt][bw][lineage][dtp]") {
    MockAdtSession mock;
    auto xml = LoadFixture("bw/bw_object_dtp_complex.xml");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = BwReadDtpDetail(mock, "ZDTP_COMPLEX");
    REQUIRE(result.IsOk());

    const auto& detail = result.Value();
    CHECK(detail.type == "FLEXIBLE");
    CHECK(detail.request_selection_mode == "DELTA");
    CHECK(detail.extraction_settings.at("packageSize") == "50000");
    CHECK(detail.execution_settings.at("processingMode") == "SERIAL");
    CHECK(detail.runtime_properties.at("tempStorage") == "HANA");
    CHECK(detail.error_handling.at("errorDtp") == "ZDTP_ERROR");
    CHECK(detail.dtp_execution.at("background") == "true");
    CHECK(detail.dtp_execution.at("simulation") == "true");

    REQUIRE(detail.semantic_group_fields.size() == 2);
    CHECK(detail.semantic_group_fields[0] == "0CALDAY");

    REQUIRE(detail.filter_fields.size() == 2);
    CHECK(detail.filter_fields[0].name == "CALDAY");
    REQUIRE(detail.filter_fields[0].selections.size() == 1);
    CHECK(detail.filter_fields[0].selections[0].op == "BT");
    CHECK(detail.filter_fields[0].selections[0].low == "20240101");

    REQUIRE(detail.program_flow.size() == 3);
    CHECK(detail.program_flow[1].id == "FLT");
    CHECK(detail.program_flow[1].type == "FILTER");
    CHECK(detail.program_flow[1].next == "SRC");
}

TEST_CASE("BwReadDtpDetail: sends correct URL", "[adt][bw][lineage][dtp]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<dtpa:dataTransferProcess xmlns:dtpa=\"x\"/>"}));

    auto result = BwReadDtpDetail(mock, "ZDTP_SALES", "a");
    REQUIRE(result.IsOk());

    auto& path = mock.GetCalls()[0].path;
    CHECK(path.find("/sap/bw/modeling/dtpa/zdtp_sales/a") != std::string::npos);
}

TEST_CASE("BwReadDtpDetail: 404 returns NotFound", "[adt][bw][lineage][dtp]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, "Not Found"}));
    for (int i = 0; i < 2; ++i) {  // no data preview either
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok({404, {}, ""}));
    }

    auto result = BwReadDtpDetail(mock, "NONEXISTENT");
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::NotFound);
}

TEST_CASE("BwReadDtpDetail: connection error propagated", "[adt][bw][lineage][dtp]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Err(Error{
        "Get", "/dtpa/TEST", std::nullopt, "Connection refused", std::nullopt}));

    auto result = BwReadDtpDetail(mock, "TEST");
    REQUIRE(result.IsErr());
}

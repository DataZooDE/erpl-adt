#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_export.hpp>
#include <nlohmann/json.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <cctype>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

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

}  // namespace

// ---------------------------------------------------------------------------
// BwExportInfoarea tests
// ---------------------------------------------------------------------------

TEST_CASE("BwExportInfoarea: ADSO fields collected via nodes + adso_detail",
          "[adt][bw][export]") {
    MockAdtSession mock;
    // GetNodes for AREA 0D_NW_DEMO
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_area_nodes.xml")}));
    // ADSO detail
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/live_adso_ZT133E1.xml")}));
    // DTP detail
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_dtp.xml")}));
    // DTP lineage: needs dtp, rsds, trfn reads (BwBuildLineageGraph)
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_dtp.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_rsds.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_trfn.xml")}));
    // xref disabled in batch export — no additional GETs needed

    BwExportOptions opts;
    opts.infoarea_name = "0D_NW_DEMO";
    opts.include_lineage = true;
    opts.include_queries = false;

    auto result = BwExportInfoarea(mock, opts);
    REQUIRE(result.IsOk());

    const auto& exp = result.Value();
    CHECK(exp.infoarea == "0D_NW_DEMO");
    CHECK(exp.schema_version == "1.0");
    CHECK(exp.contract == "bw.infoarea.export");
    CHECK_FALSE(exp.exported_at.empty());

    // Should have at least the ADSO object
    bool found_adso = false;
    for (const auto& obj : exp.objects) {
        if (obj.type == "ADSO" && obj.name == "ZADSO_SALES") {
            found_adso = true;
            CHECK_FALSE(obj.fields.empty());
        }
    }
    CHECK(found_adso);
}

TEST_CASE("BwExportInfoarea: types_filter skips detail reads",
          "[adt][bw][export]") {
    MockAdtSession mock;
    // GetNodes for the BFS pass
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_area_nodes.xml")}));

    BwExportOptions opts;
    opts.infoarea_name = "0D_NW_DEMO";
    opts.types_filter = {"QUERY"};  // No QUERY nodes in fixture — yields empty objects

    auto result = BwExportInfoarea(mock, opts);
    REQUIRE(result.IsOk());

    const auto& exp = result.Value();
    CHECK(exp.objects.empty());
}

TEST_CASE("BwExportInfoarea: no objects from a search that ignores the infoarea",
          "[adt][bw][export]") {
    // bwsearch has no infoArea parameter: SAP answers infoArea=<nonsense> with
    // the first 500 objects of the whole system. They are not exported.
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_area_nodes.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_search.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_iobj.xml")}));

    BwExportOptions opts;
    opts.infoarea_name = "0D_NW_DEMO";
    opts.types_filter = {"IOBJ"};

    auto result = BwExportInfoarea(mock, opts);
    REQUIRE(result.IsOk());
    CHECK(result.Value().objects.empty());
    CHECK(mock.GetCallCount() == 1);
}

TEST_CASE("BwExportInfoarea: TRFN read 404 yields warning, not error",
          "[adt][bw][export]") {
    MockAdtSession mock;
    // Nodes fixture contains ADSO + DTPA — we test a scenario where nodes has a TRFN
    // We use bw_nodes.xml which has TRFN + DTPA
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_nodes.xml")}));
    // TRFN read -> 404 (partial failure)
    mock.EnqueueGet(Result<HttpResponse, Error>::Err(
        Error{"Get", "/sap/bw/modeling/trfn/ZTRFN_SALES/a", 404,
              "Object not found", std::nullopt, ErrorCategory::NotFound}));
    // DTPA read
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_dtp.xml")}));
    // Lineage reads (DTP, RSDS, TRFN)
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_dtp.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_rsds.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_trfn.xml")}));

    BwExportOptions opts;
    opts.infoarea_name = "0D_NW_DEMO";
    opts.include_lineage = true;
    opts.include_queries = false;

    auto result = BwExportInfoarea(mock, opts);
    // Result must still be Ok (partial failure)
    REQUIRE(result.IsOk());
    // Warning must be recorded
    CHECK_FALSE(result.Value().warnings.empty());
    bool found_trfn_warn = false;
    for (const auto& w : result.Value().warnings) {
        if (w.find("TRFN") != std::string::npos ||
            w.find("ZTRFN_SALES") != std::string::npos) {
            found_trfn_warn = true;
        }
    }
    CHECK(found_trfn_warn);
}

TEST_CASE("BwExportInfoarea: empty infoarea_name is validation error",
          "[adt][bw][export]") {
    MockAdtSession mock;
    BwExportOptions opts;
    // opts.infoarea_name left empty

    auto result = BwExportInfoarea(mock, opts);
    REQUIRE(result.IsErr());
    CHECK(result.Error().message.find("infoarea_name") != std::string::npos);
}

// ---------------------------------------------------------------------------
// BwExportQuery tests
// ---------------------------------------------------------------------------

TEST_CASE("BwExportQuery: happy path - provider is ADSO",
          "[adt][bw][export]") {
    MockAdtSession mock;
    // GET 1: query XML (BwReadQueryComponent)
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_query.xml")}));
    // GET 2: ADSO detail for provider ZCP_SALES
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/live_adso_ZT133E1.xml")}));

    BwExportOptions opts;
    opts.include_xref_edges = false;
    opts.include_elem_provider_edges = false;
    opts.include_lineage = false;

    auto result = BwExportQuery(mock, "ZQ_SALES", opts);
    REQUIRE(result.IsOk());

    const auto& exp = result.Value();
    CHECK(exp.contract == "bw.query.export");
    REQUIRE(exp.objects.size() == 2);
    CHECK(exp.objects[0].type == "ELEM");
    CHECK(exp.objects[0].name == "ZQ_SALES");
    CHECK(exp.objects[1].type == "ADSO");
    CHECK(exp.objects[1].name == "ZCP_SALES");
    CHECK(exp.dataflow_edges.size() == 1);
}

TEST_CASE("BwExportQuery: provider fallback - ADSO read fails, type is CUBE",
          "[adt][bw][export]") {
    MockAdtSession mock;
    // GET 1: query XML succeeds
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_query.xml")}));
    // GET 2: ADSO detail fails (provider is a classic HCPR, not ADSO)
    mock.EnqueueGet(Result<HttpResponse, Error>::Err(
        Error{"Get", "/sap/bw/modeling/adso/ZCP_SALES/a", 404,
              "Not found", std::nullopt, ErrorCategory::NotFound}));

    BwExportOptions opts;
    opts.include_xref_edges = false;
    opts.include_elem_provider_edges = false;
    opts.include_lineage = false;

    auto result = BwExportQuery(mock, "ZQ_SALES", opts);
    REQUIRE(result.IsOk());

    const auto& exp = result.Value();
    REQUIRE(exp.objects.size() == 2);
    CHECK(exp.objects[0].type == "ELEM");
    CHECK(exp.objects[1].type == "CUBE");
    CHECK(exp.objects[1].name == "ZCP_SALES");
    // Edge still present: provider -> query
    CHECK(exp.dataflow_edges.size() == 1);
}

TEST_CASE("BwExportQuery: iobj_refs harvested from query components",
          "[adt][bw][export]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_query.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/live_adso_ZT133E1.xml")}));

    BwExportOptions opts;
    opts.include_xref_edges = false;
    opts.include_elem_provider_edges = false;
    opts.include_lineage = false;

    auto result = BwExportQuery(mock, "ZQ_SALES", opts);
    REQUIRE(result.IsOk());

    const auto& query_obj = result.Value().objects[0];
    // ZQ_SALES has an RKF -> restricted_key_figure, a CKF ->
    // calculated_key_figure, and ZVAR_FISCYEAR with uppercase VARIABLE type
    // -> variable ref (case-insensitive detection).
    CHECK_FALSE(query_obj.iobj_refs.empty());
    bool found_restricted_key_figure = false;
    bool found_calculated_key_figure = false;
    bool found_variable = false;
    for (const auto& ref : query_obj.iobj_refs) {
        if (ref.role == "restricted_key_figure") found_restricted_key_figure = true;
        if (ref.role == "calculated_key_figure") found_calculated_key_figure = true;
        if (ref.role == "variable") found_variable = true;
    }
    CHECK(found_restricted_key_figure);
    CHECK(found_calculated_key_figure);
    CHECK(found_variable);  // uppercase VARIABLE type must be detected
}

TEST_CASE("BwExportQuery: BwReadQueryComponent failure propagates as Err",
          "[adt][bw][export]") {
    MockAdtSession mock;
    // Query read fails (e.g. object does not exist)
    mock.EnqueueGet(Result<HttpResponse, Error>::Err(
        Error{"Get", "/sap/bw/modeling/query/ZNONEXISTENT/a", 404,
              "Object not found", std::nullopt, ErrorCategory::NotFound}));

    BwExportOptions opts;
    opts.include_xref_edges = false;
    opts.include_elem_provider_edges = false;
    opts.include_lineage = false;

    auto result = BwExportQuery(mock, "ZNONEXISTENT", opts);
    REQUIRE(result.IsErr());
}

// ---------------------------------------------------------------------------
// BwExportCube tests
// ---------------------------------------------------------------------------

TEST_CASE("BwExportCube: happy path - provider detail is ADSO",
          "[adt][bw][export]") {
    MockAdtSession mock;
    // GET 1: ADSO detail
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/live_adso_ZT133E1.xml")}));

    BwExportOptions opts;
    opts.include_xref_edges = false;
    opts.include_elem_provider_edges = false;
    opts.include_lineage = false;

    auto result = BwExportCube(mock, "ZADSO_SALES", opts);
    REQUIRE(result.IsOk());

    const auto& exp = result.Value();
    CHECK(exp.contract == "bw.cube.export");
    CHECK(exp.infoarea == "ZADSO_SALES");
    REQUIRE(exp.objects.size() == 1);
    CHECK(exp.objects[0].type == "ADSO");
    CHECK(exp.objects[0].name == "ZADSO_SALES");
    CHECK_FALSE(exp.objects[0].fields.empty());
}

TEST_CASE("BwExportCube: a provider that is no ADSO gets its real type and fields",
          "[adt][bw][export]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, ""}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {},
        // Trimmed capture of /sap/bw/modeling/infoprov/0tct_mc01/a
        "<Composite:infoprovider name=\"0TCT_MC01\" "
        "xmlns:Composite=\"http://www.sap.com/bw/modeling/CompositeModel.ecore\" "
        "xmlns:adtcore=\"http://www.sap.com/adt/core\">"
        "<endUserTexts label=\"Front-End and OLAP Statistics (Aggregated)\"/>"
        "<element name=\"0CALDAY\" infoObjectName=\"0CALDAY\"><inlineType name=\"DATS\" length=\"8\"/></element>"
        "<tlogoProperties adtcore:name=\"0TCT_MC01\" adtcore:type=\"MPRO\"/>"
        "</Composite:infoprovider>"}));
    BwExportOptions opts;
    opts.include_xref_edges = false;
    opts.include_elem_provider_edges = false;
    auto result = BwExportCube(mock, "0TCT_MC01", opts);
    REQUIRE(result.IsOk());
    const auto& obj = result.Value().objects.at(0);
    CHECK(obj.type == "MPRO");
    CHECK(obj.description == "Front-End and OLAP Statistics (Aggregated)");
    CHECK(obj.fields.size() == 1);
    CHECK(result.Value().warnings.empty());
}

TEST_CASE("BwExportCube: a provider that does not exist is NotFound", "[adt][bw][export]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, ""}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, "<Composite:infoprovider name=\"\" xmlns:Composite=\"x\"/>"}));
    BwExportOptions opts;
    auto result = BwExportCube(mock, "ZNONSENSE9", opts);
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::NotFound);
}

TEST_CASE("BwExportCube and BwExportQuery: an unreadable provider is not called a CUBE",
          "[adt][bw][export]") {
    BwExportOptions opts;
    opts.include_xref_edges = false;
    opts.include_elem_provider_edges = false;
    for (const int status : {403, 415, 500}) {
        MockAdtSession mock;
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({status, {}, ""}));
        auto cube = BwExportCube(mock, "ZCP_SALES", opts);
        REQUIRE(cube.IsOk());
        CHECK(cube.Value().objects.at(0).type == "unknown");
        REQUIRE(cube.Value().warnings.size() == 1);
        CHECK(cube.Value().warnings[0].find("ZCP_SALES") != std::string::npos);
        CHECK(cube.Value().provenance.at(0).status == "error");

        MockAdtSession query_mock;
        query_mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
            {200, {}, LoadFixture("bw/bw_object_query.xml")}));
        query_mock.EnqueueGet(Result<HttpResponse, Error>::Ok({status, {}, ""}));
        auto query = BwExportQuery(query_mock, "ZQ_SALES", opts);
        REQUIRE(query.IsOk());
        CHECK(query.Value().objects.at(1).type == "unknown");
        CHECK(query.Value().warnings.size() == 1);
    }
}

TEST_CASE("BwExportCube: ADSO read fails, type falls back to CUBE stub",
          "[adt][bw][export]") {
    MockAdtSession mock;
    // ADSO detail fails -> classic InfoCube/HCPR fallback
    mock.EnqueueGet(Result<HttpResponse, Error>::Err(
        Error{"Get", "/sap/bw/modeling/adso/ZCP_SALES/a", 404,
              "Not found", std::nullopt, ErrorCategory::NotFound}));

    BwExportOptions opts;
    opts.include_xref_edges = false;
    opts.include_elem_provider_edges = false;
    opts.include_lineage = false;

    auto result = BwExportCube(mock, "ZCP_SALES", opts);
    REQUIRE(result.IsOk());

    const auto& exp = result.Value();
    REQUIRE(exp.objects.size() == 1);
    CHECK(exp.objects[0].type == "CUBE");
    CHECK(exp.objects[0].name == "ZCP_SALES");
    // Fields are empty for a stub
    CHECK(exp.objects[0].fields.empty());
}

TEST_CASE("BwRenderExportCatalogJson: iobj_refs keep formula and exception aggregation",
          "[adt][bw][export]") {
    BwInfoareaExport exp;
    BwExportedObject obj;
    obj.name = "ZQ";
    obj.type = "ELEM";
    BwQueryIobjRef ref;
    ref.name = "ZCKF";
    ref.role = "calculated_key_figure";
    ref.formula = "A / B [exception: AV0 by 0CALDAY]";
    ref.exception_aggregation = BwExceptionAggregation{};
    ref.exception_aggregation->type = "AV0";
    ref.exception_aggregation->ref_characteristic = "0CALDAY";
    obj.iobj_refs.push_back(ref);
    exp.objects.push_back(std::move(obj));

    const auto j = nlohmann::json::parse(BwRenderExportCatalogJson(exp));
    const auto& out = j.at("objects")[0].at("iobj_refs")[0];
    CHECK(out.at("formula") == "A / B [exception: AV0 by 0CALDAY]");
    CHECK(out.at("exception_aggregation").at("type") == "AV0");
    CHECK(out.at("exception_aggregation").at("ref_characteristic") == "0CALDAY");
}

// ---------------------------------------------------------------------------
// BwRenderExportCatalogJson tests
// ---------------------------------------------------------------------------

TEST_CASE("BwRenderExportCatalogJson: contract, objects and dataflow present",
          "[adt][bw][export]") {
    BwInfoareaExport exp;
    exp.infoarea = "TEST_AREA";
    exp.exported_at = "2026-01-01T00:00:00Z";

    BwExportedObject obj;
    obj.name = "ZADSO_TEST";
    obj.type = "ADSO";
    obj.description = "Test ADSO";
    BwExportedField f;
    f.name = "MATERIAL";
    f.data_type = "CHAR";
    f.key = true;
    obj.fields.push_back(f);
    exp.objects.push_back(std::move(obj));

    BwLineageNode ln;
    ln.id = "obj:ADSO:ZADSO_TEST";
    ln.type = "ADSO";
    ln.name = "ZADSO_TEST";
    exp.dataflow_nodes.push_back(ln);

    auto json_str = BwRenderExportCatalogJson(exp);
    CHECK_FALSE(json_str.empty());
    CHECK(json_str.find("\"contract\"") != std::string::npos);
    CHECK(json_str.find("bw.infoarea.export") != std::string::npos);
    CHECK(json_str.find("\"objects\"") != std::string::npos);
    CHECK(json_str.find("\"dataflow\"") != std::string::npos);
    CHECK(json_str.find("ZADSO_TEST") != std::string::npos);
}

// ---------------------------------------------------------------------------
// Bug regression: BwGetNodes provenance recorded after call (q9n)
// ---------------------------------------------------------------------------

TEST_CASE("BwExportInfoarea: an infoarea that cannot be read is an error, not an empty export",
          "[adt][bw][export]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Err(
        Error{"Get", "/sap/bw/modeling/repo/infoproviderstructure/AREA/0D_NW_DEMO",
              503, "Service unavailable", std::nullopt, ErrorCategory::Internal}));

    BwExportOptions opts;
    opts.infoarea_name = "0D_NW_DEMO";
    auto result = BwExportInfoarea(mock, opts);
    REQUIRE(result.IsErr());
    CHECK(result.Error().message == "Service unavailable");
}

TEST_CASE("BwExportInfoarea: a subfolder that cannot be read is a warning",
          "[adt][bw][export]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {},
        "<feed xmlns=\"http://www.w3.org/2005/Atom\" xmlns:bwModel=\"b\"><entry>"
        "<id>/sap/bw/modeling/repo/infoproviderstructure/area/0sub</id><content>"
        "<bwModel:object objectName=\"0SUB\" objectType=\"AREA\"/></content></entry></feed>"}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({503, {}, ""}));

    BwExportOptions opts;
    opts.infoarea_name = "0D_NW_DEMO";
    auto result = BwExportInfoarea(mock, opts);
    REQUIRE(result.IsOk());
    const auto& exp = result.Value();
    REQUIRE(exp.warnings.size() == 1);
    CHECK(exp.warnings[0].find("0SUB") != std::string::npos);
    REQUIRE(exp.provenance.size() == 2);
    CHECK(exp.provenance[1].status == "error");
}

TEST_CASE("BwExportInfoarea: nothing listed says what that can mean", "[adt][bw][export]") {
    // SAP answers an infoarea that does not exist with 200 and an empty feed.
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, "<feed xmlns=\"http://www.w3.org/2005/Atom\"/>"}));
    BwExportOptions opts;
    opts.infoarea_name = "ZNONSENSE9";
    auto result = BwExportInfoarea(mock, opts);
    REQUIRE(result.IsOk());
    REQUIRE(result.Value().warnings.size() == 1);
    CHECK(result.Value().warnings[0].find("does not exist") != std::string::npos);
}

// ---------------------------------------------------------------------------
// 9dp: include_iobj_refs decoupled from include_elem_provider_edges
// ---------------------------------------------------------------------------

TEST_CASE("BwExportOptions: include_iobj_refs alone triggers CollectOrphanElemEdges without adding edges",
          "[adt][bw][export]") {
    // When include_iobj_refs=true but include_elem_provider_edges=false,
    // CollectOrphanElemEdges is called but must NOT add any provider edges.
    // The query result has no ELEM objects, so no extra HTTP calls are made.
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_query.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/live_adso_ZT133E1.xml")}));

    BwExportOptions opts;
    opts.include_xref_edges = false;
    opts.include_elem_provider_edges = false;  // provider edges suppressed
    opts.include_iobj_refs = true;             // iobj_refs harvesting enabled
    opts.include_lineage = false;

    auto result = BwExportQuery(mock, "ZQ_SALES", opts);
    REQUIRE(result.IsOk());

    // 3 HTTP calls: query read + adso read + CollectOrphanElemEdges re-reads the
    // query object (type=ELEM/subtype=REP) to harvest its iobj_refs.
    // If include_iobj_refs were false (and include_elem_provider_edges false),
    // CollectOrphanElemEdges would not be called and GetCallCount() would be 2.
    CHECK(mock.GetCallCount() == 3);

    // Exactly 1 dataflow edge: the direct query-provider relationship recorded
    // before CollectOrphanElemEdges runs. CollectOrphanElemEdges must not add
    // a duplicate edge because (a) include_edges=false was passed and (b) the
    // query already has an incoming edge (skip guard).
    const auto& exp = result.Value();
    CHECK(exp.dataflow_edges.size() == 1);
}

// ---------------------------------------------------------------------------
// Bug regression: IobjRole case-insensitive VARIABLE detection (9it)
// ---------------------------------------------------------------------------

TEST_CASE("BwExportQuery: uppercase VARIABLE type maps to variable role",
          "[adt][bw][export]") {
    MockAdtSession mock;
    // The query fixture contains ZVAR_FISCYEAR with type="VARIABLE" (uppercase)
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_query.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/live_adso_ZT133E1.xml")}));

    BwExportOptions opts;
    opts.include_xref_edges = false;
    opts.include_elem_provider_edges = false;
    opts.include_lineage = false;

    auto result = BwExportQuery(mock, "ZQ_SALES", opts);
    REQUIRE(result.IsOk());

    const auto& query_obj = result.Value().objects[0];
    bool found_variable = false;
    for (const auto& ref : query_obj.iobj_refs) {
        if (ref.role == "variable" && ref.name == "ZVAR_FISCYEAR") {
            found_variable = true;
        }
    }
    CHECK(found_variable);
}

// ---------------------------------------------------------------------------
// BwRenderExportMermaid tests
// ---------------------------------------------------------------------------

TEST_CASE("BwRenderExportMermaid: contains graph LR, infoarea name, ADSO node",
          "[adt][bw][export]") {
    BwInfoareaExport exp;
    exp.infoarea = "0D_NW_DEMO";

    BwExportedObject adso;
    adso.name = "ZADSO_SALES";
    adso.type = "ADSO";
    adso.description = "Sales DSO";
    exp.objects.push_back(adso);

    BwExportedObject rsds;
    rsds.name = "ZRSDS_ERP";
    rsds.type = "RSDS";
    exp.objects.push_back(rsds);

    BwExportedObject dtp;
    dtp.name = "ZDTP_SALES";
    dtp.type = "DTPA";
    dtp.dtp_source_name = "ZRSDS_ERP";
    dtp.dtp_source_type = "RSDS";
    dtp.dtp_target_name = "ZADSO_SALES";
    dtp.dtp_target_type = "ADSO";
    exp.objects.push_back(dtp);

    auto mmd = BwRenderExportMermaid(exp);
    CHECK_FALSE(mmd.empty());
    CHECK(mmd.find("graph LR") != std::string::npos);
    CHECK(mmd.find("0D_NW_DEMO") != std::string::npos);
    CHECK(mmd.find("ZADSO_SALES") != std::string::npos);
    // DTP edge
    CHECK(mmd.find("-->") != std::string::npos);
    CHECK(mmd.find("ZDTP_SALES") != std::string::npos);
}

TEST_CASE("BwRenderExportMermaid: a partial diagram says so", "[adt][bw][export]") {
    BwInfoareaExport exp;
    exp.infoarea = "0D_NW_DEMO";
    CHECK(BwRenderExportMermaid(exp).find("%% warning:") == std::string::npos);

    exp.warnings = {"xref CUBE X: line one\nline two"};
    const auto mmd = BwRenderExportMermaid(exp);
    // One comment line: a line break would end the comment and break the diagram.
    CHECK(mmd.find("\n%% warning: xref CUBE X: line one line two\n") != std::string::npos);
    CHECK(mmd.find("graph LR") < mmd.find("%% warning:"));
}

TEST_CASE("BwExportCube: users of a provider keep their subtype and are all read",
          "[adt][bw][export]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/live_adso_ZT133E1.xml")}));
    // Trimmed capture of the where-used list of 0TCT_MC01
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {},
        "<atom:feed xmlns:atom=\"http://www.w3.org/2005/Atom\" "
        "xmlns:bwModel=\"http://www.sap.com/bw/modeling\"><atom:entry>"
        "<atom:content type=\"application/xml\"><bwModel:object objectName=\"0TCT_MC01_RK213\" "
        "objectType=\"ELEM\" objectSubtype=\"RKF\" objectStatus=\"active\"/></atom:content>"
        "<atom:id>/sap/bw/modeling/rkf/0tct_mc01_rk213/a</atom:id></atom:entry></atom:feed>"}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_query_rkf.xml")}));

    auto result = BwExportCube(mock, "ZT133E1", BwExportOptions{});
    REQUIRE(result.IsOk());
    REQUIRE(result.Value().objects.size() == 2);
    CHECK(result.Value().objects[1].subtype == "RKF");
    REQUIRE(mock.GetCallCount() == 3);
    // "rkf" media types are refused on the query route (HTTP 415).
    CHECK(mock.GetCalls()[2].path.find("/query/0tct_mc01_rk213/") != std::string::npos);
    CHECK(mock.GetCalls()[2].headers.at("Accept").find(".query-") != std::string::npos);
}

TEST_CASE("BwExportInfoarea: the dataflow holds the edges of every DTP", "[adt][bw][export]") {
    const auto feed = [](const std::vector<std::pair<std::string, std::string>>& nodes) {
        std::string xml = "<feed xmlns=\"http://www.w3.org/2005/Atom\" "
                          "xmlns:bwModel=\"http://www.sap.com/bw/modeling\">";
        for (const auto& [type, name] : nodes) {
            xml += "<entry><title>x</title><id>/x</id><content><bwModel:object objectName=\"" +
                   name + "\" objectType=\"" + type + "\"/></content></entry>";
        }
        return Result<HttpResponse, Error>::Ok({200, {}, xml + "</feed>"});
    };
    MockAdtSession mock;
    mock.EnqueueGet(feed({{"DTPA", "ZDTP_A"}, {"DTPA", "ZDTP_B"}}));
    for (const std::string target : {"ZTGT_A", "ZTGT_B"}) {
        for (int read = 0; read < 2; ++read) {  // the detail, then the lineage
            mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {},
                "<dtpa:dataTransferProcess xmlns:dtpa=\"x\" name=\"ZDTP\"><source>"
                "<dataStoreObject name=\"ZSRC\"/></source><target><dataStoreObject name=\"" +
                target + "\"/></target></dtpa:dataTransferProcess>"}));
        }
        mock.EnqueueGet(feed({}));  // no transformation
    }
    BwExportOptions options;
    options.infoarea_name = "0AREA";
    auto result = BwExportInfoarea(mock, options);
    REQUIRE(result.IsOk());

    std::set<std::string> ids;
    std::set<std::string> edges;
    for (const auto& edge : result.Value().dataflow_edges) {
        ids.insert(edge.id);
        edges.insert(edge.from + " " + edge.to);
    }
    CHECK(edges == std::set<std::string>{"obj:ADSO:ZSRC obj:DTPA:ZDTP_A",
                                         "obj:DTPA:ZDTP_A obj:ADSO:ZTGT_A",
                                         "obj:ADSO:ZSRC obj:DTPA:ZDTP_B",
                                         "obj:DTPA:ZDTP_B obj:ADSO:ZTGT_B"});
    CHECK(ids.size() == 4);  // still an id per edge
}

TEST_CASE("BwExportInfoarea: says which infoareas lie below the depth", "[adt][bw][export]") {
    MockAdtSession mock;
    const auto area = [](const std::string& name) {
        return Result<HttpResponse, Error>::Ok({200, {},
            "<feed xmlns=\"http://www.w3.org/2005/Atom\" "
            "xmlns:bwModel=\"http://www.sap.com/bw/modeling\"><entry><title>x</title>"
            "<id>/area/" + name + "</id><content><bwModel:object objectName=\"" + name +
            "\" objectType=\"AREA\"/></content></entry></feed>"});
    };
    mock.EnqueueGet(area("0SUB"));
    mock.EnqueueGet(area("0DEEP"));
    BwExportOptions options;
    options.infoarea_name = "0AREA";
    options.max_depth = 1;
    auto result = BwExportInfoarea(mock, options);
    REQUIRE(result.IsOk());
    CHECK(result.Value().cut_areas == std::vector<std::string>{"0DEEP"});
    CHECK(result.Value().incomplete_lists.empty());
    REQUIRE(result.Value().warnings.size() == 1);
    CHECK(result.Value().warnings[0].find("0DEEP") != std::string::npos);
}

// ---------------------------------------------------------------------------
// Data flow from the where-used lists of a live system (A4H, SAP_BW 816), which
// serves no TRFN or DTP document: the users of an ADSO include the
// transformation that writes into it.
// ---------------------------------------------------------------------------
namespace {

// Answers by the path, so that the order of the reads does not matter.
class FlowSap : public MockAdtSession {
public:
    Result<HttpResponse, Error> Get(std::string_view path, const HttpHeaders&) override {
        std::string lower(path);
        for (auto& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        requests.push_back(lower);
        for (const auto& [part, fixture] : routes) {
            if (lower.find(part) == std::string::npos) continue;
            if (!broken.empty() && lower.find(broken) != std::string::npos) {
                return Result<HttpResponse, Error>::Ok({500, {}, ""});
            }
            return Result<HttpResponse, Error>::Ok({200, {}, LoadFixture("bw/" + fixture)});
        }
        return Result<HttpResponse, Error>::Ok({404, {}, ""});
    }

    // No data preview.
    Result<HttpResponse, Error> Post(std::string_view, std::string_view, std::string_view,
                                     const HttpHeaders&) override {
        return Result<HttpResponse, Error>::Ok({404, {}, ""});
    }

    // The first match wins: an association is asked for after the object name.
    std::vector<std::pair<std::string, std::string>> routes = {
        {"infoproviderstructure/area/zerpl_lineage/hcpr", "live_nodes_ZERPL_LINEAGE_hcpr.xml"},
        {"infoproviderstructure/area/zerpl_lineage/adso", "live_nodes_ZERPL_LINEAGE_adso.xml"},
        {"infoproviderstructure/area/zerpl_lineage", "live_nodes_ZERPL_LINEAGE.xml"},
        {"objectname=zerpl_sal&objectversion=a&association=005",
         "live_xref_adso_ZERPL_SAL_receive.xml"},
        {"objecttype=adso&objectname=zerpl_sal", "live_xref_adso_ZERPL_SAL.xml"},
        {"objecttype=hcpr&objectname=zerpl_hcpr", "live_xref_hcpr_ZERPL_HCPR.xml"},
        {"objecttype=trfn&objectname=0kc49aevdjsqdzreql9b8vexegog4zsg&objectversion=a&association=005",
         "live_xref_trfn_ZERPL_receive.xml"},
        {"objecttype=trfn&objectname=0kc49aevdjsqdzreql9b8vexegog4zsg&objectversion=a&association=004",
         "live_xref_trfn_ZERPL_send.xml"},
        {"objecttype=dtpa&objectname=dtp_04tfnxdaavgwbnwq0ftevojmx&objectversion=a&association=005",
         "live_xref_dtp_ZERPL_receive.xml"},
        {"objecttype=dtpa&objectname=dtp_04tfnxdaavgwbnwq0ftevojmx&objectversion=a&association=004",
         "live_xref_dtp_ZERPL_send.xml"},
        {"/modeling/adso/zerpl_sal/", "live_adso_ZERPL_SAL.xml"},
        {"/modeling/hcpr/zerpl_hcpr/", "live_hcpr_ZERPL_HCPR.xml"},
        {"/modeling/rsds/zerpl_ds_sales/zerpl_file/", "live_rsds_ZERPL_DS_SALES.xml"},
        {"/modeling/query/zerpl_q_sales/", "live_query_ZERPL_Q_SALES.xml"},
    };
    std::string broken;
    std::vector<std::string> requests;
};

std::set<std::string> FlowEdges(const BwInfoareaExport& exp) {
    std::set<std::string> out;
    for (const auto& e : exp.dataflow_edges) out.insert(e.from + " " + e.type + " " + e.to);
    return out;
}

const std::string kTrfn = "0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG";
const std::string kDtp = "DTP_04TFNXDAAVGWBNWQ0FTEVOJMX";

BwExportOptions FlowOptions() {
    BwExportOptions opts;
    opts.infoarea_name = "ZERPL_LINEAGE";
    opts.include_queries = false;
    opts.include_iobj_details = false;
    return opts;
}

}  // namespace

TEST_CASE("BwExportInfoarea: the writers in a where-used list point into the provider",
          "[adt][bw][export]") {
    FlowSap sap;
    auto result = BwExportInfoarea(sap, FlowOptions());
    REQUIRE(result.IsOk());
    const auto& exp = result.Value();

    CHECK(FlowEdges(exp) == std::set<std::string>{
                                "ZERPL_DS_SALES lineage " + kTrfn,
                                kTrfn + " lineage ZERPL_SAL",
                                "ZERPL_DS_SALES lineage " + kDtp,
                                kDtp + " lineage ZERPL_SAL",
                                "ZERPL_SAL xref ZERPL_HCPR",
                                "ZERPL_HCPR xref ZERPL_Q_SALES",
                            });
    CHECK(exp.incomplete_lists.empty());

    bool source_read = false;
    for (const auto& obj : exp.objects) {
        if (obj.type != "RSDS") continue;
        CHECK(obj.name == "ZERPL_DS_SALES");
        CHECK(obj.fields.size() == 6);
        source_read = obj.definition == BwDefinition::Read;
    }
    CHECK(source_read);
    // The system has no documents for the transformation and the DTPs: each
    // says so, once per type a warning does, and the area stays complete.
    int unavailable = 0;
    for (const auto& obj : exp.objects) {
        if (obj.type != "TRFN" && obj.type != "DTPA") continue;
        CHECK(obj.definition == BwDefinition::Mentioned);
        CHECK(obj.details_unavailable.find("not available from this system") !=
              std::string::npos);
        CHECK(obj.details_unavailable_status == 404);
        ++unavailable;
    }
    CHECK(unavailable >= 2);
    CHECK(std::count_if(exp.warnings.begin(), exp.warnings.end(), [](const std::string& w) {
              return w.find("not available from this system") != std::string::npos;
          }) == 2);
}

TEST_CASE("BwExportInfoarea: without the direction of a writer no edge is guessed",
          "[adt][bw][export]") {
    FlowSap sap;
    sap.broken = "association=";  // the lists that say the direction
    auto result = BwExportInfoarea(sap, FlowOptions());
    REQUIRE(result.IsOk());
    const auto& exp = result.Value();

    CHECK(FlowEdges(exp) == std::set<std::string>{"ZERPL_SAL xref ZERPL_HCPR",
                                                  "ZERPL_HCPR xref ZERPL_Q_SALES"});
    CHECK_FALSE(exp.incomplete_lists.empty());
}

TEST_CASE("BwExportInfoarea: every end of a dataflow edge is a node",
          "[adt][bw][export]") {
    FlowSap sap;
    auto result = BwExportInfoarea(sap, FlowOptions());
    REQUIRE(result.IsOk());
    std::set<std::string> nodes;
    for (const auto& node : result.Value().dataflow_nodes) nodes.insert(node.id);
    for (const auto& edge : result.Value().dataflow_edges) {
        INFO(edge.from << " -> " << edge.to);
        CHECK(nodes.count(edge.from) == 1);
        CHECK(nodes.count(edge.to) == 1);
    }
}

namespace {

// A CompositeProvider fed by an ADSO through a DTP, read by a query.
BwInfoareaExport FlowedComposite() {
    BwInfoareaExport exp;
    exp.infoarea = "ZAREA";
    const auto add = [&exp](const std::string& name, const std::string& type,
                            const std::string& description) {
        BwExportedObject obj;
        obj.name = name;
        obj.type = type;
        obj.description = description;
        exp.objects.push_back(obj);
    };
    add("ZSTORE", "ADSO", "Store");
    add("ZCOMP", "HCPR", "Composite");
    add("DTP_X1", "DTPA", "Store to Composite");
    const auto edge = [&exp](const std::string& from, const std::string& to,
                             const std::string& from_type, const std::string& to_type) {
        BwLineageEdge e;
        e.from = from;
        e.to = to;
        e.attributes["from_type"] = from_type;
        e.attributes["to_type"] = to_type;
        exp.dataflow_edges.push_back(e);
    };
    edge("ZSTORE", "DTP_X1", "ADSO", "DTPA");
    edge("DTP_X1", "ZCOMP", "DTPA", "HCPR");
    edge("ZCOMP", "ZQUERY", "HCPR", "ELEM");
    for (const auto& [name, type] : std::vector<std::pair<std::string, std::string>>{
             {"ZSTORE", "ADSO"}, {"DTP_X1", "DTPA"}, {"ZCOMP", "HCPR"}, {"ZQUERY", "ELEM"}}) {
        BwLineageNode node;
        node.id = name;
        node.name = name;
        node.type = type;
        exp.dataflow_nodes.push_back(node);
    }
    return exp;
}

}  // namespace

TEST_CASE("BwRenderExportOpenMetadata: providers are tables and the dataflow is lineage",
          "[adt][bw][export]") {
    const auto om = nlohmann::json::parse(
        BwRenderExportOpenMetadataJson(FlowedComposite(), "bw", "A4H"));
    REQUIRE(om["tables"].size() == 2);
    CHECK(om["tables"][1]["name"] == "ZCOMP");
    CHECK(om["tables"][1]["tableType"] == "View");
    REQUIRE(om["lineage"].size() == 2);
    CHECK(om["lineage"][0]["fromEntity"] == "bw.A4H.ZAREA.ZCOMP");
    CHECK(om["lineage"][0]["toEntity"] == "bw.A4H.ZAREA.ZQUERY");
    CHECK(om["lineage"][1]["fromEntity"] == "bw.A4H.ZAREA.ZSTORE");
    CHECK(om["lineage"][1]["toEntity"] == "bw.A4H.ZAREA.ZCOMP");
    CHECK(om["lineage"][1]["via"] == "DTP_X1");
    CHECK(om["lineage"][1]["viaType"] == "DTP");
    REQUIRE(om["externalEntities"].size() == 1);
    CHECK(om["externalEntities"][0]["name"] == "ZQUERY");
}

TEST_CASE("BwRenderExportMermaid: a CompositeProvider and a DTP are labelled as such",
          "[adt][bw][export]") {
    const auto mmd = BwRenderExportMermaid(FlowedComposite());
    CHECK(mmd.find("subgraph CompositeProviders") != std::string::npos);
    CHECK(mmd.find("subgraph InfoCubes") == std::string::npos);
    CHECK(mmd.find("DTP_X1([\"DTP<br/>Store to Composite\"])") != std::string::npos);
}

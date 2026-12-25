#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_json.hpp>
#include <erpl_adt/adt/bw_query.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <algorithm>
#include <fstream>
#include <regex>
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

}  // namespace

TEST_CASE("BwReadQueryComponent: parses query-family references", "[adt][bw][query]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_query.xml")}));

    auto result = BwReadQueryComponent(mock, "QUERY", "ZQ_SALES");
    REQUIRE(result.IsOk());
    const auto& detail = result.Value();
    CHECK(detail.name == "ZQ_SALES");
    CHECK(detail.component_type == "QUERY");
    CHECK(detail.description == "Sales Query");
    CHECK(detail.info_provider == "ZCP_SALES");
    CHECK(detail.info_provider_type == "HCPR");
    REQUIRE(detail.references.size() == 5);
    CHECK(detail.references[0].name == "ZVAR_FISCYEAR");
    CHECK(detail.references[0].type == "VARIABLE");
}

TEST_CASE("BwReadQueryComponent: every component type has its own route", "[adt][bw][query]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_query.xml")}));

    auto result = BwReadQueryComponent(mock, "VARIABLE", "ZVAR_FISCYEAR");
    REQUIRE(result.IsOk());

    REQUIRE(mock.GetCallCount() == 1);
    const auto& call = mock.GetCalls()[0];
    CHECK(call.path == "/sap/bw/modeling/variable/zvar_fiscyear/a");
    CHECK(call.headers.at("Accept") ==
          "application/vnd.sap.bw.modeling.variable-v1_10_0+xml");
}

TEST_CASE("BwReadQueryComponent: 415 retries downgraded and generic Accept types",
          "[adt][bw][query]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({415, {}, "unsupported"}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({415, {}, "unsupported"}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_query.xml")}));

    auto result = BwReadQueryComponent(mock, "VARIABLE", "ZVAR_FISCYEAR");
    REQUIRE(result.IsOk());

    REQUIRE(mock.GetCallCount() == 3);
    CHECK(mock.GetCalls()[0].headers.at("Accept") ==
          "application/vnd.sap.bw.modeling.variable-v1_10_0+xml");
    CHECK(mock.GetCalls()[1].headers.at("Accept") ==
          "application/vnd.sap.bw.modeling.variable-v1_9_0+xml");
    CHECK(mock.GetCalls()[2].headers.at("Accept") == "application/xml");
}

TEST_CASE("BwReadQueryComponent: 415 after all fallbacks includes attempted Accept hint",
          "[adt][bw][query]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({415, {}, "unsupported"}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({415, {}, "unsupported"}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({415, {}, "unsupported"}));

    auto result = BwReadQueryComponent(mock, "FILTER", "ZFILTER_REGION");
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status == 415);
    REQUIRE(result.Error().hint.has_value());
    CHECK(result.Error().hint->find("application/vnd.sap.bw.modeling.filter-v1_9_0+xml") !=
          std::string::npos);
    CHECK(result.Error().hint->find("application/vnd.sap.bw.modeling.filter-v1_8_0+xml") !=
          std::string::npos);
    CHECK(result.Error().hint->find("application/xml") != std::string::npos);
}

TEST_CASE("BwReadQueryComponent: invalid type returns validation error", "[adt][bw][query]") {
    MockAdtSession mock;
    auto result = BwReadQueryComponent(mock, "ADSO", "ZQ_SALES");
    REQUIRE(result.IsErr());
    CHECK(result.Error().message.find("Unsupported query component type") != std::string::npos);
}

TEST_CASE("BwReadQueryComponent: parses SAP Qry:queryResource structure", "[adt][bw][query]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/live_query_0D_FC_NW_C01_Q0007.xml")}));

    auto result = BwReadQueryComponent(mock, "QUERY", "0D_FC_NW_C01_Q0007");
    REQUIRE(result.IsOk());
    const auto& detail = result.Value();
    CHECK(detail.name == "0D_FC_NW_C01_Q0007");
    CHECK(detail.description == "Monthly Sales by Product Group (Dyn. Date)");
    CHECK(detail.info_provider == "0D_NW_C01");
    CHECK(detail.references.empty() == false);

    bool found_variable = false;
    bool found_dimension = false;
    for (const auto& ref : detail.references) {
        if (ref.type == "VARIABLE" && ref.name == "0D_NW_ACTCMON") {
            found_variable = true;
        }
        if (ref.type == "DIMENSION" && ref.name == "0D_NW_PROD__0D_NW_PRDGP") {
            found_dimension = true;
        }
    }
    CHECK(found_variable);
    CHECK(found_dimension);
}

TEST_CASE("BwReadQueryComponent: renders filter member values, not just the "
          "characteristic name",
          "[adt][bw][query]") {
    // Real captured traffic: 0D_NW_SORG is filtered to 5 sales orgs, each
    // with a human-readable fromValueDesc (Berlin/London/Paris/New York/
    // San Francisco) — previously only the characteristic name survived,
    // the actual filtered values were parsed by nothing and discarded.
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/live_query_0D_FC_NW_C01_Q0007.xml")}));

    auto result = BwReadQueryComponent(mock, "QUERY", "0D_FC_NW_C01_Q0007");
    REQUIRE(result.IsOk());

    bool found = false;
    for (const auto& ref : result.Value().references) {
        if (ref.type == "FILTER_FIELD" && ref.name == "0D_NW_SORG") {
            found = true;
            const auto it = ref.attributes.find("formula");
            REQUIRE(it != ref.attributes.end());
            CHECK(it->second ==
                  "IN (1514 \"Berlin\", 1552 \"London\", 1592 \"Paris\", "
                  "1612 \"New York\", 1614 \"San Francisco\")");
        }
    }
    CHECK(found);
}

TEST_CASE("BwReadQueryComponent: renders variable semantics (processing "
          "type, mandatory/optional, default)",
          "[adt][bw][query]") {
    // Real captured traffic: 0D_NW_ACTCMON is a SAPExit-processed, Optional,
    // SingleValue variable. Its <defaultValues> select nothing; the "1" in
    // <defaultHint> is SAP's type hint, not a value of the characteristic.
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/live_query_0D_FC_NW_C01_Q0007.xml")}));

    auto result = BwReadQueryComponent(mock, "QUERY", "0D_FC_NW_C01_Q0007");
    REQUIRE(result.IsOk());

    bool found = false;
    for (const auto& ref : result.Value().references) {
        if (ref.type == "VARIABLE" && ref.name == "0D_NW_ACTCMON") {
            found = true;
            const auto it = ref.attributes.find("formula");
            REQUIRE(it != ref.attributes.end());
            CHECK(it->second == "SAPExit, optional, SingleValue");
            CHECK(ref.attributes.count("default_values") == 0);
            CHECK(ref.attributes.at("default_hint") == "1");
        }
    }
    CHECK(found);
}

TEST_CASE("BwReadQueryComponent: renders a calculated key figure's formula",
          "[adt][bw][query]") {
    // Real captured traffic: standalone CKF 0TCTHP24_CK_100, whose own
    // formula references another CKF (0TCTHP24_CK_109) by GUID via
    // FormulaMemberOperand — exercises both the InfoObject-operand and the
    // GUID cross-reference resolution paths in one fixture.
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_query_ckf.xml")}));

    auto result = BwReadQueryComponent(mock, "CKF", "0TCTHP24_CK_100");
    REQUIRE(result.IsOk());
    const auto& detail = result.Value();

    bool found_nested_ckf = false;
    for (const auto& ref : detail.references) {
        if (ref.name == "0TCTHP24_CK_109" && ref.type == "CALCULATEDMEASURE") {
            found_nested_ckf = true;
            const auto it = ref.attributes.find("formula");
            REQUIRE(it != ref.attributes.end());
            CHECK(it->second == "0TCTDURTION / 0TCTSTAUIK [exception: SUM]");
        }
    }
    CHECK(found_nested_ckf);
}

TEST_CASE("BwReadQueryComponent: renders a restricted key figure's restriction",
          "[adt][bw][query]") {
    // Real captured traffic: standalone CKF 0TCT_CKF_Q0107_02 with RKF
    // subcomponent 0TCT_MCWS_RK101 — a base key figure restricted by one
    // characteristic value.
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_query_rkf.xml")}));

    auto result = BwReadQueryComponent(mock, "CKF", "0TCT_CKF_Q0107_02");
    REQUIRE(result.IsOk());
    const auto& detail = result.Value();

    bool found_rkf = false;
    for (const auto& ref : detail.references) {
        if (ref.name == "0TCT_MCWS_RK101" && ref.type == "RESTRICTEDMEASURE") {
            found_rkf = true;
            const auto it = ref.attributes.find("formula");
            REQUIRE(it != ref.attributes.end());
            CHECK(it->second == "0TCTLPROOCC WHERE 0TCTBWOTYPE = AINX");
        }
    }
    CHECK(found_rkf);
}

// ---------------------------------------------------------------------------
// Selection rendering: operators, exclusions, variables, shifts, components.
// The fixtures are trimmed captures of delivered queries (0TCT*, 0D_FC*).
// ---------------------------------------------------------------------------

namespace {

std::string RenderedFormula(const std::string& body, const std::string& ref_name,
                            const std::string& ref_type) {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, body}));
    auto result = BwReadQueryComponent(mock, "QUERY", "ZQ");
    REQUIRE(result.IsOk());
    for (const auto& ref : result.Value().references) {
        if (ref.name == ref_name && ref.type == ref_type) {
            const auto it = ref.attributes.find("formula");
            return it == ref.attributes.end() ? "<none>" : it->second;
        }
    }
    return "<no such reference>";
}

}  // namespace

TEST_CASE("BwReadQueryComponent: a restriction keeps its comparison operator",
          "[adt][bw][query]") {
    const auto xml = LoadFixture("bw/live_query_0TCT_MC01_Q0201_trimmed.xml");
    CHECK(RenderedFormula(xml, "0TCT_MC01_RK210", "RESTRICTEDMEASURE").find(" <= 5") !=
          std::string::npos);
    CHECK(RenderedFormula(xml, "0TCT_MC01_RK212", "RESTRICTEDMEASURE").find(
              " BETWEEN 11 AND 60") != std::string::npos);
    CHECK(RenderedFormula(xml, "0TCT_MC01_RK213", "RESTRICTEDMEASURE").find(" > 60") !=
          std::string::npos);
}

TEST_CASE("BwReadQueryComponent: an excluded value is not rendered as selected",
          "[adt][bw][query]") {
    const auto xml = LoadFixture("bw/live_query_0TCT_MC11_Q0200_trimmed.xml");
    CHECK(RenderedFormula(xml, "0TCT_MC11_RK104", "RESTRICTEDMEASURE") ==
          "0TCTREQERR WHERE 0TCTBWOTYPE = CUBE AND 0TCTLSTAGRQ NOT IN (# \"Not Assigned\")");
    CHECK(RenderedFormula(xml, "0TCTSYSID", "FILTER_FIELD") == "NOT IN (# \"Not assigned\")");
}

TEST_CASE("BwReadQueryComponent: a selection by variable is not dropped",
          "[adt][bw][query]") {
    const auto xml = LoadFixture("bw/live_query_0TCT_MC23_Q0101_trimmed.xml");
    CHECK(RenderedFormula(xml, "0TCT_MC23_RK204", "RESTRICTEDMEASURE") ==
          "0TCTRECORDS WHERE 0TCTTIMSTMP = 0I_48CTS");
    CHECK(RenderedFormula(xml, "0TCTSYSID", "FILTER_FIELD") == "0P_SYSID");
}

TEST_CASE("BwReadQueryComponent: restriction on another key figure, with a shifted variable",
          "[adt][bw][query]") {
    const auto xml = LoadFixture("bw/live_query_0TCT_MCA1_Q0111_XLCS_trimmed.xml");
    CHECK(RenderedFormula(xml, "0TCT_MCA1_RK323", "RESTRICTEDMEASURE") ==
          "0TCT_MCA1_CK310 WHERE 0CALDAY BETWEEN 0DAT - 2 AND 0DAT");
}

TEST_CASE("BwReadQueryComponent: a hierarchy node selection is named as one",
          "[adt][bw][query]") {
    const auto xml = LoadFixture("bw/live_query_0D_FC_AE_TMPHRJN_Q001_trimmed.xml");
    const auto formula = RenderedFormula(xml, "0D_FC_SEMP", "FILTER_FIELD");
    CHECK(formula.find("node ") != std::string::npos);
}

TEST_CASE("BwReadQueryComponent: several values, exclusions and an unknown operator",
          "[adt][bw][query]") {
    // Hand-made: the trial system has no selection that mixes these.
    const std::string open =
        "<Qry:queryResource xmlns:Qry=\"http://www.sap.com/bw/Query.ecore\" "
        "xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">";
    const auto token = [](const std::string& op, const std::string& value,
                          const std::string& exclude = "false") {
        return "<Qry:tokens xsi:type=\"Qry:SelectionRange\" selectionType=\"areaSelection\" "
               "operator=\"" + op + "\" exclude=\"" + exclude + "\"><Qry:fromValue><Qry:value>" +
               value + "</Qry:value></Qry:fromValue></Qry:tokens>";
    };
    const auto tokens = token("Equal", "A") + token("Equal", "B") +
                        token("GreaterThan", "M") + token("Equal", "C", "true") +
                        token("MatchesPattern", "Z*");
    const auto xml = open +
        "<Qry:subComponents xsi:type=\"Qry:RestrictedMeasure\" technicalName=\"RK\">"
        "<Qry:member xsi:type=\"Qry:MemberSelection\">"
        "<Qry:groups infoObject=\"1KYFNM\"><Qry:tokens selectionType=\"keyFigure\" "
        "operator=\"Equal\"><Qry:fromValue><Qry:value>KF</Qry:value></Qry:fromValue></Qry:tokens>"
        "</Qry:groups><Qry:groups infoObject=\"CH\">" + tokens + "</Qry:groups></Qry:member>"
        "</Qry:subComponents><Qry:mainComponent xsi:type=\"Qry:Query\"><Qry:filter>"
        "<Qry:selections infoObject=\"CH\">" + tokens + "</Qry:selections>"
        "<Qry:selections infoObject=\"GT\">" + token("GreaterThan", "10") + "</Qry:selections>"
        "</Qry:filter></Qry:mainComponent></Qry:queryResource>";

    CHECK(RenderedFormula(xml, "RK", "RESTRICTEDMEASURE") ==
          "KF WHERE CH IN (A, B, > M, MatchesPattern Z*) AND CH NOT IN (C)");
    CHECK(RenderedFormula(xml, "CH", "FILTER_FIELD") ==
          "IN (A, B, > M, MatchesPattern Z*) AND NOT IN (C)");
    CHECK(RenderedFormula(xml, "GT", "FILTER_FIELD") == "> 10");
}

TEST_CASE("BwBuildQueryGraph: emits normalized nodes/edges contract", "[adt][bw][query]") {
    BwQueryComponentDetail detail;
    detail.name = "ZQ_SALES";
    detail.component_type = "QUERY";
    detail.description = "Sales Query";
    detail.info_provider = "ZCP_SALES";
    detail.info_provider_type = "HCPR";
    detail.attributes["foo"] = "bar";
    detail.references.push_back(BwQueryComponentRef{
        "ZVAR_FISCYEAR", "VARIABLE", "subcomponent", {{"xsi:type", "Qry:Variable"}}});
    detail.references.push_back(BwQueryComponentRef{
        "0CALMONTH", "DIMENSION", "columns", {}});

    const auto graph = BwBuildQueryGraph(detail);
    CHECK(graph.schema_version == "1.0");
    CHECK(graph.root_node_id == "Q_QUERY_ZQ_SALES");
    REQUIRE(graph.nodes.size() == 3);
    REQUIRE(graph.edges.size() == 2);
    CHECK(graph.nodes[0].id == graph.root_node_id);
    CHECK(graph.nodes[0].type == "QUERY");
    CHECK(graph.nodes[0].name == "ZQ_SALES");
    CHECK(graph.nodes[0].label.find("Sales Query") != std::string::npos);
    CHECK(graph.edges[0].from == graph.root_node_id);
    CHECK(graph.edges[0].to == "R1");
    CHECK(graph.edges[0].type == "depends_on");
    CHECK(graph.edges[0].role == "subcomponent");
}

TEST_CASE("BwRenderQueryGraphMermaid: deterministic order with escaping and subgraphs",
          "[adt][bw][query]") {
    BwQueryGraph graph;
    graph.root_node_id = "Q_QUERY_ZQ_SALES";
    graph.nodes = {
        {"R2", "DIMENSION", "0CALMONTH", "columns", "DIMENSION: 0CALMONTH", {}},
        {"Q_QUERY_ZQ_SALES", "QUERY", "ZQ_SALES", "root", "ZQ_SALES\\nSales \"Query\"", {}},
        {"R1", "VARIABLE", "ZVAR_FISCYEAR", "subcomponent", "VARIABLE: ZVAR_FISCYEAR", {}},
    };
    graph.edges = {
        {"E2", "Q_QUERY_ZQ_SALES", "R2", "depends_on", "columns", {}},
        {"E1", "Q_QUERY_ZQ_SALES", "R1", "depends_on", "subcomponent", {}},
    };

    BwQueryMermaidOptions options;
    options.layout = "compact";
    const auto mermaid = BwRenderQueryGraphMermaid(graph, options);
    CHECK(mermaid.rfind("graph TD", 0) == 0);
    CHECK(mermaid.find("subgraph Query") != std::string::npos);
    CHECK(mermaid.find("subgraph References") != std::string::npos);
    CHECK(mermaid.find("Sales \\\"Query\\\"") != std::string::npos);
    CHECK(mermaid.find("E1") == std::string::npos);  // Edge IDs are not rendered.

    const auto p_r1 = mermaid.find("R1[");
    const auto p_r2 = mermaid.find("R2[");
    REQUIRE(p_r1 != std::string::npos);
    REQUIRE(p_r2 != std::string::npos);
    CHECK(p_r1 < p_r2);
}

TEST_CASE("BwRenderQueryGraphMermaid: detailed layout emits role subgraphs and LR direction",
          "[adt][bw][query]") {
    BwQueryGraph graph;
    graph.root_node_id = "N_QUERY_ZQ_SALES";
    graph.nodes = {
        {"N_QUERY_ZQ_SALES", "QUERY", "ZQ_SALES", "root", "ZQ_SALES", {}},
        {"N_DIM_0CALMONTH", "DIMENSION", "0CALMONTH", "columns", "DIMENSION: 0CALMONTH", {}},
        {"N_VAR_ZVAR_FY", "VARIABLE", "ZVAR_FY", "subcomponent", "VARIABLE: ZVAR_FY", {}},
        {"N_FIL_ZF", "FILTER", "ZF", "filter", "FILTER: ZF", {}},
    };
    graph.edges = {
        {"E1", "N_QUERY_ZQ_SALES", "N_DIM_0CALMONTH", "depends_on", "columns", {}},
        {"E2", "N_QUERY_ZQ_SALES", "N_VAR_ZVAR_FY", "depends_on", "subcomponent", {}},
        {"E3", "N_VAR_ZVAR_FY", "N_FIL_ZF", "depends_on", "filter", {}},
    };

    BwQueryMermaidOptions options;
    options.layout = "detailed";
    options.direction = "LR";
    const auto mermaid = BwRenderQueryGraphMermaid(graph, options);

    CHECK(mermaid.rfind("graph LR", 0) == 0);
    CHECK(mermaid.find("subgraph Columns") != std::string::npos);
    CHECK(mermaid.find("subgraph Filters") != std::string::npos);
    CHECK(mermaid.find("subgraph Subcomponents") != std::string::npos);
    CHECK(mermaid.find("classDef query") != std::string::npos);
    CHECK(mermaid.find("class N_QUERY_ZQ_SALES query;") != std::string::npos);
}

TEST_CASE("BwReduceQueryGraph: summarizes high-degree role nodes with stable summary ID",
          "[adt][bw][query]") {
    BwQueryGraph graph;
    graph.root_node_id = "N_QUERY_ZQ_SALES";
    graph.nodes = {
        {"N_QUERY_ZQ_SALES", "QUERY", "ZQ_SALES", "root", "ZQ_SALES", {}},
        {"N_FILTER_A", "FILTER", "A", "filter", "FILTER: A", {}},
        {"N_FILTER_B", "FILTER", "B", "filter", "FILTER: B", {}},
        {"N_FILTER_C", "FILTER", "C", "filter", "FILTER: C", {}},
        {"N_COL_1", "DIMENSION", "0CALMONTH", "columns", "DIMENSION: 0CALMONTH", {}},
    };
    graph.edges = {
        {"E1", "N_QUERY_ZQ_SALES", "N_FILTER_A", "depends_on", "filter", {}},
        {"E2", "N_QUERY_ZQ_SALES", "N_FILTER_B", "depends_on", "filter", {}},
        {"E3", "N_QUERY_ZQ_SALES", "N_FILTER_C", "depends_on", "filter", {}},
        {"E4", "N_QUERY_ZQ_SALES", "N_COL_1", "depends_on", "columns", {}},
    };

    BwQueryGraphReduceOptions options;
    options.focus_role = "filter";
    options.max_nodes_per_role = 1;
    const auto reduced = BwReduceQueryGraph(graph, options);

    const auto& reduced_graph = reduced.first;
    const auto& reduction = reduced.second;
    CHECK(reduction.applied);
    CHECK(reduction.focus_role.has_value());
    CHECK(*reduction.focus_role == "filter");
    CHECK(reduction.max_nodes_per_role == 1);
    REQUIRE(reduction.summaries.size() == 1);
    CHECK(reduction.summaries[0].summary_node_id == "S_FILTER_MORE");
    REQUIRE(reduction.summaries[0].omitted_node_ids.size() == 2);
    REQUIRE(reduction.summaries[0].kept_node_ids.size() == 1);

    bool has_summary_node = false;
    bool has_omitted_node = false;
    for (const auto& node : reduced_graph.nodes) {
        if (node.id == "S_FILTER_MORE") {
            has_summary_node = true;
            CHECK(node.attributes.at("synthetic") == "true");
        }
        if (node.id == "N_FILTER_B" || node.id == "N_FILTER_C") {
            has_omitted_node = true;
        }
    }
    CHECK(has_summary_node);
    CHECK_FALSE(has_omitted_node);
}

TEST_CASE("BwMergeQueryAndLineageGraphs: composes upstream nodes and bridge edge",
          "[adt][bw][query]") {
    BwQueryGraph query_graph;
    query_graph.root_node_id = "N_QUERY_ZQ_SALES";
    query_graph.nodes = {
        {"N_QUERY_ZQ_SALES", "QUERY", "ZQ_SALES", "root", "ZQ_SALES", {}},
    };

    BwQueryComponentDetail detail;
    detail.name = "ZQ_SALES";
    detail.component_type = "QUERY";
    detail.info_provider = "ZCP_SALES";
    detail.info_provider_type = "HCPR";

    BwLineageGraph lineage;
    lineage.root_type = "DTPA";
    lineage.root_name = "DTP_ZSALES";
    lineage.nodes = {
        {"DTP", "DTPA", "DTP_ZSALES", "root", "/dtp", "A", {}},
        {"TRFN", "TRFN", "TRFN_ZSALES", "transformation", "/trfn", "A", {}},
    };
    lineage.edges = {
        {"LE1", "DTP", "TRFN", "dtp_to_trfn", {}},
    };
    lineage.warnings.push_back("partial xref");

    const auto merged = BwMergeQueryAndLineageGraphs(query_graph, detail, lineage);
    CHECK(merged.provenance.empty() == false);
    CHECK(merged.provenance.back() == "bw.lineage.compose");
    CHECK(merged.warnings.empty() == false);
    CHECK(merged.warnings.back().find("upstream lineage:") != std::string::npos);

    bool has_provider = false;
    bool has_bridge = false;
    bool has_upstream_edge = false;
    for (const auto& n : merged.nodes) {
        if (n.id == "N_PROVIDER_ZCP_SALES") has_provider = true;
    }
    for (const auto& e : merged.edges) {
        if (e.type == "upstream_bridge") has_bridge = true;
        if (e.type == "upstream_lineage") has_upstream_edge = true;
    }
    CHECK(has_provider);
    CHECK(has_bridge);
    CHECK(has_upstream_edge);
}

TEST_CASE("BwMergeQueryAndLineageGraphs: keeps lineage provenance and dedupes repeated branch nodes",
          "[adt][bw][query]") {
    BwQueryGraph query_graph;
    query_graph.root_node_id = "N_QUERY_ZQ_SALES";
    query_graph.nodes = {
        {"N_QUERY_ZQ_SALES", "QUERY", "ZQ_SALES", "root", "ZQ_SALES", {}},
    };

    BwQueryComponentDetail detail;
    detail.name = "ZQ_SALES";
    detail.component_type = "QUERY";
    detail.info_provider = "ZCP_SALES";
    detail.info_provider_type = "HCPR";

    BwLineageGraph lineage;
    lineage.root_type = "DTPA";
    lineage.root_name = "DTP_ZSALES";
    lineage.nodes = {
        {"DTP", "DTPA", "DTP_ZSALES", "root", "/dtp", "A", {}},
        {"TRFN", "TRFN", "TRFN_ZSALES", "transformation", "/trfn", "A", {}},
    };
    lineage.edges = {
        {"LE1", "DTP", "TRFN", "dtp_to_trfn", {}},
    };
    lineage.provenance = {
        {"BwReadDtpDetail", "/sap/bw/modeling/dtpa/DTP_ZSALES/a", "ok"},
        {"BwReadTransformation", "/sap/bw/modeling/trfn/TRFN_ZSALES/a", "ok"},
    };

    auto merged = BwMergeQueryAndLineageGraphs(query_graph, detail, lineage);
    const auto node_count_after_first = merged.nodes.size();
    const auto edge_count_after_first = merged.edges.size();

    merged = BwMergeQueryAndLineageGraphs(merged, detail, lineage);
    CHECK(merged.nodes.size() == node_count_after_first);
    CHECK(merged.edges.size() == edge_count_after_first);

    bool has_lineage_provenance = false;
    for (const auto& p : merged.provenance) {
        if (p.find("lineage:BwReadDtpDetail:ok:/sap/bw/modeling/dtpa/DTP_ZSALES/a") !=
            std::string::npos) {
            has_lineage_provenance = true;
            break;
        }
    }
    CHECK(has_lineage_provenance);
}

TEST_CASE("BwAnalyzeQueryGraph: reports fanout and summary ergonomics flags",
          "[adt][bw][query]") {
    BwQueryGraph graph;
    graph.root_node_id = "ROOT";
    graph.nodes.push_back({"ROOT", "QUERY", "ZQ", "root", "ZQ", {}});
    graph.nodes.push_back({"S_FILTER_MORE", "SUMMARY", "+5", "filter", "SUMMARY", {}});
    for (int i = 0; i < 21; ++i) {
        const auto id = "N" + std::to_string(i);
        graph.nodes.push_back({id, "FILTER", id, "filter", id, {}});
        graph.edges.push_back({"E" + std::to_string(i), "ROOT", id, "depends_on", "filter", {}});
    }

    const auto metrics = BwAnalyzeQueryGraph(graph);
    CHECK(metrics.node_count == graph.nodes.size());
    CHECK(metrics.edge_count == graph.edges.size());
    CHECK(metrics.max_out_degree == 21);
    CHECK(metrics.summary_node_count == 1);
    CHECK_FALSE(metrics.high_fanout_node_ids.empty());
    CHECK(std::find(metrics.ergonomics_flags.begin(), metrics.ergonomics_flags.end(),
                    "high_fanout") != metrics.ergonomics_flags.end());
    CHECK(std::find(metrics.ergonomics_flags.begin(), metrics.ergonomics_flags.end(),
                    "summary_nodes_present") != metrics.ergonomics_flags.end());
}

TEST_CASE("BwAssembleQueryGraph: recursively resolves query-family references with dedupe",
          "[adt][bw][query]") {
    MockAdtSession mock;
    const std::string root_xml =
        "<?xml version=\"1.0\"?>"
        "<query:query xmlns:query=\"http://www.sap.com/bw/modeling/query\""
        " name=\"ZQ_SALES\" description=\"Sales Query\">"
        "  <components>"
        "    <member name=\"ZVAR_FISCYEAR\" type=\"VARIABLE\" role=\"SELECTION\"/>"
        "    <member name=\"ZRKF_MARGIN\" type=\"RKF\" role=\"COLUMN\"/>"
        "  </components>"
        "</query:query>";
    const std::string variable_xml =
        "<?xml version=\"1.0\"?>"
        "<query:variable xmlns:query=\"http://www.sap.com/bw/modeling/query\""
        " name=\"ZVAR_FISCYEAR\" description=\"Fiscal Year Variable\">"
        "  <components>"
        "    <member name=\"ZFILTER_REGION\" type=\"FILTER\" role=\"FILTER\"/>"
        "    <member name=\"ZRKF_MARGIN\" type=\"RKF\" role=\"USAGE\"/>"
        "  </components>"
        "</query:variable>";
    const std::string rkf_xml =
        "<?xml version=\"1.0\"?>"
        "<query:rkf xmlns:query=\"http://www.sap.com/bw/modeling/query\""
        " name=\"ZRKF_MARGIN\" description=\"Margin\"/>";
    const std::string filter_xml =
        "<?xml version=\"1.0\"?>"
        "<query:filter xmlns:query=\"http://www.sap.com/bw/modeling/query\""
        " name=\"ZFILTER_REGION\" description=\"Region\"/>";

    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, root_xml}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, rkf_xml}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, variable_xml}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, filter_xml}));

    auto result = BwAssembleQueryGraph(mock, "query", "ZQ_SALES");
    REQUIRE(result.IsOk());
    const auto& graph = result.Value();

    CHECK(graph.root_node_id == "N_QUERY_ZQ_SALES");
    REQUIRE(graph.nodes.size() == 4);
    REQUIRE(graph.edges.size() == 4);
    CHECK(graph.warnings.empty());
}

TEST_CASE("BwAssembleQueryGraph: partial subcomponent failures become warnings",
          "[adt][bw][query]") {
    MockAdtSession mock;
    const std::string root_xml =
        "<?xml version=\"1.0\"?>"
        "<query:query xmlns:query=\"http://www.sap.com/bw/modeling/query\""
        " name=\"ZQ_SALES\">"
        "  <components>"
        "    <member name=\"ZVAR_MISSING\" type=\"VARIABLE\" role=\"SELECTION\"/>"
        "  </components>"
        "</query:query>";
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, root_xml}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, "<error/>"}));

    auto result = BwAssembleQueryGraph(mock, "query", "ZQ_SALES");
    REQUIRE(result.IsOk());
    const auto& graph = result.Value();

    REQUIRE(graph.nodes.size() == 2);
    REQUIRE(graph.edges.size() == 1);
    REQUIRE_FALSE(graph.warnings.empty());
    CHECK(graph.warnings[0].find("Failed to resolve VARIABLE ZVAR_MISSING") != std::string::npos);
}

TEST_CASE("BwAssembleQueryGraph: root not found propagates NotFound error",
          "[adt][bw][query]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {404, {}, "<e><message>Object ZQ_DOES_NOT_EXIST not found</message></e>"}));

    auto result = BwAssembleQueryGraph(mock, "query", "ZQ_DOES_NOT_EXIST");
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::NotFound);
    CHECK(result.Error().message.find("not found") != std::string::npos);
}

TEST_CASE("BwRenderQueryGraphMermaid: a partial diagram says so", "[adt][bw][query]") {
    BwQueryGraph graph;
    BwQueryMermaidOptions options;
    CHECK(BwRenderQueryGraphMermaid(graph, options).find("%% warning:") == std::string::npos);
    graph.warnings = {"Failed to resolve VARIABLE Z:\r\nHTTP 406"};
    const auto mmd = BwRenderQueryGraphMermaid(graph, options);
    CHECK(mmd.rfind("graph TD\n%% warning: Failed to resolve VARIABLE Z:  HTTP 406\n", 0) == 0);
}

// ---------------------------------------------------------------------------
// Structured behaviour: exception aggregation, main definition, local members.
// ---------------------------------------------------------------------------

namespace {

BwQueryComponentDetail Component(const std::string& type, const std::string& fixture) {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, LoadFixture("bw/" + fixture)}));
    auto result = BwReadQueryComponent(mock, type, "ZQ");
    REQUIRE(result.IsOk());
    return std::move(result).Value();
}

}  // namespace

TEST_CASE("BwReadQueryComponent: the main key figure's own definition", "[adt][bw][query]") {
    const auto d = Component("CKF", "bw_object_query_rkf.xml");
    REQUIRE(d.definition.has_value());
    CHECK(d.definition->name == "0TCT_CKF_Q0107_02");
    CHECK(d.definition->kind == "formula");
    CHECK(d.definition->formula == "0TCT_MCWS_RK101 [exception: CNT by 0TCTLPRNAME]");
    REQUIRE(d.definition->exception_aggregation.has_value());
    CHECK(d.definition->exception_aggregation->type == "CNT");
    CHECK(d.definition->exception_aggregation->ref_characteristic == "0TCTLPRNAME");
    CHECK_FALSE(d.definition->exception_aggregation->exclude);
}

TEST_CASE("BwReadQueryComponent: exception aggregation of subcomponents and reference 0",
          "[adt][bw][query]") {
    const auto d = Component("CKF", "bw_object_query_ckf.xml");
    REQUIRE(d.definition.has_value());
    CHECK(d.definition->exception_aggregation->type == "SUM");
    CHECK(d.definition->exception_aggregation->ref_characteristic.empty());
    const auto sub = std::find_if(d.references.begin(), d.references.end(), [](const auto& r) {
        return r.name == "0TCTHP24_CK_109";
    });
    REQUIRE(sub != d.references.end());
    REQUIRE(sub->exception_aggregation.has_value());
    CHECK(sub->exception_aggregation->type == "SUM");
    // The formula string keeps its suffix, as before.
    CHECK(sub->attributes.at("formula") == "0TCTDURTION / 0TCTSTAUIK [exception: SUM]");
}

TEST_CASE("BwReadQueryComponent: a restricted subcomponent is structured",
          "[adt][bw][query]") {
    const auto d = Component("CKF", "bw_object_query_rkf.xml");
    const auto sub = std::find_if(d.references.begin(), d.references.end(), [](const auto& r) {
        return r.name == "0TCT_MCWS_RK101";
    });
    REQUIRE(sub != d.references.end());
    CHECK(sub->key_figure == "0TCTLPROOCC");
    REQUIRE(sub->restrictions.size() == 1);
    CHECK(sub->restrictions[0].characteristic == "0TCTBWOTYPE");
    REQUIRE(sub->restrictions[0].selections.size() == 1);
    CHECK(sub->restrictions[0].selections[0].op == "Equal");
    CHECK(sub->restrictions[0].selections[0].low == "AINX");
    CHECK_FALSE(sub->restrictions[0].selections[0].exclude);
    CHECK_FALSE(sub->exception_aggregation.has_value());
}

TEST_CASE("BwReadQueryComponent: a shifted interval whose variable is in fromValue",
          "[adt][bw][query]") {
    // Hand-made: `shift` on the token, no fromShift.
    const std::string xml =
        "<Qry:queryResource xmlns:Qry=\"http://www.sap.com/bw/Query.ecore\" "
        "xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">"
        "<Qry:subComponents xsi:type=\"Qry:Variable\" id=\"V1\" technicalName=\"ZMONTH\"/>"
        "<Qry:subComponents xsi:type=\"Qry:RestrictedMeasure\" technicalName=\"RK\">"
        "<Qry:member xsi:type=\"Qry:MemberSelection\">"
        "<Qry:groups infoObject=\"1KYFNM\"><Qry:tokens selectionType=\"keyFigure\" "
        "operator=\"Equal\"><Qry:fromValue><Qry:value>KF</Qry:value></Qry:fromValue></Qry:tokens>"
        "</Qry:groups><Qry:groups infoObject=\"0CALMONTH\">"
        "<Qry:tokens operator=\"Equal\" shift=\"-11\" toShift=\"0\">"
        "<Qry:fromValue><Qry:variable>V1</Qry:variable></Qry:fromValue></Qry:tokens>"
        "</Qry:groups></Qry:member></Qry:subComponents></Qry:queryResource>";
    CHECK(RenderedFormula(xml, "RK", "RESTRICTEDMEASURE") ==
          "KF WHERE 0CALMONTH BETWEEN ZMONTH - 11 AND ZMONTH");
}

TEST_CASE("BwReadQueryComponent: local structure members keep their restrictions",
          "[adt][bw][query]") {
    const auto d = Component("QUERY", "live_query_0D_FC_NW_C01_Q0007.xml");
    CHECK_FALSE(d.definition.has_value());  // a query is not a key figure
    REQUIRE(d.members.size() == 1);
    const auto& member = d.members[0];
    CHECK(member.kind == "selection");
    CHECK(member.name == "0D_NW_NETV");
    CHECK(member.description == "Net Value stat curr");
    CHECK(member.key_figure == "0D_NW_NETV");
    CHECK(member.formula == "0D_NW_NETV WHERE 0D_NW_VERS = 0 \"Actual\"");
    REQUIRE(member.restrictions.size() == 1);
    CHECK(member.restrictions[0].characteristic == "0D_NW_VERS");
    CHECK(member.restrictions[0].selections[0].low == "0");
    CHECK(member.restrictions[0].selections[0].low_text == "Actual");
    CHECK(BwRestrictionsToJson(member.restrictions)[0]["selections"][0]["low_text"] == "Actual");
}

TEST_CASE("BwReadQueryComponent: a variable's default is what its default values select",
          "[adt][bw][query]") {
    const auto d = Component("QUERY", "live_query_0D_FC_AE_VAR_Q02.xml");
    bool found = false;
    for (const auto& ref : d.references) {
        if (ref.type != "VARIABLE") continue;
        const auto formula = ref.attributes.find("formula");
        REQUIRE(formula != ref.attributes.end());
        if (ref.name == "0D_FC_P21") {
            found = true;
            CHECK(ref.attributes.at("default_values") == "FC014 \"Pressure Cooker\"");
            CHECK(formula->second.find("default: FC014 \"Pressure Cooker\"") !=
                  std::string::npos);
        } else {
            INFO(ref.name << ": " << formula->second);
            CHECK(formula->second.find("default:") == std::string::npos);
        }
    }
    CHECK(found);
}

TEST_CASE("BwReadQueryComponent: reports the served media type", "[adt][bw][query][mediatype]") {
    const auto d = Component("CKF", "bw_object_query_rkf.xml");
    CHECK(d.media_type == "application/vnd.sap.bw.modeling.ckf-v1_10_0+xml");
}

TEST_CASE("BwQueryGraph, JSON and lines show exception aggregation, definition and members",
          "[adt][bw][query][json]") {
    const auto rkf = Component("CKF", "bw_object_query_rkf.xml");
    nlohmann::json j = {{"name", "kept"}};
    BwAddQueryJson(rkf, j);
    CHECK(j.at("name") == "kept");
    CHECK(j.at("definition").at("exception_aggregation").at("type") == "CNT");
    CHECK(j.at("definition").at("exception_aggregation").at("ref_characteristic") ==
          "0TCTLPRNAME");
    CHECK(j.at("exception_aggregation").at("type") == "CNT");
    CHECK(j.at("components")[0].at("restrictions")[0].at("characteristic") == "0TCTBWOTYPE");
    CHECK(j.contains("media_type"));

    const auto query = Component("QUERY", "live_query_0D_FC_NW_C01_Q0007.xml");
    nlohmann::json q = nlohmann::json::object();
    BwAddQueryJson(query, q);
    CHECK(q.at("members")[0].at("key_figure") == "0D_NW_NETV");

    const auto lines = BwQueryLines(rkf);
    CHECK(std::any_of(lines.begin(), lines.end(), [](const auto& line) {
        return line.first == "Exception Aggregation" && line.second == "CNT by 0TCTLPRNAME";
    }));

    const auto ckf = Component("CKF", "bw_object_query_ckf.xml");
    const auto graph = BwBuildQueryGraph(ckf);
    CHECK(std::any_of(graph.nodes.begin(), graph.nodes.end(), [](const auto& n) {
        return n.name == "0TCTHP24_CK_109" && n.attributes.count("exception_aggregation") > 0;
    }));
    CHECK(graph.nodes[0].attributes.at("exception_aggregation") == "SUM");
}

namespace {

nlohmann::json ReadCapture(const std::string& name) {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/live_query_0BWTCT_" + name + ".xml")}));
    auto result = BwReadQueryComponent(mock, "QUERY", name);
    REQUIRE(result.IsOk());
    return BwQueryComponentToJson(result.Value());
}

}  // namespace

TEST_CASE("BwReadQueryComponent: the 0BWTCT queries hold no unknown parts",
          "[adt][bw][query]") {
    for (const char* name : {"0TCT_MC11_Q0140", "0TCT_MC01_Q0114", "0TCT_MCWS_Q0107",
                             "0D_FC_NW_C01_Q0011"}) {
        INFO(name);
        const auto document = ReadCapture(name);
        CHECK(document.value("unknown_parts", nlohmann::json::array()) ==
              nlohmann::json::array());
    }
}

TEST_CASE("BwReadQueryComponent: exceptions of a query are typed", "[adt][bw][query]") {
    const auto document = ReadCapture("0TCT_MC11_Q0140");
    const auto& exception = document.at("main_component").at("exceptions").at(0);
    CHECK(exception.at("description").at("default") == false);
    CHECK(exception.at("default_hint").at("type") == "Constant");
    CHECK(exception.at("defined_cell_first_struc").at("data_cell_mode") == "GivenElement");
    CHECK(exception.at("defined_cell_first_struc").at("member").is_string());
    CHECK(exception.at("data_cell_first_struc").at("data_cell_mode") == "EvaluatedElement");
    const auto& token = exception.at("tokens").at(0);
    CHECK(token.at("kind") == "SelectionTokenForException");
    CHECK(token.at("alert_level") == "Critical1");
    CHECK(token.at("operator") == "Between");
    CHECK(token.at("from_value").at("value") == "1");
    CHECK(token.at("to_value").at("value") == "2");
}

TEST_CASE("BwReadQueryComponent: member priorities of a query are numbers",
          "[adt][bw][query]") {
    // The backend writes priority="11 ", with a blank behind the number.
    const auto priority = [](const nlohmann::json& document, const char* kind) {
        return document.at("main_component")
            .at("priorities")
            .at(kind)
            .at("tokens")
            .at(0)
            .at("priority");
    };
    const auto exceptions = ReadCapture("0TCT_MC11_Q0140");
    CHECK(priority(exceptions, "emphasize") == 11);
    CHECK(priority(exceptions, "single_values_as").is_number_integer());
    CHECK(priority(ReadCapture("0TCT_MC01_Q0114"), "decimals").is_number_integer());
    const auto signs = ReadCapture("0TCT_MCWS_Q0107");
    CHECK(priority(signs, "sign_inversion") == 2);
    CHECK(priority(signs, "formula_collision") == 5);
}

TEST_CASE("BwReadQueryComponent: a hierarchy's date by variable is read", "[adt][bw][query]") {
    const auto document = ReadCapture("0D_FC_NW_C01_Q0011");
    nlohmann::json date_to;
    for (const auto& row : document.at("main_component").at("rows")) {
        if (row.contains("hierarchy") && row.at("hierarchy").contains("date_to")) {
            date_to = row.at("hierarchy").at("date_to");
        }
    }
    CHECK(date_to.value("value", "") == "0D_NW_KEYD");
    CHECK(date_to.value("type", "") == "VariableCIN");
    CHECK(date_to.value("variable", "") == "00O2TM3G7VWQM0SGVPY0P77F0");
}

namespace {

BwQueryComponentDetail ReadFixtureQuery(const std::string& fixture) {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, LoadFixture(fixture)}));
    auto result = BwReadQueryComponent(mock, "QUERY", "Q");
    REQUIRE(result.IsOk());
    return result.Value();
}

// The formulas of the calculated key figures of a query, one per line.
std::string Formulas(const BwQueryComponentDetail& detail) {
    std::string all;
    for (const auto& ref : detail.references) {
        const auto it = ref.attributes.find("formula");
        if (it != ref.attributes.end()) all += it->second + "\n";
    }
    for (const auto& member : detail.members) all += member.formula + "\n";
    return all;
}

}  // namespace

// The fixtures' trees: /(+(a, b), 2) and *(/(-(a, b), b), 100).
TEST_CASE("BwReadQueryComponent: a formula keeps the grouping of its tree",
          "[adt][bw][query]") {
    const auto mc22 = Formulas(
        ReadFixtureQuery("bw/live_query_0BWTCT_0TCT_MC22_Q0102.xml"));
    CHECK(mc22.find("(0TCT_MC22_CK324 + 0TCT_MC22_CK424) / 2\n") != std::string::npos);

    const auto mc01 = ReadFixtureQuery("bw/live_query_0BWTCT_0TCT_MC01_Q0122.xml");
    const auto formulas = Formulas(mc01);
    INFO(formulas);
    CHECK(std::regex_search(formulas,
                            std::regex(R"(\((\S+) - (\S+)\) / \2 \* 100)")));
}

TEST_CASE("BwReadQueryComponent: brackets only where the grouping needs them",
          "[adt][bw][query]") {
    const auto render = [](const std::string& token) {
        MockAdtSession mock;
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
            {200, {},
             R"(<Qry:queryResource xmlns:Qry="q" xmlns:xsi="i"><Qry:mainComponent )"
             R"(xsi:type="Qry:CalculatedMeasure" technicalName="C"><Qry:member )"
             R"(xsi:type="Qry:MemberFormula"><Qry:formulaDefinition>)" + token +
             R"(</Qry:formulaDefinition></Qry:member></Qry:mainComponent></Qry:queryResource>)"}));
        auto result = BwReadQueryComponent(mock, "CKF", "C");
        REQUIRE(result.IsOk());
        REQUIRE(result.Value().definition.has_value());
        return result.Value().definition->formula;
    };
    const auto op = [](const std::string& tag, const std::string& code,
                       const std::string& left, const std::string& right) {
        return "<Qry:" + tag + R"( xsi:type="Qry:FormulaInfixOperator" code=")" + code +
               R"(">)" + left + right + "</Qry:" + tag + ">";
    };
    const auto leaf = [](const std::string& value) {
        return R"(<Qry:childToken xsi:type="Qry:FormulaConstant" value=")" + value + R"("/>)";
    };
    const auto pair = [&](const std::string& code, const std::string& a, const std::string& b) {
        return op("childToken", code, leaf(a), leaf(b));
    };
    CHECK(render(op("formulaToken", "-", pair("-", "a", "b"), leaf("c"))) == "a - b - c");
    CHECK(render(op("formulaToken", "-", leaf("a"), pair("-", "b", "c"))) == "a - (b - c)");
    CHECK(render(op("formulaToken", "+", leaf("a"), pair("+", "b", "c"))) == "a + b + c");
    CHECK(render(op("formulaToken", "/", leaf("a"), pair("*", "b", "c"))) == "a / (b * c)");
    CHECK(render(op("formulaToken", "+", pair("*", "a", "b"), leaf("c"))) == "a * b + c");
    CHECK(render(op("formulaToken", "**", pair("**", "a", "b"), leaf("c"))) == "(a ** b) ** c");
    CHECK(render(op("formulaToken", "*", pair("%A", "a", "b"), leaf("c"))) == "(a %A b) * c");
    // A sign binds less than **: -2 ** 2 would read as -(2 ** 2).
    const auto sign = [&](const std::string& value) {
        return R"(<Qry:childToken xsi:type="Qry:FormulaSignOperator" code="-">)" + leaf(value) +
               "</Qry:childToken>";
    };
    CHECK(render(op("formulaToken", "**", leaf("-2"), leaf("2"))) == "(-2) ** 2");
    CHECK(render(op("formulaToken", "**", leaf("a"), leaf("-2"))) == "a ** (-2)");
    CHECK(render(op("formulaToken", "**", sign("a"), leaf("2"))) == "(-(a)) ** 2");
    CHECK(render(op("formulaToken", "*", leaf("-2"), leaf("a"))) == "-2 * a");
}

TEST_CASE("BwReadQueryComponent: labels SAP escapes twice are decoded", "[adt][bw][query]") {
    const auto detail = ReadFixtureQuery("bw/live_query_0BWTCT_0TCT_MC01_Q0122.xml");
    const auto json = BwQueryComponentToJson(detail).dump();
    CHECK(json.find("&#x") == std::string::npos);
    CHECK(json.find("Short-Term Total Time") != std::string::npos);
    // The document itself stays as served.
    CHECK(detail.raw_xml.find("&amp;#xD;&amp;#xA;") != std::string::npos);
}

TEST_CASE("BwReadQueryComponent: exceptions with their key figures and alert levels",
          "[adt][bw][query]") {
    const auto detail = ReadFixtureQuery("bw/live_query_0BWTCT_0TCT_MC22_Q0102.xml");
    const auto json = BwQueryComponentToJson(detail);
    REQUIRE(json.contains("exceptions"));
    const auto& first = json.at("exceptions").at(0);
    CHECK(first.at("description") == "Dev. of Dur. in %");
    CHECK(first.at("active") == true);
    REQUIRE(first.at("key_figures").size() == 1);
    CHECK_FALSE(first.at("key_figures").at(0).at("name").get<std::string>().empty());
    CHECK(first.at("levels").at(0) ==
          nlohmann::json({{"level", "Critical1"}, {"severity", "critical"}, {"grade", 1},
                          {"rank", 4}, {"color", "yellow"}, {"operator", "Between"},
                          {"low", "10"}, {"high", "30"}}));
    CHECK(first.at("levels").at(1) ==
          nlohmann::json({{"level", "Bad1"}, {"severity", "bad"}, {"grade", 1}, {"rank", 7},
                          {"color", "red"}, {"operator", "GreaterThan"}, {"low", "30"}}));
}

TEST_CASE("BwReadQueryComponent: the offset to a variable is part of the selection",
          "[adt][bw][query]") {
    // Captured live: "Orders" and "Orders previous year" differ only by shift="-12".
    const auto xml = LoadFixture("bw/live_query_ZSDC01_Q002.xml");
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto result = BwReadQueryComponent(mock, "QUERY", "ZSDC01_Q002");
    REQUIRE(result.IsOk());
    const auto json = BwQueryComponentToJson(result.Value()).dump();
    CHECK(json.find("0CALMONTH = ZPN_MONTH\"") != std::string::npos);
    CHECK(json.find("0CALMONTH = ZPN_MONTH - 12\"") != std::string::npos);
    CHECK(json.find("\"low\":\"ZPN_MONTH - 12\"") != std::string::npos);
    CHECK(json.find("\"low_shift\":-12") != std::string::npos);
    CHECK(json.find("default: BETWEEN 20.2601 AND 20.2611") != std::string::npos);
}

TEST_CASE("BwReadQueryComponent: an interval shifted at one end of a variable",
          "[adt][bw][query]") {
    // Hand-made: the trial system has no query with a toShift on a variable.
    const std::string xml =
        "<Qry:queryResource xmlns:Qry=\"http://www.sap.com/bw/Query.ecore\" "
        "xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">"
        "<Qry:subComponents xsi:type=\"Qry:Variable\" id=\"V1\" technicalName=\"ZMONTH\"/>"
        "<Qry:subComponents xsi:type=\"Qry:RestrictedMeasure\" technicalName=\"RK\">"
        "<Qry:member xsi:type=\"Qry:MemberSelection\">"
        "<Qry:groups infoObject=\"1KYFNM\"><Qry:tokens selectionType=\"keyFigure\" "
        "operator=\"Equal\"><Qry:fromValue><Qry:value>KF</Qry:value></Qry:fromValue></Qry:tokens>"
        "</Qry:groups><Qry:groups infoObject=\"0CALMONTH\">"
        "<Qry:tokens xsi:type=\"Qry:SelectionVariable\" variable=\"V1\" shift=\"-12\" "
        "toShift=\"0\" operator=\"Equal\"/></Qry:groups></Qry:member></Qry:subComponents>"
        "</Qry:queryResource>";
    CHECK(RenderedFormula(xml, "RK", "RESTRICTEDMEASURE") ==
          "KF WHERE 0CALMONTH BETWEEN ZMONTH - 12 AND ZMONTH");
}

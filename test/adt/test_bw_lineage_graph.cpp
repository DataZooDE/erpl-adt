#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_lineage_graph.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <fstream>
#include <sstream>
#include <string>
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

TEST_CASE("BwBuildLineageGraph: builds canonical graph with field mappings",
          "[adt][bw][lineage][graph]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_dtp.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_rsds.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_trfn.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_xref.xml")}));

    BwLineageGraphOptions options;
    options.dtp_name = "ZDTP_SALES";
    options.trfn_name = "ZTRFN_SALES";
    options.max_xref = 5;

    auto result = BwBuildLineageGraph(mock, options);
    REQUIRE(result.IsOk());

    const auto& graph = result.Value();
    CHECK(graph.schema_version == "1.0");
    CHECK(graph.root_type == "DTPA");
    CHECK(graph.root_name == "ZDTP_SALES");
    CHECK_FALSE(graph.nodes.empty());
    CHECK_FALSE(graph.edges.empty());
    CHECK(graph.warnings.empty());
    CHECK(graph.provenance.size() >= 3);

    bool found_dtp_node = false;
    bool found_field_mapping = false;
    bool found_xref_edge = false;
    for (const auto& n : graph.nodes) {
        if (n.type == "DTPA" && n.name == "ZDTP_SALES") {
            found_dtp_node = true;
            break;
        }
    }
    for (const auto& e : graph.edges) {
        if (e.type == "field_mapping") {
            found_field_mapping = true;
        }
        if (e.type == "xref") {
            found_xref_edge = true;
        }
    }
    CHECK(found_dtp_node);
    CHECK(found_field_mapping);
    CHECK(found_xref_edge);
}

// --lineage-strict asks where the data comes from; who uses the target is another question.
TEST_CASE("UpstreamGaps: leaves out warnings about downstream references", "[adt][bw][lineage]") {
    BwLineageGraph graph;
    graph.warnings = {"no transformation", "XREF list cut"};
    graph.downstream_warnings = 1;
    CHECK(UpstreamGaps(graph) == std::vector<std::string>{"no transformation"});
    graph.downstream_warnings = 2;
    CHECK(UpstreamGaps(graph).empty());
}

TEST_CASE("BwBuildLineageGraph: xref failure yields partial graph warning",
          "[adt][bw][lineage][graph]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_dtp.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_rsds.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_trfn.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Err(
        Error{"Get", "/sap/bw/modeling/repo/is/xref", 500, "boom", std::nullopt,
              ErrorCategory::Internal}));

    BwLineageGraphOptions options;
    options.dtp_name = "ZDTP_SALES";
    options.trfn_name = "ZTRFN_SALES";

    auto result = BwBuildLineageGraph(mock, options);
    REQUIRE(result.IsOk());
    CHECK_FALSE(result.Value().warnings.empty());
    CHECK(result.Value().downstream_warnings == 1);
}

TEST_CASE("BwBuildLineageGraph: maps multi-source and constant transformation rules",
          "[adt][bw][lineage][graph]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_dtp_complex.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_rsds.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_trfn_complex.xml")}));

    BwLineageGraphOptions options;
    options.dtp_name = "ZDTP_COMPLEX";
    options.trfn_name = "ZTRFN_COMPLEX";
    options.include_xref = false;

    auto result = BwBuildLineageGraph(mock, options);
    REQUIRE(result.IsOk());

    const auto& graph = result.Value();
    bool found_multi_source_edge = false;
    bool found_constant_derivation = false;
    bool found_rsds_origin_edge = false;
    for (const auto& e : graph.edges) {
        if (e.type == "field_mapping" &&
            e.from == "field:RSDS:ZRSDS_ERP:WAERS" &&
            e.to == "field:ADSO:ZADSO_STAGE:AMOUNT_LOC") {
            found_multi_source_edge = true;
        }
        if (e.type == "field_derivation" &&
            e.to == "field:ADSO:ZADSO_STAGE:FIXED_FLAG") {
            found_constant_derivation = true;
        }
        if (e.type == "field_origin" &&
            e.from == "field:RSDS:ZRSDS_ERP:MATNR") {
            found_rsds_origin_edge = true;
        }
    }
    CHECK(found_multi_source_edge);
    CHECK(found_constant_derivation);
    CHECK(found_rsds_origin_edge);
}

namespace {

std::string XrefFeed(const std::vector<std::string>& trfn_names) {
    std::string entries;
    for (const auto& name : trfn_names) {
        entries += "<atom:entry><atom:content type=\"application/xml\"><bwModel:object objectName=\"" +
                   name + "\" objectType=\"TRFN\" objectStatus=\"active\"/></atom:content></atom:entry>";
    }
    return "<atom:feed xmlns:atom=\"http://www.w3.org/2005/Atom\" "
           "xmlns:bwModel=\"http://www.sap.com/bw/modeling\">" + entries + "</atom:feed>";
}

std::string Trfn(const std::string& source, const std::string& source_field) {
    return "<t:transformation xmlns:t=\"x\" xmlns:xsi=\"y\"><source name=\"" + source +
           "\" type=\"RSDS\"><segment><element name=\"" + source_field + "\"/></segment></source>"
           "<target name=\"ZSALES_DATA\" type=\"ADSO\"><segment><element name=\"TGT\"/></segment>"
           "</target><group><rule><source>" + source_field + "</source><target>TGT</target>"
           "<step xsi:type=\"t:StepDirect\"/></rule></group></t:transformation>";
}

// Builds the graph of ZDTP_SALES (RSDS ZSRC_SALES -> ADSO ZSALES_DATA) with the
// given transformations pointing at the target.
BwLineageGraph GraphWith(const std::vector<std::string>& names,
                         const std::vector<HttpResponse>& bodies, MockAdtSession& mock) {
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_dtp.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_rsds.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, XrefFeed(names)}));
    for (const auto& body : bodies) mock.EnqueueGet(Result<HttpResponse, Error>::Ok(body));
    BwLineageGraphOptions options;
    options.dtp_name = "ZDTP_SALES";
    options.include_xref = false;
    auto result = BwBuildLineageGraph(mock, options);
    REQUIRE(result.IsOk());
    return result.Value();
}

bool HasNode(const BwLineageGraph& graph, const std::string& id) {
    for (const auto& node : graph.nodes) {
        if (node.id == id) return true;
    }
    return false;
}

std::string JoinWarnings(const BwLineageGraph& graph) {
    std::string out;
    for (const auto& warning : graph.warnings) out += warning + "\n";
    return out;
}

}  // namespace

TEST_CASE("BwBuildLineageGraph: takes the transformation that starts at the DTP's source",
          "[adt][bw][lineage][graph]") {
    MockAdtSession mock;
    const auto graph = GraphWith({"T_OTHER", "T_MINE"},
                                 {{200, {}, Trfn("ZSRC_OTHER", "WRONG")},
                                  {200, {}, Trfn("ZSRC_SALES", "RIGHT")}}, mock);
    CHECK(HasNode(graph, "obj:TRFN:T_MINE"));
    CHECK_FALSE(HasNode(graph, "obj:TRFN:T_OTHER"));
    CHECK(HasNode(graph, "field:RSDS:ZSRC_SALES:RIGHT"));
    CHECK(JoinWarnings(graph) == "");
    // bwsearch ignores dependsOnObjectName for BW objects; the where-used list
    // of the target is the one that is filtered.
    CHECK(mock.GetCalls()[2].path.find("/repo/is/xref?objectType=ADSO&objectName=ZSALES_DATA") !=
          std::string::npos);
}

TEST_CASE("BwBuildLineageGraph: several matching transformations are named, not guessed",
          "[adt][bw][lineage][graph]") {
    MockAdtSession mock;
    const auto graph = GraphWith({"T_ONE", "T_TWO"},
                                 {{200, {}, Trfn("ZSRC_SALES", "A")},
                                  {200, {}, Trfn("ZSRC_SALES", "B")}}, mock);
    CHECK_FALSE(HasNode(graph, "obj:TRFN:T_ONE"));
    CHECK_FALSE(HasNode(graph, "obj:TRFN:T_TWO"));
    CHECK(JoinWarnings(graph).find("T_ONE, T_TWO") != std::string::npos);
}

TEST_CASE("BwBuildLineageGraph: no matching transformation, and one that cannot be read",
          "[adt][bw][lineage][graph]") {
    MockAdtSession mock;
    const auto graph = GraphWith({"T_OTHER", "T_BROKEN"},
                                 {{200, {}, Trfn("ZSRC_OTHER", "A")}, {500, {}, ""}}, mock);
    CHECK_FALSE(HasNode(graph, "obj:TRFN:T_OTHER"));
    const auto warnings = JoinWarnings(graph);
    CHECK(warnings.find("T_BROKEN") != std::string::npos);
    CHECK(warnings.find("No transformation connects RSDS ZSRC_SALES with ADSO ZSALES_DATA") !=
          std::string::npos);
}

TEST_CASE("BwBuildLineageGraph: an explicit transformation of other objects is flagged",
          "[adt][bw][lineage][graph]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_dtp.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("bw/bw_object_rsds.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, Trfn("ZSRC_OTHER", "A")}));
    BwLineageGraphOptions options;
    options.dtp_name = "ZDTP_SALES";
    options.trfn_name = "T_OTHER";
    options.include_xref = false;
    auto result = BwBuildLineageGraph(mock, options);
    REQUIRE(result.IsOk());
    CHECK(JoinWarnings(result.Value()).find("T_OTHER") != std::string::npos);
}

TEST_CASE("BwBuildLineageGraph: empty dtp_name is validation error",
          "[adt][bw][lineage][graph]") {
    MockAdtSession mock;
    BwLineageGraphOptions options;

    auto result = BwBuildLineageGraph(mock, options);
    REQUIRE(result.IsErr());
    CHECK(result.Error().message.find("dtp_name") != std::string::npos);
}

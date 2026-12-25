#pragma once

#include <erpl_adt/adt/bw_element_detail.hpp>
#include <erpl_adt/adt/bw_lineage_graph.hpp>
#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>
#include <nlohmann/json.hpp>

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace erpl_adt {

// One condition on a characteristic, e.g. BETWEEN low AND high.
struct BwQuerySelection {
    std::string op;    // Equal, Between, GreaterThan, ...
    std::string low;   // value, or the variable's name, with any shift
    std::string high;  // Between only
    bool exclude = false;
    bool variable = false;
    std::string low_text{};  // what SAP shows for the key `low`
    std::string high_text{};
    // The offset to a variable's value, e.g. -12; `low` and `high` show it too.
    std::string low_shift{};
    std::string high_shift{};
};

struct BwQueryRestriction {
    std::string characteristic;
    std::vector<BwQuerySelection> selections;
};

// The definition of a key figure: the main CKF/RKF of a component, or a member
// of a structure defined in place.
struct BwQueryMember {
    std::string id;
    std::string name;
    std::string description;
    std::string kind;        // selection, formula, or what SAP calls it
    std::string key_figure;  // the restricted key figure
    std::vector<BwQueryRestriction> restrictions;
    std::string formula;  // readable form of the definition
    std::optional<BwExceptionAggregation> exception_aggregation;
    std::map<std::string, std::string> calculation;  // how results are calculated
    std::map<std::string, std::string> conversions;  // currency and unit translation
};

// A structure element an exception watches.
struct BwQueryExceptionCell {
    std::string id;
    std::string name;        // its label
    std::string key_figure;  // the restricted key figure, if it is one
};

// One threshold of an exception.
struct BwQueryAlert {
    std::string level;     // as served: Good1 ... Bad3
    std::string severity;  // good, critical or bad
    int grade = 0;         // 1-3 within the severity
    int rank = 0;          // the BEx alert level 1-9
    std::string color;     // green, yellow or red
    std::string op;        // Equal, Between, GreaterThan, ...
    std::string low;
    std::string high;  // Between only; empty: no upper bound
};

struct BwQueryException {
    std::string id;
    std::string description;
    bool active = true;
    std::vector<BwQueryExceptionCell> key_figures;  // empty: not restricted to any
    std::vector<BwQueryAlert> levels;
    bool affects_data_cells = false;
    bool affects_characteristic_cells = false;
    std::string other_characteristics;  // affectsChasNotListed: all, onlyResult, ...
};

struct BwQueryComponentRef {
    std::string name;
    std::string type;
    std::string role;
    std::map<std::string, std::string> attributes;
    // Restricted and calculated key figures only.
    std::string key_figure{};
    std::vector<BwQueryRestriction> restrictions{};
    std::optional<BwExceptionAggregation> exception_aggregation{};
    std::map<std::string, std::string> calculation{};
    std::map<std::string, std::string> conversions{};
};

struct BwQueryComponentDetail {
    std::string name;
    std::string component_type;  // QUERY, VARIABLE, RKF, CKF, FILTER, STRUCTURE
    std::string description;
    std::string info_provider;
    std::string info_provider_type;
    std::map<std::string, std::string> attributes;
    std::vector<BwQueryComponentRef> references;
    std::optional<BwQueryMember> definition;  // of a CKF or RKF itself
    std::vector<BwQueryMember> members;       // local structure members
    std::vector<BwQueryException> exceptions;
    std::string schema_version;
    // The component document element by element, see bw_tree::ElementToJson.
    nlohmann::json main_component;
    nlohmann::json sub_components;
    std::string media_type;                   // the document format served
    BwObjectHeader header;
    std::string raw_xml;  // the document as served
    BwUnknownParts unknown_parts;
    std::map<std::string, std::string> extra;  // unknown parts and their values
};

struct BwQueryGraphNode {
    std::string id;
    std::string type;
    std::string name;
    std::string role;
    std::string label;
    std::map<std::string, std::string> attributes;
};

struct BwQueryGraphEdge {
    std::string id;
    std::string from;
    std::string to;
    std::string type;
    std::string role;
    std::map<std::string, std::string> attributes;
};

struct BwQueryGraph {
    std::string schema_version = "1.0";
    std::string root_node_id;
    std::vector<BwQueryGraphNode> nodes;
    std::vector<BwQueryGraphEdge> edges;
    std::vector<std::string> warnings;
    std::vector<std::string> provenance;
};

struct BwQueryMermaidOptions {
    std::string direction = "TD";   // TD or LR
    std::string layout = "detailed"; // compact or detailed
};

struct BwQueryGraphReduceSummary {
    std::string summary_node_id;
    std::string role;
    std::vector<std::string> omitted_node_ids;
    std::vector<std::string> kept_node_ids;
};

struct BwQueryGraphReduceOptions {
    std::optional<std::string> focus_role;
    size_t max_nodes_per_role = 0;  // 0 disables reduction
};

struct BwQueryGraphReduction {
    bool applied = false;
    std::optional<std::string> focus_role;
    size_t max_nodes_per_role = 0;
    std::vector<BwQueryGraphReduceSummary> summaries;
};

struct BwQueryGraphMetrics {
    size_t node_count = 0;
    size_t edge_count = 0;
    size_t max_out_degree = 0;
    size_t summary_node_count = 0;
    std::vector<std::string> high_fanout_node_ids;
    std::vector<std::string> ergonomics_flags;
};

[[nodiscard]] Result<BwQueryComponentDetail, Error> BwReadQueryComponent(
    IAdtSession& session,
    const std::string& component_type,
    const std::string& name,
    const std::string& version = "a",
    const std::string& content_type = "");

[[nodiscard]] BwQueryGraph BwBuildQueryGraph(
    const BwQueryComponentDetail& detail);

[[nodiscard]] std::string BwRenderQueryGraphMermaid(
    const BwQueryGraph& graph,
    const BwQueryMermaidOptions& options = {});

[[nodiscard]] std::pair<BwQueryGraph, BwQueryGraphReduction> BwReduceQueryGraph(
    const BwQueryGraph& graph,
    const BwQueryGraphReduceOptions& options);

[[nodiscard]] BwQueryGraph BwMergeQueryAndLineageGraphs(
    const BwQueryGraph& query_graph,
    const BwQueryComponentDetail& query_detail,
    const BwLineageGraph& lineage_graph);

[[nodiscard]] BwQueryGraphMetrics BwAnalyzeQueryGraph(const BwQueryGraph& graph);

[[nodiscard]] Result<BwQueryGraph, Error> BwAssembleQueryGraph(
    IAdtSession& session,
    const std::string& component_type,
    const std::string& name,
    const std::string& version = "a",
    const std::string& content_type = "");

[[nodiscard]] Result<BwQueryGraph, Error> BwAssembleQueryGraph(
    IAdtSession& session,
    const BwQueryComponentDetail& root_detail,
    const std::string& version = "a");

}  // namespace erpl_adt

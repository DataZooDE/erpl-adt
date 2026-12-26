#pragma once

#include <erpl_adt/storage/i_catalog_store.hpp>

#include <cstddef>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace erpl_adt {

// True for the edge kinds catalog_lineage follows as data flow.
[[nodiscard]] bool IsDataFlowKind(const std::string& kind);

// Whether from -> to of this edge says where the data goes, so that `to` uses
// `from`. Otherwise it says "from uses to": also for `uses` of a function
// module (components/shared/edges.ts of the UI kit has the same rule).
[[nodiscard]] bool IsDataFlowEdge(const std::string& kind, const std::string& from_object_type);

// The short text of a data flow edge, read along the arrow. `join` is "union"
// or "join" for a CompositeProvider input, `fields` the mapped target fields.
[[nodiscard]] std::string LineageEdgeLabel(const std::string& kind, const std::string& from_type,
                                           const std::string& to_type, const std::string& join,
                                           std::size_t fields);

// What the label of an edge needs from the edge itself, over several edges
// between the same two objects.
struct LineageEdgeFacts {
    std::string join;
    std::set<std::string> fields;
    void Add(const CatalogEdge& edge);
};

// The limit of edges one walk returns.
inline constexpr size_t kMaxLineageEdges = 1000;

struct LineageStep {
    CatalogEdge edge;
    int depth = 0;  // hops from the start, 1 is a direct edge
};

struct LineageWalk {
    std::vector<LineageStep> steps;  // nearest first
    std::string truncated_by;        // "", "max_depth" or "max_edges"
};

// Breadth-first walk over the data flow edges `follow` accepts, against the
// edge direction when `up`.
[[nodiscard]] Result<LineageWalk, Error> WalkDataFlow(
    ICatalogStore& store, const EntityId& start, bool up, int max_depth,
    const std::function<bool(const CatalogEdge&)>& follow);

enum class LineageDirection { Down, Up, Both };

struct LineageNode {
    std::string id;
    std::string technical_name;  // the id when the entity is not in the catalog
    std::string object_type;
    std::string display_name;
    std::string lane;  // BW layer
    int depth = 0;     // hops from the start, negative upstream
    std::string subtype{};  // BW query elements: REP/VAR/CKF/RKF/FILT/STR
};

struct LineageGraphEdge {
    std::string from_id;
    std::string to_id;
    std::string kind;
    std::string label{};  // what the line says, at most 24 characters
    double width = 0;     // the line's width in px; 0: the renderer's own
    std::string style{};  // solid, dotted, ...; empty: dotted for `uses` only, else solid
};

struct LineageGraph {
    std::vector<LineageNode> nodes;  // by lane, depth, technical name
    std::vector<LineageGraphEdge> edges;
    bool truncated = false;  // the flow goes on behind what is here
    // Objects found but left out to stay within the limits, per side.
    size_t omitted_upstream = 0;
    size_t omitted_downstream = 0;
};

struct LineageGraphLimits {
    // What anofox_plot_diagram draws; it drops the rest without saying so.
    size_t max_nodes = 150;
    size_t max_edges = 300;
};

// The data flow around one entity: the edges of catalog_lineage (in both
// directions for Both), except `uses` from a function module, which is a
// dependency (components/shared/edges.ts of the UI kit). Over the limits the
// farthest nodes are left out, in turn from upstream and downstream, so that
// each side gets half of the room unless it needs less. Empty when the start is not in the catalog.
[[nodiscard]] Result<std::optional<LineageGraph>, Error> BuildLineageGraph(
    ICatalogStore& store, const EntityId& start, LineageDirection direction, int max_depth,
    const LineageGraphLimits& limits = {});

// The lane of a BW object type: Source, Transformation, Storage, Virtual,
// Query, else Other.
// What the node's pill says: the subtype of a BW query element, else the type.
[[nodiscard]] std::string LineageNodePill(const LineageNode& node);

[[nodiscard]] std::string LineageLane(const std::string& object_type);

} // namespace erpl_adt

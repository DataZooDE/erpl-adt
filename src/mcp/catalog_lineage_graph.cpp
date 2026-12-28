#include <erpl_adt/mcp/catalog_lineage_graph.hpp>

#include <erpl_adt/mcp/catalog_lineage_edge.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <limits>
#include <map>
#include <set>
#include <tuple>
#include <utility>

namespace erpl_adt {

namespace {

int LaneRank(const std::string& lane) {
    static constexpr std::array<const char*, 6> kLanes = {
        "Source", "Transformation", "Storage", "Virtual", "Query", "Other"};
    return static_cast<int>(std::find(kLanes.begin(), kLanes.end(), lane) - kLanes.begin());
}

} // anonymous namespace

bool IsDataFlowKind(const std::string& kind) {
    static const std::set<std::string> kDataFlow = {"lineage", "field_mapping", "uses",
                                                    "xref", "elem-provider", "hcpr_input"};
    return kDataFlow.count(kind) != 0;
}

bool IsDataFlowEdge(const std::string& kind, const std::string& from_object_type) {
    return IsDataFlowKind(kind) && !(kind == "uses" && from_object_type == "FUGR/FF");
}

std::string LineageEdgeLabel(const std::string& kind, const std::string& from_type,
                             const std::string& to_type, const std::string& join,
                             std::size_t fields) {
    const auto either = [&](const char* type) { return from_type == type || to_type == type; };
    std::string label;
    if (kind == "hcpr_input") {
        label = join.empty() ? "input" : join;
    } else if (kind == "trfn_lookup") {
        label = "lookup";
    } else if (kind == "runs") {
        label = "runs";
    } else if (kind == "lineage" && to_type == "ELEM") {
        label = "provides";  // a query reads its InfoProvider
    } else if (kind == "lineage" || kind == "field_mapping") {
        label = either("DTPA")   ? "DTP load"
                : either("TRFN") ? "transform"
                : kind == "lineage" ? "load"
                                    : "maps";
    } else if (kind == "elem-provider" || to_type == "ELEM") {
        label = "provides";
    } else {
        label = "used by";
    }
    if (fields > 0) {
        // The middle dot is two bytes and one character.
        const auto count =
            " \xc2\xb7 " + std::to_string(fields) + (fields == 1 ? " field" : " fields");
        if (label.size() + count.size() - 1 <= 24) label += count;
    }
    return label;
}

void LineageEdgeFacts::Add(const CatalogEdge& edge) {
    if (edge.detail_json) {
        const auto detail = nlohmann::json::parse(*edge.detail_json, nullptr, false);
        if (detail.is_object() && detail.contains("node_type") && detail["node_type"].is_string()) {
            const auto type = detail["node_type"].get<std::string>();
            if (type == "union" || type == "join") join = type;
        }
    }
    const auto mapping = nlohmann::json::parse(edge.field_mapping_json, nullptr, false);
    if (!mapping.is_array()) return;
    for (const auto& entry : mapping) {
        if (entry.is_object() && entry.contains("to_field") && entry["to_field"].is_string()) {
            fields.insert(entry["to_field"].get<std::string>());
        }
    }
}

std::string LineageNodePill(const LineageNode& node) {
    return node.subtype.empty() ? node.object_type : node.subtype;
}

std::string LineageLane(const std::string& object_type) {
    if (object_type == "RSDS") return "Source";
    if (object_type == "TRFN" || object_type == "DTPA") return "Transformation";
    if (object_type == "ADSO" || object_type == "CUBE" || object_type == "IOBJ") return "Storage";
    if (object_type == "HCPR" || object_type == "MPRO") return "Virtual";
    if (object_type == "ELEM") return "Query";
    return "Other";
}

Result<LineageWalk, Error> WalkDataFlow(ICatalogStore& store, const EntityId& start, bool up,
                                        int max_depth,
                                        const std::function<bool(const CatalogEdge&)>& follow) {
    using R = Result<LineageWalk, Error>;
    LineageWalk walk;
    std::set<std::string> visited = {start.Value()};
    std::vector<EntityId> level = {start};
    // One level more than asked for, only to see if the flow goes on.
    for (int depth = 1; !level.empty() && walk.truncated_by.empty(); ++depth) {
        std::vector<EntityId> next_level;
        for (const auto& from : level) {
            // In pages: the walk stops at kMaxLineageEdges, however many edges
            // an object has.
            constexpr int kPage = 500;
            for (int offset = 0; walk.truncated_by.empty(); offset += kPage) {
                auto edges = up ? store.GetEdgesTo(from, kPage, offset)
                                : store.GetEdgesFrom(from, kPage, offset);
                if (edges.IsErr()) return R::Err(std::move(edges).Error());
                for (const auto& edge : edges.Value()) {
                    // Catalogs synced by older versions hold edges to themselves.
                    if (edge.from_id.Value() == edge.to_id.Value()) continue;
                    if (!IsDataFlowKind(edge.kind) || !follow(edge)) continue;
                    if (depth > max_depth || walk.steps.size() == kMaxLineageEdges) {
                        walk.truncated_by = depth > max_depth ? "max_depth" : "max_edges";
                        break;
                    }
                    walk.steps.push_back({edge, depth});
                    const auto& next = up ? edge.from_id : edge.to_id;
                    if (visited.insert(next.Value()).second) {
                        next_level.push_back(next);
                    }
                }
                if (edges.Value().size() < static_cast<std::size_t>(kPage)) break;
            }
            if (!walk.truncated_by.empty()) break;
        }
        level = std::move(next_level);
    }
    return R::Ok(std::move(walk));
}

Result<std::optional<LineageGraph>, Error> BuildLineageGraph(ICatalogStore& store,
                                                             const EntityId& start,
                                                             LineageDirection direction,
                                                             int max_depth,
                                                             const LineageGraphLimits& limits) {
    using R = Result<std::optional<LineageGraph>, Error>;

    // Every entity is read once. A read error ends the call after the walk.
    std::map<std::string, std::optional<CatalogEntity>> entities;
    std::optional<Error> read_error;
    const auto entity_of = [&](const EntityId& id) -> const std::optional<CatalogEntity>& {
        auto found = entities.find(id.Value());
        if (found == entities.end()) {
            auto entity = store.GetEntity(id);
            std::optional<CatalogEntity> value;
            if (entity.IsErr()) {
                read_error = entity.Error();
            } else {
                value = std::move(entity).Value();
            }
            found = entities.emplace(id.Value(), std::move(value)).first;
        }
        return found->second;
    };

    const auto& start_entity = entity_of(start);
    if (read_error) return R::Err(*read_error);
    if (!start_entity) return R::Ok(std::nullopt);

    const auto follow = [&](const CatalogEdge& edge) {
        if (edge.kind != "uses") return true;
        const auto& from = entity_of(edge.from_id);
        return IsDataFlowEdge(edge.kind, from ? from->object_type : std::string());
    };

    LineageGraph graph;
    std::map<std::string, int> depths = {{start.Value(), 0}};
    std::set<std::tuple<std::string, std::string, std::string>> edges;
    // One text per pair of objects; an edge that says more than "uses" names it.
    std::map<std::pair<std::string, std::string>, std::pair<std::string, LineageEdgeFacts>> facts;
    for (const bool up : {false, true}) {
        if (direction == (up ? LineageDirection::Down : LineageDirection::Up)) continue;
        auto walk = WalkDataFlow(store, start, up, max_depth, follow);
        if (walk.IsErr()) return R::Err(std::move(walk).Error());
        graph.truncated = graph.truncated || !walk.Value().truncated_by.empty();
        for (const auto& step : walk.Value().steps) {
            const auto& edge = step.edge;
            edges.emplace(edge.from_id.Value(), edge.to_id.Value(), edge.kind);
            auto& pair = facts[{edge.from_id.Value(), edge.to_id.Value()}];
            if (pair.first.empty() || pair.first == "xref" || pair.first == "uses") {
                pair.first = edge.kind;
            }
            pair.second.Add(edge);
            const auto& other = up ? edge.from_id : edge.to_id;
            const int depth = up ? -step.depth : step.depth;
            const auto [at, added] = depths.emplace(other.Value(), depth);
            // In a loop both walks reach a node: the nearer side counts.
            if (!added && std::abs(depth) < std::abs(at->second)) at->second = depth;
        }
    }

    for (const auto& [id, depth] : depths) {
        LineageNode node;
        node.id = id;
        node.technical_name = id;
        node.depth = depth;
        auto entity_id = EntityId::Create(id);
        if (entity_id.IsOk()) {
            if (const auto& entity = entity_of(entity_id.Value())) {
                node.technical_name = entity->technical_name;
                node.object_type = entity->object_type;
                node.subtype = entity->object_subtype.value_or("");
                // A transformation with a generated name is called by its ends.
                const auto ends = TransformationEnds(store, *entity);
                node.display_name = ends.empty() ? entity->display_name : ends;
            }
        }
        node.lane = LineageLane(node.object_type);
        graph.nodes.push_back(std::move(node));
    }
    if (read_error) return R::Err(*read_error);

    // Nearest first, so that a cut takes the farthest nodes.
    std::sort(graph.nodes.begin(), graph.nodes.end(), [](const auto& a, const auto& b) {
        const int da = std::abs(a.depth);
        const int db = std::abs(b.depth);
        return std::tie(da, a.technical_name, a.id) < std::tie(db, b.technical_name, b.id);
    });
    // The start, then one of each side in turn: every prefix is a fair share.
    std::vector<LineageNode> sides[2];
    for (size_t i = 1; i < graph.nodes.size(); ++i) {
        sides[graph.nodes[i].depth < 0 ? 0 : 1].push_back(std::move(graph.nodes[i]));
    }
    graph.nodes.resize(1);  // depth 0, so the start
    for (size_t i = 0; i < std::max(sides[0].size(), sides[1].size()); ++i) {
        for (auto& side : sides) {
            if (i < side.size()) graph.nodes.push_back(std::move(side[i]));
        }
    }
    size_t keep = std::min(graph.nodes.size(), std::max<size_t>(1, limits.max_nodes));
    const auto kept_edges = [&](size_t count) {
        std::set<std::string> ids;
        for (size_t i = 0; i < count; ++i) ids.insert(graph.nodes[i].id);
        std::vector<LineageGraphEdge> kept;
        for (const auto& [from, to, kind] : edges) {
            if (ids.count(from) == 0 || ids.count(to) == 0) continue;
            const auto type_of = [&](const std::string& id) {
                const auto found = entities.find(id);
                return found != entities.end() && found->second ? found->second->object_type
                                                                : std::string();
            };
            const auto& pair = facts.at({from, to});
            kept.push_back({from, to, kind,
                            LineageEdgeLabel(pair.first, type_of(from), type_of(to),
                                             pair.second.join, pair.second.fields.size())});
        }
        return kept;
    };
    graph.edges = kept_edges(keep);
    while (keep > 1 && graph.edges.size() > limits.max_edges) {
        graph.edges = kept_edges(--keep);
    }
    if (keep < graph.nodes.size() || graph.edges.size() > limits.max_edges) {
        graph.truncated = true;
        for (size_t i = keep; i < graph.nodes.size(); ++i) {
            ++(graph.nodes[i].depth < 0 ? graph.omitted_upstream : graph.omitted_downstream);
        }
        graph.nodes.erase(graph.nodes.begin() + static_cast<std::ptrdiff_t>(keep),
                          graph.nodes.end());
        if (graph.edges.size() > limits.max_edges) graph.edges.resize(limits.max_edges);
    }

    std::sort(graph.nodes.begin(), graph.nodes.end(), [](const auto& a, const auto& b) {
        const int la = LaneRank(a.lane);
        const int lb = LaneRank(b.lane);
        return std::tie(la, a.depth, a.technical_name, a.id) <
               std::tie(lb, b.depth, b.technical_name, b.id);
    });
    return R::Ok(std::move(graph));
}

} // namespace erpl_adt

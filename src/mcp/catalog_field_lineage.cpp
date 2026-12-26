#include <erpl_adt/mcp/catalog_field_lineage.hpp>

#include <erpl_adt/adt/catalog_lineage.hpp>

#include <algorithm>
#include <cctype>
#include <set>

namespace erpl_adt {

namespace {

// The edges a field can come in by.
bool CarriesFields(const CatalogEdge& edge) {
    return (edge.kind == "lineage" || edge.kind == "hcpr_input") &&
           !edge.field_mapping_json.empty();
}

}  // namespace

Result<nlohmann::json, Error> CatalogFieldLineageJson(ICatalogStore& store, const EntityId& start,
                                                      const std::string& field, int max_depth) {
    using R = Result<nlohmann::json, Error>;
    max_depth = std::clamp(max_depth, 1, 50);
    // The edges upstream of the start, as far as the walk can go.
    CatalogFeed feed;
    std::set<std::string> seen = {start.Value()};
    std::vector<EntityId> frontier = {start};
    for (int depth = 0; depth < max_depth && !frontier.empty(); ++depth) {
        std::vector<EntityId> next;
        for (const auto& id : frontier) {
            auto edges = store.GetEdgesTo(id, 1000);
            if (edges.IsErr()) return R::Err(std::move(edges).Error());
            for (auto& edge : edges.Value()) {
                if (!CarriesFields(edge)) continue;
                if (seen.insert(edge.from_id.Value()).second) next.push_back(edge.from_id);
                feed.edges.push_back(std::move(edge));
            }
        }
        frontier = std::move(next);
    }

    auto wanted = field;
    auto chain = CatalogColumnLineage(feed, start, wanted, max_depth);
    if (chain.size() == 1) {  // BW names are upper case; a lower case one is meant the same
        std::string upper = field;
        std::transform(upper.begin(), upper.end(), upper.begin(),
                       [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
        if (upper != field) {
            auto again = CatalogColumnLineage(feed, start, upper, max_depth);
            if (again.size() > 1) {
                chain = std::move(again);
                wanted = upper;
            }
        }
    }

    nlohmann::json hops = nlohmann::json::array();
    for (std::size_t i = 0; i < chain.size(); ++i) {
        const auto& hop = chain[i];
        nlohmann::json j = {{"hop", i}, {"id", hop.entity_id.Value()}, {"field", hop.field_name}};
        auto entity = store.GetEntity(hop.entity_id);
        if (entity.IsErr()) return R::Err(std::move(entity).Error());
        if (entity.Value()) {
            j["object_type"] = entity.Value()->object_type;
            j["technical_name"] = entity.Value()->technical_name;
        } else {
            j["object_type"] = nullptr;
            j["technical_name"] = hop.entity_id.Value();
        }
        if (!hop.edge_id.empty()) {
            j["via"] = {{"edge_id", hop.edge_id},
                        {"kind", hop.edge_kind},
                        {"mapping", nlohmann::json::parse(hop.mapping_json, nullptr, false)}};
        }
        hops.push_back(std::move(j));
    }
    nlohmann::json out = {{"id", start.Value()}, {"field", wanted}, {"hops", hops}};
    // The walk ended where no mapping goes on, unless the depth stopped it.
    out["complete"] = static_cast<int>(chain.size()) <= max_depth;
    if (chain.size() == 1) {
        out["note"] =
            "No field mapping leads into this field: no edge into the entity maps it. The "
            "catalog has field mappings for BW transformations (synced with their rules), the "
            "inputs of CompositeProviders and the InfoProvider of a query.";
    }
    return R::Ok(std::move(out));
}

}  // namespace erpl_adt

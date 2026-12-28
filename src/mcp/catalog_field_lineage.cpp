#include <erpl_adt/mcp/catalog_field_lineage.hpp>

#include <erpl_adt/adt/catalog_lineage.hpp>
#include <erpl_adt/mcp/catalog_lineage_edge.hpp>
#include <erpl_adt/mcp/catalog_lineage_graph.hpp>

#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include <tuple>

namespace erpl_adt {

namespace {

// The edges a field can come in by.
bool CarriesFields(const CatalogEdge& edge) {
    return (edge.kind == "lineage" || edge.kind == "hcpr_input") &&
           !edge.field_mapping_json.empty();
}

// The other fields the edge of a hop takes the field from, which the chain does
// not follow: the unit of an amount, the other operands of a formula.
nlohmann::json OtherSources(const CatalogFeed& feed, const LineageHop& hop) {
    const auto followed = nlohmann::json::parse(hop.mapping_json, nullptr, false);
    nlohmann::json others = nlohmann::json::array();
    for (const auto& edge : feed.edges) {
        if (edge.id != hop.edge_id) continue;
        const auto mapping = nlohmann::json::parse(edge.field_mapping_json, nullptr, false);
        if (!mapping.is_array()) break;
        for (const auto& entry : mapping) {
            if (!entry.is_object() || entry.value("to_field", std::string()) != hop.field_name ||
                entry.value("from_field", std::string()).empty() || entry == followed) {
                continue;
            }
            nlohmann::json other = {{"field", entry["from_field"]}};
            for (const char* key : {"role", "rule"}) {
                if (entry.contains(key)) other[key] = entry[key];
            }
            others.push_back(std::move(other));
        }
        break;
    }
    return others;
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
            auto others = OtherSources(feed, hop);
            if (!others.empty()) j["via"]["also_from"] = std::move(others);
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

namespace {

using nlohmann::json;

std::string Upper(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return text;
}

// Generated ids (DTP_00O2T..., transformation ids): long, without words, with
// digits. components/shared/types.ts of the UI kit has the same rule.
bool IsOpaqueName(const std::string& name) {
    auto id = name;
    for (const char* prefix : {"DTP_", "TR_"}) {
        if (id.rfind(prefix, 0) == 0) id = id.substr(std::string(prefix).size());
    }
    return id.size() >= 24 &&
           std::all_of(id.begin(), id.end(),
                       [](unsigned char c) { return std::isdigit(c) || std::isupper(c); }) &&
           std::any_of(id.begin(), id.end(), [](unsigned char c) { return std::isdigit(c); });
}

struct FieldStep {
    std::string from;  // node keys, "<entity id>#<field>"
    std::string to;
    std::string edge_id;
    std::string edge_kind;
    json entry;
};

struct FieldWalk {
    std::vector<FieldStep> steps;
    std::map<std::string, int> depths;  // key -> hops from the start, negative upstream
    // Constants written into a field on the way up: they have no source field.
    std::vector<FieldStep> constants;
    bool truncated = false;
};

std::string Key(const std::string& entity, const std::string& field) {
    return entity + "#" + field;
}

// Every field (start, field) is mapped from (up) or to (down), breadth first.
Result<FieldWalk, Error> WalkFields(ICatalogStore& store, const EntityId& start,
                                    const std::string& field, bool up, int max_depth) {
    using R = Result<FieldWalk, Error>;
    FieldWalk walk;
    const char* near = up ? "to_field" : "from_field";
    const char* far = up ? "from_field" : "to_field";
    std::vector<std::pair<EntityId, std::string>> level = {{start, field}};
    walk.depths[Key(start.Value(), field)] = 0;
    for (int depth = 1; !level.empty() && !walk.truncated; ++depth) {
        std::vector<std::pair<EntityId, std::string>> next;
        for (const auto& [id, name] : level) {
            auto edges = up ? store.GetEdgesTo(id, 1000) : store.GetEdgesFrom(id, 1000);
            if (edges.IsErr()) return R::Err(std::move(edges).Error());
            for (const auto& edge : edges.Value()) {
                if (!CarriesFields(edge)) continue;
                const auto mapping = json::parse(edge.field_mapping_json, nullptr, false);
                if (!mapping.is_array()) continue;
                for (const auto& entry : mapping) {
                    if (!entry.is_object() || entry.value(near, std::string()) != name) continue;
                    const auto other = entry.value(far, std::string());
                    const auto here = Key(id.Value(), name);
                    if (other.empty()) {
                        if (up && depth <= max_depth) {
                            walk.constants.push_back({"", here, edge.id, edge.kind, entry});
                        }
                        continue;
                    }
                    // One level more than asked for, only to see if the way goes on.
                    if (depth > max_depth || walk.steps.size() == kMaxFieldDownstreamSteps) {
                        walk.truncated = true;
                        break;
                    }
                    const auto& other_id = up ? edge.from_id : edge.to_id;
                    const auto there = Key(other_id.Value(), other);
                    walk.steps.push_back(up ? FieldStep{there, here, edge.id, edge.kind, entry}
                                            : FieldStep{here, there, edge.id, edge.kind, entry});
                    if (walk.depths.emplace(there, up ? -depth : depth).second) {
                        next.emplace_back(other_id, other);
                    }
                }
                if (walk.truncated) break;
            }
            if (walk.truncated) break;
        }
        level = std::move(next);
    }
    return R::Ok(std::move(walk));
}

}  // namespace

Result<std::optional<json>, Error> CatalogFieldLineageDiagramJson(
    ICatalogStore& store, IDiagramRenderer& renderer, const EntityId& start,
    const std::string& field, LineageDirection direction, int max_depth,
    DiagramVariant variant) {
    using R = Result<std::optional<json>, Error>;
    max_depth = std::clamp(max_depth, 1, 50);
    auto start_entity = store.GetEntity(start);
    if (start_entity.IsErr()) return R::Err(std::move(start_entity).Error());
    if (!start_entity.Value()) return R::Ok(std::nullopt);

    const bool up = direction != LineageDirection::Down;
    const bool down = direction != LineageDirection::Up;
    auto trace = CatalogFieldLineageJson(store, start, field, max_depth);
    if (trace.IsErr()) return R::Err(std::move(trace).Error());
    auto upstream = std::move(trace).Value();
    auto wanted = upstream.value("field", field);
    if (!up) upstream["hops"] = json::array({upstream["hops"][0]});

    // Both ways breadth first: a target field can have several rules, a
    // source field several targets. A lower case name means the upper case one.
    FieldWalk walked[2];
    for (const bool way_up : {true, false}) {
        if (way_up ? !up : !down) continue;
        auto walk = WalkFields(store, start, wanted, way_up, max_depth);
        if (walk.IsErr()) return R::Err(std::move(walk).Error());
        walked[way_up ? 0 : 1] = std::move(walk).Value();
    }
    if (walked[0].steps.empty() && walked[1].steps.empty() && Upper(wanted) != wanted) {
        FieldWalk again[2];
        for (const bool way_up : {true, false}) {
            if (way_up ? !up : !down) continue;
            auto walk = WalkFields(store, start, Upper(wanted), way_up, max_depth);
            if (walk.IsErr()) return R::Err(std::move(walk).Error());
            again[way_up ? 0 : 1] = std::move(walk).Value();
        }
        if (!again[0].steps.empty() || !again[1].steps.empty()) {
            wanted = Upper(wanted);
            walked[0] = std::move(again[0]);
            walked[1] = std::move(again[1]);
        }
    }

    std::map<std::string, std::tuple<std::string, std::string, int>> keys;  // entity, field, depth
    std::vector<FieldStep> steps;
    keys.emplace(Key(start.Value(), wanted), std::make_tuple(start.Value(), wanted, 0));
    for (const auto& walk : walked) {
        for (const auto& [key, depth] : walk.depths) {
            const auto hash = key.find('#');
            keys.emplace(key, std::make_tuple(key.substr(0, hash), key.substr(hash + 1), depth));
        }
        steps.insert(steps.end(), walk.steps.begin(), walk.steps.end());
    }

    std::map<std::string, std::optional<CatalogEntity>> entities;
    LineageGraph graph;
    json nodes = json::array();
    for (const auto& [key, at] : keys) {
        const auto& [entity_id, name, depth] = at;
        auto found = entities.find(entity_id);
        if (found == entities.end()) {
            std::optional<CatalogEntity> value;
            auto id = EntityId::Create(entity_id);
            if (id.IsOk()) {
                auto entity = store.GetEntity(id.Value());
                if (entity.IsErr()) return R::Err(std::move(entity).Error());
                value = std::move(entity).Value();
            }
            found = entities.emplace(entity_id, std::move(value)).first;
        }
        const auto& entity = found->second;
        LineageNode node;
        node.id = key;
        node.technical_name = name;
        node.depth = depth;
        std::string technical = entity_id;
        std::string display;
        if (entity) {
            technical = entity->technical_name;
            const auto ends = TransformationEnds(store, *entity);
            display = ends.empty() ? entity->display_name : ends;
            node.object_type = entity->object_type;
            node.subtype = entity->object_subtype.value_or("");
        }
        node.display_name = IsOpaqueName(technical) && !display.empty() ? display : technical;
        node.lane = LineageLane(node.object_type);
        json j = {{"id", key},
                  {"entity_id", entity_id},
                  {"field", name},
                  {"technical_name", technical},
                  {"object_type", node.object_type},
                  {"display_name", display},
                  {"object_label", node.display_name},
                  {"lane", node.lane},
                  {"depth", depth}};
        if (!node.subtype.empty()) j["subtype"] = node.subtype;
        nodes.push_back(std::move(j));
        graph.nodes.push_back(std::move(node));
    }
    std::stable_sort(graph.nodes.begin(), graph.nodes.end(), [](const auto& a, const auto& b) {
        return std::tie(a.depth, a.technical_name, a.id) < std::tie(b.depth, b.technical_name, b.id);
    });

    // One edge per rule; one line per pair of boxes, saying all its rules.
    json edges = json::array();
    std::set<std::string> listed;
    std::map<std::pair<std::string, std::string>, std::size_t> lines;
    for (const auto& step : steps) {
        const auto rule = FieldRuleOf(step.entry);
        const auto label = FieldRuleLabel(rule);
        if (!listed.insert(step.from + "\n" + step.to + "\n" + step.edge_id + "\n" +
                           step.entry.dump()).second) {
            continue;
        }
        json j = {{"from_id", step.from}, {"to_id", step.to},     {"kind", step.edge_kind},
                  {"edge_id", step.edge_id}, {"label", label},     {"rule", rule.kind},
                  {"changes", rule.changes}};
        for (const auto* key : {"rule_type", "formula", "constant"}) {
            if (step.entry.contains(key) && step.entry[key].is_string()) j[key] = step.entry[key];
        }
        edges.push_back(std::move(j));
        const auto [at, added] = lines.emplace(std::make_pair(step.from, step.to), graph.edges.size());
        if (added) {
            graph.edges.push_back({step.from, step.to, step.edge_kind, label,
                                   rule.changes ? kFieldLineThick : kFieldLineThin});
            continue;
        }
        auto& line = graph.edges[at->second];
        if (rule.changes) line.width = kFieldLineThick;
        const auto joined = line.label + " + " + label;
        if (line.label.find(label) == std::string::npos) {
            line.label = joined.size() <= 24 ? joined : line.label + " +";
        }
    }
    json constants = json::array();
    for (const auto& step : walked[0].constants) {
        constants.push_back({{"to_id", step.to},
                             {"edge_id", step.edge_id},
                             {"constant", step.entry.value("constant", std::string())},
                             {"rule_type", step.entry.value("rule_type", std::string())}});
    }

    const auto picture = renderer.RenderSvg(graph, variant);
    json out = {{"id", start.Value()}, {"field", wanted}};
    out["svg"] = picture.IsOk() ? json(picture.Value()) : json(nullptr);
    out["renderer"] = picture.IsOk() ? "anofox" : "none";
    if (picture.IsErr()) out["reason"] = picture.Error();
    out["nodes"] = std::move(nodes);
    out["edges"] = std::move(edges);
    if (!constants.empty()) out["constants"] = std::move(constants);
    if (!up) upstream["hops"][0]["field"] = wanted;
    out["hops"] = upstream["hops"];
    out["complete"] = !up || upstream.value("complete", true);
    out["truncated"] = walked[0].truncated || walked[1].truncated || !out["complete"].get<bool>();
    if (out["edges"].empty() && !out.contains("constants")) {
        out["note"] =
            "No field mapping leads into or out of this field. The catalog has field mappings "
            "for BW transformations (synced with their rules), the inputs of CompositeProviders "
            "and the InfoProvider of a query.";
    }
    return R::Ok(std::move(out));
}

}  // namespace erpl_adt

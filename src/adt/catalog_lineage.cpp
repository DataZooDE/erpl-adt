#include <erpl_adt/adt/catalog_lineage.hpp>

#include <erpl_adt/adt/catalog_ids.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstddef>
#include <ctime>
#include <map>
#include <optional>
#include <set>
#include <sstream>

namespace erpl_adt {

namespace {

std::string UtcTimestampNow() {
    std::time_t now = std::time(nullptr);
    struct tm utc {};
#if defined(_WIN32)
    gmtime_s(&utc, &now);
#else
    gmtime_r(&now, &utc);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &utc);
    return buf;
}

// BwLineageGraph field-scoped node ids look like "field:TYPE:NAME:FIELD"
// (see bw_lineage_graph.cpp's FieldNodeId) — the owning object is TYPE/NAME.
struct FieldNodeRef {
    std::string object_type;
    std::string object_name;
    std::string field_name;
};

std::optional<FieldNodeRef> ParseFieldNodeId(const std::string& id) {
    static constexpr std::string_view kPrefix = "field:";
    if (id.rfind(kPrefix, 0) != 0) return std::nullopt;
    auto rest = id.substr(kPrefix.size());
    auto p1 = rest.find(':');
    if (p1 == std::string::npos) return std::nullopt;
    auto object_type = rest.substr(0, p1);
    auto rest2 = rest.substr(p1 + 1);
    auto p2 = rest2.find(':');
    if (p2 == std::string::npos) return std::nullopt;
    return FieldNodeRef{object_type, rest2.substr(0, p2), rest2.substr(p2 + 1)};
}

// "obj:TYPE:NAME" — see bw_lineage_graph.cpp's ObjectNodeId.
std::optional<std::pair<std::string, std::string>> ParseObjectNodeId(const std::string& id) {
    static constexpr std::string_view kPrefix = "obj:";
    if (id.rfind(kPrefix, 0) != 0) return std::nullopt;
    auto rest = id.substr(kPrefix.size());
    auto p1 = rest.find(':');
    if (p1 == std::string::npos) return std::nullopt;
    return std::make_pair(rest.substr(0, p1), rest.substr(p1 + 1));
}

std::string EscapeJsonString(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '"' || c == '\\') out += '\\';
        out += c;
    }
    return out;
}

// One BW TRFN rule's field mapping, widened beyond the bare from/to pair —
// rule_type ("StepDirect"/"StepFormula"/"StepConstant"/...), formula, and
// constant come straight from BwTransformationRule (already fully parsed by
// ParseTrfnRule, bw_lineage.cpp) but were previously dropped at this exact
// conversion step. Empty strings mean "not applicable to this rule type",
// same convention BwTransformationRule itself already uses.
struct FieldMappingEntry {
    std::string from_field;
    std::string to_field;
    std::string rule_type;
    std::string formula;
    std::string constant;
    std::string role;  // "unit": from_field only gives the unit of the value
};

std::string RenderFieldMappingJson(const std::vector<FieldMappingEntry>& mappings) {
    std::ostringstream oss;
    oss << "[";
    for (size_t i = 0; i < mappings.size(); ++i) {
        if (i > 0) oss << ",";
        const auto& m = mappings[i];
        oss << R"({"from_field":")" << EscapeJsonString(m.from_field)
            << R"(","to_field":")" << EscapeJsonString(m.to_field) << R"(")";
        if (!m.rule_type.empty()) {
            oss << R"(,"rule_type":")" << EscapeJsonString(m.rule_type) << R"(")";
        }
        if (!m.formula.empty()) {
            oss << R"(,"formula":")" << EscapeJsonString(m.formula) << R"(")";
        }
        if (!m.constant.empty()) {
            oss << R"(,"constant":")" << EscapeJsonString(m.constant) << R"(")";
        }
        if (!m.role.empty()) oss << R"(,"role":")" << EscapeJsonString(m.role) << R"(")";
        oss << "}";
    }
    oss << "]";
    return oss.str();
}

} // anonymous namespace

BwLineageConversion ConvertBwLineageGraph(const std::string& system_sid,
                                           const BwLineageGraph& graph,
                                           const std::set<std::string>& known_entity_ids) {
    BwLineageConversion result;
    std::set<std::string> all_known = known_entity_ids;

    // Resolve every node to its owning entity ID, stubbing in entities for
    // anything not already part of the current build.
    std::map<std::string, EntityId> node_owner;  // graph node id -> owning EntityId
    std::string dtp_id;             // whose reads the dtp_* edges come from
    std::string transformation_id;  // ... and the trfn_* edges and field mappings
    std::map<std::string, std::string> node_owner_field;  // field nodes only: field name

    for (const auto& node : graph.nodes) {
        std::string object_type;
        std::string object_name;
        std::string field_name;

        if (auto field_ref = ParseFieldNodeId(node.id)) {
            object_type = field_ref->object_type;
            object_name = field_ref->object_name;
            field_name = field_ref->field_name;
        } else if (auto obj_ref = ParseObjectNodeId(node.id)) {
            object_type = obj_ref->first;
            object_name = obj_ref->second;
        } else {
            continue;  // unrecognized node id shape — nothing to anchor an entity to
        }

        auto entity_id = DeriveEntityId(system_sid, CatalogDomain::Bw, object_type, object_name);
        node_owner.insert_or_assign(node.id, entity_id);
        if (node.role == "dtp") dtp_id = entity_id.Value();
        if (node.role == "transformation") transformation_id = entity_id.Value();
        if (!field_name.empty()) node_owner_field[node.id] = field_name;

        if (all_known.insert(entity_id.Value()).second) {
            CatalogEntity stub(entity_id);
            stub.system_sid = system_sid;
            stub.domain = CatalogDomain::Bw;
            stub.object_type = object_type;
            stub.technical_name = object_name;
            stub.display_name = object_name;
            stub.extracted_at = UtcTimestampNow();
            stub.detail = CatalogDetail::Reference;
            result.stub_entities.push_back(std::move(stub));
        }
    }

    // Direct object-to-object structural edges.
    static const std::set<std::string> kObjectEdgeTypes = {
        "dtp_source", "dtp_target", "trfn_source", "trfn_target"};
    static const std::set<std::string> kUsesEdgeTypes = {"xref"};
    static const std::set<std::string> kFieldEdgeTypes = {"field_mapping", "field_derivation"};

    std::map<std::pair<std::string, std::string>, std::string> direct_edge_kind;
    std::map<std::pair<std::string, std::string>, std::vector<FieldMappingEntry>>
        field_mappings;

    for (const auto& edge : graph.edges) {
        auto from_it = node_owner.find(edge.from);
        auto to_it = node_owner.find(edge.to);
        if (from_it == node_owner.end() || to_it == node_owner.end()) continue;

        auto key = std::make_pair(from_it->second.Value(), to_it->second.Value());

        // With the transformation known, a field goes through it: in under its
        // source name, out by the rule. The same edges as the transformation's
        // own, so that a field trace names the rule and the diagram draws no
        // second line source -> target.
        if (kFieldEdgeTypes.count(edge.type) && !transformation_id.empty() &&
            key.first != transformation_id && key.second != transformation_id) {
            auto from_field_it = node_owner_field.find(edge.from);
            auto to_field_it = node_owner_field.find(edge.to);
            if (from_field_it == node_owner_field.end() || to_field_it == node_owner_field.end()) {
                continue;
            }
            FieldMappingEntry in;
            in.from_field = from_field_it->second;
            in.to_field = from_field_it->second;
            auto& entering = field_mappings[{key.first, transformation_id}];
            const bool known = std::any_of(entering.begin(), entering.end(), [&](const auto& e) {
                return e.from_field == in.from_field;
            });
            if (!known) entering.push_back(std::move(in));
            FieldMappingEntry out;
            out.from_field = from_field_it->second;
            out.to_field = to_field_it->second;
            for (const auto& [attr, member] :
                 {std::pair{"rule_type", &FieldMappingEntry::rule_type},
                  std::pair{"formula", &FieldMappingEntry::formula},
                  std::pair{"constant", &FieldMappingEntry::constant},
                  std::pair{"role", &FieldMappingEntry::role}}) {
                const auto it = edge.attributes.find(attr);
                if (it != edge.attributes.end()) out.*member = it->second;
            }
            field_mappings[{transformation_id, key.second}].push_back(std::move(out));
            continue;  // no short cut source -> target past the transformation
        }

        if (kObjectEdgeTypes.count(edge.type) || kUsesEdgeTypes.count(edge.type)) {
            direct_edge_kind[key] = kUsesEdgeTypes.count(edge.type) ? "uses" : "lineage";
        } else if (kFieldEdgeTypes.count(edge.type)) {
            auto from_field_it = node_owner_field.find(edge.from);
            auto to_field_it = node_owner_field.find(edge.to);
            if (from_field_it != node_owner_field.end() && to_field_it != node_owner_field.end()) {
                FieldMappingEntry entry;
                entry.from_field = from_field_it->second;
                entry.to_field = to_field_it->second;
                auto rule_type_it = edge.attributes.find("rule_type");
                if (rule_type_it != edge.attributes.end()) entry.rule_type = rule_type_it->second;
                auto formula_it = edge.attributes.find("formula");
                if (formula_it != edge.attributes.end()) entry.formula = formula_it->second;
                auto constant_it = edge.attributes.find("constant");
                if (constant_it != edge.attributes.end()) entry.constant = constant_it->second;
                auto role_it = edge.attributes.find("role");
                if (role_it != edge.attributes.end()) entry.role = role_it->second;
                field_mappings[key].push_back(std::move(entry));
            }
        }
        // "contains_field", "field_origin", and anything else are structural
        // noise for the entity-level graph — intentionally not emitted.
    }

    std::set<std::pair<std::string, std::string>> pairs;
    for (const auto& [key, _] : direct_edge_kind) pairs.insert(key);
    for (const auto& [key, _] : field_mappings) pairs.insert(key);

    for (const auto& key : pairs) {
        CatalogEdge cedge(EntityId::Create(key.first).Value(), EntityId::Create(key.second).Value());
        cedge.id = key.first + "->" + key.second;
        auto kind_it = direct_edge_kind.find(key);
        cedge.kind = (kind_it != direct_edge_kind.end()) ? kind_it->second : "lineage";
        auto fm_it = field_mappings.find(key);
        if (fm_it != field_mappings.end()) {
            cedge.field_mapping_json = RenderFieldMappingJson(fm_it->second);
        }
        cedge.extracted_at = UtcTimestampNow();
        cedge.owner_id = (key.first == dtp_id || key.second == dtp_id) ? dtp_id : transformation_id;
        result.edges.push_back(std::move(cedge));
    }

    return result;
}

std::vector<CatalogEdge> UniqueEdges(std::vector<CatalogEdge> edges) {
    std::vector<CatalogEdge> unique;
    std::map<std::string, std::size_t> index;
    for (auto& edge : edges) {
        const auto [known, is_new] = index.emplace(edge.id, unique.size());
        if (is_new) {
            unique.push_back(std::move(edge));
            continue;
        }
        // The mapping of the transformation's own definition knows more of its
        // rules than the lineage graph of a DTP that uses it.
        auto& kept = unique[known->second];
        const auto of_definition = [](const CatalogEdge& e) {
            return e.owner_id == DefinitionOwnerId(e.from_id) ||
                   e.owner_id == DefinitionOwnerId(e.to_id);
        };
        if (kept.field_mapping_json.empty() ||
            (!edge.field_mapping_json.empty() && of_definition(edge) && !of_definition(kept))) {
            kept = std::move(edge);
        }
    }
    return unique;
}

std::vector<CatalogEdge> CatalogWhereUsed(const CatalogFeed& feed, const EntityId& target) {
    std::vector<CatalogEdge> result;
    for (const auto& edge : feed.edges) {
        if (edge.to_id.Value() == target.Value()) {
            result.push_back(edge);
        }
    }
    return result;
}

namespace {

struct FieldStep {
    const CatalogEdge* edge;
    std::string from_field;
    std::string entry;
};

// The steps into (entity, field), in feed order.
std::vector<FieldStep> StepsInto(const CatalogFeed& feed, const std::string& entity,
                                 const std::string& field) {
    static const std::set<std::string> kFollowed = {"lineage", "hcpr_input"};
    std::vector<FieldStep> steps;
    for (const auto& edge : feed.edges) {
        if (kFollowed.count(edge.kind) == 0 || edge.to_id.Value() != entity) continue;
        if (edge.field_mapping_json.empty()) continue;
        const auto mapping = nlohmann::json::parse(edge.field_mapping_json, nullptr, false);
        if (!mapping.is_array()) continue;
        for (const auto& entry : mapping) {
            if (!entry.is_object()) continue;
            const auto to = entry.value("to_field", std::string());
            const auto from = entry.value("from_field", std::string());
            if (to != field || from.empty()) continue;
            steps.push_back({&edge, from, entry.dump()});
            break;
        }
    }
    return steps;
}

// The longest way upstream from (entity, field) within `depth` hops; of two as
// long the first in the feed. A way through a transformation is longer than
// the short cut past it, so the rule is named where it is known.
std::vector<LineageHop> Longest(const CatalogFeed& feed, const EntityId& entity,
                                const std::string& field, int depth,
                                std::set<std::string>& on_path, int& budget) {
    std::vector<LineageHop> best = {{entity, field, "", "", ""}};
    if (depth <= 0 || budget <= 0) return best;
    for (const auto& step : StepsInto(feed, entity.Value(), field)) {
        if (--budget < 0) break;
        const auto key = step.edge->from_id.Value() + "#" + step.from_field;
        if (!on_path.insert(key).second) continue;  // a cycle
        auto rest = Longest(feed, step.edge->from_id, step.from_field, depth - 1, on_path, budget);
        on_path.erase(key);
        if (rest.size() + 1 <= best.size()) continue;
        std::vector<LineageHop> way = {
            {entity, field, step.edge->id, step.edge->kind, step.entry}};
        way.insert(way.end(), rest.begin(), rest.end());
        best = std::move(way);
    }
    return best;
}

}  // namespace

std::vector<LineageHop> CatalogColumnLineage(const CatalogFeed& feed,
                                              const EntityId& start_entity,
                                              const std::string& field_name,
                                              int max_depth) {
    std::set<std::string> on_path = {start_entity.Value() + "#" + field_name};
    int budget = 20000;  // steps looked at, against a feed with many crossing ways
    return Longest(feed, start_entity, field_name, max_depth, on_path, budget);
}

} // namespace erpl_adt

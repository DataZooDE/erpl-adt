#include <erpl_adt/mcp/catalog_lineage_edge.hpp>

#include <erpl_adt/mcp/catalog_lineage_graph.hpp>

#include <algorithm>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace erpl_adt {

namespace {

using nlohmann::json;

std::string Text(const json& object, const char* key) {
    if (!object.is_object()) return "";
    const auto found = object.find(key);
    return found != object.end() && found->is_string() ? found->get<std::string>() : "";
}

// A BW InfoObject name without the leading 0 of SAP's own: CALDAY and 0CALDAY
// are the same day.
std::string Bare(const std::string& name) {
    return !name.empty() && name[0] == '0' ? name.substr(1) : name;
}

}  // namespace

FieldRule FieldRuleOf(const json& entry) {
    const auto from = Text(entry, "from_field");
    const auto to = Text(entry, "to_field");
    auto kind = Text(entry, "kind");
    if (kind.empty()) {
        if (!Text(entry, "formula").empty()) {
            kind = "formula";
        } else if (from.empty() && entry.is_object() && entry.contains("constant")) {
            kind = "constant";
        } else if (!Text(entry, "lookup_object").empty()) {
            kind = "read";
        } else {
            kind = from == to ? "copied" : "renamed";
        }
    }
    static const std::set<std::string> kPassedOn = {"direct", "copied", "renamed", "noupdate"};
    bool changes = kPassedOn.count(kind) == 0;
    // A time rule from a day to the same day passes it on; to a month it derives one.
    if (kind == "time") changes = Bare(from) != Bare(to);
    return {kind, changes};
}

std::string FieldRuleLabel(const FieldRule& rule) {
    static const std::map<std::string, std::string> kLabels = {
        {"direct", "= direct"},     {"copied", "= copied"},      {"renamed", "N renamed"},
        {"formula", "\xc6\x92 formula"}, {"constant", "1 constant"}, {"read", "lookup"},
        {"noupdate", "no update"},  {"initial", "initial value"},
    };
    const auto found = kLabels.find(rule.kind);
    return found != kLabels.end() ? found->second : rule.kind;
}

std::string TransformationEnds(ICatalogStore& store, const CatalogEntity& entity) {
    if (entity.object_type != "TRFN") return "";
    if (!entity.display_name.empty() && entity.display_name != entity.technical_name) return "";
    auto rows = store.GetBwRows(entity.id);
    if (rows.IsErr()) return "";
    for (const auto& row : rows.Value()) {
        if (row.table != "bw_trfn_settings") continue;
        const auto source = Text(row.values, "source_name");
        const auto target = Text(row.values, "target_name");
        if (!source.empty() && !target.empty()) return source + " \xe2\x86\x92 " + target;
    }
    return "";
}

namespace {

json EndJson(ICatalogStore& store, const CatalogEntity& entity) {
    const auto ends = TransformationEnds(store, entity);
    return {{"id", entity.id.Value()},
            {"technical_name", entity.technical_name},
            {"object_type", entity.object_type},
            {"display_name", ends.empty() ? entity.display_name : ends}};
}

// Every edge from `from` to `to`, in the store's order.
Result<std::vector<CatalogEdge>, Error> EdgesBetween(ICatalogStore& store, const EntityId& from,
                                                     const EntityId& to) {
    using R = Result<std::vector<CatalogEdge>, Error>;
    std::vector<CatalogEdge> found;
    constexpr int kPage = 500;
    for (int offset = 0;; offset += kPage) {
        auto edges = store.GetEdgesFrom(from, kPage, offset);
        if (edges.IsErr()) return R::Err(std::move(edges).Error());
        for (auto& edge : edges.Value()) {
            if (edge.to_id.Value() == to.Value()) found.push_back(std::move(edge));
        }
        if (edges.Value().size() < static_cast<std::size_t>(kPage)) break;
    }
    return R::Ok(std::move(found));
}

// The rows of one bw table of an entity.
std::vector<json> BwRows(const std::vector<CatalogBwRow>& rows, const std::string& table) {
    std::vector<json> found;
    for (const auto& row : rows) {
        if (row.table == table) found.push_back(row.values);
    }
    std::stable_sort(found.begin(), found.end(), [](const json& a, const json& b) {
        return a.value("ordinal", 0) < b.value("ordinal", 0);
    });
    return found;
}

json RoutineJson(const json& row) {
    json out = {{"kind", Text(row, "kind")},
                {"class", Text(row, "class_name")},
                {"method", Text(row, "method")}};
    if (row.contains("abap_source") && row["abap_source"].is_string()) {
        out["code"] = row["abap_source"];
        out["extracted"] = row.value("extracted", true);
        if (!Text(row, "language").empty()) out["language"] = Text(row, "language");
    }
    return out;
}

// One row of the arrow's field table from a mapping entry; the rule of a
// transformation from its bw_trfn_rules and bw_trfn_routines rows.
json FieldRow(const json& entry, const std::vector<json>& rules,
              const std::vector<json>& routines) {
    const auto rule = FieldRuleOf(entry);
    const auto from = Text(entry, "from_field");
    json row = {{"to_field", Text(entry, "to_field")},
                {"from_fields", from.empty() ? json::array() : json::array({from})},
                {"kind", rule.kind},
                {"changes", rule.changes}};
    for (const auto* key : {"rule", "rule_type", "formula", "constant", "role"}) {
        const auto value = Text(entry, key);
        if (!value.empty() || (std::string(key) == "constant" && entry.contains(key))) {
            row[key] = value;
        }
    }
    const auto id = Text(entry, "rule");
    const json* stored = nullptr;
    for (const auto& r : rules) {
        if (!id.empty() && Text(r, "rule_id") == id) stored = &r;
    }
    if (stored) {
        for (const auto* key : {"rule_type", "formula", "constant"}) {
            if (!row.contains(key) && !Text(*stored, key).empty()) row[key] = Text(*stored, key);
        }
        if (!Text(*stored, "lookup_object").empty()) {
            row["lookup"] = {{"object", Text(*stored, "lookup_object")},
                             {"type", Text(*stored, "lookup_type")}};
        }
        if ((*stored).contains("steps") && (*stored)["steps"].is_array() &&
            !(*stored)["steps"].empty()) {
            row["steps"] = (*stored)["steps"];
        }
        const auto klass = Text(*stored, "routine_class");
        const auto method = Text(*stored, "routine_method");
        if (!klass.empty() || !method.empty() || rule.kind == "routine") {
            json routine = {{"kind", "rule"}, {"class", klass}, {"method", method}};
            for (const auto& r : routines) {
                if (Text(r, "rule_id") == id ||
                    (!method.empty() && Text(r, "method") == method &&
                     Text(r, "class_name") == klass)) {
                    routine = RoutineJson(r);
                    break;
                }
            }
            row["routine"] = std::move(routine);
        }
    } else if (!Text(entry, "lookup_object").empty()) {
        row["lookup"] = {{"object", Text(entry, "lookup_object")}, {"type", ""}};
    }
    return row;
}

// The value of a JSON setting, or null.
json Setting(const json& row, const char* key) {
    return row.is_object() && row.contains(key) ? row[key] : json(nullptr);
}

json DtpJson(const CatalogEntity& dtp, const std::vector<CatalogBwRow>& bw) {
    json out = {{"id", dtp.id.Value()},
                {"technical_name", dtp.technical_name},
                {"display_name", dtp.display_name}};
    const auto settings = BwRows(bw, "bw_dtp_settings");
    const json row = settings.empty() ? json::object() : settings.front();
    out["type"] = Text(row, "dtp_type");
    out["source"] = {{"name", Text(row, "source_name")}, {"type", Text(row, "source_type")}};
    out["target"] = {{"name", Text(row, "target_name")}, {"type", Text(row, "target_type")}};
    out["source_system"] = Text(row, "source_system");
    auto mode = Text(Setting(row, "extraction"), "extraction_mode");
    if (mode.empty()) mode = Text(row, "request_selection_mode");
    out["extraction_mode"] = mode;
    json more = json::object();
    for (const auto* key : {"request_selection", "extraction", "execution", "runtime",
                            "error_handling", "dtp_execution", "semantic_groups"}) {
        const auto value = Setting(row, key);
        if (!value.is_null() && !(value.is_object() && value.empty())) more[key] = value;
    }
    if (!Text(row, "filter_routine").empty()) more["filter_routine"] = Text(row, "filter_routine");
    out["settings"] = std::move(more);
    out["filters"] = json::array();
    for (const auto& filter : BwRows(bw, "bw_dtp_filters")) {
        json f = json::object();
        for (const auto* key : {"field", "name", "selection_type", "op", "low", "high", "routine"}) {
            if (!Text(filter, key).empty()) f[key] = Text(filter, key);
        }
        if (filter.value("excluding", false)) f["excluding"] = true;
        out["filters"].push_back(std::move(f));
    }
    if (out["filters"].empty()) {
        const auto media = Text(row, "media_type");
        out["filter_note"] =
            settings.empty()
                ? "The settings of this DTP are not in the catalog: it was not read."
            : media.rfind("bw-tables:", 0) == 0
                ? "The filter is not in the catalog: this DTP was read from the BW tables, "
                  "where SAP keeps the filter in a compressed cluster that cannot be read."
                : "No filter is recorded for this DTP: it loads every record of its source.";
    }
    return out;
}

}  // namespace

Result<std::optional<json>, Error> CatalogLineageEdgeJson(ICatalogStore& store,
                                                          const EntityId& from,
                                                          const EntityId& to) {
    using R = Result<std::optional<json>, Error>;
    std::map<std::string, std::optional<CatalogEntity>> entities;
    const auto entity_of = [&](const EntityId& id) -> Result<std::optional<CatalogEntity>, Error> {
        const auto found = entities.find(id.Value());
        if (found != entities.end()) {
            return Result<std::optional<CatalogEntity>, Error>::Ok(found->second);
        }
        auto entity = store.GetEntity(id);
        if (entity.IsOk()) entities[id.Value()] = entity.Value();
        return entity;
    };
    auto from_entity = entity_of(from);
    if (from_entity.IsErr()) return R::Err(std::move(from_entity).Error());
    auto to_entity = entity_of(to);
    if (to_entity.IsErr()) return R::Err(std::move(to_entity).Error());
    if (!from_entity.Value() || !to_entity.Value()) return R::Ok(std::nullopt);
    const auto& source = *from_entity.Value();
    const auto& target = *to_entity.Value();

    auto between = EdgesBetween(store, from, to);
    if (between.IsErr()) return R::Err(std::move(between).Error());
    json out = {{"from", EndJson(store, source)}, {"to", EndJson(store, target)}};
    json kinds = json::array();
    std::string kind;  // as the diagram names the arrow
    LineageEdgeFacts facts;
    std::vector<const CatalogEdge*> flow;
    for (const auto& edge : between.Value()) {
        if (!IsDataFlowEdge(edge.kind, source.object_type)) continue;
        flow.push_back(&edge);
        if (std::find(kinds.begin(), kinds.end(), edge.kind) == kinds.end()) {
            kinds.push_back(edge.kind);
        }
        if (kind.empty() || kind == "xref" || kind == "uses") kind = edge.kind;
        facts.Add(edge);
    }
    out["kinds"] = kinds;
    out["label"] = kind.empty() ? "" : LineageEdgeLabel(kind, source.object_type,
                                                        target.object_type, facts.join,
                                                        facts.fields.size());

    // The rules of a transformation at either end.
    const CatalogEntity* trfn = source.object_type == "TRFN"   ? &source
                                : target.object_type == "TRFN" ? &target
                                                               : nullptr;
    std::vector<json> rules;
    std::vector<json> routines;
    if (trfn) {
        auto bw = store.GetBwRows(trfn->id);
        if (bw.IsErr()) return R::Err(std::move(bw).Error());
        rules = BwRows(bw.Value(), "bw_trfn_rules");
        routines = BwRows(bw.Value(), "bw_trfn_routines");
        out["transformation"] = EndJson(store, *trfn);
        // Start, end and expert routines work on all fields of the load: the
        // arrow out of the transformation shows them.
        json whole = json::array();
        for (const auto& r : routines) {
            if (Text(r, "rule_id").empty() && Text(r, "kind") != "rule") {
                whole.push_back(RoutineJson(r));
            }
        }
        if (trfn == &source && !whole.empty()) out["routines"] = std::move(whole);
    }

    // A row per target field and rule: a rule with several source fields
    // (a formula) is one row, two rules into the same field are two.
    json fields = json::array();
    std::map<std::string, std::size_t> rows;
    for (const auto* edge : flow) {
        const auto mapping = json::parse(edge->field_mapping_json, nullptr, false);
        if (!mapping.is_array()) continue;
        for (const auto& entry : mapping) {
            if (!entry.is_object() || Text(entry, "to_field").empty()) continue;
            const auto rule = Text(entry, "rule");
            const auto key = edge->kind + "\n" + Text(entry, "to_field") + "\n" +
                             (rule.empty() ? "=" + Text(entry, "from_field") : rule);
            const auto [at, added] = rows.emplace(key, fields.size());
            if (!added) {
                auto& sources = fields[at->second]["from_fields"];
                const auto more = Text(entry, "from_field");
                if (!more.empty() && std::find(sources.begin(), sources.end(), more) == sources.end()) {
                    sources.push_back(more);
                }
                continue;
            }
            auto row = FieldRow(entry, rules, routines);
            if (flow.size() > 1) row["edge_kind"] = edge->kind;
            fields.push_back(std::move(row));
        }
    }
    out["fields"] = fields;

    // A DTP at either end: its settings, and the transformations that map the
    // fields it moves.
    const CatalogEntity* dtp = source.object_type == "DTPA"   ? &source
                               : target.object_type == "DTPA" ? &target
                                                              : nullptr;
    if (dtp) {
        auto bw = store.GetBwRows(dtp->id);
        if (bw.IsErr()) return R::Err(std::move(bw).Error());
        out["dtp"] = DtpJson(*dtp, bw.Value());
        std::set<std::string> sources;
        std::set<std::string> targets;
        auto into = store.GetEdgesTo(dtp->id, 500);
        if (into.IsErr()) return R::Err(std::move(into).Error());
        for (const auto& e : into.Value()) {
            if (e.kind == "lineage") sources.insert(e.from_id.Value());
        }
        auto out_of = store.GetEdgesFrom(dtp->id, 500);
        if (out_of.IsErr()) return R::Err(std::move(out_of).Error());
        for (const auto& e : out_of.Value()) {
            if (e.kind == "lineage") targets.insert(e.to_id.Value());
        }
        json transformations = json::array();
        for (const auto& t : targets) {
            auto target_id = EntityId::Create(t);
            if (target_id.IsErr()) continue;
            auto feeding = store.GetEdgesTo(target_id.Value(), 500);
            if (feeding.IsErr()) return R::Err(std::move(feeding).Error());
            for (const auto& e : feeding.Value()) {
                if (e.kind != "lineage") continue;
                auto candidate = entity_of(e.from_id);
                if (candidate.IsErr()) return R::Err(std::move(candidate).Error());
                if (!candidate.Value() || candidate.Value()->object_type != "TRFN") continue;
                auto reads = store.GetEdgesTo(e.from_id, 500);
                if (reads.IsErr()) return R::Err(std::move(reads).Error());
                for (const auto& r : reads.Value()) {
                    if (r.kind != "lineage" || sources.count(r.from_id.Value()) == 0) continue;
                    auto j = EndJson(store, *candidate.Value());
                    j["from_id"] = r.from_id.Value();
                    j["to_id"] = t;
                    transformations.push_back(std::move(j));
                    break;
                }
            }
        }
        out["transformations"] = std::move(transformations);
    }

    if (fields.empty()) {
        out["note"] =
            flow.empty() ? "No data flow edge leads from " + source.technical_name + " to " +
                               target.technical_name + "."
            : dtp ? "A DTP moves records from its source to its target; it maps no fields. "
                    "The fields are mapped by the transformation between the same two objects."
                  : "This link has no field mapping in the catalog: it says that " +
                        target.technical_name + " uses " + source.technical_name +
                        ", not which fields go where.";
    }
    return R::Ok(std::move(out));
}

}  // namespace erpl_adt

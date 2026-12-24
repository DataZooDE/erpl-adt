#include <erpl_adt/mcp/catalog_tool_handlers.hpp>

#include <erpl_adt/adt/catalog_bw.hpp>
#include <erpl_adt/mcp/tool_metadata.hpp>

#include <erpl_adt/adt/catalog_overlay.hpp>
#include <erpl_adt/core/log.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <limits>
#include <map>
#include <set>
#include <sstream>

namespace erpl_adt {

namespace {

// Both forms, same rationale as mcp_tool_handlers.cpp: the text block keeps
// older clients working, structuredContent stops everyone re-parsing it.
ToolResult MakeOkResult(const nlohmann::json& data) {
    ToolResult result;
    result.is_error = false;
    result.content = nlohmann::json::array({{{"type", "text"}, {"text", data.dump()}}});
    result.structured = data;
    return result;
}

ToolResult MakeErrorResult(const Error& error) {
    ToolResult result;
    result.is_error = true;
    result.content = nlohmann::json::array({{{"type", "text"}, {"text", error.ToJson()}}});
    return result;
}

ToolResult MakeParamError(const std::string& msg) {
    ToolResult result;
    result.is_error = true;
    result.content = nlohmann::json::array({{{"type", "text"}, {"text", msg}}});
    return result;
}

std::optional<std::string> RequireString(const nlohmann::json& params, const std::string& key,
                                         ToolResult& out_error) {
    if (!params.contains(key) || !params[key].is_string() || params[key].get<std::string>().empty()) {
        out_error = MakeParamError("Missing required parameter: " + key);
        return std::nullopt;
    }
    return params[key].get<std::string>();
}

std::string OptString(const nlohmann::json& params, const std::string& key,
                      const std::string& default_val = "") {
    if (params.contains(key) && params[key].is_string()) return params[key].get<std::string>();
    return default_val;
}

int OptInt(const nlohmann::json& params, const std::string& key, int default_val) {
    if (params.contains(key) && params[key].is_number_integer()) return params[key].get<int>();
    return default_val;
}

nlohmann::json StringProp(const std::string& desc) {
    return {{"type", "string"}, {"description", desc}};
}
nlohmann::json IntProp(const std::string& desc) {
    return {{"type", "integer"}, {"description", desc}};
}
nlohmann::json MakeSchema(nlohmann::json properties, nlohmann::json required) {
    if (properties.is_null()) properties = nlohmann::json::object();
    if (required.is_null()) required = nlohmann::json::array();
    return {{"type", "object"}, {"properties", std::move(properties)}, {"required", std::move(required)}};
}

// FR-MCP-3: every catalog_* response carries schema_version and
// cache_synced_at so a caller can tell how fresh an answer is without a
// separate round-trip. Only a run that read its whole scope makes the cache
// fresh: cache_last_run tells about a later one that failed or is partial.
void AttachCacheMeta(ICatalogStore& store, nlohmann::json& j) {
    auto warnings = nlohmann::json::array();
    auto version = store.SchemaVersion();
    j["schema_version"] = version.IsOk() ? version.Value() : 0;
    if (version.IsErr()) warnings.push_back("schema_version: " + version.Error().ToString());

    // null: no `catalog sync` has completed yet (full sink only)
    j["cache_synced_at"] = nullptr;
    auto complete = store.RecentSyncRuns(1, "ok");
    if (complete.IsErr()) {
        warnings.push_back("cache_synced_at: " + complete.Error().ToString());
    } else if (!complete.Value().empty()) {
        j["cache_synced_at"] = complete.Value()[0].finished_at;
        j["cache_synced_scope"] = complete.Value()[0].scope;
    }
    auto last = store.RecentSyncRuns(1);
    if (last.IsErr()) {
        warnings.push_back("cache_last_run: " + last.Error().ToString());
    } else if (!last.Value().empty()) {
        const auto& run = last.Value()[0];
        j["cache_last_run"] = {
            {"finished_at", run.finished_at}, {"scope", run.scope}, {"status", run.status}};
    }
    if (!warnings.empty()) j["cache_warnings"] = std::move(warnings);
}

// NFR-5: every catalog_* call logs (tool, latency_ms, result_count) at -v so
// the §5.1 latency targets are checkable in the field, not just claimed.
void LogToolLatency(const std::string& tool, std::chrono::steady_clock::time_point start,
                     size_t result_count) {
    auto latency_ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start)
            .count();
    std::ostringstream msg;
    msg << "tool=" << tool << " latency_ms=" << latency_ms << " result_count=" << result_count;
    LogInfo("catalog", msg.str());
}

nlohmann::json EntityToJson(const CatalogEntity& e) {
    nlohmann::json ej;
    ej["id"] = e.id.Value();
    ej["domain"] = ToString(e.domain);
    ej["object_type"] = e.object_type;
    if (e.object_subtype.has_value()) ej["object_subtype"] = *e.object_subtype;
    ej["technical_name"] = e.technical_name;
    ej["display_name"] = e.display_name;
    if (!e.system_sid.empty()) ej["system_sid"] = e.system_sid;
    if (e.package_or_infoarea.has_value()) ej["package_or_infoarea"] = *e.package_or_infoarea;
    if (e.abap_package.has_value()) ej["abap_package"] = *e.abap_package;
    if (e.biz_definition.has_value()) ej["biz_definition"] = *e.biz_definition;
    if (e.biz_owner.has_value()) ej["biz_owner"] = *e.biz_owner;
    if (e.biz_lob.has_value()) ej["biz_lob"] = *e.biz_lob;
    if (e.biz_confidentiality.has_value()) ej["biz_confidentiality"] = *e.biz_confidentiality;
    if (e.biz_curated_by.has_value()) ej["biz_curated_by"] = *e.biz_curated_by;
    if (e.biz_curated_at.has_value()) ej["biz_curated_at"] = *e.biz_curated_at;
    if (!e.extracted_at.empty()) ej["extracted_at"] = e.extracted_at;
    if (e.changed_by.has_value()) ej["changed_by"] = *e.changed_by;
    if (e.changed_at.has_value()) ej["changed_at"] = *e.changed_at;
    if (e.source_table.has_value()) ej["source_table"] = *e.source_table;
    ej["curated"] = e.biz_curated_by.has_value() || e.biz_curated_at.has_value();
    if (!e.raw_json.empty()) ej["raw_source"] = e.raw_json;
    return ej;
}

nlohmann::json EdgeToJson(const CatalogEdge& e) {
    nlohmann::json ej;
    ej["id"] = e.id;
    ej["from_id"] = e.from_id.Value();
    ej["to_id"] = e.to_id.Value();
    ej["kind"] = e.kind;
    ej["resolution"] = e.resolution;
    if (!e.field_mapping_json.empty()) {
        ej["field_mapping"] = nlohmann::json::parse(e.field_mapping_json, nullptr, false);
    }
    if (e.detail_json.has_value()) {
        ej["detail"] = nlohmann::json::parse(*e.detail_json, nullptr, false);
    }
    return ej;
}

// An edge and every kind that relates its two ends in the same way.
struct MergedEdge {
    CatalogEdge edge;
    std::vector<std::string> kinds;
};

// A CompositeProvider built on a provider is also in that provider's where-used
// list: one row for the hcpr_input edge, which says more, with both kinds.
std::vector<MergedEdge> MergeEdges(const std::vector<CatalogEdge>& edges) {
    const auto ends = [](const CatalogEdge& e) {
        return std::pair{e.from_id.Value(), e.to_id.Value()};
    };
    std::set<std::pair<std::string, std::string>> inputs;
    std::set<std::pair<std::string, std::string>> used;
    for (const auto& edge : edges) {
        if (edge.kind == "hcpr_input") inputs.insert(ends(edge));
        if (edge.kind == "xref") used.insert(ends(edge));
    }
    std::vector<MergedEdge> merged;
    for (const auto& edge : edges) {
        if (edge.kind == "xref" && inputs.count(ends(edge)) != 0) continue;
        MergedEdge row{edge, {edge.kind}};
        if (edge.kind == "hcpr_input" && used.count(ends(edge)) != 0) row.kinds.push_back("xref");
        merged.push_back(std::move(row));
    }
    return merged;
}

// The SAP systems the cached entities come from, sorted. The store has no query
// for them, so this reads the header row of every entity.
Result<std::set<std::string>, Error> SystemSids(ICatalogStore& store) {
    ICatalogStore::SearchOptions options;
    options.max_results = std::numeric_limits<int>::max() - 1;  // the store adds one
    auto page = store.SearchFtsPage("", options);  // "" lists, it does not search
    if (page.IsErr()) {
        return Result<std::set<std::string>, Error>::Err(std::move(page).Error());
    }
    std::set<std::string> sids;
    for (const auto& hit : page.Value().hits) {
        if (!hit.entity.system_sid.empty()) sids.insert(hit.entity.system_sid);
    }
    return Result<std::set<std::string>, Error>::Ok(std::move(sids));
}

// EdgeToJson plus the technical name, object type and display name of both
// ends, null for an end that is not in the catalog. One instance per tool call:
// it looks every distinct id up once.
class NamedEdges {
public:
    explicit NamedEdges(ICatalogStore& store) : store_(store) {}

    Result<nlohmann::json, Error> ToJson(const CatalogEdge& e) {
        nlohmann::json ej = EdgeToJson(e);
        for (const auto& [side, id] : {std::pair{std::string("from"), &e.from_id},
                                       std::pair{std::string("to"), &e.to_id}}) {
            auto found = names_.find(id->Value());
            if (found == names_.end()) {
                auto entity = store_.GetEntity(*id);
                if (entity.IsErr()) {
                    return Result<nlohmann::json, Error>::Err(std::move(entity).Error());
                }
                Names names;
                if (const auto& value = entity.Value()) {
                    names = {value->technical_name, value->object_type, value->display_name};
                }
                found = names_.emplace(id->Value(), std::move(names)).first;
            }
            ej[side + "_technical_name"] = found->second.technical_name;
            ej[side + "_object_type"] = found->second.object_type;
            ej[side + "_display_name"] = found->second.display_name;
        }
        return Result<nlohmann::json, Error>::Ok(std::move(ej));
    }

private:
    // JSON values: null until the entity is found.
    struct Names {
        nlohmann::json technical_name;
        nlohmann::json object_type;
        nlohmann::json display_name;
    };
    ICatalogStore& store_;
    std::map<std::string, Names> names_;
};

nlohmann::json LineageDiagramJson(const LineageGraph& graph,
                                  const Result<std::string, std::string>& svg) {
    nlohmann::json j;
    j["svg"] = svg.IsOk() ? nlohmann::json(svg.Value()) : nlohmann::json(nullptr);
    j["renderer"] = svg.IsOk() ? "anofox" : "none";
    if (svg.IsErr()) j["reason"] = svg.Error();
    j["nodes"] = nlohmann::json::array();
    for (const auto& node : graph.nodes) {
        j["nodes"].push_back({{"id", node.id},
                              {"technical_name", node.technical_name},
                              {"object_type", node.object_type},
                              {"display_name", node.display_name},
                              {"depth", node.depth},
                              {"lane", node.lane}});
    }
    j["edges"] = nlohmann::json::array();
    for (const auto& edge : graph.edges) {
        j["edges"].push_back(
            {{"from_id", edge.from_id}, {"to_id", edge.to_id}, {"kind", edge.kind}});
    }
    j["truncated"] = graph.truncated;
    return j;
}

} // anonymous namespace

Result<std::optional<nlohmann::json>, Error> CatalogLineageDiagramJson(
    ICatalogStore& store, IDiagramRenderer& renderer, const EntityId& id,
    LineageDirection direction, int max_depth, DiagramVariant variant) {
    using R = Result<std::optional<nlohmann::json>, Error>;
    auto graph = BuildLineageGraph(store, id, direction,
                                   std::clamp(max_depth, 1, kMaxDiagramDepth));
    if (graph.IsErr()) return R::Err(std::move(graph).Error());
    if (!graph.Value().has_value()) return R::Ok(std::nullopt);
    const auto& found = *graph.Value();
    return R::Ok(LineageDiagramJson(found, renderer.RenderSvg(found, variant)));
}

std::optional<LineageDirection> ParseLineageDirection(const std::string& text) {
    if (text == "down") return LineageDirection::Down;
    if (text == "up") return LineageDirection::Up;
    if (text == "both") return LineageDirection::Both;
    return std::nullopt;
}

std::optional<DiagramVariant> ParseDiagramVariant(const std::string& text) {
    if (text == "light") return DiagramVariant::Light;
    if (text == "dark") return DiagramVariant::Dark;
    return std::nullopt;
}

Result<std::optional<nlohmann::json>, Error> CatalogGetJson(ICatalogStore& store,
                                                            const EntityId& id) {
    using R = Result<std::optional<nlohmann::json>, Error>;
    auto entity_result = store.GetEntity(id);
    if (entity_result.IsErr()) return R::Err(std::move(entity_result).Error());
    if (!entity_result.Value().has_value()) return R::Ok(std::nullopt);
    auto fields_result = store.GetFields(id);
    if (fields_result.IsErr()) return R::Err(std::move(fields_result).Error());

    nlohmann::json j = EntityToJson(*entity_result.Value());
    j["fields"] = nlohmann::json::array();
    for (const auto& f : fields_result.Value()) {
        nlohmann::json fj;
        fj["name"] = f.name;
        if (f.data_type.has_value()) fj["data_type"] = *f.data_type;
        if (f.role.has_value()) fj["role"] = *f.role;
        if (f.description.has_value()) fj["description"] = *f.description;
        if (f.length.has_value()) fj["length"] = *f.length;
        if (f.decimals.has_value()) fj["decimals"] = *f.decimals;
        if (f.aggregation.has_value()) fj["aggregation"] = *f.aggregation;
        if (f.unit.has_value()) fj["unit"] = *f.unit;
        if (f.formula.has_value()) fj["formula"] = *f.formula;
        if (f.is_key) fj["is_key"] = true;
        if (f.check_table.has_value()) fj["check_table"] = *f.check_table;
        if (f.fixed_values_json.has_value()) {
            fj["fixed_values"] = nlohmann::json::parse(*f.fixed_values_json, nullptr, false);
        }
        if (f.source_expression.has_value()) fj["source_expression"] = *f.source_expression;
        if (f.annotations_json.has_value()) {
            fj["annotations"] = nlohmann::json::parse(*f.annotations_json, nullptr, false);
        }
        j["fields"].push_back(std::move(fj));
    }

    auto rows = store.GetBwRows(id);
    if (rows.IsErr()) return R::Err(std::move(rows).Error());
    if (!rows.Value().empty()) j["bw"] = CatalogBwToJson(rows.Value());
    return R::Ok(std::move(j));
}

void RegisterCatalogStoreTools(ToolRegistry& registry, std::shared_ptr<ICatalogStore> store,
                               std::shared_ptr<IDiagramRenderer> renderer) {
    if (!renderer) renderer = MakeAnofoxDiagramRenderer();

    registry.Register(
        "catalog_search",
        "Fast full-text/semantic search over an already-sunk catalog cache — no ADT/SAP call. "
        "Hits are ranked: exact technical name, then names starting with or containing the "
        "query, then names, descriptions and curation, then field texts; typos are matched "
        "only when little else is found. "
        "Use for interactive lookups (agent context assembly, type-ahead); use catalog_build/"
        "catalog_export instead when you need a live, current-state extraction.",
        MakeSchema(
            {{"query",
              StringProp("Search text — empty (or \"*\") browses all entities in "
                          "technical-name order instead of ranking a match")},
             {"mode", StringProp("fts (default) | vss | hybrid — vss/hybrid require embeddings")},
             {"max_results", IntProp("Maximum results per page (default: 20)")},
             {"cursor", IntProp("Opaque pagination cursor from a prior response's next_cursor "
                                "(default: 0, first page)")},
             {"domain", StringProp("Filter to one domain: ABAP | DDIC | CDS | BW")},
             {"object_type",
              StringProp("Filter to one exact object type, e.g. \"TABL/DT\", \"IOBJ\" — see "
                          "catalog_object_types for what's actually present")},
             {"subtype",
              StringProp("Filter to one exact object subtype, e.g. \"REP\" (a real BW query, "
                          "as opposed to \"VAR\"/\"CKF\"/\"RKF\"/\"FILT\"/\"STR\" which also "
                          "carry object_type ELEM) — see catalog_object_subtypes for what's "
                          "actually present")},
             {"curated_only", {{"type", "boolean"},
                               {"description", "Only entities a steward has curated"}}}},
            {}),
        [store](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            if (params.contains("query") && !params["query"].is_string()) {
                return MakeParamError("query must be a string");
            }
            // Empty query is deliberately allowed (unlike RequireString's
            // usual empty-rejects-as-missing rule) — it's the "browse
            // everything" signal, not a malformed request.
            auto query = OptString(params, "query", "");
            auto mode = OptString(params, "mode", "fts");
            if (mode != "fts") {
                return MakeParamError("mode '" + mode +
                                      "' requires an embedding provider; only 'fts' is available "
                                      "via this tool today (vss/hybrid: use `catalog search` CLI)");
            }
            ICatalogStore::SearchOptions options;
            options.max_results = OptInt(params, "max_results", 20);
            options.offset = OptInt(params, "cursor", 0);
            if (params.contains("domain") && params["domain"].is_string()) {
                options.domain = params["domain"].get<std::string>();
            }
            if (params.contains("object_type") && params["object_type"].is_string()) {
                options.object_type = params["object_type"].get<std::string>();
            }
            if (params.contains("subtype") && params["subtype"].is_string()) {
                options.object_subtype = params["subtype"].get<std::string>();
            }
            if (params.contains("curated_only") && params["curated_only"].is_boolean()) {
                options.curated_only = params["curated_only"].get<bool>();
            }

            auto t0 = std::chrono::steady_clock::now();
            auto result = store->SearchFtsPage(query, options);
            if (result.IsErr()) return MakeErrorResult(result.Error());
            LogToolLatency("catalog_search", t0, result.Value().hits.size());

            nlohmann::json j;
            j["hits"] = nlohmann::json::array();
            for (const auto& hit : result.Value().hits) {
                nlohmann::json hj = EntityToJson(hit.entity);
                hj["score"] = hit.score;
                j["hits"].push_back(std::move(hj));
            }
            j["has_more"] = result.Value().has_more;
            j["next_cursor"] = result.Value().has_more
                                    ? nlohmann::json(options.offset +
                                                      static_cast<int>(result.Value().hits.size()))
                                    : nlohmann::json(nullptr);
            AttachCacheMeta(*store, j);
            return MakeOkResult(j);
        });

    registry.Register(
        "catalog_get",
        "Fetch one catalog entity (with its fields) by ID from the cache — no ADT/SAP call.",
        MakeSchema({{"id", StringProp("Entity ID (from catalog_search/catalog_build)")}}, {"id"}),
        [store](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto id_str = RequireString(params, "id", err);
            if (!id_str) return err;
            auto id = EntityId::Create(*id_str);
            if (id.IsErr()) return MakeParamError(id.Error());

            auto found = CatalogGetJson(*store, id.Value());
            if (found.IsErr()) return MakeErrorResult(found.Error());
            if (!found.Value().has_value()) {
                return MakeParamError("No entity with id: " + *id_str);
            }
            nlohmann::json j = std::move(*std::move(found).Value());
            AttachCacheMeta(*store, j);
            return MakeOkResult(j);
        });

    registry.Register(
        "catalog_where_used",
        "Catalog-wide where-used: every cached entity with an edge pointing at the given ID "
        "(FR-7) — no ADT/SAP call. When has_more is true there are more users: pass next_cursor.",
        MakeSchema(
            {{"id", StringProp("Entity ID")},
             {"max_results", IntProp("Maximum results per page (default: 50)")},
             {"cursor", IntProp("Opaque pagination cursor from a prior response's next_cursor "
                                "(default: 0, first page)")}},
            {"id"}),
        [store](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto id_str = RequireString(params, "id", err);
            if (!id_str) return err;
            auto id = EntityId::Create(*id_str);
            if (id.IsErr()) return MakeParamError(id.Error());
            const int max_results = std::max(1, OptInt(params, "max_results", 50));
            const int offset = std::max(0, OptInt(params, "cursor", 0));

            // All of them: a page is cut after rows are merged.
            auto edges_result =
                store->GetEdgesTo(id.Value(), std::numeric_limits<int>::max());
            if (edges_result.IsErr()) return MakeErrorResult(edges_result.Error());
            const auto rows = MergeEdges(edges_result.Value());
            const auto first = std::min(rows.size(), static_cast<size_t>(offset));
            const auto last = std::min(rows.size(), first + static_cast<size_t>(max_results));
            const bool has_more = last < rows.size();

            nlohmann::json j;
            j["edges"] = nlohmann::json::array();
            NamedEdges named(*store);
            for (size_t i = first; i < last; ++i) {
                auto ej = named.ToJson(rows[i].edge);
                if (ej.IsErr()) return MakeErrorResult(ej.Error());
                auto row = std::move(ej).Value();
                row["kinds"] = rows[i].kinds;
                j["edges"].push_back(std::move(row));
            }
            j["has_more"] = has_more;
            j["next_cursor"] =
                has_more ? nlohmann::json(offset + max_results) : nlohmann::json(nullptr);
            AttachCacheMeta(*store, j);
            return MakeOkResult(j);
        });

    registry.Register(
        "catalog_edges",
        "The direct edges of one cached entity, all kinds (uses_iobj, unit_of, exception_ref, "
        "fk, ...), with the names of both ends — no ADT/SAP call. direction \"out\" (default) "
        "gives what this entity depends on or refers to, \"in\" what points at it. One hop "
        "only; use catalog_lineage for the data flow over several hops. When has_more is true "
        "pass next_cursor.",
        MakeSchema(
            {{"id", StringProp("Entity ID")},
             {"direction",
              {{"type", "string"},
               {"enum", {"out", "in"}},
               {"description", "out (default): edges from the entity; in: edges to it"}}},
             {"kinds",
              {{"type", "array"},
               {"items", {{"type", "string"}}},
               {"description", "Only these edge kinds; empty or absent: all"}}},
             {"max_results", IntProp("Maximum results per page (default: 50)")},
             {"cursor", IntProp("Opaque pagination cursor from a prior response's next_cursor "
                                "(default: 0, first page)")}},
            {"id"}),
        [store](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto id_str = RequireString(params, "id", err);
            if (!id_str) return err;
            auto id = EntityId::Create(*id_str);
            if (id.IsErr()) return MakeParamError(id.Error());

            const auto direction = params.value("direction", nlohmann::json("out"));
            if (direction != "out" && direction != "in") {
                return MakeParamError("direction must be \"out\" or \"in\"");
            }
            std::set<std::string> kinds;
            if (params.contains("kinds")) {
                const auto& wanted = params["kinds"];
                if (!wanted.is_array() ||
                    !std::all_of(wanted.begin(), wanted.end(),
                                 [](const nlohmann::json& kind) { return kind.is_string(); })) {
                    return MakeParamError("kinds must be an array of strings");
                }
                for (const auto& kind : wanted) kinds.insert(kind.get<std::string>());
            }
            const auto max_results =
                static_cast<size_t>(std::max(1, OptInt(params, "max_results", 50)));
            const auto offset = static_cast<size_t>(std::max(0, OptInt(params, "cursor", 0)));

            auto t0 = std::chrono::steady_clock::now();
            // All of them: the store cannot filter by kind, nor skip outgoing ones.
            constexpr int kAll = std::numeric_limits<int>::max();
            auto edges = direction == "out" ? store->GetEdgesFrom(id.Value(), kAll)
                                            : store->GetEdgesTo(id.Value(), kAll);
            if (edges.IsErr()) return MakeErrorResult(edges.Error());

            nlohmann::json j;
            j["edges"] = nlohmann::json::array();
            NamedEdges named(*store);
            size_t matched = 0;
            bool has_more = false;
            std::vector<CatalogEdge> wanted_edges;
            for (const auto& edge : edges.Value()) {
                if (kinds.empty() || kinds.count(edge.kind) != 0) wanted_edges.push_back(edge);
            }
            for (const auto& [edge, row_kinds] : MergeEdges(wanted_edges)) {
                if (matched++ < offset) continue;
                if (j["edges"].size() == max_results) {
                    has_more = true;
                    break;
                }
                auto ej = named.ToJson(edge);
                if (ej.IsErr()) return MakeErrorResult(ej.Error());
                auto row = std::move(ej).Value();
                row["kinds"] = row_kinds;
                j["edges"].push_back(std::move(row));
            }
            LogToolLatency("catalog_edges", t0, j["edges"].size());
            j["has_more"] = has_more;
            j["next_cursor"] =
                has_more ? nlohmann::json(offset + max_results) : nlohmann::json(nullptr);
            AttachCacheMeta(*store, j);
            return MakeOkResult(j);
        });

    registry.Register(
        "catalog_lineage",
        "End-to-end lineage from the cache: every data flow edge up to max_depth hops, on all "
        "branches — no ADT/SAP call. direction \"down\" (default) gives what this entity feeds "
        "into, \"up\" what it is fed by. In BW this includes transformations, DTPs, queries and "
        "the CompositeProviders built on an InfoProvider (hcpr_input). Foreign keys, CDS "
        "associations and InfoObject usage are no data flow and are not followed. When truncated "
        "is true the flow goes on behind max_depth or the limit of 1000 edges (see truncated_by): "
        "call again with a higher max_depth, or with the id where it stopped.",
        MakeSchema(
            {{"id", StringProp("Entity ID")},
             {"direction",
              {{"type", "string"},
               {"enum", {"down", "up"}},
               {"description", "down (default): what the entity feeds into; up: what feeds it"}}},
             {"max_depth", IntProp("Max hops to follow (default: 5)")}},
            {"id"}),
        [store](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto id_str = RequireString(params, "id", err);
            if (!id_str) return err;
            auto start_id = EntityId::Create(*id_str);
            if (start_id.IsErr()) return MakeParamError(start_id.Error());
            const int max_depth = OptInt(params, "max_depth", 5);
            const auto direction =
                params.value("direction", nlohmann::json("down")).is_string()
                    ? params.value("direction", std::string("down"))
                    : std::string();
            if (direction != "down" && direction != "up") {
                return MakeParamError("direction must be \"down\" or \"up\"");
            }
            const bool up = direction == "up";

            auto walk = WalkDataFlow(*store, start_id.Value(), up, max_depth,
                                     [](const CatalogEdge&) { return true; });
            if (walk.IsErr()) return MakeErrorResult(walk.Error());
            nlohmann::json chain = nlohmann::json::array();
            NamedEdges named(*store);
            for (const auto& step : walk.Value().steps) {
                auto converted = named.ToJson(step.edge);
                if (converted.IsErr()) return MakeErrorResult(converted.Error());
                auto ej = std::move(converted).Value();
                ej["depth"] = step.depth;
                chain.push_back(std::move(ej));
            }
            const auto& truncated_by = walk.Value().truncated_by;

            nlohmann::json j;
            j["direction"] = direction;
            j["chain"] = std::move(chain);
            j["truncated"] = !truncated_by.empty();
            if (!truncated_by.empty()) j["truncated_by"] = truncated_by;
            AttachCacheMeta(*store, j);
            return MakeOkResult(j);
        });

    registry.Register(
        "catalog_lineage_diagram",
        "The data flow around one entity as a picture: nodes (with their BW layer as lane), "
        "edges and an SVG drawn by the optional anofox_visualization DuckDB extension, from the "
        "cache — no ADT/SAP call. Follows the same edges as catalog_lineage. Every node box of "
        "the SVG carries data-node with the entity id. Without the extension renderer is "
        "\"none\", svg is null and reason says why; nodes and edges are still there. truncated "
        "is true when the flow goes on behind max_depth or 150 nodes / 300 edges.",
        MakeSchema(
            {{"id", StringProp("Entity ID")},
             {"direction",
              {{"type", "string"},
               {"enum", {"down", "up", "both"}},
               {"description", "both (default), down: what it feeds into, up: what feeds it"}}},
             {"max_depth", IntProp("Max hops to follow (default: 3, max: 8)")},
             {"variant",
              {{"type", "string"},
               {"enum", {"light", "dark"}},
               {"description", "Colours of the SVG (default: light)"}}}},
            {"id"}),
        [store, renderer](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto id_str = RequireString(params, "id", err);
            if (!id_str) return err;
            auto id = EntityId::Create(*id_str);
            if (id.IsErr()) return MakeParamError(id.Error());
            const auto direction = ParseLineageDirection(OptString(params, "direction", "both"));
            if (!direction) {
                return MakeParamError("direction must be \"down\", \"up\" or \"both\"");
            }
            const auto variant = ParseDiagramVariant(OptString(params, "variant", "light"));
            if (!variant) return MakeParamError("variant must be \"light\" or \"dark\"");

            auto t0 = std::chrono::steady_clock::now();
            auto diagram =
                CatalogLineageDiagramJson(*store, *renderer, id.Value(), *direction,
                                          OptInt(params, "max_depth", 3), *variant);
            if (diagram.IsErr()) return MakeErrorResult(diagram.Error());
            if (!diagram.Value().has_value()) {
                return MakeParamError("No entity with id: " + *id_str);
            }
            nlohmann::json j = std::move(*std::move(diagram).Value());
            LogToolLatency("catalog_lineage_diagram", t0, j["nodes"].size());
            AttachCacheMeta(*store, j);
            ToolResult result = MakeOkResult(j);
            // The picture is for a view, not for a model to read: once is enough.
            nlohmann::json text = j;
            if (text["svg"].is_string()) text["svg"] = "(in structuredContent)";
            result.content[0]["text"] = text.dump();
            return result;
        });

    registry.Register(
        "catalog_driver_tree",
        "Calculated key-figure formula for a field, if captured (FR-4) — no ADT/SAP call.",
        MakeSchema({{"id", StringProp("Entity ID")}}, {"id"}),
        [store](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto id_str = RequireString(params, "id", err);
            if (!id_str) return err;
            auto id = EntityId::Create(*id_str);
            if (id.IsErr()) return MakeParamError(id.Error());

            auto fields_result = store->GetFields(id.Value());
            if (fields_result.IsErr()) return MakeErrorResult(fields_result.Error());

            nlohmann::json j;
            j["fields"] = nlohmann::json::array();
            for (const auto& f : fields_result.Value()) {
                if (!f.formula.has_value() || f.formula->empty()) continue;
                nlohmann::json fj;
                fj["name"] = f.name;
                fj["formula"] = *f.formula;
                j["fields"].push_back(std::move(fj));
            }
            AttachCacheMeta(*store, j);
            return MakeOkResult(j);
        });

    registry.Register(
        "catalog_sync_status",
        "Recent `catalog sync` run history (sync_runs) — no ADT/SAP call. Status is ok, partial "
        "(incomplete_scopes could not be read completely and keep their old content there) or "
        "interrupted. changed counts objects whose stored content differs, unchanged those read "
        "again and found as stored. Shows up to 20 warnings per run; warning_count has the number "
        "of all.",
        MakeSchema({{"max_results", IntProp("Maximum runs to return (default: 10)")}}, {}),
        [store](const nlohmann::json& params) -> ToolResult {
            int max_results = OptInt(params, "max_results", 10);
            auto runs_result = store->RecentSyncRuns(max_results);
            if (runs_result.IsErr()) return MakeErrorResult(runs_result.Error());

            constexpr size_t kMaxWarnings = 20;  // per run; warning_count has the real number
            nlohmann::json j;
            j["runs"] = nlohmann::json::array();
            for (const auto& run : runs_result.Value()) {
                j["runs"].push_back({{"id", run.id},
                                     {"started_at", run.started_at},
                                     {"finished_at", run.finished_at},
                                     {"mode", run.mode},
                                     {"scope", run.scope},
                                     {"added", run.added},
                                     {"changed", run.changed},
                                     {"removed", run.removed},
                                     {"unchanged", run.unchanged},
                                     {"status", run.status},
                                     {"incomplete_scopes", run.incomplete_scopes},
                                     {"warning_count", run.warnings.size()},
                                     {"warnings", std::vector<std::string>(
                                          run.warnings.begin(),
                                          run.warnings.begin() +
                                              static_cast<std::ptrdiff_t>(std::min<size_t>(
                                                  run.warnings.size(), kMaxWarnings)))}});
            }
            AttachCacheMeta(*store, j);
            return MakeOkResult(j);
        });

    registry.Register(
        "catalog_stats",
        "Cheap health check: row counts, curated-entity count, unresolved-edge count and the SAP "
        "system the cache was read from (system_sid; null when the cache is empty or holds "
        "several, which system_sids lists) — no ADT/SAP call.",
        MakeSchema(nlohmann::json::object(), nlohmann::json::array()),
        [store](const nlohmann::json&) -> ToolResult {
            auto stats_result = store->Stats();
            if (stats_result.IsErr()) return MakeErrorResult(stats_result.Error());
            const auto& stats = stats_result.Value();

            nlohmann::json j;
            j["entity_count"] = stats.entity_count;
            j["field_count"] = stats.field_count;
            j["edge_count"] = stats.edge_count;
            j["unresolved_edge_count"] = stats.unresolved_edge_count;
            j["curated_entity_count"] = stats.curated_entity_count;
            auto sids = SystemSids(*store);
            if (sids.IsErr()) return MakeErrorResult(sids.Error());
            j["system_sids"] = sids.Value();
            j["system_sid"] = sids.Value().size() == 1 ? nlohmann::json(*sids.Value().begin())
                                                       : nlohmann::json(nullptr);
            AttachCacheMeta(*store, j);
            return MakeOkResult(j);
        });

    registry.Register(
        "catalog_object_types",
        "Distinct (domain, object_type) pairs actually present in the cache, with counts — no "
        "ADT/SAP call. Lets a caller build an object-type filter (e.g. \"only IOBJ\", \"only "
        "TABL/DT\") from what's really there instead of guessing at every domain's possible "
        "object types, which vary a lot (BW: IOBJ/ADSO/CUBE/ELEM/...; ABAP: TABL/CLAS/FUGR/...). "
        "Optional `query` narrows counts to the same match catalog_search with that query text "
        "would return, so a caller can keep a domain/type filter row's counts in sync with "
        "whatever the user has currently typed instead of always showing whole-catalog totals.",
        MakeSchema(
            {{"query",
              StringProp("Search text to narrow counts by — empty (or \"*\") counts the whole "
                          "catalog")}},
            {}),
        [store](const nlohmann::json& params) -> ToolResult {
            auto query = OptString(params, "query", "");
            auto types_result = store->ListObjectTypeCounts(query);
            if (types_result.IsErr()) return MakeErrorResult(types_result.Error());

            nlohmann::json j;
            j["types"] = nlohmann::json::array();
            for (const auto& t : types_result.Value()) {
                j["types"].push_back(
                    {{"domain", t.domain}, {"object_type", t.object_type}, {"count", t.count}});
            }
            AttachCacheMeta(*store, j);
            return MakeOkResult(j);
        });

    registry.Register(
        "catalog_object_subtypes",
        "Distinct (domain, object_type, object_subtype) triples actually present in the cache, "
        "with counts — no ADT/SAP call. Only meaningful where object_subtype is set (BW ELEM "
        "today: REP is a real query, VAR/CKF/RKF/FILT/STR are variables/key figures/filters/"
        "structures that share object_type ELEM but aren't queries). Use to build a filter "
        "that isolates real queries from everything else ELEM covers. Optional `query` narrows "
        "counts the same way as catalog_object_types.",
        MakeSchema(
            {{"query",
              StringProp("Search text to narrow counts by — empty (or \"*\") counts the whole "
                          "catalog")}},
            {}),
        [store](const nlohmann::json& params) -> ToolResult {
            auto query = OptString(params, "query", "");
            auto subtypes_result = store->ListObjectSubtypeCounts(query);
            if (subtypes_result.IsErr()) return MakeErrorResult(subtypes_result.Error());

            nlohmann::json j;
            j["subtypes"] = nlohmann::json::array();
            for (const auto& t : subtypes_result.Value()) {
                j["subtypes"].push_back({{"domain", t.domain},
                                         {"object_type", t.object_type},
                                         {"object_subtype", t.object_subtype},
                                         {"count", t.count}});
            }
            AttachCacheMeta(*store, j);
            return MakeOkResult(j);
        });

    registry.Register(
        "catalog_annotate",
        "Curate business-glossary fields (definition/owner/LoB/confidentiality) onto one cached "
        "entity — writes only the overlay, never SAP. An unknown id is reported as an error, "
        "not silently ignored.",
        MakeSchema(
            {{"id", StringProp("Entity ID")},
             {"definition", StringProp("Business definition")},
             {"owner", StringProp("Business owner/contact")},
             {"lob", StringProp("Line of Business")},
             {"confidentiality", StringProp("Public | Internal | Confidential")},
             {"curated_by", StringProp("Attribution (default: mcp)")}},
            {"id"}),
        [store](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            auto id_str = RequireString(params, "id", err);
            if (!id_str) return err;

            OverlayEntry entry;
            entry.entity_id = *id_str;
            if (params.contains("definition")) entry.definition = OptString(params, "definition");
            if (params.contains("owner")) entry.owner = OptString(params, "owner");
            if (params.contains("lob")) entry.lob = OptString(params, "lob");
            if (params.contains("confidentiality")) {
                entry.confidentiality = OptString(params, "confidentiality");
            }

            auto curated_by = OptString(params, "curated_by", "mcp");
            auto result = ApplyOverlay(*store, {entry}, curated_by);
            if (!result.orphan_ids.empty()) {
                return MakeParamError("No entity with id: " + *id_str);
            }
            if (!result.write_errors.empty()) {
                return MakeParamError(result.write_errors[0]);
            }

            nlohmann::json j;
            j["applied"] = result.applied_count;
            AttachCacheMeta(*store, j);
            return MakeOkResult(j);
        });
    // Same reviewed table as the ADT tools — see mcp/tool_metadata.hpp.
    ApplyToolMetadata(registry);
    ApplyToolOutputSchemas(registry);
}

} // namespace erpl_adt

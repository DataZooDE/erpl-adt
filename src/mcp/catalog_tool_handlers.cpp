#include <erpl_adt/mcp/catalog_tool_handlers.hpp>

#include <erpl_adt/adt/catalog_bw.hpp>
#include <erpl_adt/adt/catalog_store_export.hpp>
#include <erpl_adt/mcp/catalog_field_lineage.hpp>
#include <erpl_adt/mcp/catalog_lineage_edge.hpp>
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
#include <tuple>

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
// The most one answer weighs by default, text and structuredContent together:
// well below the 25k tokens an MCP client takes.
constexpr std::size_t kMaxResultChars = 80000;
// One of those two copies of a list or document.
constexpr std::size_t kMaxCopyChars = 38000;

std::size_t JsonSize(const nlohmann::json& j) {
    return j.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace).size();
}

// The cache metadata of catalog_stats and catalog_sync_status. Every other
// answer says only how old the cache is, and what is wrong with it.
void AttachCacheMeta(ICatalogStore& store, nlohmann::json& j) {
    auto warnings = nlohmann::json::array();
    auto version = store.SchemaVersion();
    j["schema_version"] = version.IsOk() ? version.Value() : 0;
    if (version.IsErr()) warnings.push_back("schema_version: " + version.Error().ToString());

    // null: no `catalog sync` has completed yet (full sink only). Completed:
    // every scope was read; a referenced InfoObject that could not be read
    // makes a run "partial" but not stale.
    j["cache_synced_at"] = nullptr;
    // cache_last_run is the latest run however it ended: what a monitor looks at.
    auto last = store.RecentSyncRuns(50);
    if (last.IsErr()) {
        warnings.push_back("cache_last_run: " + last.Error().ToString());
    } else {
        for (const auto& run : last.Value()) {
            const bool complete = run.status == "ok" || (run.status == "partial" &&
                                                         run.incomplete_scopes.empty());
            if (!complete) continue;
            j["cache_synced_at"] = run.finished_at;
            j["cache_synced_scope"] = run.scope;
            j["cache_synced_status"] = run.status;
            break;
        }
        if (!last.Value().empty()) {
            const auto& run = last.Value().front();
            j["cache_last_run"] = {
                {"finished_at", run.finished_at}, {"scope", run.scope}, {"status", run.status}};
        }
    }
    if (!warnings.empty()) j["cache_warnings"] = std::move(warnings);
}

void AttachFreshness(ICatalogStore& store, nlohmann::json& j) {
    nlohmann::json meta = nlohmann::json::object();
    AttachCacheMeta(store, meta);
    j["cache_synced_at"] = meta["cache_synced_at"];
    if (meta.contains("cache_last_run") && meta["cache_last_run"]["status"] != "ok") {
        j["cache_last_run"] = meta["cache_last_run"];
    }
    if (meta.contains("cache_warnings")) j["cache_warnings"] = meta["cache_warnings"];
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

// EdgeToJson plus the technical name, object type and display name of both
// ends, null for an end that is not in the catalog. One instance per tool call:
// it looks every distinct id up once.
class NamedEdges {
public:
    explicit NamedEdges(ICatalogStore& store) : store_(store) {}

    // Empty for an entity that is not in the catalog.
    Result<std::string, Error> ObjectType(const EntityId& id) {
        auto entity = store_.GetEntity(id);
        if (entity.IsErr()) return Result<std::string, Error>::Err(std::move(entity).Error());
        return Result<std::string, Error>::Ok(
            entity.Value() ? entity.Value()->object_type : std::string());
    }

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
        nlohmann::json out = {{"id", node.id},
                              {"technical_name", node.technical_name},
                              {"object_type", node.object_type},
                              {"display_name", node.display_name},
                              {"depth", node.depth},
                              {"lane", node.lane}};
        if (!node.subtype.empty()) out["subtype"] = node.subtype;
        j["nodes"].push_back(std::move(out));
    }
    j["edges"] = nlohmann::json::array();
    for (const auto& edge : graph.edges) {
        j["edges"].push_back(
            {{"from_id", edge.from_id},
             {"to_id", edge.to_id},
             {"kind", edge.kind},
             {"label", edge.label}});
    }
    j["truncated"] = graph.truncated;
    if (graph.omitted_upstream + graph.omitted_downstream > 0) {
        j["omitted"] = {{"upstream", graph.omitted_upstream},
                        {"downstream", graph.omitted_downstream}};
    }
    return j;
}

// The parameters that say which entity is meant.
nlohmann::json EntityRefProps(nlohmann::json properties = nlohmann::json::object()) {
    properties["id"] = StringProp("Entity ID (from catalog_search); or give technical_name");
    properties["technical_name"] =
        StringProp("Technical name instead of id (case-insensitive)");
    properties["object_type"] = StringProp(
        "Only with technical_name: the object type, when several objects have the name");
    return properties;
}

// Why a filtered search found nothing, when a filter names what the catalog
// does not have; else empty.
std::string UnknownFilter(ICatalogStore& store, const ICatalogStore::SearchOptions& options) {
    const auto check = [](const char* what, const std::optional<std::string>& wanted,
                          const std::set<std::string>& present) -> std::string {
        if (!wanted || wanted->empty() || present.count(*wanted) != 0) return "";
        std::string listed;
        for (const auto& value : present) listed += (listed.empty() ? "" : ", ") + value;
        return std::string("No ") + what + " '" + *wanted + "' in this catalog. Present: " +
               listed;
    };
    std::set<std::string> domains;
    std::set<std::string> types;
    std::set<std::string> subtypes;
    auto counted = store.ListObjectTypeCounts("");
    auto sub = store.ListObjectSubtypeCounts("");
    if (counted.IsErr() || sub.IsErr() || counted.Value().empty()) return "";
    for (const auto& type : counted.Value()) {
        domains.insert(type.domain);
        types.insert(type.object_type);
    }
    for (const auto& type : sub.Value()) subtypes.insert(type.object_subtype);
    auto message = check("domain", options.domain, domains);
    if (message.empty()) message = check("object_type", options.object_type, types);
    if (message.empty()) message = check("subtype", options.object_subtype, subtypes);
    return message;
}

// The entity a call is about, or the tool error that says why there is none.
std::optional<CatalogEntity> RequireEntity(ICatalogStore& store, const nlohmann::json& params,
                                           ToolResult& error) {
    for (const char* key : {"id", "technical_name", "object_type"}) {
        if (params.contains(key) && !params[key].is_string()) {
            error = MakeParamError(std::string(key) + " must be a string");
            return std::nullopt;
        }
    }
    auto found = ResolveCatalogEntity(store, OptString(params, "id"),
                                      OptString(params, "technical_name"),
                                      OptString(params, "object_type"));
    if (found.IsErr()) {
        const auto category = found.Error().category;
        error = category == ErrorCategory::Internal ? MakeErrorResult(found.Error())
                                                    : MakeParamError(found.Error().message);
        return std::nullopt;
    }
    return std::move(found).Value();
}

// Like RequireEntity for the tools that walk edges: an id that only edges know
// (a target outside what was synced) is a node of the graph, not an unknown id.
std::optional<EntityId> RequireNode(ICatalogStore& store, const nlohmann::json& params,
                                    ToolResult& error) {
    const auto entity = RequireEntity(store, params, error);
    if (entity) return entity->id;
    auto id = EntityId::Create(OptString(params, "id"));
    if (id.IsErr()) return std::nullopt;
    for (const auto& edges : {store.GetEdgesTo(id.Value(), 1), store.GetEdgesFrom(id.Value(), 1)}) {
        if (edges.IsOk() && !edges.Value().empty()) return std::move(id).Value();
    }
    return std::nullopt;
}

constexpr std::size_t kGetTextBudget = kMaxCopyChars;
constexpr int kGetPageSize = 100;

} // anonymous namespace

Result<CatalogEntity, Error> ResolveCatalogEntity(ICatalogStore& store, const std::string& id,
                                                  const std::string& technical_name,
                                                  const std::string& object_type) {
    using R = Result<CatalogEntity, Error>;
    const auto fail = [](const std::string& message, ErrorCategory category) {
        return R::Err(Error{"catalog", "", std::nullopt, message, std::nullopt, category});
    };
    if (id.empty() && technical_name.empty()) {
        return fail("Missing required parameter: id (or technical_name)",
                    ErrorCategory::Validation);
    }
    if (!id.empty()) {
        auto parsed = EntityId::Create(id);
        if (parsed.IsErr()) return fail(parsed.Error(), ErrorCategory::Validation);
        auto entity = store.GetEntity(parsed.Value());
        if (entity.IsErr()) return R::Err(std::move(entity).Error());
        if (entity.Value().has_value()) return R::Ok(*std::move(entity).Value());
    }
    // A name given as the id is taken as the name.
    const auto& name = technical_name.empty() ? id : technical_name;
    const std::string missing =
        (technical_name.empty() ? "No entity with id: " + id
                                : "No entity with technical_name: " + technical_name +
                                      (object_type.empty() ? "" : " of type " + object_type)) +
        " (not in the catalog)";
    auto ids = store.FindEntitiesByName(name, object_type);
    if (ids.IsErr()) return R::Err(std::move(ids).Error());
    std::vector<CatalogEntity> found;
    for (const auto& candidate : ids.Value()) {
        auto entity = store.GetEntity(candidate);
        if (entity.IsErr()) return R::Err(std::move(entity).Error());
        if (entity.Value().has_value()) found.push_back(*std::move(entity).Value());
    }
    if (found.empty()) return fail(missing, ErrorCategory::NotFound);
    // An RRCA entry carries the name of the provider it belongs to.
    if (found.size() > 1 && object_type.empty()) {
        const auto provider = std::stable_partition(
            found.begin(), found.end(),
            [](const CatalogEntity& entity) { return entity.object_type != "RRCA"; });
        if (provider != found.begin()) found.erase(provider, found.end());
    }
    if (found.size() > 1) {
        std::string listed;
        for (const auto& entity : found) {
            listed += (listed.empty() ? " " : ", ") + entity.object_type + " id=" +
                      entity.id.Value();
        }
        return fail("Several entities are named " + name +
                        "; give the id (or object_type). Candidates:" + listed,
                    ErrorCategory::Validation);
    }
    return R::Ok(std::move(found.front()));
}

Result<nlohmann::json, std::string> ShapeCatalogEntity(const nlohmann::json& full,
                                                       const std::vector<std::string>& sections,
                                                       int max_items, int cursor) {
    using R = Result<nlohmann::json, std::string>;
    const std::set<std::string> wanted(sections.begin(), sections.end());
    if (wanted.count("all") != 0) return R::Ok(full);

    std::set<std::string> known = {"all", "fields", "bw", "raw_source"};
    if (full.contains("bw")) {
        for (const auto& item : full.at("bw").items()) known.insert("bw." + item.key());
    }
    for (const auto& name : wanted) {
        if (known.count(name) != 0) continue;
        std::string listed;
        for (const auto& k : known) listed += (listed.empty() ? "" : ", ") + k;
        return R::Err("Unknown section '" + name + "'. This entity has: " + listed);
    }

    const bool everything = wanted.empty();
    const auto selected = [&](const std::string& name) {
        return everything || wanted.count(name) != 0 ||
               (name.rfind("bw.", 0) == 0 && wanted.count("bw") != 0);
    };
    // A definition repeats its row; a raw document is the whole source.
    const auto slim = [](nlohmann::json value) {
        if (value.is_object()) value.erase("definition");
        return value;
    };

    const auto offset = static_cast<std::size_t>(std::max(0, cursor));
    std::size_t page = static_cast<std::size_t>(max_items > 0 ? max_items : kGetPageSize);
    bool drop_bw = false;
    // What every answer starts with, copied once without the large parts.
    nlohmann::json header = nlohmann::json::object();
    for (const auto& [key, value] : full.items()) {
        if (key == "fields" || key == "bw") continue;
        if (key == "raw_source" && wanted.count("raw_source") == 0) continue;
        header[key] = value;
    }
    static const nlohmann::json kNone = nlohmann::json::array();
    const auto& fields = full.contains("fields") ? full.at("fields") : kNone;
    for (;;) {
        nlohmann::json out = header;
        nlohmann::json counts = nlohmann::json::object();
        nlohmann::json pages = nlohmann::json::array();
        nlohmann::json omitted = nlohmann::json::array();
        const auto put = [&](nlohmann::json& into, const std::string& key,
                             const std::string& section, const nlohmann::json& rows) {
            counts[section] = rows.size();
            auto shown = nlohmann::json::array();
            for (std::size_t i = offset; i < rows.size() && shown.size() < page; ++i) {
                shown.push_back(slim(rows[i]));
            }
            const auto end = offset + shown.size();
            if (shown.size() < rows.size()) {
                pages.push_back({{"section", section},
                                 {"total", rows.size()},
                                 {"offset", offset},
                                 {"returned", shown.size()},
                                 {"next_cursor", end < rows.size()
                                                     ? nlohmann::json(end)
                                                     : nlohmann::json(nullptr)}});
            }
            into[key] = std::move(shown);
        };
        counts["fields"] = fields.size();
        if (selected("fields")) {
            put(out, "fields", "fields", fields);
        } else {
            omitted.push_back("fields");
        }
        if (full.contains("bw")) {
            auto bw = nlohmann::json::object();
            for (const auto& [key, value] : full.at("bw").items()) {
                const std::string section = "bw." + key;
                if (value.is_array()) counts[section] = value.size();
                const bool asked = selected(section) && (key != "raw" || wanted.count(section) != 0);
                if (!asked || (drop_bw && wanted.count(section) == 0)) {
                    omitted.push_back(section);
                } else if (value.is_array()) {
                    put(bw, key, section, value);
                } else {
                    bw[key] = slim(value);
                }
            }
            if (!bw.empty()) out["bw"] = std::move(bw);
        }
        if (full.contains("raw_source") && !out.contains("raw_source")) {
            omitted.push_back("raw_source");
        }
        out["counts"] = std::move(counts);
        out["truncated"] = !pages.empty() || drop_bw;
        if (!pages.empty()) out["pages"] = std::move(pages);
        if (!omitted.empty()) out["omitted"] = std::move(omitted);
        if (out["truncated"].get<bool>() || out.contains("omitted")) {
            out["hint"] =
                "Not everything is shown (see counts, pages, omitted). Ask for one part with "
                "sections (e.g. [\"fields\"] or [\"bw.query_components\"]) and cursor = "
                "next_cursor; sections [\"all\"] returns the whole entity, which can be very "
                "large. BW definition columns are only in \"all\".";
        }
        const auto size = out.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace).size();
        if (size <= kGetTextBudget) return R::Ok(std::move(out));
        if (page > 1) {
            page /= 2;
        } else if (!drop_bw) {
            drop_bw = true;
        } else {
            return R::Ok(std::move(out));
        }
    }
}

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
                               std::shared_ptr<IDiagramRenderer> renderer,
                               const std::string& default_curated_by) {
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
            if (result.Value().hits.empty() && options.offset == 0) {
                const auto unknown = UnknownFilter(*store, options);
                if (!unknown.empty()) return MakeParamError(unknown);
            }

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
            AttachFreshness(*store, j);
            return MakeOkResult(j);
        });

    registry.Register(
        "catalog_get",
        "Fetch one catalog entity (with its fields and BW details) from the cache — no ADT/SAP "
        "call. Large entities are cut to stay readable: counts says how much there is, pages "
        "what was cut (pass cursor = next_cursor), omitted what was left out. sections picks "
        "parts; [\"all\"] returns everything.",
        MakeSchema(
            EntityRefProps(
                {{"sections",
                  {{"type", "array"},
                   {"items", {{"type", "string"}}},
                   {"description",
                    "Parts to return besides the header: fields, bw, bw.<name>, raw_source, or "
                    "all. Default: fields and bw, paged"}}},
                 {"max_items", IntProp("Rows per list (default: 100, fewer for large entities)")},
                 {"cursor", IntProp("First row of each list: a pages[].next_cursor")}}),
            nlohmann::json::array()),
        [store](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            std::vector<std::string> sections;
            if (params.contains("sections")) {
                const auto& wanted = params["sections"];
                if (!wanted.is_array() ||
                    !std::all_of(wanted.begin(), wanted.end(),
                                 [](const nlohmann::json& v) { return v.is_string(); })) {
                    return MakeParamError("sections must be an array of strings");
                }
                for (const auto& v : wanted) sections.push_back(v.get<std::string>());
            }
            const auto entity = RequireEntity(*store, params, err);
            if (!entity) return err;

            auto found = CatalogGetJson(*store, entity->id);
            if (found.IsErr()) return MakeErrorResult(found.Error());
            if (!found.Value().has_value()) {
                return MakeParamError("No entity with id: " + entity->id.Value());
            }
            auto shaped = ShapeCatalogEntity(*found.Value(), sections,
                                             OptInt(params, "max_items", 0),
                                             OptInt(params, "cursor", 0));
            if (shaped.IsErr()) return MakeParamError(shaped.Error());
            nlohmann::json j = std::move(shaped).Value();
            AttachFreshness(*store, j);
            return MakeOkResult(j);
        });

    registry.Register(
        "catalog_where_used",
        "Catalog-wide where-used: the objects that use or consume the given one, that is what "
        "is affected if it changes — no ADT/SAP call. For data flow (lineage, hcpr_input, "
        "xref, elem-provider) these are the targets it feeds, for dependencies (InfoObject "
        "usage, foreign keys, ...) the objects referring to it; user_id/user_technical_name "
        "name the user of each edge. Inputs of the object are not listed (catalog_lineage "
        "direction up). One hop only. When has_more is true there are more users: pass "
        "next_cursor.",
        MakeSchema(
            EntityRefProps(
                {{"max_results", IntProp("Maximum results per page (default: 50)")},
                 {"cursor", IntProp("Opaque pagination cursor from a prior response's "
                                    "next_cursor (default: 0, first page)")}}),
            nlohmann::json::array()),
        [store](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            const auto node = RequireNode(*store, params, err);
            if (!node) return err;
            const auto& id = *node;
            const int max_results = std::max(1, OptInt(params, "max_results", 50));
            const int offset = std::max(0, OptInt(params, "cursor", 0));

            NamedEdges named(*store);
            const auto own_type = named.ObjectType(id);
            if (own_type.IsErr()) return MakeErrorResult(own_type.Error());
            // All of them: a page is cut after rows are merged. A user is the
            // target of a data flow edge, the source of every other one.
            constexpr int kAll = std::numeric_limits<int>::max();
            std::vector<CatalogEdge> used_by;
            for (const bool outgoing : {true, false}) {
                auto edges = outgoing ? store->GetEdgesFrom(id, kAll) : store->GetEdgesTo(id, kAll);
                if (edges.IsErr()) return MakeErrorResult(edges.Error());
                for (auto& edge : edges.Value()) {
                    // Catalogs written by older versions hold objects that use themselves.
                    if (edge.from_id.Value() == edge.to_id.Value()) continue;
                    auto from_type = own_type.Value();
                    if (!outgoing && edge.kind == "uses") {
                        auto found = named.ObjectType(edge.from_id);
                        if (found.IsErr()) return MakeErrorResult(found.Error());
                        from_type = std::move(found).Value();
                    }
                    if (IsDataFlowEdge(edge.kind, from_type) == outgoing) {
                        used_by.push_back(std::move(edge));
                    }
                }
            }
            std::sort(used_by.begin(), used_by.end(),
                      [](const CatalogEdge& a, const CatalogEdge& b) { return a.id < b.id; });
            const auto rows = MergeEdges(used_by);
            const auto first = std::min(rows.size(), static_cast<size_t>(offset));
            const auto last = std::min(rows.size(), first + static_cast<size_t>(max_results));
            const bool has_more = last < rows.size();

            nlohmann::json j;
            j["relation"] = "used-by";
            j["edges"] = nlohmann::json::array();
            for (size_t i = first; i < last; ++i) {
                auto ej = named.ToJson(rows[i].edge);
                if (ej.IsErr()) return MakeErrorResult(ej.Error());
                auto row = std::move(ej).Value();
                row["kinds"] = rows[i].kinds;
                const std::string user = rows[i].edge.from_id.Value() == id.Value() ? "to" : "from";
                row["user_id"] = row[user + "_id"];
                row["user_technical_name"] = row[user + "_technical_name"];
                row["user_object_type"] = row[user + "_object_type"];
                j["edges"].push_back(std::move(row));
            }
            j["has_more"] = has_more;
            j["next_cursor"] =
                has_more ? nlohmann::json(offset + max_results) : nlohmann::json(nullptr);
            AttachFreshness(*store, j);
            return MakeOkResult(j);
        });

    registry.Register(
        "catalog_edges",
        "The direct edges of one cached entity, all kinds (uses_iobj, unit_of, exception_ref, "
        "fk, ...), with the names of both ends — no ADT/SAP call. direction is the direction of "
        "the stored edge, not who uses whom: \"out\" (default) gives the edges from the entity, "
        "\"in\" the edges to it (for data flow: its inputs). To ask what uses an object, call "
        "catalog_where_used. One hop only; use catalog_lineage for the data flow over several "
        "hops. When has_more is true pass next_cursor.",
        MakeSchema(
            EntityRefProps({{"direction",
              {{"type", "string"},
               {"enum", {"out", "in"}},
               {"description", "out (default): edges from the entity; in: edges to it"}}},
             {"kinds",
              {{"type", "array"},
               {"items", {{"type", "string"}}},
               {"description", "Only these edge kinds; empty or absent: all"}}},
             {"max_results", IntProp("Maximum results per page (default: 50)")},
             {"cursor", IntProp("Opaque pagination cursor from a prior response's next_cursor "
                                "(default: 0, first page)")}}),
            nlohmann::json::array()),
        [store](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            const auto node = RequireNode(*store, params, err);
            if (!node) return err;
            const auto& id = *node;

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
            if (!kinds.empty()) {
                static const std::set<std::string> kKnown = {
                    "uses", "uses_iobj", "fk", "association", "lineage", "field_mapping", "xref",
                    "hcpr_input", "elem-provider", "compounding", "attribute", "unit_of",
                    "exception_ref", "noncumulative_flow", "reference", "stock_coverage",
                    "trfn_lookup", "contains", "where_used", "runs"};
                for (const auto& kind : kinds) {
                    if (kKnown.count(kind) != 0) continue;
                    std::string listed;
                    for (const auto& known : kKnown) {
                        listed += (listed.empty() ? "" : ", ") + known;
                    }
                    // A kind this version does not know may still be stored.
                    bool stored = false;
                    for (const bool out : {true, false}) {
                        auto own = out ? store->GetEdgesFrom(id, std::numeric_limits<int>::max())
                                       : store->GetEdgesTo(id, std::numeric_limits<int>::max());
                        if (own.IsErr()) return MakeErrorResult(own.Error());
                        for (const auto& edge : own.Value()) stored = stored || edge.kind == kind;
                    }
                    if (!stored) {
                        return MakeParamError("Unknown edge kind '" + kind +
                                              "'. Valid kinds: " + listed);
                    }
                }
            }
            const auto max_results =
                static_cast<size_t>(std::max(1, OptInt(params, "max_results", 50)));
            const auto offset = static_cast<size_t>(std::max(0, OptInt(params, "cursor", 0)));

            auto t0 = std::chrono::steady_clock::now();
            // All of them: the store cannot filter by kind, nor skip outgoing ones.
            constexpr int kAll = std::numeric_limits<int>::max();
            auto edges = direction == "out" ? store->GetEdgesFrom(id, kAll)
                                            : store->GetEdgesTo(id, kAll);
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
            AttachFreshness(*store, j);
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
        "call again with a higher max_depth, or with the id where it stopped. A long chain comes "
        "in pages: when has_more is true pass cursor = next_cursor.",
        MakeSchema(
            EntityRefProps({{"direction",
              {{"type", "string"},
               {"enum", {"down", "up"}},
               {"description", "down (default): what the entity feeds into; up: what feeds it"}}},
             {"max_depth", IntProp("Max hops to follow (default: 5)")},
             {"cursor", IntProp("The next_cursor of the answer before (default: 0)")}}),
            nlohmann::json::array()),
        [store](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            const auto node = RequireNode(*store, params, err);
            if (!node) return err;
            const int max_depth = OptInt(params, "max_depth", 5);
            const auto direction =
                params.value("direction", nlohmann::json("down")).is_string()
                    ? params.value("direction", std::string("down"))
                    : std::string();
            if (direction != "down" && direction != "up") {
                return MakeParamError("direction must be \"down\" or \"up\"");
            }
            const bool up = direction == "up";

            auto walk = WalkDataFlow(*store, *node, up, max_depth,
                                     [](const CatalogEdge&) { return true; });
            if (walk.IsErr()) return MakeErrorResult(walk.Error());
            nlohmann::json chain = nlohmann::json::array();
            NamedEdges named(*store);
            const auto& steps = walk.Value().steps;
            const auto first = static_cast<std::size_t>(std::max(0, OptInt(params, "cursor", 0)));
            std::size_t next = std::min(first, steps.size());
            for (std::size_t size = 0; next < steps.size(); ++next) {
                auto converted = named.ToJson(steps[next].edge);
                if (converted.IsErr()) return MakeErrorResult(converted.Error());
                auto ej = std::move(converted).Value();
                ej["depth"] = steps[next].depth;
                LineageEdgeFacts facts;
                facts.Add(steps[next].edge);
                const auto type = [&ej](const char* key) {
                    return ej[key].is_string() ? ej[key].get<std::string>() : std::string();
                };
                ej["label"] = LineageEdgeLabel(steps[next].edge.kind, type("from_object_type"),
                                               type("to_object_type"), facts.join,
                                               facts.fields.size());
                size += JsonSize(ej) + 1;
                if (size > kMaxCopyChars && !chain.empty()) break;
                chain.push_back(std::move(ej));
            }
            const auto& truncated_by = walk.Value().truncated_by;

            nlohmann::json j;
            j["direction"] = direction;
            j["chain"] = std::move(chain);
            j["truncated"] = !truncated_by.empty();
            if (!truncated_by.empty()) j["truncated_by"] = truncated_by;
            if (next < steps.size()) {
                j["has_more"] = true;
                j["next_cursor"] = next;
                j["total_edges"] = steps.size();
            }
            if (steps.empty()) {
                j["note"] =
                    "No data flow edge in this direction. InfoObject usage, foreign keys and "
                    "other dependencies are not data flow: catalog_where_used lists what uses "
                    "an object.";
            }
            AttachFreshness(*store, j);
            return MakeOkResult(j);
        });

    registry.Register(
        "catalog_field_lineage",
        "Where one field of an entity comes from, hop by hop, from the cache — no ADT/SAP call. "
        "For a BW query's characteristic or key figure: the InfoProvider field it reads, the "
        "part provider of a CompositeProvider, the DataStore object, the transformation rule "
        "(rule_type, formula, constant) and the DataSource field. Follows the edges that carry "
        "a field mapping; ends where no mapping goes on (complete: false when max_depth cut it).",
        MakeSchema(EntityRefProps({{"field", StringProp("Field (BW: InfoObject or field name)")},
                                   {"max_depth", IntProp("Max hops to follow (default: 10)")}}),
                   nlohmann::json::array({"field"})),
        [store](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            const auto node = RequireNode(*store, params, err);
            if (!node) return err;
            const auto field = OptString(params, "field");
            if (field.empty()) return MakeParamError("Missing required parameter: field");
            auto trace = CatalogFieldLineageJson(
                *store, *node, field, OptInt(params, "max_depth", kDefaultFieldLineageDepth));
            if (trace.IsErr()) return MakeErrorResult(trace.Error());
            auto j = std::move(trace).Value();
            AttachFreshness(*store, j);
            return MakeOkResult(j);
        });

    registry.Register(
        "catalog_lineage_edge",
        "What one arrow of catalog_lineage_diagram stands for, from the cache — no ADT/SAP "
        "call: the data flow edges from from_id to to_id, each target field with its source "
        "fields and the rule behind it (kind: direct, formula, constant, routine, read, time, "
        "...; formula, constant, lookup, routine code where synced), the transformation's "
        "start/end routines, and for a DTP at either end its source, target, extraction mode, "
        "settings and filter and the transformations that map its fields. fields is empty "
        "and note says why when the edges carry no field mapping.",
        MakeSchema({{"from_id", StringProp("Entity id where the arrow starts")},
                    {"to_id", StringProp("Entity id the arrow points at")}},
                   nlohmann::json::array({"from_id", "to_id"})),
        [store](const nlohmann::json& params) -> ToolResult {
            const auto from = OptString(params, "from_id");
            const auto to = OptString(params, "to_id");
            if (from.empty() || to.empty()) {
                return MakeParamError("Missing required parameters: from_id and to_id");
            }
            auto from_id = EntityId::Create(from);
            auto to_id = EntityId::Create(to);
            if (from_id.IsErr() || to_id.IsErr()) return MakeParamError("Invalid entity id");
            auto arrow = CatalogLineageEdgeJson(*store, from_id.Value(), to_id.Value());
            if (arrow.IsErr()) return MakeErrorResult(arrow.Error());
            if (!arrow.Value()) {
                return MakeParamError("No entity with id: " + from + " or " + to);
            }
            auto j = *arrow.Value();
            AttachFreshness(*store, j);
            return MakeOkResult(j);
        });

    registry.Register(
        "catalog_field_lineage_diagram",
        "One field's way as a picture, from the cache — no ADT/SAP call: a node per object and "
        "field (id \"<entity id>#<field>\", data-node in the SVG), in the BW lanes of "
        "catalog_lineage_diagram, an edge per step labelled with its rule (= direct, "
        "\xc6\x92 formula, 1 constant, routine, lookup, ...; changes: true where the value is "
        "changed). Up follows catalog_field_lineage (the same hops), down every field the "
        "mappings take it to. Without the anofox_visualization extension renderer is \"none\" "
        "and svg null; nodes, edges and hops are still there.",
        MakeSchema(
            EntityRefProps(
                {{"field", StringProp("Field (BW: InfoObject or field name)")},
                 {"direction",
                  {{"type", "string"},
                   {"enum", {"down", "up", "both"}},
                   {"description", "both (default), up: where it comes from, down: what it feeds"}}},
                 {"max_depth", IntProp("Max hops to follow each way (default: 10)")},
                 {"variant",
                  {{"type", "string"},
                   {"enum", {"light", "dark"}},
                   {"description", "Colours of the SVG (default: light)"}}}}),
            nlohmann::json::array({"field"})),
        [store, renderer](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            const auto entity = RequireEntity(*store, params, err);
            if (!entity) return err;
            const auto field = OptString(params, "field");
            if (field.empty()) return MakeParamError("Missing required parameter: field");
            const auto direction = ParseLineageDirection(OptString(params, "direction", "both"));
            if (!direction) {
                return MakeParamError("direction must be \"down\", \"up\" or \"both\"");
            }
            const auto variant = ParseDiagramVariant(OptString(params, "variant", "light"));
            if (!variant) return MakeParamError("variant must be \"light\" or \"dark\"");
            auto t0 = std::chrono::steady_clock::now();
            auto diagram = CatalogFieldLineageDiagramJson(
                *store, *renderer, entity->id, field, *direction,
                OptInt(params, "max_depth", kDefaultFieldLineageDepth), *variant);
            if (diagram.IsErr()) return MakeErrorResult(diagram.Error());
            if (!diagram.Value()) return MakeParamError("No entity with id: " + entity->id.Value());
            auto j = *diagram.Value();
            AttachFreshness(*store, j);
            LogToolLatency("catalog_field_lineage_diagram", t0, j["nodes"].size());
            ToolResult result = MakeOkResult(j);
            if (j["svg"].is_string()) {
                auto text = j;
                text["svg"] = "(in structuredContent)";
                result.content[0]["text"] = text.dump();
            }
            return result;
        });

    registry.Register(
        "catalog_lineage_diagram",
        "The data flow around one entity as a picture: nodes (with their BW layer as lane), "
        "edges and an SVG drawn by the optional anofox_visualization DuckDB extension, from the "
        "cache — no ADT/SAP call. Follows the same edges as catalog_lineage. Every node box of "
        "the SVG carries data-node with the entity id. Without the extension renderer is "
        "\"none\", svg is null and reason says why; nodes and edges are still there. truncated "
        "is true when the flow goes on behind max_depth or 150 nodes / 300 edges; omitted says "
        "how many objects upstream and downstream were left out. A large SVG is left out, and "
        "then fewer nodes are answered if needed, unless include_svg is true.",
        MakeSchema(
            EntityRefProps({{"direction",
              {{"type", "string"},
               {"enum", {"down", "up", "both"}},
               {"description", "both (default), down: what it feeds into, up: what feeds it"}}},
             {"max_depth", IntProp("Max hops to follow (default: 3, max: 8)")},
             {"variant",
              {{"type", "string"},
               {"enum", {"light", "dark"}},
               {"description", "Colours of the SVG (default: light)"}}},
             {"include_svg",
              {{"type", "boolean"},
               {"description",
                "true: always the SVG and all nodes, however large; false: never the SVG. "
                "Default: the SVG when the answer stays small"}}},
             {"max_nodes", IntProp("At most this many nodes (default and max: 150)")}}),
            nlohmann::json::array()),
        [store, renderer](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            const auto entity = RequireEntity(*store, params, err);
            if (!entity) return err;
            const auto& id = entity->id;
            const auto direction = ParseLineageDirection(OptString(params, "direction", "both"));
            if (!direction) {
                return MakeParamError("direction must be \"down\", \"up\" or \"both\"");
            }
            const auto variant = ParseDiagramVariant(OptString(params, "variant", "light"));
            if (!variant) return MakeParamError("variant must be \"light\" or \"dark\"");

            if (params.contains("include_svg") && !params["include_svg"].is_boolean()) {
                return MakeParamError("include_svg must be true or false");
            }
            const bool named_nodes = params.contains("max_nodes");
            const bool asked_svg = params.value("include_svg", false);
            const bool no_svg = params.contains("include_svg") && !asked_svg;
            LineageGraphLimits limits;
            if (named_nodes) {
                limits.max_nodes = static_cast<std::size_t>(
                    std::clamp(OptInt(params, "max_nodes", 150), 1, 150));
            }

            auto t0 = std::chrono::steady_clock::now();
            const int depth = std::clamp(OptInt(params, "max_depth", 3), 1, kMaxDiagramDepth);
            auto graph = BuildLineageGraph(*store, id, *direction, depth, limits);
            if (graph.IsErr()) return MakeErrorResult(graph.Error());
            if (!graph.Value().has_value()) {
                return MakeParamError("No entity with id: " + id.Value());
            }
            const std::string left_out =
                "SVG left out to keep the answer readable; include_svg = true returns it.";
            const Result<std::string, std::string> picture =
                no_svg ? Result<std::string, std::string>::Err(left_out)
                       : renderer->RenderSvg(*graph.Value(), *variant);
            nlohmann::json j = LineageDiagramJson(*graph.Value(), picture);
            AttachFreshness(*store, j);
            // The picture is for a view, not for a model to read: once is enough.
            const auto text_of = [](nlohmann::json text) {
                if (text["svg"].is_string()) text["svg"] = "(in structuredContent)";
                return text;
            };
            const auto too_big = [&] {
                return JsonSize(j) + JsonSize(text_of(j)) > kMaxResultChars - 2000;
            };
            if (!asked_svg && too_big() && j["svg"].is_string()) {
                j["svg"] = nullptr;
                j["renderer"] = "none";
                j["reason"] = left_out;
            }
            // Still too much: fewer nodes, the same share of each side.
            while (!asked_svg && !named_nodes && too_big() && j["nodes"].size() > 10) {
                limits.max_nodes = j["nodes"].size() * 3 / 4;
                auto smaller = BuildLineageGraph(*store, id, *direction, depth, limits);
                if (smaller.IsErr()) return MakeErrorResult(smaller.Error());
                const auto reason = j.value("reason", left_out);
                j = LineageDiagramJson(*smaller.Value(),
                                       Result<std::string, std::string>::Err(reason));
                AttachFreshness(*store, j);
            }
            LogToolLatency("catalog_lineage_diagram", t0, j["nodes"].size());
            ToolResult result = MakeOkResult(j);
            result.content[0]["text"] = text_of(j).dump();
            return result;
        });

    registry.Register(
        "catalog_driver_tree",
        "Formulas and restrictions of an object's calculated and restricted key figures, its own "
        "included (named like the object), if captured (FR-4) — no ADT/SAP call.",
        MakeSchema(EntityRefProps(), nlohmann::json::array()),
        [store](const nlohmann::json& params) -> ToolResult {
            ToolResult err;
            const auto entity = RequireEntity(*store, params, err);
            if (!entity) return err;
            const auto& id = entity->id;

            auto fields_result = store->GetFields(id);
            if (fields_result.IsErr()) return MakeErrorResult(fields_result.Error());

            nlohmann::json j;
            j["fields"] = nlohmann::json::array();
            for (const auto& f : fields_result.Value()) {
                if (!f.formula.has_value() || f.formula->empty()) continue;
                // Older catalog files hold these as formulas too.
                if (f.role == "variable" || f.role == "filter") continue;
                nlohmann::json fj;
                fj["name"] = f.name;
                fj["formula"] = *f.formula;
                j["fields"].push_back(std::move(fj));
            }
            AttachFreshness(*store, j);
            return MakeOkResult(j);
        });

    registry.Register(
        "catalog_sync_status",
        "Recent `catalog sync` run history (sync_runs) — no ADT/SAP call. Status is ok, partial "
        "(incomplete_scopes could not be read completely and keep their old content there), "
        "failed (nothing was read; the warnings say why) or interrupted. changed counts objects whose stored content differs, unchanged those read "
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
        "several, which system_sids lists) — no ADT/SAP call. With scopes: true, also how "
        "many objects each package or InfoArea holds (scopes), and how many an export of it has "
        "(scope_totals: members and total).",
        MakeSchema({{"scopes",
                     {{"type", "boolean"},
                      {"description",
                       "Also list the object counts per domain, system and package or "
                       "InfoArea (default: false)"}}}},
                   nlohmann::json::array()),
        [store](const nlohmann::json& params) -> ToolResult {
            auto stats_result = store->Stats();
            if (stats_result.IsErr()) return MakeErrorResult(stats_result.Error());
            const auto& stats = stats_result.Value();

            nlohmann::json j;
            j["entity_count"] = stats.entity_count;
            j["field_count"] = stats.field_count;
            j["edge_count"] = stats.edge_count;
            j["unresolved_edge_count"] = stats.unresolved_edge_count;
            j["curated_entity_count"] = stats.curated_entity_count;
            auto orphans = store->ListOrphanedCuration();
            if (orphans.IsErr()) return MakeErrorResult(orphans.Error());
            j["orphaned_curation_count"] = orphans.Value().size();
            if (!orphans.Value().empty()) {
                constexpr std::size_t kMaxListed = 50;
                j["orphaned_curation"] = nlohmann::json::array();
                for (const auto& o : orphans.Value()) {
                    if (j["orphaned_curation"].size() == kMaxListed) break;
                    j["orphaned_curation"].push_back({{"system_sid", o.system_sid},
                                                      {"object_type", o.object_type},
                                                      {"technical_name", o.technical_name}});
                }
            }
            auto sids = store->ListSystemIds();
            if (sids.IsErr()) return MakeErrorResult(sids.Error());
            j["system_sids"] = sids.Value();
            j["system_sid"] = sids.Value().size() == 1 ? nlohmann::json(*sids.Value().begin())
                                                       : nlohmann::json(nullptr);
            const auto wanted = params.find("scopes");
            if (wanted != params.end() && wanted->is_boolean() && wanted->get<bool>()) {
                auto scopes = store->ListScopeCounts();
                if (scopes.IsErr()) return MakeErrorResult(scopes.Error());
                j["scopes"] = nlohmann::json::array();
                for (const auto& s : scopes.Value()) {
                    j["scopes"].push_back({{"domain", s.domain},
                                           {"system_sid", s.system_sid},
                                           {"package_or_infoarea", s.package_or_infoarea},
                                           {"count", s.count}});
                }
                // What an export of each package or InfoArea holds: more than
                // its members, see scope_reason in catalog_export.
                auto objects = store->ListScopeObjects("", CatalogScopeKind::Any);
                if (objects.IsErr()) return MakeErrorResult(objects.Error());
                std::map<std::tuple<std::string, std::string, std::string>,
                         std::pair<int64_t, int64_t>>
                    totals;  // (kind, system, name) -> members, total
                for (const auto& o : objects.Value()) {
                    auto& total = totals[{o.kind, o.system_sid, o.name}];
                    if (o.reason == "member") ++total.first;
                    ++total.second;
                }
                j["scope_totals"] = nlohmann::json::array();
                for (const auto& [key, total] : totals) {
                    j["scope_totals"].push_back({{"kind", std::get<0>(key)},
                                                 {"system_sid", std::get<1>(key)},
                                                 {"package_or_infoarea", std::get<2>(key)},
                                                 {"members", total.first},
                                                 {"total", total.second}});
                }
            }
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
            AttachFreshness(*store, j);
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
            AttachFreshness(*store, j);
            return MakeOkResult(j);
        });

    registry.Register(
        "catalog_annotate",
        "Curate business-glossary fields (definition/owner/LoB/confidentiality) onto one cached "
        "entity — writes only the overlay, never SAP. Give at least one field; \"\" clears it. "
        "An unknown id, an unknown argument or an invalid value is reported as an error, not "
        "silently ignored.",
        MakeSchema(
            EntityRefProps(
                {{"definition", StringProp("Business definition")},
                 {"owner", StringProp("Business owner/contact")},
                 {"lob", StringProp("Line of Business")},
                 {"confidentiality",
                  StringProp("Public | Internal | Confidential (any case); \"\" clears")},
                 {"curated_by", StringProp("Attribution (default: " + default_curated_by + ")")}}),
            nlohmann::json::array()),
        [store, default_curated_by](const nlohmann::json& params) -> ToolResult {
            OverlayEntry entry;
            for (const auto& item : params.items()) {
                const auto& key = item.key();
                if (key == "id" || key == "technical_name" || key == "object_type") continue;
                auto* target = key == "definition"        ? &entry.definition
                               : key == "owner"           ? &entry.owner
                               : key == "lob"             ? &entry.lob
                               : key == "confidentiality" ? &entry.confidentiality
                                                          : nullptr;
                if (target == nullptr && key != "curated_by") {
                    return MakeParamError("unknown argument '" + key +
                                          "' (definition, owner, lob, confidentiality, "
                                          "curated_by)");
                }
                if (!item.value().is_string()) {
                    return MakeParamError("'" + key +
                                          "' must be a string; \"\" clears a field");
                }
                if (target != nullptr) *target = item.value().get<std::string>();
            }
            if (auto why = CheckOverlayEntry(entry)) return MakeParamError(*why);

            ToolResult err;
            const auto entity = RequireEntity(*store, params, err);
            if (!entity) return err;
            entry.entity_id = entity->id.Value();

            auto curated_by = OptString(params, "curated_by", default_curated_by);
            auto result = ApplyOverlay(*store, {entry}, curated_by);
            if (!result.orphan_ids.empty()) {
                return MakeParamError("No entity with id: " + entry.entity_id);
            }
            if (!result.write_errors.empty()) {
                return MakeParamError(result.write_errors[0]);
            }

            nlohmann::json j;
            j["applied"] = result.applied_count;
            AttachFreshness(*store, j);
            return MakeOkResult(j);
        });
    // One catalog_export for both sources: with `sid` it is the ADT tool of
    // that name, where the server has SAP (a new extraction); without, the
    // export of the attached catalog.
    auto live_export = registry.Take("catalog_export");
    auto export_properties = nlohmann::json{
        {"format",
         {{"type", "string"},
          {"enum", {"json", "csv", "openmetadata", "mermaid"}},
          {"description", "json (default), csv (one row per object), openmetadata, mermaid"}}},
        {"scope",
         {{"type", "object"},
          {"properties",
           {{"infoarea", StringProp("Only the objects of this BW InfoArea")},
            {"package", StringProp("Only the objects of this ABAP package")}}},
          {"description",
           "Default: the whole catalog. A scope also brings what loads into it and what it "
           "uses; see scope_reason"}}},
        {"include_curation",
         {{"type", "boolean"},
          {"description", "Curated definition, owner, LoB, confidentiality (default: true)"}}},
        {"system_sid",
         StringProp("Only the stored objects of this SAP system (see catalog_stats)")},
        {"offset", IntProp("Objects to skip: the next_offset of the answer before")},
        {"limit", IntProp("At most this many objects")},
        {"max_chars",
         IntProp("Longest text to return (default: about 35000, so that the answer stays "
                 "readable); whole objects only, so fewer objects come back. 0: no limit "
                 "(HTTP only)")}};
    std::string export_description =
        "Export the stored catalog, curation included, as text — no ADT/SAP call. A whole "
        "catalog can be very large: give a scope. Returns the text, a suggested filename, its "
        "mime_type, entity_count, total_entities and truncated; a truncated answer says in "
        "next_offset where to go on.";
    if (live_export) {
        export_properties["sid"] = StringProp(
            "Instead: read SAP now for this system ID and export that (see catalog_build)");
        for (const char* key : {"package", "infoarea"}) {
            export_properties[key] = StringProp("With sid: what to read, comma-separated");
        }
        export_properties["max_depth"] = IntProp("With sid: package recursion depth");
        export_properties["include_raw_source"] = {{"type", "boolean"}};
        export_properties["iobj_details"] = {{"type", "boolean"}};
        export_properties["with_routine_source"] = {{"type", "boolean"}};
        export_properties["service_name"] = StringProp("With sid: OpenMetadata service name");
        export_properties["system_id"] = StringProp("With sid: OpenMetadata system id");
    }
    registry.Register(
        "catalog_export", export_description,
        MakeSchema(std::move(export_properties), nlohmann::json::array()),
        [store, live_export](const nlohmann::json& params) -> ToolResult {
            if (params.contains("sid") && live_export) {
                if (params.contains("system_sid")) {
                    return MakeParamError(
                        "give sid (read SAP now) or system_sid (the stored objects of a "
                        "system), not both");
                }
                return live_export(params);
            }
            CatalogStoreExportOptions options;
            options.format = OptString(params, "format", "json");
            if (params.contains("scope")) {
                const auto& scope = params["scope"];
                if (!scope.is_object()) {
                    return MakeParamError("scope must be an object with infoarea or package");
                }
                for (const auto& item : scope.items()) {
                    if ((item.key() != "infoarea" && item.key() != "package") ||
                        !item.value().is_string()) {
                        return MakeParamError(
                            "scope takes infoarea or package, as a string; got " + item.key());
                    }
                }
                if (scope.contains("infoarea")) options.infoarea = OptString(scope, "infoarea");
                if (scope.contains("package")) options.package = OptString(scope, "package");
            }
            if (params.contains("include_curation") && params["include_curation"].is_boolean()) {
                options.include_curation = params["include_curation"].get<bool>();
            }
            const auto number = [&params](const char* key, long long fallback) {
                const auto found = params.find(key);
                return found != params.end() && found->is_number_integer()
                           ? std::max(0LL, found->get<long long>())
                           : fallback;
            };
            if (params.contains("system_sid")) {
                if (!params["system_sid"].is_string()) {
                    return MakeParamError("system_sid must be a string");
                }
                const auto sid = params["system_sid"].get<std::string>();
                if (!sid.empty()) options.system_sid = sid;
            }
            options.offset = static_cast<std::size_t>(number("offset", 0));
            // By default what counts is the text as it is sent, escaped.
            const bool by_default = !params.contains("max_chars");
            const auto max_chars = static_cast<std::size_t>(
                number("max_chars", static_cast<long long>(kMaxCopyChars)));
            const auto size_of = [by_default](const std::string& text) {
                return by_default ? JsonSize(nlohmann::json(text)) : text.size();
            };
            if (const auto limit = number("limit", 0); limit > 0) {
                options.limit = static_cast<std::size_t>(limit);
            }
            // No object takes less than this, so more cannot fit. Start small and
            // grow: every try renders all its objects.
            std::size_t most = 0;
            if (max_chars > 0) {
                most = std::max<std::size_t>(1, max_chars / 50);
                most = std::min(options.limit.value_or(most), most);
                options.limit = std::min<std::size_t>(16, most);
            }
            auto exported = ExportCatalogStore(*store, options);
            while (exported.IsOk() && max_chars > 0 && *options.limit < most &&
                   exported.Value().entity_count == *options.limit &&
                   size_of(exported.Value().text) <= max_chars &&
                   options.offset + exported.Value().entity_count <
                       exported.Value().total_entities) {
                options.limit = std::min(*options.limit * 2, most);
                exported = ExportCatalogStore(*store, options);
            }
            // A page holds whole objects, at least one.
            while (exported.IsOk() && max_chars > 0 &&
                   size_of(exported.Value().text) > max_chars &&
                   exported.Value().entity_count > 1) {
                const auto count = exported.Value().entity_count;
                const auto fits = static_cast<std::size_t>(
                    static_cast<double>(count) * static_cast<double>(max_chars) /
                    static_cast<double>(size_of(exported.Value().text)));
                // Objects differ a lot in size: never drop more than half at once.
                options.limit = std::max<std::size_t>(1, std::min(std::max(fits, count / 2), count - 1));
                exported = ExportCatalogStore(*store, options);
            }
            if (exported.IsErr()) {
                return exported.Error().category == ErrorCategory::Internal
                           ? MakeErrorResult(exported.Error())
                           : MakeParamError(exported.Error().message);
            }
            auto value = std::move(exported).Value();
            // One object that alone is more than a model can take: name it and
            // answer with an empty document, so that paging goes on.
            std::string too_big;
            const auto next = options.offset + value.entity_count;
            if (by_default && value.entity_count == 1 && size_of(value.text) > max_chars) {
                auto empty_options = options;
                empty_options.offset = value.total_entities;
                auto empty = ExportCatalogStore(*store, empty_options);
                if (empty.IsErr()) return MakeErrorResult(empty.Error());
                too_big = "The object " + value.first_id + " at offset " +
                          std::to_string(options.offset) + " has " +
                          std::to_string(value.text.size()) +
                          " characters and is left out: read it in parts with catalog_get, or "
                          "pass max_chars.";
                value = std::move(empty).Value();
            }
            ToolResult result;
            result.structured = {{"filename", value.filename},
                                 {"mime_type", value.mime_type},
                                 {"entity_count", value.entity_count},
                                 {"total_entities", value.total_entities},
                                 {"truncated", false}};
            if (!value.scope_counts.empty()) {
                result.structured["scope_counts"] = value.scope_counts;
            }
            if (!too_big.empty()) result.structured["skipped"] = too_big;
            if (next < value.total_entities) {
                result.structured["truncated"] = true;
                result.structured["next_offset"] = next;
                result.structured["hint"] =
                    "Call again with offset " + std::to_string(next) +
                    ", or narrow the scope. For a whole file use the CLI: erpl-adt catalog "
                    "export --db <path.duckdb> --out <file>.";
            }
            result.content = nlohmann::json::array({{{"type", "text"}, {"text", value.text}}});
            if (!too_big.empty()) {
                result.content.push_back({{"type", "text"}, {"text", too_big}});
            }
            result.structured["text"] = std::move(value.text);
            if (next < value.total_entities) {
                result.content.push_back(
                    {{"type", "text"}, {"text", result.structured["hint"]}});
            }
            return result;
        });

    registry.SetPrepare("catalog_lineage_diagram", [renderer] { renderer->Prepare(); });
    registry.SetPrepare("catalog_field_lineage_diagram", [renderer] { renderer->Prepare(); });

    // Same reviewed table as the ADT tools — see mcp/tool_metadata.hpp.
    ApplyToolMetadata(registry);
    ApplyToolOutputSchemas(registry);
    // The table describes the ADT tool; alone, the export writes nothing.
    if (!live_export) {
        ToolAnnotations reads;
        reads.read_only = true;
        reads.idempotent = true;
        (void)registry.Annotate("catalog_export", reads, "Export the catalog");
    }
}

} // namespace erpl_adt

#include <erpl_adt/adt/bw_export.hpp>
#include <erpl_adt/adt/bw_json.hpp>

#include <erpl_adt/adt/bw_lineage.hpp>
#include <erpl_adt/adt/bw_lineage_graph.hpp>
#include <erpl_adt/adt/bw_nodes.hpp>
#include <erpl_adt/adt/bw_object.hpp>
#include <erpl_adt/adt/bw_query.hpp>
#include <erpl_adt/adt/bw_rsds.hpp>
#include <erpl_adt/adt/bw_xref.hpp>

#include "bw_tables.hpp"
#include "mermaid_comment.hpp"

#include <nlohmann/json.hpp>

#include <erpl_adt/adt/bw_object_path.hpp>
#include <erpl_adt/core/url.hpp>
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <ctime>
#include <map>
#include <queue>
#include <set>
#include <sstream>
#include <string>
#include <tuple>

namespace erpl_adt {

namespace {

// ---------------------------------------------------------------------------
// Timestamp helper
// ---------------------------------------------------------------------------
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

// ---------------------------------------------------------------------------
// Extract source-system from RSDS URI.
// Pattern: /sap/bw/modeling/rsds/{NAME}/{LOGSYS}/a
// ---------------------------------------------------------------------------
std::string ExtractSourceSystemFromUri(const std::string& uri) {
    if (uri.empty()) return "";
    // split by '/'
    std::vector<std::string> parts;
    std::istringstream ss(uri);
    std::string tok;
    while (std::getline(ss, tok, '/')) {
        if (!tok.empty()) parts.push_back(tok);
    }
    // find "rsds" part
    for (std::size_t i = 0; i + 2 < parts.size(); ++i) {
        if (parts[i] == "rsds") {
            return parts[i + 2];
        }
    }
    return "";
}

// ---------------------------------------------------------------------------
// TypeMatches — check if an object type passes the filter
// ---------------------------------------------------------------------------
bool TypeMatches(const std::string& type,
                 const std::vector<std::string>& filter) {
    if (filter.empty()) return true;
    for (const auto& f : filter) {
        if (f == type) return true;
    }
    return false;
}

// Forward declarations — defined below, alongside their other query-component
// helpers; CollectIobjRefs needs them.
std::string IobjRole(const BwQueryComponentRef& ref);
std::optional<std::string> IobjFormula(const BwQueryComponentRef& ref);

// A definition the reader warns about was not completely understood. It still is
// the definition if its core content was recognised; otherwise it was not read.
void SetOutcome(BwExportedObject& obj, const std::vector<std::string>& reader_warnings,
                bool core_recognised) {
    obj.incomplete = !reader_warnings.empty();
    obj.definition =
        obj.incomplete && !core_recognised ? BwDefinition::Failed : BwDefinition::Read;
}

// The InfoObjects a query refers to, one entry per name (not role+name):
// MakeFieldId in catalog_build.cpp hashes only entity_id+name, so an InfoObject
// used in two roles (a variable that is also a filter) would give two fields
// with one ID and violate the PRIMARY KEY of the fields table on write.
std::vector<BwQueryIobjRef> CollectIobjRefs(const BwQueryComponentDetail& detail) {
    std::set<std::string> seen;
    std::vector<BwQueryIobjRef> refs;
    for (const auto& ref : detail.references) {
        const auto role = IobjRole(ref);
        if (role.empty() || !seen.insert(ref.name).second) continue;
        BwQueryIobjRef iobj_ref;
        iobj_ref.name = ref.name;
        iobj_ref.role = role;
        iobj_ref.formula = IobjFormula(ref);
        iobj_ref.exception_aggregation = ref.exception_aggregation;
        refs.push_back(std::move(iobj_ref));
    }
    return refs;
}

void SetOutcome(BwExportedObject& obj, const BwAdsoDetail& d) {
    SetOutcome(obj, d.warnings, !d.fields.empty());
}

template <typename Fields>
void AddFields(const Fields& source, BwExportedObject& obj) {
    for (const auto& f : source) {
        BwExportedField ef;
        ef.name = f.name;
        ef.description = f.description;
        ef.info_object = f.info_object;
        ef.data_type = f.data_type;
        ef.length = f.length;
        ef.decimals = f.decimals;
        ef.key = f.key;
        ef.element = f.element;
        obj.fields.push_back(std::move(ef));
    }
}

void AddElementFields(const std::vector<BwElementDetail>& elements, BwExportedObject& obj) {
    for (const auto& e : elements) {
        BwExportedField ef;
        ef.name = e.name;
        ef.description = e.description;
        ef.info_object = e.info_object;
        ef.data_type = e.data_type;
        ef.length = e.length != 0 ? e.length : e.precision;
        ef.decimals = e.scale;
        ef.key = e.is_key;
        ef.element = e;
        obj.fields.push_back(std::move(ef));
    }
}

// The document of a CompositeProvider: nodes, inputs, mappings and fields.
// `unread` is set if SAP has one and it could not be read.
bool ReadHcpr(IAdtSession& session, const std::string& name, const std::string& version,
              BwExportedObject& obj, BwInfoareaExport& exp, bool& unread) {
    auto res = BwReadCompositeProviderDetail(session, name, version);
    exp.provenance.push_back({"BwReadCompositeProviderDetail",
                              BwObjectPath("HCPR", name, version),
                              res.IsOk() ? "ok" : "error"});
    if (res.IsErr()) {
        exp.warnings.push_back("HCPR " + name + ": " + res.Error().message);
        unread = res.Error().category != ErrorCategory::NotFound;
        return false;
    }
    obj.detail.hcpr = std::move(res).Value();
    const auto& d = *obj.detail.hcpr;
    exp.warnings.insert(exp.warnings.end(), d.warnings.begin(), d.warnings.end());
    if (!d.description.empty()) obj.description = d.description;
    if (!d.package_name.empty()) obj.package_name = d.package_name;
    return true;
}

// A transformation or DTP the system answers 404 for: some releases have no BW
// Modeling REST resource for them. That is recorded on the object, so that a
// reader of the catalog learns why there are no details.
//
// Or one whose BW tables SAP does not let be read. That is no answer about the
// object: what the catalog has of it stays.
bool MarkUnavailable(const Error& error, BwExportedObject& obj, BwInfoareaExport& exp) {
    if (bw_tables::IsRefused(error)) {
        obj.definition = BwDefinition::Refused;
        obj.details_unavailable_status = error.http_status.value_or(0);
        obj.details_unavailable = "The BW tables with the details cannot be read: " +
                                  error.message +
                                  (error.http_status.has_value()
                                       ? " (HTTP " + std::to_string(*error.http_status) + ")."
                                       : ".");
        exp.details_unread = true;
        return true;
    }
    if (error.http_status != 404) return false;
    const bool trfn = obj.type == "TRFN";
    obj.definition = BwDefinition::Mentioned;
    obj.details_unavailable_status = 404;
    obj.details_unavailable =
        std::string(trfn ? "Transformation" : "DTP") +
        " details are not available from this system: " +
        (error.not_found == NotFoundKind::RouteMissing
             ? std::string("it offers no BW Modeling REST resource for ") +
                   (trfn ? "transformations" : "DTPs")
             : std::string("it answered the BW Modeling REST request with \"not found\"")) +
        " (HTTP 404).";
    return true;
}

// One warning per type for all objects without details.
void WarnUnavailable(BwInfoareaExport& exp) {
    for (const char* type : {"TRFN", "DTPA"}) {
        std::map<std::string, std::size_t> counts;  // why -> objects
        for (const auto& obj : exp.objects) {
            if (obj.type != type || obj.details_unavailable.empty()) continue;
            ++counts[obj.definition == BwDefinition::Refused
                         ? obj.details_unavailable
                         : "details are not available from this system (HTTP 404)"];
        }
        for (const auto& [why, count] : counts) {
            exp.warnings.push_back(std::to_string(count) + " " + type + " objects: " + why);
        }
    }
}

// ---------------------------------------------------------------------------
// CollectObjectDetail — fetch per-type detail and fill BwExportedObject.
// Partial failures are recorded in exp.warnings rather than returned as Error.
// ---------------------------------------------------------------------------
void CollectObjectDetail(IAdtSession& session,
                         const BwNodeEntry& node,
                         const BwExportOptions& opts,
                         BwExportedObject& obj,
                         BwInfoareaExport& exp) {
    obj.definition = BwDefinition::Failed;  // until one of the reads below says otherwise
    const std::string& type = node.type;
    const std::string& name = node.name;

    if (type == "ADSO") {
        auto res = BwReadAdsoDetail(session, name, opts.version);
        if (res.IsErr()) {
            exp.warnings.push_back("ADSO " + name + ": " + res.Error().message);
            return;
        }
        const auto& d = res.Value();
        SetOutcome(obj, d);
        exp.warnings.insert(exp.warnings.end(), d.warnings.begin(), d.warnings.end());
        obj.description = d.description;
        obj.package_name = d.package_name;
        AddFields(d.fields, obj);
        obj.detail.adso = d;
        exp.provenance.push_back(
            {"BwReadAdsoDetail",
             BwObjectPath("ADSO", name, opts.version),
             "ok"});

    } else if (type == "RSDS") {
        std::string source_sys = ExtractSourceSystemFromUri(node.uri);
        auto res = BwReadRsdsDetail(session, name, source_sys, opts.version);
        if (res.IsErr()) {
            exp.warnings.push_back("RSDS " + name + ": " + res.Error().message);
            return;
        }
        const auto& d = res.Value();
        SetOutcome(obj, d.warnings, !d.fields.empty());
        exp.warnings.insert(exp.warnings.end(), d.warnings.begin(), d.warnings.end());
        obj.description = d.description;
        obj.package_name = d.package_name;
        for (const auto& f : d.fields) {
            BwExportedField ef;
            ef.name = f.name;
            ef.description = f.description;
            ef.segment_id = f.segment_id;
            ef.data_type = f.data_type;
            ef.length = f.length;
            ef.decimals = f.decimals;
            ef.key = f.key;
            obj.fields.push_back(std::move(ef));
        }
        obj.detail.rsds = d;
        exp.provenance.push_back(
            {"BwReadRsdsDetail",
             BwObjectPath("RSDS", name, opts.version, source_sys),
             "ok"});

    } else if (type == "TRFN") {
        auto res = BwReadTransformation(session, name, opts.version);
        if (res.IsErr()) {
            if (MarkUnavailable(res.Error(), obj, exp)) return;
            exp.warnings.push_back("TRFN " + name + ": " + res.Error().message);
            return;
        }
        const auto& d = res.Value();
        SetOutcome(obj, d.warnings,
                   !d.source_name.empty() && !d.target_name.empty() &&
                       !d.source_fields.empty() && !d.target_fields.empty() && !d.rules.empty());
        exp.warnings.insert(exp.warnings.end(), d.warnings.begin(), d.warnings.end());
        obj.description = d.description;
        obj.trfn_source_name = d.source_name;
        obj.trfn_source_type = d.source_type;
        obj.trfn_target_name = d.target_name;
        obj.trfn_target_type = d.target_type;
        obj.detail.trfn = d;
        if (!d.unread.empty()) exp.details_unread = true;
        if (opts.include_routine_source) {
            auto& trfn = *obj.detail.trfn;
            const auto before = trfn.warnings.size();
            BwReadTrfnRoutineSources(session, trfn);
            exp.warnings.insert(exp.warnings.end(),
                                trfn.warnings.begin() + static_cast<std::ptrdiff_t>(before),
                                trfn.warnings.end());
            // Tables that were read and hold no code: there is none to miss.
            const bool no_code = trfn.media_type == kBwTrfnTablesMediaType && !trfn.code_refused;
            for (const auto& routine : trfn.routines) {
                if (routine.source.empty() && !routine.extracted && !no_code) {
                    exp.code_unread.insert("TRFN " + name + " " + routine.kind + " " +
                                           (routine.field.empty() ? routine.method : routine.field));
                }
            }
        }
        exp.provenance.push_back(
            {"BwReadTransformation",
             BwObjectPath("TRFN", name, opts.version),
             "ok"});

    } else if (type == "DTPA") {
        auto dres = BwReadDtpDetail(session, name, opts.version);
        if (dres.IsErr()) {
            if (MarkUnavailable(dres.Error(), obj, exp)) return;
            exp.warnings.push_back("DTPA " + name + ": " + dres.Error().message);
            return;
        }
        const auto& d = dres.Value();
        SetOutcome(obj, d.warnings, !d.source_name.empty() && !d.target_name.empty());
        // With lineage the graph below repeats the DTP's own warnings.
        if (!opts.include_lineage) {
            exp.warnings.insert(exp.warnings.end(), d.warnings.begin(), d.warnings.end());
        }
        obj.description = d.description;
        obj.dtp_source_name = d.source_name;
        obj.dtp_source_type = d.source_type;
        obj.dtp_target_name = d.target_name;
        obj.dtp_target_type = d.target_type;
        obj.detail.dtp = d;
        if (!d.unread.empty()) exp.details_unread = true;
        exp.provenance.push_back(
            {"BwReadDtpDetail",
             BwObjectPath("DTPA", name, opts.version),
             "ok"});

        if (opts.include_lineage) {
            BwLineageGraphOptions lg;
            lg.dtp_name = name;
            lg.version = opts.version;
            lg.include_xref = false;  // avoid slow xref per DTP in batch export
            auto lres = BwBuildLineageGraph(session, lg);
            if (lres.IsErr()) {
                exp.warnings.push_back("DTPA lineage " + name + ": " +
                                       lres.Error().message);
            } else {
                obj.lineage = lres.Value();
                obj.dataflow_read = obj.definition == BwDefinition::Read &&
                                    !lres.Value().transformation_read_failed &&
                                    !lres.Value().transformation_refused;
                obj.dataflow_refused = lres.Value().transformation_refused &&
                                       !lres.Value().transformation_read_failed;
                if (lres.Value().transformation_refused) exp.details_unread = true;
                for (const auto& w : lres.Value().warnings) {
                    exp.warnings.push_back("DTPA lineage " + name + ": " + w);
                }
            }
        }

    } else if (type == "QUERY" || type == "ELEM") {
        // BFS-walked queries surface as type "ELEM", not "QUERY" — this
        // branch used to only fire for "QUERY", which real infoarea walks
        // essentially never produce, so ELEM queries (the single largest
        // BW object type in a typical system) got zero fields.
        if (!opts.include_queries) obj.definition = BwDefinition::Mentioned;
        if (opts.include_queries) {
            auto qres = BwAssembleQueryGraph(session, "query", name, opts.version);
            if (qres.IsErr()) {
                exp.warnings.push_back(type + " " + name + ": " + qres.Error().message);
            } else {
                obj.query_graph = qres.Value();
            }

            // A query's "fields" are the characteristics/key figures/
            // variables it's built from — surfaced as iobj_refs (with role
            // dimension/filter/variable/key_figure) rather than as
            // BwExportedField rows, since a query has no field list of its
            // own the way a table or InfoProvider does.
            auto cres = BwReadQueryComponent(session, "QUERY", name, opts.version, "");
            if (cres.IsOk()) obj.detail.query = cres.Value();
            if (cres.IsErr()) {
                exp.warnings.push_back(type + " " + name + " components: " +
                                       cres.Error().message);
            } else {
                obj.definition = BwDefinition::Read;
                if (obj.description.empty()) obj.description = cres.Value().description;
                obj.query_info_provider = cres.Value().info_provider;
                obj.iobj_refs = CollectIobjRefs(cres.Value());
            }
        }
        exp.provenance.push_back(
            {"BwAssembleQueryGraph",
             BwObjectPath("QUERY", name, opts.version),
             opts.include_queries ? "ok" : "skipped"});

    } else if (type == "CUBE" || type == "MPRO" || type == "HCPR" ||
              type == "ODSO" || type == "HYBR") {
        // These InfoProvider types have no per-type detail endpoint the way
        // ADSO does, but /sap/bw/modeling/infoprov/{name} exposes the same
        // dimensional structure (characteristics + key figures) uniformly
        // across all of them.
        bool unread = false;
        if (type == "HCPR" && ReadHcpr(session, name, opts.version, obj, exp, unread)) {
            SetOutcome(obj, obj.detail.hcpr->warnings, !obj.detail.hcpr->nodes.empty());
            AddElementFields(obj.detail.hcpr->fields, obj);
            return;
        }
        auto ires = BwReadInfoProviderDetail(session, name, opts.version);
        if (ires.IsErr()) {
            exp.warnings.push_back(type + " " + name + ": " + ires.Error().message);
        } else {
            const auto& d = ires.Value();
            // The flat view does not stand in for a document that failed.
            obj.definition = unread ? BwDefinition::Failed : BwDefinition::Read;
            if (!d.description.empty()) obj.description = d.description;
            AddFields(d.fields, obj);
            obj.detail.provider = d;
        }
        exp.provenance.push_back(
            {"BwReadInfoProviderDetail",
             BwObjectPath("INFOPROV", name, opts.version),
             ires.IsOk() ? "ok" : "error"});

    } else if (type == "IOBJ" && opts.include_iobj_details) {
        const BwInfoObjectDetail* cached = nullptr;
        if (opts.iobj_cache != nullptr) {
            const auto found = opts.iobj_cache->find(name);
            if (found != opts.iobj_cache->end() && found->second.IsOk()) {
                cached = &found->second.Value();
            }
        }
        if (cached != nullptr) {
            obj.detail.iobj = *cached;
        } else {
            auto res = BwReadInfoObjectDetail(session, name, opts.version);
            exp.provenance.push_back({"BwReadInfoObjectDetail",
                                      BwObjectPath("IOBJ", name, opts.version),
                                      res.IsOk() ? "ok" : "error"});
            if (res.IsErr()) {
                exp.warnings.push_back("IOBJ " + name + ": " + res.Error().message);
                return;
            }
            obj.detail.iobj = std::move(res).Value();
            if (opts.iobj_cache != nullptr) {
                opts.iobj_cache->insert_or_assign(
                    name, Result<BwInfoObjectDetail, Error>::Ok(*obj.detail.iobj));
            }
        }
        const auto& d = *obj.detail.iobj;
        SetOutcome(obj, d.warnings, BwInfoObjectRecognised(d));
        exp.warnings.insert(exp.warnings.end(), d.warnings.begin(), d.warnings.end());
        obj.description = d.description;
        obj.package_name = d.package_name;
        obj.subtype = d.iobj_type;

    } else {
        // Types with no known standalone ADT detail endpoint: metadata from
        // BFS nodes or search results is already sufficient — skip BwReadObject.
        // IOBJ was here too, but the generic BwReadObject fallback below now
        // works for it (bw_object.cpp's GetDefaultAcceptType fixed
        // alongside this — confirmed live against A4H) — un-skipping it
        // gives InfoObject entities a real description/package/status
        // instead of nothing.
        static const std::set<std::string> kNoDetailTypes = {};
        if (kNoDetailTypes.count(type)) {
            return;
        }

        // Fallback: read generic metadata only
        BwReadOptions ro;
        ro.object_type = type;
        ro.object_name = name;
        ro.version = opts.version;
        if (!node.uri.empty()) ro.uri = node.uri;
        auto mres = BwReadObject(session, ro);
        if (mres.IsErr()) {
            exp.warnings.push_back(type + " " + name + ": " + mres.Error().message);
            return;
        }
        const auto& m = mres.Value();
        obj.definition = BwDefinition::Read;
        obj.description = m.description;
        obj.package_name = m.package_name;
        obj.status = m.status;
        exp.provenance.push_back(
            {"BwReadObject",
             BwObjectPath(type, name, opts.version),
             "ok"});
    }
}

// Edges found through where-used lists name their ends; no DTP graph lists a
// node for those. Every end gets one, so that no edge points to nothing. An end
// that is no object of the export is marked external.
void AddEndpointNodes(BwInfoareaExport& exp) {
    std::set<std::string> listed;
    for (const auto& n : exp.dataflow_nodes) listed.insert(n.id);
    std::map<std::string, std::string> object_types;  // name -> type
    for (const auto& obj : exp.objects) {
        const auto [it, added] = object_types.emplace(obj.name, obj.type);
        if (!added && it->second == "RRCA") it->second = obj.type;
    }
    for (const auto& edge : exp.dataflow_edges) {
        for (const bool from : {true, false}) {
            const auto& end = from ? edge.from : edge.to;
            if (end.empty() || !listed.insert(end).second) continue;
            const auto object = object_types.find(end);
            const auto type = edge.attributes.find(from ? "from_type" : "to_type");
            BwLineageNode node;
            node.id = end;
            node.name = end;
            node.type = type != edge.attributes.end()   ? type->second
                        : object != object_types.end() ? object->second
                                                       : "unknown";
            node.role = object != object_types.end() ? "object" : "external";
            exp.dataflow_nodes.push_back(std::move(node));
        }
    }
}

bool IsConnectorType(const std::string& type) { return type == "TRFN" || type == "DTPA"; }

std::map<std::string, const BwLineageNode*> NodesById(const BwInfoareaExport& exp) {
    std::map<std::string, const BwLineageNode*> nodes;
    for (const auto& n : exp.dataflow_nodes) nodes.emplace(n.id, &n);
    return nodes;
}

// The object name an edge end stands for.
std::string EndName(const std::map<std::string, const BwLineageNode*>& nodes,
                    const std::string& end) {
    const auto it = nodes.find(end);
    return it == nodes.end() || it->second->name.empty() ? end : it->second->name;
}

// The dataflow by object name, and which of the names are transformations or DTPs.
struct NamedFlow {
    std::map<std::string, std::set<std::string>> next;
    std::map<std::string, std::set<std::string>> previous;
    std::map<std::string, std::string> connectors;  // name -> type
};

NamedFlow ReadFlow(const BwInfoareaExport& exp) {
    const auto nodes = NodesById(exp);
    NamedFlow flow;
    for (const auto& edge : exp.dataflow_edges) {
        const auto from = EndName(nodes, edge.from);
        const auto to = EndName(nodes, edge.to);
        flow.next[from].insert(to);
        flow.previous[to].insert(from);
        for (const auto& end : {edge.from, edge.to}) {
            const auto node = nodes.find(end);
            if (node != nodes.end() && IsConnectorType(node->second->type)) {
                flow.connectors.emplace(EndName(nodes, end), node->second->type);
            }
        }
    }
    return flow;
}

struct TableLineage {
    std::string from;
    std::string to;
    std::string via;  // the transformation or DTP next to `to`, if any
    std::string via_type;
};

// The dataflow between the ends that are no transformation or DTP.
std::vector<TableLineage> ContractConnectors(const NamedFlow& flow) {
    std::vector<TableLineage> out;
    for (const auto& [from, targets] : flow.next) {
        if (flow.connectors.count(from) != 0) continue;
        std::set<std::string> seen;
        std::vector<std::pair<std::string, std::string>> pending;  // (end, via)
        for (const auto& to : targets) pending.emplace_back(to, "");
        for (std::size_t i = 0; i < pending.size(); ++i) {
            const auto [end, via] = pending[i];
            if (flow.connectors.count(end) == 0) {
                const auto type = flow.connectors.find(via);
                out.push_back({from, end, via,
                               type == flow.connectors.end() ? ""
                               : type->second == "DTPA"      ? "DTP"
                                                             : "TRFN"});
                continue;
            }
            const auto following = flow.next.find(end);
            if (!seen.insert(end).second || following == flow.next.end()) continue;
            for (const auto& to : following->second) pending.emplace_back(to, end);
        }
    }
    return out;
}

// ---------------------------------------------------------------------------
// BuildDataflowGraph — merge all DTP lineage graphs into exp.dataflow_*
// ---------------------------------------------------------------------------
void BuildDataflowGraph(BwInfoareaExport& exp) {
    std::set<std::string> seen_nodes;
    std::set<std::string> edge_ids;
    // By content: every lineage graph numbers its edges from the start, and two
    // DTPs on one transformation repeat its edges.
    std::set<std::tuple<std::string, std::string, std::string,
                        std::map<std::string, std::string>>> seen_edges;

    for (const auto& obj : exp.objects) {
        if (!obj.lineage.has_value()) continue;
        for (const auto& n : obj.lineage->nodes) {
            if (!n.id.empty() && seen_nodes.insert(n.id).second) {
                exp.dataflow_nodes.push_back(n);
            }
        }
        for (const auto& e : obj.lineage->edges) {
            if (e.id.empty() ||
                !seen_edges.insert({e.from, e.to, e.type, e.attributes}).second) {
                continue;
            }
            exp.dataflow_edges.push_back(e);
            if (!edge_ids.insert(e.id).second) {
                exp.dataflow_edges.back().id = e.id + "@" + obj.name;
            }
        }
    }
    AddEndpointNodes(exp);
}

// Transformations and DTPs move data. A where-used list names them without
// saying whether they write into the object or read from it.
bool IsFlowObject(const std::string& type) { return type == "TRFN" || type == "DTPA"; }

// The object a where-used entry names. A DataSource comes with its source
// system behind the name ("ZDS      ZSYS"); it is known by the name alone.
std::string XrefName(const BwXrefEntry& entry) {
    return entry.type == "RSDS" ? entry.name.substr(0, entry.name.find(' ')) : entry.name;
}

// Add the object of a where-used entry to the export if not there yet.
// Returns its index if it was added.
std::optional<std::size_t> AddXrefObject(const BwXrefEntry& entry,
                                         std::set<std::string>& known_keys,
                                         BwInfoareaExport& exp) {
    const auto name = XrefName(entry);
    if (!known_keys.insert(entry.type + ":" + name).second) return std::nullopt;
    BwExportedObject obj;
    obj.name = name;
    obj.type = entry.type;
    obj.subtype = entry.subtype;
    obj.status = entry.status;
    obj.description = entry.description;
    obj.uri = entry.uri;
    exp.objects.push_back(std::move(obj));
    return exp.objects.size() - 1;
}

// ---------------------------------------------------------------------------
// CollectDataFlowEnds — for every transformation and DTP that is only known
// from a where-used list, ask what it receives data from (association 005) and
// sends data to (004). Not every release serves TRFN and DTPA documents (the
// A4H trial serves neither), and these lists are what says the direction.
// A DataSource found this way is read: no InfoArea lists it.
// ---------------------------------------------------------------------------
void CollectDataFlowEnds(IAdtSession& session, const BwExportOptions& options,
                         BwInfoareaExport& exp) {
    std::set<std::string> known_keys;
    for (const auto& obj : exp.objects) known_keys.insert(obj.type + ":" + obj.name);
    std::set<std::string> seen_edges;
    for (const auto& e : exp.dataflow_edges) seen_edges.insert(e.from + "->" + e.to);
    int edge_idx = static_cast<int>(exp.dataflow_edges.size());

    // The vector grows while it is walked: a transformation names its DTPs.
    for (std::size_t i = 0; i < exp.objects.size(); ++i) {
        const auto name = exp.objects[i].name;
        const auto type = exp.objects[i].type;
        if (!IsFlowObject(type) || exp.objects[i].definition == BwDefinition::Read) continue;

        bool complete = true;
        for (const bool incoming : {true, false}) {
            BwXrefOptions xref;
            xref.object_type = type;
            xref.object_name = name;
            xref.object_version = "A";
            xref.association = incoming ? "005" : "004";

            const std::string endpoint = "/sap/bw/modeling/repo/is/xref?objectType=" + UrlEncode(type) +
                                         "&objectName=" + UrlEncode(name) +
                                         "&association=" + *xref.association;
            auto res = BwGetXrefsDetailed(session, xref);
            exp.provenance.push_back({"BwGetXrefs", endpoint, res.IsOk() ? "ok" : "error"});
            if (res.IsErr() || res.Value().feed_incomplete) {
                complete = false;
                exp.incomplete_lists.push_back("data flow of " + type + " " + name);
                exp.warnings.push_back("xref " + type + " " + name + ": " +
                                       (res.IsErr() ? res.Error().message
                                                    : "SAP cut the list, there is more data flow"));
                if (res.IsErr()) continue;
            }

            for (const auto& entry : res.Value().entries) {
                if (entry.name.empty() || entry.type.empty()) continue;
                const auto other = XrefName(entry);
                const auto added = AddXrefObject(entry, known_keys, exp);
                if (IsFlowObject(entry.type)) continue;  // the pipe, not an end of it

                if (added && entry.type == "RSDS") {
                    BwNodeEntry node;
                    node.name = other;
                    node.type = entry.type;
                    node.uri = entry.uri;
                    BwExportedObject source = exp.objects[*added];
                    CollectObjectDetail(session, node, options, source, exp);
                    exp.objects[*added] = std::move(source);
                }

                const auto& from = incoming ? other : name;
                const auto& to = incoming ? name : other;
                if (!seen_edges.insert(from + "->" + to).second) continue;
                BwLineageEdge edge;
                edge.id = "edge:flow:" + std::to_string(++edge_idx);
                edge.from = from;
                edge.to = to;
                edge.type = "lineage";
                edge.attributes["from_type"] = incoming ? entry.type : type;
                edge.attributes["to_type"] = incoming ? type : entry.type;
                exp.dataflow_edges.push_back(std::move(edge));
            }
        }
        // The definition itself, where the system serves it. No InfoArea lists
        // a transformation or DTP on every release.
        if (exp.objects[i].details_unavailable.empty() &&
            exp.objects[i].definition == BwDefinition::Mentioned) {
            BwNodeEntry node;
            node.name = name;
            node.type = type;
            node.uri = exp.objects[i].uri;
            BwExportedObject flow = exp.objects[i];
            CollectObjectDetail(session, node, options, flow, exp);
            exp.objects[i] = std::move(flow);
        }
        exp.objects[i].dataflow_read = complete;
    }
}

// ---------------------------------------------------------------------------
// CollectInfoproviderXrefEdges — for each CUBE/MPRO/ADSO/HCPR in exp.objects,
// call the xref API to get consuming queries and add them as dataflow edges.
// ---------------------------------------------------------------------------
void CollectInfoproviderXrefEdges(IAdtSession& session, BwInfoareaExport& exp) {
    static const std::set<std::string> kInfoproviderTypes = {
        "CUBE", "MPRO", "HCPR", "ADSO", "DSO",
        "ODSO", "HYBR", "ISET", "ALVL", "COPR",
    };

    std::set<std::string> known_keys;
    for (const auto& obj : exp.objects) {
        known_keys.insert(obj.type + ":" + obj.name);
    }

    // Track edges already added
    std::set<std::string> seen_edges;
    for (const auto& e : exp.dataflow_edges) {
        seen_edges.insert(e.from + "->" + e.to);
    }
    int edge_idx = static_cast<int>(exp.dataflow_edges.size());

    // Snapshot the infoproviders we want to iterate (don't iterate while appending)
    std::vector<std::size_t> providers;
    for (std::size_t i = 0; i < exp.objects.size(); ++i) {
        if (kInfoproviderTypes.count(exp.objects[i].type)) providers.push_back(i);
    }

    for (const auto index : providers) {
        const auto prov = exp.objects[index];  // a copy: the vector grows below
        BwXrefOptions xref;
        xref.object_type = prov.type;
        xref.object_name = prov.name;
        xref.object_version = "A";

        const std::string prov_ep = "/sap/bw/modeling/repo/is/xref?objectType=" +
                                    UrlEncode(prov.type) + "&objectName=" + UrlEncode(prov.name);
        auto xres = BwGetXrefsDetailed(session, xref);
        if (xres.IsErr()) {
            exp.incomplete_lists.push_back("users of " + prov.type + " " + prov.name);
            exp.warnings.push_back("xref " + prov.type + " " + prov.name + ": " +
                                   xres.Error().message);
            exp.provenance.push_back({"BwGetXrefs", prov_ep, "error"});
            continue;
        }
        exp.provenance.push_back({"BwGetXrefs", prov_ep, "ok"});
        if (xres.Value().feed_incomplete) {
            exp.incomplete_lists.push_back("users of " + prov.type + " " + prov.name);
            exp.warnings.push_back("xref " + prov.type + " " + prov.name +
                                   ": SAP cut the list, there are more users");
        }
        exp.objects[index].dataflow_read = !xres.Value().feed_incomplete;

        for (const auto& entry : xres.Value().entries) {
            if (entry.name.empty() || entry.type.empty()) continue;

            AddXrefObject(entry, known_keys, exp);
            // Which way the data goes: CollectDataFlowEnds.
            if (IsFlowObject(entry.type)) continue;

            // Add edge infoprovider → consumer
            const auto consumer = XrefName(entry);
            // A MultiProvider is listed among its own users, as itself and as an
            // entry of another type with its name: no data flow. Edges are by
            // name, so either would be a self-loop.
            if (consumer == prov.name) continue;
            std::string edge_key = prov.name + "->" + consumer;
            if (seen_edges.insert(edge_key).second) {
                BwLineageEdge edge;
                edge.id = "edge:xref:" + std::to_string(++edge_idx);
                edge.from = prov.name;
                edge.to = consumer;
                edge.type = "xref";
                exp.dataflow_edges.push_back(std::move(edge));
            }
        }
    }
}

// ---------------------------------------------------------------------------
// IobjRole — map a BwQueryComponentRef type to a BwQueryIobjRef role string.
// Returns empty string for refs that should be skipped.
// ---------------------------------------------------------------------------
std::string IobjRole(const BwQueryComponentRef& ref) {
    if (ref.name.empty()) return "";
    const auto& t = ref.type;
    // DIMENSION refs carry their query axis in ref.role ("rows"/"columns"/
    // "free", set by CollectQueryResourceReferences) — surface that instead
    // of collapsing every axis into one generic "dimension" bucket.
    if (t == "DIMENSION") {
        if (ref.role == "rows")    return "row";
        if (ref.role == "columns") return "column";
        if (ref.role == "free")    return "free";
        return "dimension";
    }
    if (t == "FILTER_FIELD") return "filter";
    // subComponents: Qry:Variable, variable, VARIABLE, etc. — case-insensitive.
    std::string t_lower = t;
    std::transform(t_lower.begin(), t_lower.end(), t_lower.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    if (t_lower.find("ariable") != std::string::npos) return "variable";
    // Restricted/calculated key figures — real SAP xsi:type names
    // (RestrictedMeasure/CalculatedMeasure, confirmed live) as well as the
    // shorter RKF/CKF tokens used by older systems/synthetic fixtures.
    if (t == "RESTRICTEDMEASURE" || t == "RKF") return "restricted_key_figure";
    if (t == "CALCULATEDMEASURE" || t == "CKF") return "calculated_key_figure";
    // Plain key figures: token-based (KEY_FIGURE) or any other normalized
    // xsi:type variant containing "KEYFIG".
    if (t == "KEY_FIGURE" || t.find("KEYFIG") != std::string::npos) return "key_figure";
    // Skip MEMBER (characteristic value hints) and unrecognised refs.
    return "";
}

// The synthetic "formula" attribute is stashed onto a restricted/calculated
// key figure's ref by CollectQueryResourceReferences (bw_query.cpp) — every
// other ref type has no such attribute.
std::optional<std::string> IobjFormula(const BwQueryComponentRef& ref) {
    const auto it = ref.attributes.find("formula");
    if (it == ref.attributes.end()) return std::nullopt;
    return it->second;
}

// ---------------------------------------------------------------------------
// CollectOrphanElemEdges — for each ELEM that has no incoming dataflow edge,
// fetch its query XML and parse providerName to derive the missing edge.
//
// This covers two cases xref alone cannot handle:
//   1. ELEM→infoprovider edges where the provider was not in kInfoproviderTypes
//      (e.g., an ELEM whose provider is itself another reusable ELEM/QUERY).
//   2. CKF/RKF that reference a CUBE/MPRO directly (the xref is CUBE→consumers,
//      which may not enumerate all CKF/RKF subtypes on every SAP version).
// ---------------------------------------------------------------------------
void CollectOrphanElemEdges(IAdtSession& session,
                             const std::string& version,
                             BwInfoareaExport& exp,
                             bool include_edges) {
    // Build set of names that already have incoming edges.
    std::set<std::string> has_incoming;
    for (const auto& e : exp.dataflow_edges) {
        has_incoming.insert(e.to);
    }

    // Build object index and edge dedup set.
    std::map<std::string, bool> known_keys;
    for (const auto& obj : exp.objects) {
        known_keys[obj.type + ":" + obj.name] = true;
    }
    std::set<std::string> seen_edges;
    for (const auto& e : exp.dataflow_edges) {
        seen_edges.insert(e.from + "->" + e.to);
    }
    int edge_idx = static_cast<int>(exp.dataflow_edges.size());

    // Snapshot ALL ELEM objects to iterate.
    // - iobj_refs are collected for every ELEM (including those already covered by xref).
    // - Provider edges are only added for ELEMs that have no incoming edge yet.
    // exp.objects may grow during the loop (provider-less elems are appended to the snapshot,
    // not to exp.objects), so snapshot once up front.
    std::vector<std::pair<size_t, BwExportedObject>> elems;  // index into exp.objects + copy
    for (size_t i = 0; i < exp.objects.size(); ++i) {
        const auto& obj = exp.objects[i];
        if (obj.type == "ELEM" && !obj.name.empty()) {
            elems.emplace_back(i, obj);
        }
    }

    for (auto& [obj_idx, elem] : elems) {
        const std::string ep = BwObjectPath("QUERY", elem.name, version);

        // The query route serves every ELEM subtype (key figures, variables, ...).
        auto res = BwReadQueryComponent(session, "QUERY", elem.name, version, "");
        if (res.IsErr()) {
            auto& definition = exp.objects[obj_idx].definition;
            if (definition != BwDefinition::Read) definition = BwDefinition::Failed;
            exp.warnings.push_back("elem-provider " + elem.name + ": " + res.Error().message);
            exp.provenance.push_back({"BwReadQueryComponent", ep, "error"});
            continue;
        }
        exp.provenance.push_back({"BwReadQueryComponent", ep, "ok"});

        const auto& detail = res.Value();
        exp.objects[obj_idx].definition = BwDefinition::Read;
        exp.objects[obj_idx].detail.query = detail;

        auto iobj_refs = CollectIobjRefs(detail);

        // Write back into the live exp.objects entry.
        if (!iobj_refs.empty()) {
            exp.objects[obj_idx].iobj_refs = std::move(iobj_refs);
        }

        // --- Provider edge (orphan ELEMs only) ---
        if (!include_edges) continue;
        if (detail.info_provider.empty()) continue;
        if (has_incoming.count(elem.name)) continue;

        const std::string provider = detail.info_provider;
        bool provider_known = known_keys.count("CUBE:" + provider) ||
                              known_keys.count("MPRO:" + provider) ||
                              known_keys.count("ADSO:" + provider) ||
                              known_keys.count("HCPR:" + provider) ||
                              known_keys.count("ELEM:" + provider) ||
                              known_keys.count("RSDS:" + provider);
        if (!provider_known) continue;

        std::string edge_key = provider + "->" + elem.name;
        if (seen_edges.insert(edge_key).second) {
            BwLineageEdge edge;
            edge.id = "edge:elem:" + std::to_string(++edge_idx);
            edge.from = provider;
            edge.to = elem.name;
            edge.type = "elem-provider";
            exp.dataflow_edges.push_back(std::move(edge));
        }
    }
}

// ---------------------------------------------------------------------------
// ReadProvider — type, texts and fields of an InfoProvider known by name only.
// An error is returned only if SAP says that there is no such provider; any
// other failure leaves the type "unknown" (or CUBE, if it is proven to be no
// ADSO) and adds a warning.
// ---------------------------------------------------------------------------
std::optional<Error> ReadProvider(IAdtSession& session, const std::string& name,
                                  const std::string& version, BwExportedObject& obj,
                                  BwInfoareaExport& exp) {
    obj.name = name;
    obj.definition = BwDefinition::Failed;
    const std::string adso_endpoint = BwObjectPath("ADSO", name, version);
    auto adso = BwReadAdsoDetail(session, name, version);
    if (adso.IsOk()) {
        const auto& d = adso.Value();
        SetOutcome(obj, d);
        exp.warnings.insert(exp.warnings.end(), d.warnings.begin(), d.warnings.end());
        obj.type = "ADSO";
        obj.description = d.description;
        obj.package_name = d.package_name;
        AddFields(d.fields, obj);
        obj.detail.adso = d;
        exp.provenance.push_back({"BwReadAdsoDetail", adso_endpoint, "ok"});
        return std::nullopt;
    }
    if (adso.Error().category != ErrorCategory::NotFound) {
        obj.type = "unknown";
        exp.warnings.push_back(name + ": type, fields and users of the InfoProvider are "
                               "unknown, it could not be read: " + adso.Error().message);
        exp.provenance.push_back({"BwReadAdsoDetail", adso_endpoint, "error"});
        return std::nullopt;
    }
    exp.provenance.push_back({"BwReadAdsoDetail", adso_endpoint, "skipped"});

    // Not an ADSO. The generic route knows every other kind of InfoProvider.
    auto provider = BwReadInfoProviderDetail(session, name, version);
    const bool found = provider.IsOk();
    exp.provenance.push_back({"BwReadInfoProviderDetail",
                              BwObjectPath("INFOPROV", name, version),
                              found ? "ok" : "error"});
    if (!found) {
        obj.type = "CUBE";
        exp.warnings.push_back(name + ": no ADSO; which other InfoProvider it is and its "
                               "fields could not be read: " + provider.Error().message);
        if (provider.Error().category == ErrorCategory::NotFound) {
            return std::move(provider).Error();
        }
        return std::nullopt;
    }
    const auto& d = provider.Value();
    obj.definition = BwDefinition::Read;
    obj.type = d.type.empty() ? "CUBE" : d.type;
    obj.description = d.description;
    bool unread = false;
    if (obj.type == "HCPR" && ReadHcpr(session, name, version, obj, exp, unread)) {
        SetOutcome(obj, obj.detail.hcpr->warnings, !obj.detail.hcpr->nodes.empty());
        AddElementFields(obj.detail.hcpr->fields, obj);
        return std::nullopt;
    }
    if (unread) obj.definition = BwDefinition::Failed;
    AddFields(d.fields, obj);
    obj.detail.provider = d;
    return std::nullopt;
}

// The InfoObjects an InfoObject refers to: its compounding parents, attributes
// and reference InfoObject and, for a key figure, unit, flows and what
// exception aggregation and stock coverage refer to.
std::vector<std::string> ReferencedByIobj(const BwInfoObjectDetail& d) {
    std::vector<std::string> names = d.compounding;
    for (const auto& a : d.attributes) names.push_back(a.name);
    names.insert(names.end(), {d.unit_iobj, d.inflow, d.outflow, d.value_change,
                               d.reference_iobj, d.exception_aggregation.ref_characteristic});
    if (d.stock_coverage) {
        names.push_back(d.stock_coverage->stock_keyfigure);
        names.push_back(d.stock_coverage->demand_keyfigure);
        names.push_back(d.stock_coverage->time_granularity);
    }
    return names;
}

// Read the InfoObjects the objects of the export refer to, level by level.
void DiscoverInfoObjects(IAdtSession& session, const BwExportOptions& opts,
                         BwInfoareaExport& exp) {
    if (!opts.include_iobj_details) return;
    BwIobjCache own;
    BwIobjCache& cache = opts.iobj_cache != nullptr ? *opts.iobj_cache : own;

    std::queue<std::pair<std::string, int>> pending;
    std::set<std::string> queued;
    const auto add = [&](const std::string& name, int level) {
        if (name.empty() || level > opts.max_depth) return;
        // A navigation attribute X__Y is no InfoObject of its own: X and Y are.
        const auto split = name.find("__");
        const auto parts = split == std::string::npos
                               ? std::vector<std::string>{name}
                               : std::vector<std::string>{name.substr(0, split),
                                                          name.substr(split + 2)};
        for (const auto& part : parts) {
            if (!part.empty() && queued.insert(part).second) pending.push({part, level});
        }
    };

    // Listed InfoObjects are read; what they refer to is the first level.
    for (const auto& obj : exp.objects) {
        if (!obj.detail.iobj) continue;
        queued.insert(obj.name);
        exp.iobjects.emplace(obj.name, *obj.detail.iobj);
    }
    for (const auto& obj : exp.objects) {
        for (const auto& field : obj.fields) {
            add(field.info_object, 1);
            if (!field.element) continue;
            for (const auto& name : field.element->compounding) add(name, 1);
            for (const auto& a : field.element->nav_attributes) add(a.info_object, 1);
        }
        if (obj.detail.iobj) {
            for (const auto& name : ReferencedByIobj(*obj.detail.iobj)) add(name, 1);
        }
        if (obj.detail.trfn) {
            for (const auto& rule : obj.detail.trfn->rules) {
                if (rule.step.lookup_type == "IOBJ") add(rule.step.lookup_object, 1);
            }
        }
    }

    while (!pending.empty()) {
        const auto [name, level] = pending.front();
        pending.pop();
        auto known = cache.find(name);
        if (known == cache.end()) {
            auto res = BwReadInfoObjectDetail(session, name, opts.version);
            exp.provenance.push_back({"BwReadInfoObjectDetail",
                                      BwObjectPath("IOBJ", name, opts.version),
                                      res.IsOk() ? "ok" : "error"});
            if (res.IsOk()) {
                const auto& d = res.Value();
                exp.warnings.insert(exp.warnings.end(), d.warnings.begin(), d.warnings.end());
            } else {
                const auto category = res.Error().category;
                // Nothing else can be read either, and the next export tries again.
                if (category == ErrorCategory::Connection ||
                    category == ErrorCategory::Authentication ||
                    category == ErrorCategory::Authorization ||
                    category == ErrorCategory::CsrfToken) {
                    exp.warnings.push_back("IOBJ " + name + ": " + res.Error().message);
                    exp.iobj_unread.insert(name);
                    exp.iobj_read_failed = true;
                    return;
                }
            }
            known = cache.emplace(name, std::move(res)).first;
        }
        if (known->second.IsErr()) {
            const auto& error = known->second.Error();
            exp.warnings.push_back("IOBJ " + name + ": " + error.message);
            exp.iobj_unread.insert(name);
            if (error.category != ErrorCategory::NotFound) exp.iobj_read_failed = true;
            continue;
        }
        const auto& detail = known->second.Value();
        exp.iobjects.emplace(name, detail);
        for (const auto& next : ReferencedByIobj(detail)) add(next, level + 1);
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// BwExportInfoarea
// ---------------------------------------------------------------------------
namespace {

// The chains that run the DTPs of the export.
void CollectProcessChains(IAdtSession& session, const std::set<std::string>& known,
                          BwInfoareaExport& exp) {
    std::set<std::string> dtps;
    for (const auto& obj : exp.objects) {
        if (obj.type == "DTPA") dtps.insert(obj.name);
    }
    auto chains = BwReadProcessChains(session, dtps, known);
    exp.provenance.push_back({"BwReadProcessChains", "/sap/bc/adt/datapreview/freestyle",
                              chains.IsOk() ? "ok" : "error"});
    if (chains.IsErr()) {
        exp.warnings.push_back("process chains not read: " + chains.Error().message);
        exp.chains_error = std::move(chains).Error();
        return;
    }
    auto read = std::move(chains).Value();
    for (auto& chain : read) {
        BwExportedObject obj;
        obj.name = chain.name;
        obj.type = "RSPC";
        obj.description = chain.description;
        obj.definition = BwDefinition::Read;
        obj.detail.chain = std::move(chain);
        exp.objects.push_back(std::move(obj));
    }
}

}  // namespace

Result<BwInfoareaExport, Error> BwExportInfoarea(
    IAdtSession& session,
    const BwExportOptions& options) {

    if (options.infoarea_name.empty()) {
        return Result<BwInfoareaExport, Error>::Err(Error{
            "BwExportInfoarea", "", std::nullopt,
            "infoarea_name must not be empty",
            std::nullopt, ErrorCategory::Validation});
    }

    BwInfoareaExport exp;
    exp.infoarea = options.infoarea_name;
    exp.exported_at = UtcTimestampNow();

    // BFS over infoarea tree.
    // Containers: AREA and semanticalFolder — both may have child objects.
    // semanticalFolder nodes use endpoint_override since they have no standalone
    // infoproviderstructure/{type}/{name} URL; their URI IS the structure endpoint.
    struct QueueEntry {
        std::string area_name;
        std::optional<std::string> endpoint_override;
        int depth;
    };
    std::queue<QueueEntry> q;
    q.push({options.infoarea_name, std::nullopt, 0});
    std::set<std::string> visited_endpoints;
    visited_endpoints.insert(options.infoarea_name);
    std::map<std::string, std::string> below_max_depth;  // key -> name

    while (!q.empty()) {
        auto entry = q.front();
        q.pop();
        const auto& area_name = entry.area_name;
        const int depth = entry.depth;

        BwNodesOptions no;
        no.object_type = "AREA";
        no.object_name = area_name;
        if (entry.endpoint_override.has_value()) {
            no.endpoint_override = entry.endpoint_override;
        }

        std::string prov_endpoint = entry.endpoint_override.value_or(
            "/sap/bw/modeling/repo/infoproviderstructure/AREA/" + UrlEncode(area_name));
        auto nodes_res = BwGetNodes(session, no);
        if (nodes_res.IsErr()) {
            // Without the root nothing is known: that is no empty infoarea.
            if (exp.provenance.empty()) {
                return Result<BwInfoareaExport, Error>::Err(std::move(nodes_res).Error());
            }
            exp.provenance.push_back({"BwGetNodes", prov_endpoint, "error"});
            exp.incomplete_lists.push_back("infoarea " + area_name);
            exp.warnings.push_back("GetNodes " + area_name + ": " +
                                   nodes_res.Error().message);
            continue;
        }
        if (exp.provenance.empty() && nodes_res.Value().empty()) {
            exp.root_empty = true;
            exp.incomplete_lists.push_back("infoarea " + area_name);
            exp.warnings.push_back("SAP lists nothing below infoarea " +
                options.infoarea_name + "; it answers the same if the infoarea does not exist");
        }
        exp.provenance.push_back({"BwGetNodes", prov_endpoint, "ok"});

        for (const auto& node : nodes_res.Value()) {
            // Recurse into container types: AREA and semanticalFolder
            if (node.type == "AREA" || node.type == "semanticalFolder") {
                // Use URI as dedup key for semanticalFolder (name may collide)
                std::string key = node.uri.empty() ? node.name : node.uri;
                if (depth + 1 > options.max_depth) {
                    below_max_depth.emplace(key, node.name);
                } else if (visited_endpoints.find(key) == visited_endpoints.end()) {
                    visited_endpoints.insert(key);
                    std::optional<std::string> ep_override;
                    if (!node.uri.empty() && node.type == "semanticalFolder") {
                        ep_override = node.uri;
                    }
                    q.push({node.name, ep_override, depth + 1});
                }
                continue;
            }

            // Apply types filter
            if (!TypeMatches(node.type, options.types_filter)) continue;

            BwExportedObject obj;
            obj.name = node.name;
            obj.type = node.type;
            obj.subtype = node.subtype;
            obj.status = node.status;
            obj.description = node.description;
            obj.uri = node.uri;

            CollectObjectDetail(session, node, options, obj, exp);
            exp.objects.push_back(std::move(obj));
            if (options.on_object) options.on_object(exp.objects.size());
        }
    }

    std::string cut;
    for (const auto& [key, name] : below_max_depth) {
        if (visited_endpoints.count(key) != 0) continue;  // also reachable on a shorter way
        exp.cut_areas.push_back(name);
        cut += (cut.empty() ? "" : ", ") + name;
    }
    if (!cut.empty()) {
        exp.warnings.push_back("not read, below the maximum depth of " +
                               std::to_string(options.max_depth) + ": " + cut);
    }

    if (options.include_xref_edges) {
        CollectInfoproviderXrefEdges(session, exp);
        CollectDataFlowEnds(session, options, exp);
    }
    if (options.include_elem_provider_edges || options.include_iobj_refs) {
        CollectOrphanElemEdges(session, options.version, exp,
                               options.include_elem_provider_edges);
    }
    BuildDataflowGraph(exp);
    WarnUnavailable(exp);
    DiscoverInfoObjects(session, options, exp);
    if (options.include_process_chains) {
        CollectProcessChains(session, options.known_chains, exp);
    }
    return Result<BwInfoareaExport, Error>::Ok(std::move(exp));
}

// ---------------------------------------------------------------------------
// BwExportQuery — export a single query (ELEM) and its connected graph.
// ---------------------------------------------------------------------------
Result<BwInfoareaExport, Error> BwExportQuery(
    IAdtSession& session,
    const std::string& name,
    const BwExportOptions& options) {

    BwInfoareaExport exp;
    exp.infoarea = name;
    exp.contract = "bw.query.export";
    exp.exported_at = UtcTimestampNow();

    // Fetch query XML to get info_provider and references.
    auto res = BwReadQueryComponent(session, "QUERY", name, options.version, "");
    if (res.IsErr()) {
        return Result<BwInfoareaExport, Error>::Err(res.Error());
    }
    const auto& detail = res.Value();
    exp.provenance.push_back(
        {"BwReadQueryComponent",
         BwObjectPath("QUERY", name, options.version),
         "ok"});

    // Build the query object.
    BwExportedObject query_obj;
    query_obj.name = name;
    query_obj.type = "ELEM";
    query_obj.subtype = "REP";
    query_obj.uri = BwObjectPath("QUERY", name, options.version);
    query_obj.description = detail.description;
    query_obj.query_info_provider = detail.info_provider;
    query_obj.definition = BwDefinition::Read;
    query_obj.detail.query = detail;

    query_obj.iobj_refs = CollectIobjRefs(detail);
    exp.objects.push_back(std::move(query_obj));

    // Add the infoprovider as an object and connect it with an edge.
    const std::string& provider = detail.info_provider;
    if (!provider.empty()) {
        BwExportedObject prov_obj;
        // A missing provider is in the warnings; the query is still exported.
        (void)ReadProvider(session, provider, options.version, prov_obj, exp);
        exp.objects.push_back(std::move(prov_obj));

        // Edge: provider → query
        BwLineageEdge edge;
        edge.id = "edge:elem:1";
        edge.from = provider;
        edge.to = name;
        edge.type = "elem-provider";
        exp.dataflow_edges.push_back(std::move(edge));
    }

    if (options.include_xref_edges) {
        CollectInfoproviderXrefEdges(session, exp);
        CollectDataFlowEnds(session, options, exp);
    }
    if (options.include_elem_provider_edges || options.include_iobj_refs) {
        CollectOrphanElemEdges(session, options.version, exp,
                               options.include_elem_provider_edges);
    }
    BuildDataflowGraph(exp);
    WarnUnavailable(exp);
    DiscoverInfoObjects(session, options, exp);
    return Result<BwInfoareaExport, Error>::Ok(std::move(exp));
}

// ---------------------------------------------------------------------------
// BwExportCube — export a single infoprovider (ADSO/CUBE/MPRO) and its graph.
// ---------------------------------------------------------------------------
Result<BwInfoareaExport, Error> BwExportCube(
    IAdtSession& session,
    const std::string& name,
    const BwExportOptions& options) {

    BwInfoareaExport exp;
    exp.infoarea = name;
    exp.contract = "bw.cube.export";
    exp.exported_at = UtcTimestampNow();

    BwExportedObject cube_obj;
    if (auto missing = ReadProvider(session, name, options.version, cube_obj, exp)) {
        return Result<BwInfoareaExport, Error>::Err(std::move(*missing));
    }
    exp.objects.push_back(std::move(cube_obj));

    // Discover consuming queries and feeding DTPs via xref.
    if (options.include_xref_edges) {
        CollectInfoproviderXrefEdges(session, exp);
    }

    // Fill in lineage for any DTPA objects discovered via xref.
    if (options.include_lineage) {
        // Snapshot size before iterating — CollectObjectDetail doesn't add objects.
        const size_t n = exp.objects.size();
        for (size_t i = 1; i < n; ++i) {  // i=0 is the cube itself
            auto& obj = exp.objects[i];
            if (obj.type != "DTPA") continue;
            BwNodeEntry node;
            node.name = obj.name;
            node.type = obj.type;
            node.uri = obj.uri;
            CollectObjectDetail(session, node, options, obj, exp);
        }
    }

    // After the DTPs above: what was read says its ends itself.
    if (options.include_xref_edges) {
        CollectDataFlowEnds(session, options, exp);
    }

    // Fill iobj_refs for ELEM objects discovered via xref.
    if (options.include_elem_provider_edges || options.include_iobj_refs) {
        CollectOrphanElemEdges(session, options.version, exp,
                               options.include_elem_provider_edges);
    }

    BuildDataflowGraph(exp);
    WarnUnavailable(exp);
    DiscoverInfoObjects(session, options, exp);
    return Result<BwInfoareaExport, Error>::Ok(std::move(exp));
}

// ---------------------------------------------------------------------------
// BwRenderExportCatalogJson
// ---------------------------------------------------------------------------
std::string BwRenderExportCatalogJson(const BwInfoareaExport& exp) {
    nlohmann::json j;
    j["schema_version"] = exp.schema_version;
    j["contract"] = exp.contract;
    j["infoarea"] = exp.infoarea;
    j["exported_at"] = exp.exported_at;

    nlohmann::json objects = nlohmann::json::array();
    for (const auto& obj : exp.objects) {
        nlohmann::json oj;
        oj["name"] = obj.name;
        oj["type"] = obj.type;
        if (!obj.subtype.empty()) oj["subtype"] = obj.subtype;
        if (!obj.status.empty()) oj["status"] = obj.status;
        if (obj.incomplete) oj["incomplete"] = true;
        if (!obj.description.empty()) oj["description"] = obj.description;
        if (!obj.package_name.empty()) oj["package_name"] = obj.package_name;
        if (!obj.uri.empty()) oj["uri"] = obj.uri;

        // Fields
        if (!obj.fields.empty()) {
            nlohmann::json fields = nlohmann::json::array();
            for (const auto& f : obj.fields) {
                nlohmann::json fj;
                fj["name"] = f.name;
                if (!f.description.empty()) fj["description"] = f.description;
                if (!f.data_type.empty()) fj["data_type"] = f.data_type;
                if (!f.info_object.empty()) fj["info_object"] = f.info_object;
                if (!f.segment_id.empty()) fj["segment_id"] = f.segment_id;
                if (f.length > 0) fj["length"] = f.length;
                if (f.decimals > 0) fj["decimals"] = f.decimals;
                fj["key"] = f.key;
                if (f.element.has_value()) BwAddElementJson(*f.element, fj);
                const auto iobj = exp.iobjects.find(f.info_object);
                if (iobj != exp.iobjects.end()) {
                    const auto& d = iobj->second;
                    if (!fj.contains("aggregation") && !d.aggregation.empty()) {
                        fj["aggregation"] = d.aggregation;
                    }
                    if (!d.exception_aggregation.type.empty()) {
                        fj["exception_aggregation"] =
                            BwExceptionAggregationToJson(d.exception_aggregation);
                    }
                    if (!d.unit_iobj.empty()) fj["unit_iobj"] = d.unit_iobj;
                    if (!d.fixed_unit.empty() && !fj.contains("fixed_unit")) {
                        fj["fixed_unit"] = d.fixed_unit;
                    }
                }
                fields.push_back(std::move(fj));
            }
            oj["fields"] = std::move(fields);
        }

        // DTPA
        if (!obj.dtp_source_name.empty()) {
            oj["source"] = {{"name", obj.dtp_source_name},
                            {"type", obj.dtp_source_type}};
            oj["target"] = {{"name", obj.dtp_target_name},
                            {"type", obj.dtp_target_type}};
        }
        if (obj.lineage.has_value()) {
            nlohmann::json lg;
            lg["dtp"] = obj.name;
            nlohmann::json lnodes = nlohmann::json::array();
            for (const auto& n : obj.lineage->nodes) {
                lnodes.push_back(
                    {{"id", n.id}, {"type", n.type}, {"name", n.name}});
            }
            lg["nodes"] = std::move(lnodes);
            nlohmann::json ledges = nlohmann::json::array();
            for (const auto& e : obj.lineage->edges) {
                ledges.push_back(
                    {{"id", e.id}, {"from", e.from}, {"to", e.to},
                     {"type", e.type}});
            }
            lg["edges"] = std::move(ledges);
            oj["lineage"] = std::move(lg);
        }

        // TRFN
        if (!obj.trfn_source_name.empty()) {
            oj["source"] = {{"name", obj.trfn_source_name},
                            {"type", obj.trfn_source_type}};
            oj["target"] = {{"name", obj.trfn_target_name},
                            {"type", obj.trfn_target_type}};
        }

        // QUERY
        if (obj.query_graph.has_value()) {
            oj["query_info_provider"] = obj.query_info_provider;
            oj["query_node_count"] =
                static_cast<int>(obj.query_graph->nodes.size());
        }

        // IOBJ refs (dimensions, filters, variables used by this query)
        if (!obj.iobj_refs.empty()) {
            nlohmann::json refs = nlohmann::json::array();
            for (const auto& r : obj.iobj_refs) {
                nlohmann::json rj = {{"name", r.name}, {"role", r.role}};
                if (r.formula.has_value()) rj["formula"] = *r.formula;
                if (r.exception_aggregation.has_value()) {
                    rj["exception_aggregation"] =
                        BwExceptionAggregationToJson(*r.exception_aggregation);
                }
                refs.push_back(std::move(rj));
            }
            oj["iobj_refs"] = std::move(refs);
        }

        objects.push_back(std::move(oj));
    }
    j["objects"] = std::move(objects);

    // Dataflow section
    {
        nlohmann::json df;
        nlohmann::json dnodes = nlohmann::json::array();
        for (const auto& n : exp.dataflow_nodes) {
            dnodes.push_back(
                {{"id", n.id}, {"type", n.type}, {"name", n.name},
                 {"role", n.role}});
        }
        df["nodes"] = std::move(dnodes);
        nlohmann::json dedges = nlohmann::json::array();
        for (const auto& e : exp.dataflow_edges) {
            dedges.push_back(
                {{"id", e.id}, {"from", e.from}, {"to", e.to},
                 {"type", e.type}});
        }
        df["edges"] = std::move(dedges);
        j["dataflow"] = std::move(df);
    }

    j["warnings"] = exp.warnings;

    nlohmann::json prov = nlohmann::json::array();
    for (const auto& p : exp.provenance) {
        prov.push_back({{"operation", p.operation},
                        {"endpoint", p.endpoint},
                        {"status", p.status}});
    }
    j["provenance"] = std::move(prov);

    return j.dump(2);
}

// ---------------------------------------------------------------------------
// BwRenderExportOpenMetadataJson
// ---------------------------------------------------------------------------
std::string BwRenderExportOpenMetadataJson(
    const BwInfoareaExport& exp,
    const std::string& service_name,
    const std::string& system_id) {

    // FQN pattern: service.system.infoarea.object
    auto fqn = [&](const std::string& name) -> std::string {
        std::string s = service_name;
        if (!system_id.empty()) s += "." + system_id;
        s += "." + exp.infoarea + "." + name;
        return s;
    };

    nlohmann::json root;
    root["serviceType"] = "SapBw";
    root["serviceName"] = service_name;
    root["systemId"] = system_id;
    root["infoarea"] = exp.infoarea;
    root["exportedAt"] = exp.exported_at;

    nlohmann::json tables = nlohmann::json::array();
    for (const auto& obj : exp.objects) {
        static const std::set<std::string> kViews = {"HCPR", "COPR", "MPRO", "CUBE",
                                                     "HYBR", "ISET", "ALVL"};
        const bool stored = obj.type == "ADSO" || obj.type == "ODSO" || obj.type == "DSO";
        if (!stored && obj.type != "RSDS" && kViews.count(obj.type) == 0) continue;
        nlohmann::json t;
        t["name"] = obj.name;
        t["fullyQualifiedName"] = fqn(obj.name);
        t["tableType"] = stored ? "Regular" : obj.type == "RSDS" ? "External" : "View";
        if (!obj.description.empty()) t["description"] = obj.description;
        nlohmann::json cols = nlohmann::json::array();
        for (const auto& f : obj.fields) {
            nlohmann::json c;
            c["name"] = f.name;
            c["dataType"] = f.data_type.empty() ? "VARCHAR" : f.data_type;
            if (!f.description.empty()) c["description"] = f.description;
            c["constraint"] = f.key ? "PRIMARY_KEY" : "NULL";
            cols.push_back(std::move(c));
        }
        t["columns"] = std::move(cols);
        tables.push_back(std::move(t));
    }
    root["tables"] = std::move(tables);

    // Lineage edges as FQN → FQN: the DTPs whose document names both ends, and
    // the dataflow graph with transformations and DTPs contracted to "via".
    nlohmann::json lineage = nlohmann::json::array();
    std::set<std::tuple<std::string, std::string, std::string>> listed;
    for (const auto& obj : exp.objects) {
        if (obj.type != "DTPA") continue;
        if (obj.dtp_source_name.empty() || obj.dtp_target_name.empty()) continue;
        nlohmann::json le;
        le["fromEntity"] = fqn(obj.dtp_source_name);
        le["toEntity"] = fqn(obj.dtp_target_name);
        le["via"] = obj.name;
        le["viaType"] = "DTP";
        listed.insert({obj.dtp_source_name, obj.dtp_target_name, obj.name});
        lineage.push_back(std::move(le));
    }
    for (const auto& edge : ContractConnectors(ReadFlow(exp))) {
        if (!listed.insert({edge.from, edge.to, edge.via}).second) continue;
        nlohmann::json le;
        le["fromEntity"] = fqn(edge.from);
        le["toEntity"] = fqn(edge.to);
        if (!edge.via.empty()) {
            le["via"] = edge.via;
            le["viaType"] = edge.via_type;
        }
        lineage.push_back(std::move(le));
    }
    // Ends of the lineage that are no table here: queries, other areas' objects.
    std::set<std::string> known;
    for (const auto& t : root["tables"]) known.insert(t.at("name").get<std::string>());
    std::map<std::string, std::string> types;
    for (const auto& n : exp.dataflow_nodes) types.emplace(n.name, n.type);
    nlohmann::json external = nlohmann::json::array();
    for (const auto& le : lineage) {
        for (const char* key : {"fromEntity", "toEntity"}) {
            const auto full = le.at(key).get<std::string>();
            const auto name = full.substr(fqn("").size());
            if (!known.insert(name).second) continue;
            const auto type = types.find(name);
            external.push_back({{"name", name},
                                {"fullyQualifiedName", full},
                                {"type", type == types.end() ? "unknown" : type->second}});
        }
    }
    root["externalEntities"] = std::move(external);
    root["lineage"] = std::move(lineage);

    root["warnings"] = exp.warnings;

    return root.dump(2);
}

// ---------------------------------------------------------------------------
// BwRenderExportMermaid
// ---------------------------------------------------------------------------
std::string BwRenderExportMermaid(const BwInfoareaExport& exp,
                                   const BwMermaidOptions& mopts) {
    std::ostringstream out;
    out << "%%{init: {'flowchart': {'curve': 'basis'}}}%%\n";
    out << "graph LR\n" << MermaidWarnings(exp.warnings);
    out << "\n";

    // Build set of nodes that participate in edges — these must be rendered.
    std::set<std::string> edge_nodes;
    for (const auto& e : exp.dataflow_edges) {
        if (!e.from.empty()) edge_nodes.insert(e.from);
        if (!e.to.empty()) edge_nodes.insert(e.to);
    }

    // Types that are internal plumbing or raw attribute objects.
    // ELEM is only skipped if it has no edges; with edges it becomes a Query node.
    auto is_infrastructure = [&](const BwExportedObject& obj) {
        if (obj.type == "DTPA" || obj.type == "TRFN" || obj.type == "IOBJ") {
            return true;
        }
        if (obj.type == "ELEM") {
            // Show as a query only when it participates in the dataflow graph.
            return edge_nodes.find(obj.name) == edge_nodes.end();
        }
        return false;
    };

    // Collect dataflow-relevant objects by category.
    // CUBE/HCPR → InfoCubes, MPRO/VRRC → MultiProviders,
    // RSDS → Sources, ADSO/DSO → Staging, QUERY/ELEM(with edges) → Queries.
    std::vector<const BwExportedObject*> sources, staging, cubes, composites, mpros,
        infosets, levels, hybrids, queries;
    for (const auto& obj : exp.objects) {
        if (is_infrastructure(obj)) continue;
        if (obj.type == "RSDS") {
            sources.push_back(&obj);
        } else if (obj.type == "ADSO" || obj.type == "DSO" || obj.type == "ODSO") {
            staging.push_back(&obj);
        } else if (obj.type == "CUBE") {
            cubes.push_back(&obj);
        } else if (obj.type == "HCPR" || obj.type == "COPR") {
            composites.push_back(&obj);
        } else if (obj.type == "MPRO" || obj.type == "VRRC") {
            mpros.push_back(&obj);
        } else if (obj.type == "ISET") {
            infosets.push_back(&obj);
        } else if (obj.type == "ALVL") {
            levels.push_back(&obj);
        } else if (obj.type == "HYBR") {
            hybrids.push_back(&obj);
        } else if (obj.type == "QUERY" || obj.type == "ELEM") {
            queries.push_back(&obj);
        }
        // All other types are silently omitted from the diagram.
    }

    // Helper: sanitize name for Mermaid node id
    auto node_id = [](const std::string& name) -> std::string {
        std::string id = name;
        for (char& c : id) {
            if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_') c = '_';
        }
        return id;
    };

    // Helper: truncate description for labels
    auto label = [](const std::string& name,
                    const std::string& desc) -> std::string {
        std::string text = name;
        if (!desc.empty() && desc != name) {
            text += "<br/>" + desc.substr(0, 40);
        }
        // Escape internal double-quotes; wrap in quotes for Mermaid
        std::string escaped;
        escaped.reserve(text.size() + 2);
        for (char c : text) {
            if (c == '"') escaped += "#quot;";
            else escaped += c;
        }
        return "\"" + escaped + "\"";
    };

    auto emit_subgraph = [&](const std::string& title,
                              const std::vector<const BwExportedObject*>& objs) {
        if (objs.empty()) return;
        out << "  subgraph " << title << "\n";
        for (const auto* obj : objs) {
            out << "    " << node_id(obj->name) << "["
                << label(obj->name, obj->description) << "]\n";
        }
        out << "  end\n\n";
    };

    emit_subgraph("Sources", sources);
    // Use the infoarea name as the Staging subgraph title so it's visible in the diagram.
    std::string staging_title = staging.empty() ? "" : ("Staging[" + exp.infoarea + "]");
    if (!staging.empty()) {
        out << "  subgraph " << staging_title << "\n";
        for (const auto* obj : staging) {
            out << "    " << node_id(obj->name) << "["
                << label(obj->name, obj->description) << "]\n";
        }
        out << "  end\n\n";
    }
    emit_subgraph("InfoCubes", cubes);
    emit_subgraph("CompositeProviders", composites);
    emit_subgraph("MultiProviders", mpros);
    emit_subgraph("InfoSets", infosets);
    emit_subgraph("AggregationLevels", levels);
    emit_subgraph("HybridProviders", hybrids);
    emit_subgraph("Queries", queries);

    // Optional InfoObjects subgraph: collect unique IOBJs referenced by visible queries.
    if (mopts.iobj_edges) {
        // Gather IOBJs used by query nodes that are in the diagram.
        std::set<std::string> visible_queries;
        for (const auto* q : queries) visible_queries.insert(q->name);

        // iobj_name → description (empty for now — IOBJ metadata not fetched)
        std::map<std::string, std::string> iobj_map;
        // role abbreviations for edge labels
        auto role_label = [](const std::string& role) -> std::string {
            if (role == "dimension") return "dim";
            if (role == "filter")    return "filter";
            if (role == "variable")  return "var";
            if (role == "key_figure") return "kf";
            return role;
        };

        // Collect all referenced IOBJs from visible queries.
        for (const auto& obj : exp.objects) {
            if (!visible_queries.count(obj.name)) continue;
            for (const auto& r : obj.iobj_refs) {
                iobj_map.emplace(r.name, "");
            }
        }

        if (!iobj_map.empty()) {
            out << "  subgraph InfoObjects\n";
            for (const auto& [iobj_name, desc] : iobj_map) {
                out << "    " << node_id(iobj_name) << "["
                    << label(iobj_name, desc) << "]\n";
            }
            out << "  end\n\n";

            // Emit query → iobj edges with role label.
            for (const auto& obj : exp.objects) {
                if (!visible_queries.count(obj.name)) continue;
                for (const auto& r : obj.iobj_refs) {
                    out << "  " << node_id(obj.name)
                        << " -->|" << role_label(r.role) << "| "
                        << node_id(r.name) << "\n";
                }
            }
        }
    }

    // Dataflow edges (provider → query).
    out << "\n";
    if (!exp.dataflow_edges.empty()) {
        auto flow = ReadFlow(exp);
        // A transformation or DTP is named by its description, or by its ends:
        // its technical name is a generated key.
        std::map<std::string, std::string> descriptions;
        for (const auto& obj : exp.objects) descriptions.emplace(obj.name, obj.description);
        const auto joined = [](const std::set<std::string>& names) {
            std::string text;
            for (const auto& n : names) text += (text.empty() ? "" : ", ") + n;
            return text.empty() ? std::string("?") : text;
        };
        for (const auto& [name, type] : flow.connectors) {
            auto text = descriptions[name];
            if (text.empty() || text == name) {
                text = joined(flow.previous[name]) + " to " + joined(flow.next[name]);
            }
            out << "  " << node_id(name) << "(["
                << label(type == "DTPA" ? "DTP" : "Transformation", text) << "])\n";
        }
        for (const auto& [from, targets] : flow.next) {
            for (const auto& to : targets) {
                out << "  " << node_id(from) << " --> " << node_id(to) << "\n";
            }
        }
    } else {
        // Fallback: DTP objects with source/target resolved.
        for (const auto& obj : exp.objects) {
            if (obj.type != "DTPA") continue;
            if (obj.dtp_source_name.empty() || obj.dtp_target_name.empty()) continue;
            out << "  " << node_id(obj.dtp_source_name)
                << " -->|" << obj.name << "| "
                << node_id(obj.dtp_target_name) << "\n";
        }
    }

    return out.str();
}

}  // namespace erpl_adt

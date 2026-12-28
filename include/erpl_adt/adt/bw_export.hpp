#pragma once

#include <functional>
#include <erpl_adt/adt/bw_element_detail.hpp>
#include <erpl_adt/adt/bw_hcpr.hpp>
#include <erpl_adt/adt/bw_iobj.hpp>
#include <erpl_adt/adt/bw_lineage.hpp>
#include <erpl_adt/adt/bw_rsds.hpp>

#include <erpl_adt/adt/bw_lineage_graph.hpp>
#include <erpl_adt/adt/bw_process_chain.hpp>
#include <erpl_adt/adt/bw_query.hpp>
#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <map>
#include <set>
#include <optional>
#include <string>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// BwQueryIobjRef — one InfoObject reference from a query (row, column, free
// characteristic, filter, variable, or key figure).
// ---------------------------------------------------------------------------
struct BwQueryIobjRef {
    std::string name;
    std::string role;  // "row" | "column" | "free" | "filter" | "variable" |
                        // "key_figure" | "restricted_key_figure" | "calculated_key_figure"
    // Human-readable formula (calculated key figure) or restriction
    // (restricted key figure) — unset for every other role.
    std::optional<std::string> formula;
    std::optional<BwExceptionAggregation> exception_aggregation;
};

// ---------------------------------------------------------------------------
// BwExportedField — a single field from an exported object.
// ---------------------------------------------------------------------------
struct BwExportedField {
    std::string name;
    std::string description;
    std::string data_type;
    std::string info_object;
    std::string segment_id;
    int length = 0;
    int decimals = 0;
    bool key = false;
    std::optional<BwElementDetail> element;  // InfoProvider fields only
};

// What an export knows about the definition (fields, components) of an object.
enum class BwDefinition {
    Mentioned,  // only named by another object, e.g. in a where-used list
    Failed,     // asked for, but not read: the request failed or the content is unrecognised
    Refused,    // as Failed, but asking again does not help: SAP does not let it be read
    Read,       // read; see BwExportedObject::incomplete
};

// The definition of an object as read: how it behaves. At most one is set.
struct BwObjectDefinition {
    std::optional<BwInfoObjectDetail> iobj;
    std::optional<BwAdsoDetail> adso;
    std::optional<BwInfoProviderDetail> provider;
    std::optional<BwHcprDetail> hcpr;
    std::optional<BwQueryComponentDetail> query;
    std::optional<BwTransformationDetail> trfn;
    std::optional<BwDtpDetail> dtp;
    std::optional<BwRsdsDetail> rsds;
    std::optional<BwProcessChain> chain;
};

// InfoObjects already read in this run; empty: it could not be read.
// What was read of an InfoObject, or why it could not be: every export that
// needs it takes the same outcome.
using BwIobjCache = std::map<std::string, Result<BwInfoObjectDetail, Error>>;

// ---------------------------------------------------------------------------
// BwExportedObject — one BW object (ADSO, RSDS, TRFN, DTPA, QUERY, …) with
// all collected metadata and optional lineage / query graphs.
// ---------------------------------------------------------------------------
struct BwExportedObject {
    std::string name;
    std::string type;
    std::string subtype;
    std::string status;
    std::string description;
    std::string package_name;
    std::string uri;

    BwDefinition definition = BwDefinition::Mentioned;
    // The reader did not understand every part of the definition. What it did
    // understand is used; the warnings of the export say what was left out.
    bool incomplete = false;
    // All dataflow edges that come from this object's own reads are there: the
    // users of an InfoProvider, the lineage of a DTP.
    bool dataflow_read = false;
    // ... or not, because SAP does not let the tables of a transformation be read.
    bool dataflow_refused = false;
    // The system does not deliver the definition: why, for the reader of the
    // catalog. The object is Mentioned (HTTP 404) or Refused, no failed read.
    std::string details_unavailable;
    int details_unavailable_status = 0;

    std::vector<BwExportedField> fields;
    BwObjectDefinition detail;

    // DTP-specific
    std::string dtp_source_name;
    std::string dtp_source_type;
    std::string dtp_target_name;
    std::string dtp_target_type;
    std::optional<BwLineageGraph> lineage;

    // TRFN-specific
    std::string trfn_source_name;
    std::string trfn_source_type;
    std::string trfn_target_name;
    std::string trfn_target_type;

    // QUERY-specific
    std::string query_info_provider;
    std::optional<BwQueryGraph> query_graph;
    std::vector<BwQueryIobjRef> iobj_refs;  // dimensions, filters, variables used by this query
};

// ---------------------------------------------------------------------------
// BwExportOptions — options for a full infoarea export.
// ---------------------------------------------------------------------------
struct BwExportOptions {
    std::string infoarea_name;
    std::string version = "a";
    int max_depth = 10;
    bool include_lineage = true;
    bool include_queries = true;
    bool include_xref_edges = true;         // Derive INFOPROVIDER→QUERY edges via xref API
    bool include_elem_provider_edges = true;  // Parse orphan ELEM XMLs to recover missing provider edges
    bool include_iobj_refs = false;           // Also harvest iobj_refs from ELEM XMLs (--iobj-edges)
    std::vector<std::string> types_filter;  // empty = all
    // Read every InfoObject the objects refer to, and the ones those refer to,
    // up to max_depth steps.
    bool include_iobj_details = false;
    bool include_routine_source = false;  // ABAP code of transformation routines
    // Also the process chains that run the DTPs, as objects of the type RSPC.
    bool include_process_chains = false;
    // Chains to be read also if they run none of the DTPs (any more).
    std::set<std::string> known_chains;
    BwIobjCache* iobj_cache = nullptr;    // shared between exports of one run
    // Told after each object that was read: how many so far.
    std::function<void(std::size_t)> on_object = {};
};

// ---------------------------------------------------------------------------
// BwInfoareaExport — result of exporting an entire infoarea.
//
// An object that is not in `objects` is proven to be gone only if
// `incomplete_lists` and `cut_areas` are empty. Never derive that from the
// texts in `warnings`.
// ---------------------------------------------------------------------------
struct BwInfoareaExport {
    std::string schema_version = "1.0";
    std::string contract = "bw.infoarea.export";
    std::string infoarea;
    std::string exported_at;
    std::vector<BwExportedObject> objects;
    std::vector<BwLineageNode> dataflow_nodes;   // merged / deduped from all DTP lineages
    std::vector<BwLineageEdge> dataflow_edges;
    std::vector<std::string> incomplete_lists;  // lists of objects that failed or that SAP cut
    std::vector<std::string> cut_areas;         // infoareas and folders below max_depth
    std::vector<std::string> warnings;
    std::vector<BwLineageProvenance> provenance;
    // The InfoObjects read for include_iobj_details, by name.
    std::map<std::string, BwInfoObjectDetail> iobjects;
    bool iobj_read_failed = false;  // one could not be read, although it may exist
    std::set<std::string> iobj_unread;  // InfoObjects whose definition was not read
    // Transformation routines whose source was asked for and not read.
    std::set<std::string> code_unread;
    // Why the process chains are not among the objects, although asked for.
    std::optional<Error> chains_error;
    // A transformation or DTP, or a part of one, is missing because SAP does not
    // let the BW tables with it be read.
    bool details_unread = false;
    bool root_empty = false;  // SAP listed nothing below the infoarea itself
};

// ---------------------------------------------------------------------------
// BwExportInfoarea — enumerate and export all objects in an infoarea.
// ---------------------------------------------------------------------------
[[nodiscard]] Result<BwInfoareaExport, Error> BwExportInfoarea(
    IAdtSession& session,
    const BwExportOptions& options);

// ---------------------------------------------------------------------------
// BwExportQuery — export a single BW query (ELEM) and its connected graph.
// options.infoarea_name is ignored; name is the query technical name.
// ---------------------------------------------------------------------------
[[nodiscard]] Result<BwInfoareaExport, Error> BwExportQuery(
    IAdtSession& session,
    const std::string& name,
    const BwExportOptions& options);

// ---------------------------------------------------------------------------
// BwExportCube — export a single BW infoprovider (ADSO/CUBE/MPRO) and its
// connected graph. options.infoarea_name is ignored; name is the object name.
// ---------------------------------------------------------------------------
[[nodiscard]] Result<BwInfoareaExport, Error> BwExportCube(
    IAdtSession& session,
    const std::string& name,
    const BwExportOptions& options);

// ---------------------------------------------------------------------------
// Serializers
// ---------------------------------------------------------------------------
[[nodiscard]] std::string BwRenderExportCatalogJson(const BwInfoareaExport&);

[[nodiscard]] std::string BwRenderExportOpenMetadataJson(
    const BwInfoareaExport&,
    const std::string& service_name = "erpl_adt",
    const std::string& system_id = "");

struct BwMermaidOptions {
    bool iobj_edges = false;  // Show InfoObject nodes (dimensions, filters, variables)
};

[[nodiscard]] std::string BwRenderExportMermaid(const BwInfoareaExport&,
                                                const BwMermaidOptions& = {});

} // namespace erpl_adt

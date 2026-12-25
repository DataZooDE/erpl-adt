#pragma once

#include <erpl_adt/adt/bw_element_detail.hpp>
#include <erpl_adt/adt/bw_hcpr.hpp>
#include <erpl_adt/adt/bw_iobj.hpp>
#include <erpl_adt/adt/bw_lineage.hpp>
#include <erpl_adt/adt/bw_object.hpp>
#include <erpl_adt/adt/bw_query.hpp>
#include <erpl_adt/adt/bw_rsds.hpp>

#include <nlohmann/json.hpp>

#include <optional>
#include <string>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// How BW definitions are shown. The CLI, the MCP tools and the exports share
// these, so they name the same things the same way.
// ---------------------------------------------------------------------------
namespace erpl_adt {

using BwLines = std::vector<std::pair<std::string, std::string>>;

struct BwTextTable {
    std::vector<std::string> headers;
    std::vector<std::vector<std::string>> rows;
};

// Add what an element says about a field to `field`. Keys already there stay;
// empty values are left out.
void BwAddElementJson(const BwElementDetail& element, nlohmann::json& field);

// The complete definition of each element, name, key status and length included.
[[nodiscard]] nlohmann::json BwElementsToJson(const std::vector<BwElementDetail>& elements);

[[nodiscard]] nlohmann::json BwHierarchiesToJson(const BwHierarchyProperties& hierarchies);
[[nodiscard]] nlohmann::json BwRestrictionsToJson(
    const std::vector<BwQueryRestriction>& restrictions);
[[nodiscard]] nlohmann::json BwStockCoverageToJson(const BwStockCoverage& stock);

[[nodiscard]] nlohmann::json BwExceptionAggregationToJson(
    const BwExceptionAggregation& aggregation);

// Add the structured behaviour of a query component to `j`: media type, the
// component's own definition, local members and key figure subcomponents.
void BwAddQueryJson(const BwQueryComponentDetail& detail, nlohmann::json& j);
[[nodiscard]] BwLines BwQueryLines(const BwQueryComponentDetail& detail);
// The whole component: header fields, references and what BwAddQueryJson adds.
[[nodiscard]] nlohmann::json BwQueryComponentToJson(const BwQueryComponentDetail& detail);

[[nodiscard]] nlohmann::json BwInfoObjectToJson(const BwInfoObjectDetail& detail);
[[nodiscard]] BwLines BwInfoObjectLines(const BwInfoObjectDetail& detail);

[[nodiscard]] nlohmann::json BwAdsoDetailToJson(const BwAdsoDetail& detail);
[[nodiscard]] BwTextTable BwAdsoFieldTable(const BwAdsoDetail& detail);
// Model type, settings, navigation attributes and compounding.
[[nodiscard]] BwLines BwAdsoLines(const BwAdsoDetail& detail);


[[nodiscard]] nlohmann::json BwHcprToJson(const BwHcprDetail& detail);
// Settings, nodes, inputs and join conditions.
[[nodiscard]] BwLines BwHcprLines(const BwHcprDetail& detail);
[[nodiscard]] BwTextTable BwHcprMappingTable(const BwHcprDetail& detail);
[[nodiscard]] BwTextTable BwHcprFieldTable(const BwHcprDetail& detail);

[[nodiscard]] nlohmann::json BwTransformationToJson(const BwTransformationDetail& detail);
// Flags, rules and routines (with their source, if it was read).
[[nodiscard]] BwLines BwTransformationLines(const BwTransformationDetail& detail);

[[nodiscard]] nlohmann::json BwDtpToJson(const BwDtpDetail& detail);
// Delta mode, settings, semantic groups and filter.
[[nodiscard]] BwLines BwDtpLines(const BwDtpDetail& detail);

[[nodiscard]] nlohmann::json BwRsdsToJson(const BwRsdsDetail& detail);
// Type, delta process, adapter and segments.
[[nodiscard]] BwLines BwRsdsLines(const BwRsdsDetail& detail);
[[nodiscard]] BwTextTable BwRsdsFieldTable(const BwRsdsDetail& detail);

// What the document of an object says beyond its generic metadata, for the
// types that have a reader: IOBJ, HCPR, TRFN, DTPA and RSDS.
struct BwStructuredDefinition {
    std::string key;    // JSON key: infoobject, hcpr, trfn, dtp, rsds; empty: none
    std::string title;  // heading of the text output
    nlohmann::json json;
    BwLines lines;
    // What was not understood or could not be read.
    std::vector<std::string> warnings;
    // For the tables of the text output.
    std::optional<BwHcprDetail> hcpr;
    std::optional<BwRsdsDetail> rsds;
};

struct BwStructuredOptions {
    std::string object_type;  // as asked for, any case; empty: the document's
    std::string source_system;
    bool routine_source = false;  // TRFN: fetch the ABAP of the routines
};

// The one reading of a document for `bw read` and `bw_read_object`. A document
// that cannot be parsed gives an empty key and a warning.
[[nodiscard]] BwStructuredDefinition BwReadStructuredDefinition(
    IAdtSession& session, const BwObjectMetadata& metadata, const BwStructuredOptions& options);

}  // namespace erpl_adt

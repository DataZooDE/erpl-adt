#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace erpl_adt {

struct BwLineageNode {
    std::string id;
    std::string type;
    std::string name;
    std::string role;
    std::string uri;
    std::string version;
    std::map<std::string, std::string> attributes;
};

struct BwLineageEdge {
    std::string id;
    std::string from;
    std::string to;
    std::string type;
    std::map<std::string, std::string> attributes;
};

struct BwLineageProvenance {
    std::string operation;
    std::string endpoint;
    std::string status;  // ok, skipped, partial
};

struct BwLineageGraph {
    std::string schema_version = "1.0";
    std::string root_type = "DTPA";
    std::string root_name;
    // A read of the transformation failed, or SAP cut the list of candidates:
    // the edges of it can be missing. Not set if there simply is none.
    bool transformation_read_failed = false;
    // As above, because SAP does not let the BW tables of one be read: asking
    // again does not help.
    bool transformation_refused = false;
    std::vector<BwLineageNode> nodes;
    std::vector<BwLineageEdge> edges;
    std::vector<BwLineageProvenance> provenance;
    std::vector<std::string> warnings;
    // The last so many warnings concern only what uses the target (XREF). They
    // say nothing about where its data comes from.
    size_t downstream_warnings = 0;
};

// The warnings that make the way from the source to the target incomplete.
[[nodiscard]] std::vector<std::string> UpstreamGaps(const BwLineageGraph& graph);

struct BwLineageGraphOptions {
    std::string dtp_name;
    std::string version = "a";
    std::optional<std::string> trfn_name;
    bool include_xref = true;
    int max_xref = 100;
};

[[nodiscard]] Result<BwLineageGraph, Error> BwBuildLineageGraph(
    IAdtSession& session,
    const BwLineageGraphOptions& options);

}  // namespace erpl_adt


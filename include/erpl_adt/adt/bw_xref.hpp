#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <optional>
#include <string>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// BwXrefEntry — a single cross-reference from a BW object.
// ---------------------------------------------------------------------------
struct BwXrefEntry {
    std::string name;
    std::string type;
    std::string subtype;             // ELEM: REP, CKF, RKF, VAR, ...
    std::string version;
    std::string status;
    std::string description;
    std::string uri;
    std::string association_type;    // "001", "003", etc.
    std::string association_label;   // "Used by", "Requires"
};

// ---------------------------------------------------------------------------
// BwGetXrefs — get cross-references for a BW object.
//
// Endpoint: GET /sap/bw/modeling/repo/is/xref?objectType=...&objectName=...
// Accept:   application/atom+xml
//
// XML response is parsed directly with tinyxml2.
// ---------------------------------------------------------------------------

struct BwXrefOptions {
    std::optional<std::string> endpoint_override;      // Full endpoint URL override
    std::string object_type;                            // Required
    std::string object_name;                            // Required
    std::optional<std::string> object_version;          // "A", "M"
    std::optional<std::string> association;              // Filter by association code
    std::optional<std::string> associated_object_type;  // Filter by related type
    int max_results = 0;                                // 0 = no limit
};

struct BwXrefResponse {
    std::vector<BwXrefEntry> entries;
    bool feed_incomplete = false;  // there are more than max_results
};

[[nodiscard]] Result<BwXrefResponse, Error> BwGetXrefsDetailed(
    IAdtSession& session,
    const BwXrefOptions& options);

// The entries only.
[[nodiscard]] Result<std::vector<BwXrefEntry>, Error> BwGetXrefs(
    IAdtSession& session,
    const BwXrefOptions& options);

} // namespace erpl_adt

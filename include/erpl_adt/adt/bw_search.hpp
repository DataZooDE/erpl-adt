#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <optional>
#include <string>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// BwSearchResult — a single result from a BW object search.
// ---------------------------------------------------------------------------
struct BwSearchResult {
    std::string name;
    std::string type;           // e.g. "ADSO", "IOBJ"
    std::string subtype;
    std::string description;
    std::string version;        // "A" (active), "M" (modified), "N" (new)
    std::string status;         // "active", "inactive", "off"
    std::string technical_name;
    std::string uri;            // e.g. "/sap/bw/modeling/adso/ZADSO001/a"
    std::string last_changed;
};

struct BwSearchResponse {
    std::vector<BwSearchResult> results;
    bool feed_incomplete = false;  // the search stopped at max_results
};

// ---------------------------------------------------------------------------
// BwSearchObjects — search the BW repository for modeling objects.
//
// Endpoint: GET /sap/bw/modeling/is/bwsearch?searchTerm=...
// Accept:   application/atom+xml
//
// XML response is parsed directly with tinyxml2.
// ---------------------------------------------------------------------------

struct BwSearchOptions {
    std::optional<std::string> endpoint_override;      // Full endpoint URL override
    std::string query;                               // Required: search term
    int max_results = 100;                           // Maximum results
    std::optional<std::string> object_type;          // e.g. "ADSO", "IOBJ"
    std::optional<std::string> object_sub_type;      // e.g. "REP", "SOB", "RKF"
    std::optional<std::string> object_status;        // "active", "inactive", "off", "productive"
    std::optional<std::string> object_version;       // "A", "M", "N"
    std::optional<std::string> changed_by;           // Last changed by user
    std::optional<std::string> changed_on_from;      // Changed on or after date
    std::optional<std::string> changed_on_to;        // Changed on or before date
    std::optional<std::string> created_by;           // Created by user
    std::optional<std::string> created_on_from;      // Created on or after date
    std::optional<std::string> created_on_to;        // Created on or before date
    std::optional<std::string> depends_on_name;      // HANA objects only, else ignored
    std::optional<std::string> depends_on_type;      // "HAOB"
    // Filter by infoarea. Measured on S/4 2025: the backend ignores it. Use it
    // only if the discovery template lists infoArea; otherwise BwGetXrefs on
    // the AREA lists what is assigned to it.
    std::optional<std::string> info_area;
    bool search_in_description = false;              // Also search descriptions
    bool search_in_name = true;                      // Search in names (default)
};

// ---------------------------------------------------------------------------
// BwPrepareSearchFilters — bring user input into the form the backend reads.
//
// CL_RSO_RES_IS_BWSEARCH does not complain about values it cannot use, it
// answers with no objects or with all of them:
//  - a status is "active", "inactive", "off" or "productive" (ACT, INA, OFF and
//    PRD are accepted here),
//  - dates are timestamps (2020-01-31T00:00:00Z; 2020-01-31 and 20200131 are
//    accepted here), and a lower limit needs an upper one,
//  - dependsOn works for HANA objects (type HAOB) only.
// Returns an error for a filter that would be ignored. Call it before building
// a request from the options of a user.
// ---------------------------------------------------------------------------
[[nodiscard]] Result<void, Error> BwPrepareSearchFilters(BwSearchOptions& options);

[[nodiscard]] Result<std::vector<BwSearchResult>, Error> BwSearchObjects(
    IAdtSession& session,
    const BwSearchOptions& options);

[[nodiscard]] Result<BwSearchResponse, Error> BwSearchObjectsDetailed(
    IAdtSession& session,
    const BwSearchOptions& options);

} // namespace erpl_adt

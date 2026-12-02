#pragma once

#include <erpl_adt/adt/ddic.hpp>

#include <string>
#include <vector>

namespace erpl_adt {

// One answer of the repository tree (POST /sap/bc/adt/repository/nodestructure).
struct NodeStructure {
    std::vector<PackageEntry> entries;
    // Nodes SAP could not render ("Error loading node:"): objects may be missing.
    std::vector<std::string> unrendered;
    // SAP sends no body for an existing parent without children AND for a
    // parent that does not exist.
    bool no_answer = false;
};

// `parent_type` is e.g. DEVC/K or FUGR/F. Implemented in ddic.cpp.
[[nodiscard]] Result<NodeStructure, Error> ReadNodeStructure(
    IAdtSession& session, const std::string& operation, const std::string& parent_type,
    const std::string& parent_name);

}  // namespace erpl_adt

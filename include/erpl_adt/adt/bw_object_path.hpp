#pragma once

#include <string>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// BwObjectPath — /sap/bw/modeling/{type}/{name}[/{source_system}][/{version}]
//
// The place that builds this path (bw_rsds.cpp keeps the upper case name of a
// DataSource, which could not be measured). Measured: the type segment must be
// lower case, names match in any case, and the slashes of a namespaced name
// must be encoded: "/adso//bic/azfoo/a" answers 404 "No suitable resource
// found" and makes an activation dump, "/adso/%2Fbic%2Fazfoo/a" works in both.
// Only DataSources (RSDS) have a source system.
// ---------------------------------------------------------------------------
[[nodiscard]] std::string BwObjectPath(const std::string& type,
                                       const std::string& name,
                                       const std::string& version = "",
                                       const std::string& source_system = "");

} // namespace erpl_adt

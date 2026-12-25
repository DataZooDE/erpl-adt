#pragma once

#include <erpl_adt/adt/catalog_model.hpp>

#include <nlohmann/json.hpp>

#include <vector>

namespace erpl_adt {

// The "bw" block of an entity: its bw_* rows grouped by table without the
// prefix. Tables with one row per object (infoobject, adso_settings,
// hcpr_settings, trfn_settings, dtp_settings, rsds_settings, raw) are objects, the others
// arrays. bw_unknown_parts gives "schema_complete": false and "unknown_parts". Empty rows
// give an empty object.
[[nodiscard]] nlohmann::json CatalogBwToJson(const std::vector<CatalogBwRow>& rows);

}  // namespace erpl_adt

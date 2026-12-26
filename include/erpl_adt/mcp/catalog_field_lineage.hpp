#pragma once

#include <erpl_adt/storage/i_catalog_store.hpp>

#include <nlohmann/json.hpp>

#include <string>

namespace erpl_adt {

inline constexpr int kDefaultFieldLineageDepth = 10;

// The way of one field upstream, from the catalog alone: hop by hop over the
// data flow edges that carry a field mapping (a query reading its provider, a
// CompositeProvider's part providers, a transformation's rules), as far as the
// mappings go (catalog_field_lineage, `catalog lineage --field`).
//
// {id, field, hops: [{hop, id, object_type, technical_name, field,
//   via: {edge_id, kind, mapping}}], complete, note?}
// `via` says how the field came into this hop from the next one; the last hop
// has none. `complete` is false when max_depth stopped the walk.
[[nodiscard]] Result<nlohmann::json, Error> CatalogFieldLineageJson(
    ICatalogStore& store, const EntityId& start, const std::string& field,
    int max_depth = kDefaultFieldLineageDepth);

}  // namespace erpl_adt

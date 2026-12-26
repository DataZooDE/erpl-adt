#pragma once

#include <erpl_adt/mcp/diagram_renderer.hpp>
#include <erpl_adt/storage/i_catalog_store.hpp>

#include <nlohmann/json.hpp>

#include <optional>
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

// The lines of a field's way: thick where the value is changed on the step
// (a formula, routine, constant, lookup), thin where it is passed on.
inline constexpr double kFieldLineThin = 1.5;
inline constexpr double kFieldLineThick = 4.0;
// At most this many steps downstream: a field can feed many others.
inline constexpr std::size_t kMaxFieldDownstreamSteps = 60;

// One field's way as a picture (catalog_field_lineage_diagram): a box per
// object and field, in the lanes of the lineage diagram, an arrow per step
// labelled with its rule: up every field the mappings take this one from,
// down every field they take it to.
//
// {id, field, renderer, svg, reason?, nodes: [{id, entity_id, field,
//  technical_name, object_type, subtype?, display_name, object_label, lane,
//  depth}], edges: [{from_id, to_id, kind, edge_id, label, rule, changes,
//  rule_type?, formula?, constant?}], constants?: [{to_id, constant, edge_id,
//  rule_type}], hops, complete, truncated, note?}
// Both ways are walked breadth first, so a field with two rules shows both
// sources; `hops` is the one way catalog_field_lineage names.
// A node id is "<entity id>#<field>". Empty when the start is not in the
// catalog.
[[nodiscard]] Result<std::optional<nlohmann::json>, Error> CatalogFieldLineageDiagramJson(
    ICatalogStore& store, IDiagramRenderer& renderer, const EntityId& start,
    const std::string& field, LineageDirection direction,
    int max_depth = kDefaultFieldLineageDepth, DiagramVariant variant = DiagramVariant::Light);

}  // namespace erpl_adt

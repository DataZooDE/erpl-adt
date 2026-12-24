#pragma once

#include <erpl_adt/mcp/diagram_renderer.hpp>
#include <erpl_adt/mcp/tool_registry.hpp>
#include <erpl_adt/storage/i_catalog_store.hpp>

#include <nlohmann/json.hpp>

#include <memory>
#include <optional>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// RegisterCatalogStoreTools — the fast, read-only `catalog_*` MCP tool
// group (BRD.md FR-MCP-1): every handler reads the already-open `store`
// directly (opened once at MCP server startup, NFR-1) — zero ADT/SAP calls
// in the hot path, unlike catalog_build/catalog_export (mcp_tool_handlers.cpp)
// which do call ADT. Registered separately from RegisterAdtTools because
// this group has no IAdtSession dependency at all.
// ---------------------------------------------------------------------------
// `renderer` draws catalog_lineage_diagram; anofox from the environment when
// null.
void RegisterCatalogStoreTools(ToolRegistry& registry, std::shared_ptr<ICatalogStore> store,
                               std::shared_ptr<IDiagramRenderer> renderer = nullptr);

inline constexpr int kMaxDiagramDepth = 8;

[[nodiscard]] std::optional<LineageDirection> ParseLineageDirection(const std::string& text);
[[nodiscard]] std::optional<DiagramVariant> ParseDiagramVariant(const std::string& text);

// What catalog_lineage_diagram and `catalog lineage` return: {svg, renderer,
// reason, nodes, edges, truncated}. Empty when there is no such entity.
// max_depth is clamped to 1..kMaxDiagramDepth.
[[nodiscard]] Result<std::optional<nlohmann::json>, Error> CatalogLineageDiagramJson(
    ICatalogStore& store, IDiagramRenderer& renderer, const EntityId& id,
    LineageDirection direction, int max_depth, DiagramVariant variant);

// One cached entity with its fields and, for BW, its "bw" block — what
// catalog_get and `catalog get` return. Empty when there is no such entity.
[[nodiscard]] Result<std::optional<nlohmann::json>, Error> CatalogGetJson(ICatalogStore& store,
                                                                          const EntityId& id);

} // namespace erpl_adt

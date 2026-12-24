#pragma once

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
void RegisterCatalogStoreTools(ToolRegistry& registry, std::shared_ptr<ICatalogStore> store);

// One cached entity with its fields and, for BW, its "bw" block — what
// catalog_get and `catalog get` return. Empty when there is no such entity.
[[nodiscard]] Result<std::optional<nlohmann::json>, Error> CatalogGetJson(ICatalogStore& store,
                                                                          const EntityId& id);

} // namespace erpl_adt

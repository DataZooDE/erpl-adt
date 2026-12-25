#pragma once

#include <erpl_adt/core/result.hpp>
#include <erpl_adt/storage/i_catalog_store.hpp>

#include <cstddef>
#include <map>
#include <optional>
#include <string>

namespace erpl_adt {

// What `catalog export` and the catalog_export tool write out: the catalog as
// stored, curation included, never a new read of SAP.
struct CatalogStoreExportOptions {
    std::string format = "json";          // json | csv | openmetadata | mermaid
    std::optional<std::string> infoarea;  // at most one of the two scopes
    std::optional<std::string> package;
    bool include_curation = true;
    std::optional<std::string> system_sid;  // only the objects of this SAP system
    std::size_t offset = 0;            // entities to skip, in id order
    std::optional<std::size_t> limit;  // entities to write; unset: all
};

struct CatalogStoreExport {
    std::string text;
    std::string filename;  // a suggestion, without a directory
    std::string mime_type;
    std::size_t entity_count = 0;    // in `text`
    std::size_t total_entities = 0;  // in the scope
    std::string first_id{};          // of this page; empty when it has none
    // Of a scoped export, over the whole scope: scope_reason -> entities.
    std::map<std::string, std::size_t> scope_counts{};
};

[[nodiscard]] Result<CatalogStoreExport, Error> ExportCatalogStore(
    ICatalogStore& store, const CatalogStoreExportOptions& options);

} // namespace erpl_adt

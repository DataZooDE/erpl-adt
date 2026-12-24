#pragma once

#include <erpl_adt/core/result.hpp>
#include <erpl_adt/storage/i_catalog_store.hpp>

#include <cstddef>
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
};

struct CatalogStoreExport {
    std::string text;
    std::string filename;  // a suggestion, without a directory
    std::string mime_type;
    std::size_t entity_count = 0;
};

[[nodiscard]] Result<CatalogStoreExport, Error> ExportCatalogStore(
    ICatalogStore& store, const CatalogStoreExportOptions& options);

} // namespace erpl_adt

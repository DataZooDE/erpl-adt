#pragma once

#include <erpl_adt/adt/catalog_model.hpp>

#include <string>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// CatalogContentHash — says whether writing an entity would change what the
// store holds about it. `fields` are the fields of this entity only.
//
// Covers what is read from SAP: the entity, its fields and its bw_* rows. Not
// covered: extracted_at, the biz_* curation (made in the catalog, and kept by
// an upsert), how the reading went (detail and the *_unknown markers) and
// bw_raw (the same XML is in raw_json). The order of fields, rows and JSON keys
// does not matter. Edges are not covered: they are compared one by one, as they
// can belong to an object that this run did not read.
//
// The form is "h1:<entity and fields>:<bw rows>". An entity without BW detail
// says nothing about the stored rows, so its second part is that of
// `stored_hash` (empty: none).
// ---------------------------------------------------------------------------
[[nodiscard]] std::string CatalogContentHash(const CatalogEntity& entity,
                                             const std::vector<CatalogField>& fields,
                                             const std::string& stored_hash = "");

// The ABAP source of routines is fetched on request only. A routine that `detail`
// names without its source, and that `stored` has with it, keeps it: it is what
// the store would hold after writing `detail`.
void KeepStoredRoutineSource(CatalogBwDetail& detail, const std::vector<CatalogBwRow>& stored);

// True if KeepStoredRoutineSource has something to look for.
[[nodiscard]] bool LacksRoutineSource(const CatalogBwDetail& detail);

} // namespace erpl_adt

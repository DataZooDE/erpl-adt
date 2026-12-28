#pragma once

#include <erpl_adt/adt/bw_export.hpp>
#include <erpl_adt/adt/catalog_model.hpp>

#include <map>
#include <string>
#include <vector>

// What a BW definition says, as generic catalog fields, edges and bw_* rows.
namespace erpl_adt::catalog_bw {

struct Context {
    const std::string& system_sid;
    const BwInfoareaExport& exported;
    const std::map<std::string, std::string>& name_to_type;  // objects of the export
    bool include_raw_source = false;
    std::string extracted_at;
    // Into `exported`, by AddIndexes.
    std::map<std::string, const BwInfoObjectDetail*> infoobjects = {};
    std::map<std::string, std::vector<const BwExportedObject*>> objects = {};  // "TYPE NAME"
};

void AddIndexes(Context& context);

// Adds the fields of `obj` to the feed, its edges (owned by DefinitionOwnerId) and the
// entities they point at, and sets the entity's detail rows.
void MapObject(const Context& context, const BwExportedObject& obj, CatalogEntity& entity,
               CatalogFeed& feed);

// An InfoObject that was read because other objects refer to it.
void MapReferencedInfoObject(const Context& context, const BwInfoObjectDetail& iobj,
                             CatalogEntity& entity, CatalogFeed& feed);

}  // namespace erpl_adt::catalog_bw

#pragma once

#include <erpl_adt/storage/i_catalog_store.hpp>

#include <nlohmann/json.hpp>

#include <optional>
#include <string>

namespace erpl_adt {

// How one entry of a field mapping carries its value from the source field to
// the target field.
struct FieldRule {
    // The BW rule kind where the entry names one (direct, time, formula,
    // constant, routine, read, conversion, initial, noupdate, hierarchy), else
    // "copied" (the same name) or "renamed".
    std::string kind;
    // The value is changed on this step: a formula, routine, constant, lookup,
    // conversion; not where it is passed on as it is.
    bool changes = false;
};

[[nodiscard]] FieldRule FieldRuleOf(const nlohmann::json& entry);

// The short text of a rule on an arrow: a sign and a word, "= direct",
// "ƒ formula", "1 constant", "N renamed", "routine".
[[nodiscard]] std::string FieldRuleLabel(const FieldRule& rule);

// What to call a transformation whose name is a generated id and that has no
// description: "<source> -> <target>" (with an arrow) from its settings; empty otherwise.
[[nodiscard]] std::string TransformationEnds(ICatalogStore& store, const CatalogEntity& entity);

// What one arrow of the lineage diagram stands for (catalog_lineage_edge):
// every data flow edge from `from` to `to`, the target fields with their source
// fields and the rule behind each (rule type, formula, constant, lookup,
// routine code where the catalog has it), and for a DTP at either end its
// settings and the transformations that map its fields.
//
// {from: {id, technical_name, object_type, display_name}, to: {...}, kinds,
//  label, fields: [{to_field, from_fields, kind, changes, rule_type?, rule?,
//  formula?, constant?, lookup?: {object, type}, routine?: {class, method,
//  kind, code?, extracted?}, steps?, role?}], transformation?: {...},
//  routines?: [...], dtp?: {...}, transformations?: [...], note?}
// Empty when either end is not in the catalog.
[[nodiscard]] Result<std::optional<nlohmann::json>, Error> CatalogLineageEdgeJson(
    ICatalogStore& store, const EntityId& from, const EntityId& to);

}  // namespace erpl_adt

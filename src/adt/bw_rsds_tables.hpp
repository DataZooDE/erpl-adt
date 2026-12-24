#pragma once

#include <erpl_adt/adt/bw_rsds.hpp>

// The attributes of a DataSource's adapter and of its field mappings, once, for
// the parser and the JSON: the XML name, the JSON key and the member.
namespace erpl_adt::bw_rsds {

template <typename Owner, typename Value>
struct Attribute {
    const char* xml;
    const char* key;
    Value Owner::* member;
};

constexpr Attribute<BwRsdsAdapter, std::string> kAdapterTexts[] = {
    {"name", "name", &BwRsdsAdapter::name},
    {"category", "category", &BwRsdsAdapter::category},
    {"externalObject", "external_object", &BwRsdsAdapter::external_object},
    {"fixddic", "fixddic", &BwRsdsAdapter::fixddic},
    {"fixobjnm", "fixobjnm", &BwRsdsAdapter::fixobjnm},
    {"profile", "profile", &BwRsdsAdapter::profile},
    {"contextDescription", "context_description", &BwRsdsAdapter::context_description},
    {"displayName", "display_name", &BwRsdsAdapter::display_name},
    {"semantics", "semantics", &BwRsdsAdapter::semantics},
    {"applicationComponent", "application_component", &BwRsdsAdapter::application_component},
    {"delta", "delta", &BwRsdsAdapter::delta},
    {"contentVersion", "content_version", &BwRsdsAdapter::content_version},
    {"realtime", "realtime", &BwRsdsAdapter::realtime},
    {"pathSuffix", "path_suffix", &BwRsdsAdapter::path_suffix},
    {"entityType", "entity_type", &BwRsdsAdapter::entity_type},
    {"hanaType", "hana_type", &BwRsdsAdapter::hana_type},
    {"schema", "schema", &BwRsdsAdapter::schema},
    {"database", "database", &BwRsdsAdapter::database},
    {"remoteSource", "remote_source", &BwRsdsAdapter::remote_source},
    {"sdiAdapter", "sdi_adapter", &BwRsdsAdapter::sdi_adapter},
    {"insertSet", "insert_set", &BwRsdsAdapter::insert_set},
    {"upsertSet", "upsert_set", &BwRsdsAdapter::upsert_set},
    {"filterCondition", "filter_condition", &BwRsdsAdapter::filter_condition},
    {"codepage", "codepage", &BwRsdsAdapter::codepage},
};

constexpr Attribute<BwRsdsAdapter, std::optional<bool>> kAdapterFlags[] = {
    {"currentlyUsed", "currently_used", &BwRsdsAdapter::currently_used},
    {"insertPossible", "insert_possible", &BwRsdsAdapter::insert_possible},
    {"upsertPossible", "upsert_possible", &BwRsdsAdapter::upsert_possible},
    {"filterPossible", "filter_possible", &BwRsdsAdapter::filter_possible},
};

constexpr Attribute<BwRsdsFieldMapping, std::string> kFieldMappingTexts[] = {
    {"datasourceField", "datasource_field", &BwRsdsFieldMapping::datasource_field},
    {"externalField", "external_field", &BwRsdsFieldMapping::external_field},
    {"description", "description", &BwRsdsFieldMapping::description},
    {"reference", "reference", &BwRsdsFieldMapping::reference},
};

constexpr Attribute<BwRsdsFieldMapping, std::optional<int>> kFieldMappingInts[] = {
    {"length", "length", &BwRsdsFieldMapping::length},
    {"decimals", "decimals", &BwRsdsFieldMapping::decimals},
    {"scale", "scale", &BwRsdsFieldMapping::scale},
};

constexpr Attribute<BwRsdsFieldMapping, std::optional<bool>> kFieldMappingFlags[] = {
    {"selectionMandatory", "selection_mandatory", &BwRsdsFieldMapping::selection_mandatory},
    {"selectionOnly", "selection_only", &BwRsdsFieldMapping::selection_only},
    {"selectionNonDefault", "selection_non_default", &BwRsdsFieldMapping::selection_non_default},
    {"selectionEqual", "selection_equal", &BwRsdsFieldMapping::selection_equal},
    {"selectionBetween", "selection_between", &BwRsdsFieldMapping::selection_between},
    {"selectionPattern", "selection_pattern", &BwRsdsFieldMapping::selection_pattern},
    {"transfer", "transfer", &BwRsdsFieldMapping::transfer},
    {"transferNonDefault", "transfer_non_default", &BwRsdsFieldMapping::transfer_non_default},
    {"deltaField", "delta_field", &BwRsdsFieldMapping::delta_field},
    {"partitioning", "partitioning", &BwRsdsFieldMapping::partitioning},
    {"keyfigure", "keyfigure", &BwRsdsFieldMapping::keyfigure},
    {"partitioningPossible", "partitioning_possible", &BwRsdsFieldMapping::partitioning_possible},
    {"keyfigurePossible", "keyfigure_possible", &BwRsdsFieldMapping::keyfigure_possible},
    {"nullable", "nullable", &BwRsdsFieldMapping::nullable},
    {"keyfield", "keyfield", &BwRsdsFieldMapping::keyfield},
};

}  // namespace erpl_adt::bw_rsds

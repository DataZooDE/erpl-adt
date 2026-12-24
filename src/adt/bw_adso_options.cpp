#include "bw_adso_options.hpp"

#include "bw_typed.hpp"

namespace erpl_adt::bw_adso {

namespace {

using Element = tinyxml2::XMLElement;
using atom_parser::FirstChildByLocalName;
using bw_typed::Children;
using bw_typed::Field;
using nlohmann::json;

using P = BwAdsoProperties;
const Field<P> kProperties[] = {
    {"@name", "document_name", &P::document_name},
    {"@version", "version",
     &P::version},
    {"@coldConnectionName", "cold_connection_name",
     &P::cold_connection_name},
    {"@dapOrigin", "dap_origin",
     &P::dap_origin},
    {"@dynamicPartitionGranularity", "dynamic_partition_granularity",
     &P::dynamic_partition_granularity},
    {"@mergeMode", "merge_mode",
     &P::merge_mode},
    {"@ncumtim", "ncum_time",
     &P::ncum_time},
    {"@temperatureSchema", "temperature_schema",
     &P::temperature_schema},
    {"@type", "type",
     &P::type},
    {"@uomObject", "uom_object",
     &P::uom_object},
    {"@schemaVersion", "schema_version",
     &P::schema_version},
    {"@nameQualifier", "name_qualifier",
     &P::name_qualifier},
    {"@objectType", "object_type",
     &P::object_type},
    {"@dataCategory", "data_category",
     &P::data_category},
    {"@deploymentSchemaName", "deployment_schema_name",
     &P::deployment_schema_name},
    {"@physicalSchemaName", "physical_schema_name",
     &P::physical_schema_name},
    {"@fieldNamePrefix", "field_name_prefix",
     &P::field_name_prefix},
    {"@planningEnabled", "planning_enabled",
     &P::planning_enabled},
    {"@setableRuntimeProperties", "setable_runtime_properties",
     &P::setable_runtime_properties},
    {"@virtualNavigationAttributes", "virtual_navigation_attributes",
     &P::virtual_navigation_attributes},
    {"@withColumnView", "with_column_view",
     &P::with_column_view},
    {"@withHanaModel", "with_hana_model",
     &P::with_hana_model},
    {"@activateData", "activate_data",
     &P::activate_data},
    {"@autorefresh", "autorefresh",
     &P::autorefresh},
    {"@checkDeltaConsistency", "check_delta_consistency",
     &P::check_delta_consistency},
    {"@compatibilityViews", "compatibility_views",
     &P::compatibility_views},
    {"@conversionNecessary", "conversion_necessary",
     &P::conversion_necessary},
    {"@cubeDeltaOnly", "cube_delta_only",
     &P::cube_delta_only},
    {"@directUpdate", "direct_update",
     &P::direct_update},
    {"@dynamicPartitions", "dynamic_partitions",
     &P::dynamic_partitions},
    {"@dynamicTieringPerPartition", "dynamic_tiering_per_partition",
     &P::dynamic_tiering_per_partition},
    {"@exceptionalUpdate", "exceptional_update",
     &P::exceptional_update},
    {"@extendedAqTable", "extended_aq_table",
     &P::extended_aq_table},
    {"@forceNoConcat", "force_no_concat",
     &P::force_no_concat},
    {"@invertedIndividuals", "inverted_individuals",
     &P::inverted_individuals},
    {"@isNcum", "is_ncum",
     &P::is_ncum},
    {"@isReportingObject", "is_reporting_object",
     &P::is_reporting_object},
    {"@logRalOutput", "log_ral_output",
     &P::log_ral_output},
    {"@noAqDeletion", "no_aq_deletion",
     &P::no_aq_deletion},
    {"@oDataGen", "odata_gen",
     &P::odata_gen},
    {"@planningMode", "planning_mode",
     &P::planning_mode},
    {"@pushMode", "push_mode",
     &P::push_mode},
    {"@snapShotScenario", "snap_shot_scenario",
     &P::snap_shot_scenario},
    {"@uniqueDataRecords", "unique_data_records",
     &P::unique_data_records},
    {"@writeChangelog", "write_changelog",
     &P::write_changelog},
    {"@readOnly", "read_only",
     &P::read_only},
    {"@expectedRowCount", "expected_row_count",
     &P::expected_row_count},
    {"@nextRemodelingVersion", "next_remodeling_version",
     &P::next_remodeling_version},
};

using Lt = BwLocalizedText;
const Field<Lt> kText[] = {
    {"@textType", "text_type", &Lt::text_type},
    {"@label", "label", &Lt::label},
    {"@quickInfo", "quick_info", &Lt::quick_info},
};

std::optional<BwLocalizedText> Text(const Element* parent, const char* name,
                                    bw_typed::Extra& extra) {
    const auto* element = FirstChildByLocalName(parent, name);
    if (element == nullptr) return std::nullopt;
    BwLocalizedText text;
    bw_typed::Read(element, text, kText, extra, name);
    return text;
}

template <typename T, typename Fields>
json OneToJson(const T& block, const Fields& fields) {
    json j = json::object();
    bw_typed::Write(block, j, fields);
    return j;
}

// TABLES

}  // namespace

void ReadOptions(const Element* root, BwAdsoDetail& d) {
    auto& o = d.options;
    bw_typed::Read(root, o.properties, kProperties, d.extra, "");
    o.descriptions = Text(root, "descriptions", d.extra);
    o.end_user_texts = Text(root, "endUserTexts", d.extra);
    o.tlogo_properties = ReadBwTlogoProperties(root, d.extra);
    // READ
}

void AddOptionsJson(const BwAdsoDetail& d, json& j) {
    const auto& o = d.options;
    bw_typed::Write(o.properties, j, kProperties);
    if (o.descriptions) j["descriptions"] = OneToJson(*o.descriptions, kText);
    if (o.end_user_texts) j["end_user_texts"] = OneToJson(*o.end_user_texts, kText);
    if (o.tlogo_properties) {
        j["tlogo_properties"] = BwTlogoPropertiesToJson(*o.tlogo_properties);
    }
    // JSON
}

void AddOptionsLines(const BwAdsoDetail& d, BwLines& lines) {
    const auto& o = d.options;
    const auto add = [&lines](const char* label, const std::string& value) {
        if (!value.empty()) lines.emplace_back(label, value);
    };
    if (o.tlogo_properties) {
        add("InfoArea", o.tlogo_properties->info_area);
        add("Changed By", o.tlogo_properties->changed_by);
    }
    // LINES
}

}  // namespace erpl_adt::bw_adso

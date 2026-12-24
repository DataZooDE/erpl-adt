#pragma once

#include <erpl_adt/adt/bw_anonymization_rule.hpp>
#include <erpl_adt/adt/bw_element_detail.hpp>
#include <erpl_adt/adt/bw_tlogo_properties.hpp>

#include <optional>
#include <string>
#include <vector>

// The schema classes of a DataStore object document beyond its fields.
namespace erpl_adt {

// The flags and other attributes of <dataStore>.
struct BwAdsoProperties {
    std::string document_name;  // @name; the object is known by the requested one
    std::string version;
    std::string cold_connection_name;
    std::string dap_origin;
    std::string dynamic_partition_granularity;
    std::string merge_mode;
    std::string ncum_time;
    std::string temperature_schema;
    std::string type;
    std::string uom_object;
    std::string schema_version;
    std::string name_qualifier;
    std::string object_type;
    std::string data_category;
    std::string deployment_schema_name;
    std::string physical_schema_name;
    std::string field_name_prefix;
    std::optional<bool> planning_enabled;
    std::optional<bool> setable_runtime_properties;
    std::optional<bool> virtual_navigation_attributes;
    std::optional<bool> with_column_view;
    std::optional<bool> with_hana_model;
    std::optional<bool> activate_data;
    std::optional<bool> autorefresh;
    std::optional<bool> check_delta_consistency;
    std::optional<bool> compatibility_views;
    std::optional<bool> conversion_necessary;
    std::optional<bool> cube_delta_only;
    std::optional<bool> direct_update;
    std::optional<bool> dynamic_partitions;
    std::optional<bool> dynamic_tiering_per_partition;
    std::optional<bool> exceptional_update;
    std::optional<bool> extended_aq_table;
    std::optional<bool> force_no_concat;
    std::optional<bool> inverted_individuals;
    std::optional<bool> is_ncum;
    std::optional<bool> is_reporting_object;
    std::optional<bool> log_ral_output;
    std::optional<bool> no_aq_deletion;
    std::optional<bool> odata_gen;
    std::optional<bool> planning_mode;
    std::optional<bool> push_mode;
    std::optional<bool> snap_shot_scenario;
    std::optional<bool> unique_data_records;
    std::optional<bool> write_changelog;
    std::optional<bool> read_only;
    std::optional<int> expected_row_count;
    std::optional<int> next_remodeling_version;
};

// A database table SAP generated for the DataStore object.
struct BwAdsoTable {
    std::string table_name;
    std::string table_type;
    std::string ddic_status;
};

struct BwAdsoDimension {
    std::string name;
    std::optional<BwLocalizedText> descriptions;
    std::optional<BwLocalizedText> end_user_texts;
    std::vector<std::string> child;
};

struct BwAdsoDataStoreIndex {
    std::string table_type;
};

struct BwAdsoIndex {
    std::string name;
    std::string order;
    std::string unique;
    std::string table_type;
    std::vector<std::string> element;
};

struct BwAdsoPartition {
    std::string field;
    std::string range_low;
    std::string range_high;
    std::string int_low_value;
    std::string int_high_value;
    std::string temperature;
    std::optional<int> partition_number;
};

struct BwAdsoSemanticGroup {
    std::string group_name;
    std::string group_field;
};

struct BwAdsoSemanticGroupRef {
    std::string name;
};

struct BwAdsoTemplate {
    std::string object_name;
    std::string tlogo;
};

struct BwAdsoElementInitialization {
    std::string element_name;
    std::string source_element;
    std::string mode;
    std::string value;
    std::string int_value;
    std::string json;
    std::optional<bool> element_is_info_object;
    std::optional<bool> src_element_is_info_object;
    std::optional<int> remodeling_version;
};

struct BwAdsoChaConst {
    std::string field;
    std::string options;
    std::string range_low;
    std::string range_high;
    std::string int_low_value;
    std::string int_high_value;
};

struct BwAdsoPushUri {
    std::string uri;
    std::string description;
    std::string method;
    std::string relation;
};

struct BwAdsoOptions {
    BwAdsoProperties properties;
    std::optional<BwLocalizedText> descriptions;
    std::optional<BwLocalizedText> end_user_texts;
    std::optional<BwTlogoProperties> tlogo_properties;
    std::vector<BwAdsoTable> tables;
    std::vector<BwAdsoDimension> dimension;
    std::vector<BwAdsoDataStoreIndex> data_store_index;
    std::vector<BwAdsoIndex> index;
    std::vector<BwAdsoPartition> partitioning_criteria;
    std::vector<std::string> validity_elements;
    std::vector<std::string> hash_elements;
    std::vector<BwAdsoSemanticGroup> semantic_group;
    std::vector<BwAdsoSemanticGroupRef> referenced_semantic_group;
    std::optional<BwAdsoTemplate> template_object;  // <template>
    std::vector<BwAdsoElementInitialization> element_initialization;
    std::vector<BwAdsoChaConst> cha_const;
    std::vector<BwAdsoPushUri> push_uri;
    std::vector<BwAnonymizationRule> anonymization_rule;
};

}  // namespace erpl_adt

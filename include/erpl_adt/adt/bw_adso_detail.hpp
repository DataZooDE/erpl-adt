#pragma once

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

struct BwAdsoOptions {
    BwAdsoProperties properties;
    std::optional<BwLocalizedText> descriptions;
    std::optional<BwLocalizedText> end_user_texts;
    std::optional<BwTlogoProperties> tlogo_properties;
};

}  // namespace erpl_adt

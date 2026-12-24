#pragma once

#include <erpl_adt/adt/bw_anonymization_rule.hpp>
#include <erpl_adt/adt/bw_tlogo_properties.hpp>

#include <optional>
#include <string>
#include <vector>

// The schema classes of an InfoObject document beyond what bw_iobj.hpp reads
// into its own members.
namespace erpl_adt {

// A reference to an InfoObject, in every shape the schema has: a plain
// InfoObjectReference, or one of its subclasses (an attribute, a compound or
// navigation parent, ...), named by `kind`.
struct BwIobjRef {
    std::string kind;  // the xsi:type
    std::string name;
    std::string description;
    std::string short_description;
    std::string info_object_type;
    std::string ref;
    std::string type;
    std::string data_type;
    std::string mime_type;
    std::string inventory_type;
    std::string constant;
    std::string derived_path;
    std::string navigation_attribute_name;
    std::string navigation_attribute_description;
    std::string navigation_attribute_short_description;
    std::optional<int> length;
    std::optional<int> f4_help_order;
    std::optional<bool> authorization_relevant;
    std::optional<bool> calculation_scenario_navigation_attribute;
    std::optional<bool> display_in_query;
    std::optional<bool> has_attributes;
    std::optional<bool> has_navigation_attributes;
    std::optional<bool> part_of_index;
    std::optional<bool> short_description_set;
    std::optional<bool> sid_key_figure;
    std::optional<bool> time_dependent;
    std::optional<bool> use_text_of_original_characteristic;
    std::vector<BwIobjRef> compound_parent;
    std::vector<BwIobjRef> navigation_parent;
    std::vector<BwIobjRef> referenced_characteristic;
};

// Attributes and simple children of <infoObject> that have no member elsewhere.
struct BwIobjRootOptions {
    std::string document_name;  // @name; the object is known by the requested one
    std::string version;
    std::string application_component;
    std::string authorization_field;
    std::string enhanced_master_data_update;
    std::string fixed_unit_of_measure;
    std::string system_alias_for_obn;
    std::string transfer_routine_class_name_m;
    std::string transfer_routine_code_id;
    std::string object_specific_data_type;
    std::string keyfigure_semantic;
    std::string unit_type;
    std::string mime_type;
    std::string uuid;
    std::string meta_object;
    std::string sid_conversion_type;
    std::string technical_info_object;
    std::string constant;
    std::optional<bool> attribute_only;
    std::optional<bool> read_access_logging_enabled;
    std::optional<bool> short_description_set;
    std::optional<bool> data_privacy_personal_data;
    std::optional<bool> export_data_source;
    std::optional<bool> include_initial_value_in_sorting_sequence;
    std::optional<bool> info_provider;
    std::optional<bool> info_source_with_direct_update;
    std::optional<bool> inputable;
    std::optional<bool> master_data_maintenance_with_authority_check;
    std::optional<bool> odata_gen;
    std::optional<bool> push_iobj;
    std::optional<bool> ral_output_logging_enabled;
    std::optional<bool> real_time_data_acquisition_process_permitted;
    std::optional<bool> with_lower_case_letters;
    std::optional<bool> with_transfer_routine;
    std::optional<bool> authorization_relevant;
    std::optional<bool> document_property;
    std::optional<bool> high_cardinality;
};

struct BwRalDomainBusinessArea {
    std::string domain;
    std::string business_area;
};

// A DDIC object SAP generated for the object.
struct BwDdicRef {
    std::string name;
    std::string status;
    std::string uri;
};

// What <masterDataProperties> says besides being switched on.
struct BwIobjMasterDataOptions {
    std::optional<bool> with_xxl_attributes;
    std::optional<BwDdicRef> attribute_sid_table;
    std::optional<BwDdicRef> time_dependent_attribute_sid_table;
    std::optional<BwDdicRef> xxl_attribute_table;
    std::optional<BwDdicRef> master_data_view;
    std::optional<BwDdicRef> master_data_table;
    std::optional<BwDdicRef> time_dependent_master_data_table;
    std::optional<BwDdicRef> master_data_inbound_table;
    std::optional<BwDdicRef> master_data_outbound_table;
};

struct BwIobjTextOptions {
    std::optional<bool> inputable;
    std::optional<bool> long_text_xl;
    std::optional<BwDdicRef> text_table;
    std::optional<BwDdicRef> text_inbound_table;
    std::optional<BwDdicRef> text_outbound_table;
};

struct BwNameValue {
    std::string name;
    std::string value;
};

struct BwIobjHierarchyOptions {
    std::string bia_status;
    std::string hierarchy_class;
    std::string type;
    std::optional<bool> temporal_hierarchy_join;
    std::vector<BwIobjRef> hierarchy_characteristic;
    std::vector<BwNameValue> hierarchy_class_parameter;
    std::optional<BwDdicRef> hierarchy_table;
    std::optional<BwDdicRef> hierarchy_sid_table;
    std::optional<BwDdicRef> sid_hierarchy_structure_table;
    std::optional<BwDdicRef> hierarchy_interval_table;
};

// <masterDataAccess> besides its type and read class.
struct BwIobjAccessOptions {
    std::string sap_hana_view;
    std::string sap_hana_package;
    std::vector<BwNameValue> read_class_parameter;
};

struct BwIobjMasterDataRoutine {
    std::string href;
    std::string id;
    std::string program_name;
};

// <runtimeProperties>: how queries on the InfoObject as a provider run.
struct BwIobjRuntimeProperties {
    std::string cache_mode;
    std::string cache_usage_mode;
    std::string data_integrity;
    std::string delta_cache_class_name;
    std::string document_application_id;
    std::string force_db_push_down;
    std::string hana_optimizations;
    std::string info_provider_grouping;
    std::string materialize_intermediate_query_result_enum_field;
    std::string nls_usage;
    std::string optimization_mode;
    std::string profile;
    std::string properties_version;
    std::string read_mode;
    std::string statistic_details;
    std::optional<bool> calculate_with_high_precision;
    std::optional<bool> document_support;
    std::optional<bool> force_cache_usage;
    std::optional<bool> formula_calc_after_aggregation;
    std::optional<bool> generation_log;
    std::optional<bool> info_provider_support;
    std::optional<bool> materialize_intermediate_query_result;
    std::optional<bool> most_recent_master_data;
    std::optional<bool> no_parallel_processing;
    std::optional<bool> read_child_members;
    std::optional<bool> update_cache_by_delta_process;
    std::optional<bool> use_selection_of_structure_elements;
    std::optional<int> cache_delay;
    std::optional<int> olap_effort;
    std::optional<int> optimization_periods;
};

struct BwIobjQueryFilterValue {
    std::string during_query_execution;
    std::string for_query_definition;
    std::string for_query_execution;
};

struct BwIobjBexMap {
    std::string geographical_type;
    std::vector<BwIobjRef> geographical_attribute;
    std::optional<BwDdicRef> geo_table;
};

struct BwIobjHanaAttributeMapping {
    std::string type;
    std::string target_field;
    std::vector<BwIobjRef> source_field;
};

struct BwIobjEliminationEntry {
    std::optional<BwIobjRef> elimination_characteristic;
    std::optional<BwIobjRef> same_reference_characteristic;
};

struct BwIobjElimination {
    std::string elimination_mode;
    std::vector<BwIobjEliminationEntry> elimination_entry;
};

struct BwIobjProviderNavigation {
    std::string navigation_attribute_name;
    std::vector<BwIobjRef> characteristic;
    std::vector<BwIobjRef> attribute;
};

struct BwHanaView {
    std::optional<bool> enabled;
    std::string id;
    std::string type;
};

struct BwIobjExternalHanaView {
    std::string package;
    std::optional<BwHanaView> master_data_view;
    std::optional<BwHanaView> info_provider_view;
};

struct BwIobjUnitsOfMeasure {
    std::string name;
    std::string description;
    std::string info_area;
    std::string status;
    std::optional<bool> generated;
};

struct BwIobjNumberRangeObject {
    std::string id;
    std::string type;
    std::string short_description;
    std::string long_description;
};

struct BwIobjDisplayProperties {
    std::string bex_description;
    std::string display;
    std::string display_type;
    std::string text_type;
    std::string selection;
    std::string filter_value_selection_mode;
    std::optional<int> digits_to_display;
    std::optional<int> decimal_places;
};

struct BwIobjInventoryContext {
    std::string in_flow;
    std::string out_flow;
    std::optional<BwIobjRef> in_flow_ref;
    std::optional<BwIobjRef> out_flow_ref;
    std::optional<BwIobjRef> non_cumulative_value_change;
};

struct BwIobjStockCoverageProperties {
    std::string calculation_type;
    std::optional<int> periods;
    std::optional<BwIobjRef> referenced_stock_keyfigure;
    std::optional<BwIobjRef> referenced_demand_keyfigure;
    std::optional<BwIobjRef> time_granularity_of_stock_coverage;
};

// Root elements that mostly key figures, units and XXL InfoObjects have.
struct BwIobjValueOptions {
    std::string semantics;
    std::string unit_currency_info_object;
    std::optional<bool> high_precision;
};

struct BwIobjOptions {
    BwIobjRootOptions root;
    std::string data_element_status;
    std::string data_element_uri;
    std::optional<BwIobjRef> referenced_info_object;
    std::optional<BwRalDomainBusinessArea> ral_domain_business_area;
    std::optional<BwTlogoProperties> tlogo_properties;
    std::optional<BwIobjMasterDataOptions> master_data;  // set if the element was there
    std::optional<BwIobjTextOptions> text_properties;    // set if the element was there
    std::optional<BwDdicRef> sid_table;
    std::optional<BwIobjHierarchyOptions> hierarchy_properties;
    std::optional<BwIobjAccessOptions> master_data_access;
    std::optional<BwIobjMasterDataRoutine> master_data_routine;
    std::vector<BwIobjRef> compound_parent;
    std::vector<BwIobjRef> navigation_parent;
    std::optional<BwIobjRuntimeProperties> runtime_properties;
    std::optional<BwIobjQueryFilterValue> query_filter_value;
    std::optional<BwIobjBexMap> bex_map;
    std::vector<BwIobjHanaAttributeMapping> hana_attribute_mapping;  // one per source
    std::optional<BwIobjElimination> elimination;
    std::optional<BwIobjProviderNavigation> info_provider_navigation_attribute;
    std::optional<BwIobjExternalHanaView> external_sap_hana_view;
    BwIobjValueOptions value;
    std::optional<BwIobjRef> unit_currency_info_object_ref;
    std::optional<BwIobjRef> currency_attribute;
    std::optional<BwIobjRef> base_unit_of_measure;
    std::optional<BwIobjRef> data_store_object_for_authority_check;
    std::vector<BwIobjRef> exception_referenced_characteristic;
    std::vector<BwIobjRef> xxl_attribute;
    std::vector<BwAnonymizationRule> anonymization_rule;
    std::optional<BwIobjUnitsOfMeasure> units_of_measure_for_characteristic;
    std::vector<BwIobjNumberRangeObject> number_range_object;
    std::optional<BwIobjDisplayProperties> display_properties;
    std::optional<BwIobjInventoryContext> inventory_context;
    std::optional<BwIobjStockCoverageProperties> stock_coverage_properties;
};

}  // namespace erpl_adt

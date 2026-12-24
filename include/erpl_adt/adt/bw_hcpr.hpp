#pragma once

#include <erpl_adt/adt/bw_element_detail.hpp>
#include <erpl_adt/adt/bw_tlogo.hpp>
#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// CompositeProvider (HCPR): the union and join nodes, what each takes from
// which part provider, and the fields it offers.
// ---------------------------------------------------------------------------
namespace erpl_adt {

struct BwHcprMapping {
    std::string target;                   // field of the node
    std::string source;                   // field of the input
    std::optional<std::string> constant;  // set instead of source
    bool is_null = false;                 // the field is filled with null
    std::string int_value;                // the constant as a number
    std::string type;                     // xsi:type without prefix
    std::map<std::string, std::string> extra;
};

// <runtimeProperties> of a view, <partProviderRuntimeProperties> of an input:
// how queries on it are executed and cached.
struct BwHcprRuntimeProperties {
    std::string cache_delay;
    std::string cache_mode;
    std::string cache_usage_mode;
    std::optional<bool> calculate_with_high_precision;
    std::string data_integrity;
    std::string delta_cache_class_name;
    std::optional<bool> force_cache_usage;
    std::string hana_optimizations;
    std::string info_provider_grouping;
    std::optional<bool> materialize_intermediate_query_result;
    std::string materialize_intermediate_query_result_enum_field;
    std::optional<bool> force_db_push_down;
    std::string nls_usage;
    std::optional<bool> no_parallel_processing;
    std::string read_mode;
    std::optional<bool> update_cache_by_delta_process;
    std::optional<bool> use_selection_of_structure_elements;
    std::string profile;
    std::optional<bool> most_recent_master_data;
};

struct BwHcprInput {
    std::string name;
    std::string alias;          // e.g. U1.ADSO.1
    std::string provider;       // part provider, or node name
    std::string provider_type;  // from the alias, or NODE; empty if unknown
    std::vector<BwHcprMapping> mappings;
    std::map<std::string, std::string> extra;
    std::optional<bool> select_all;
    std::string last_modified;
    std::optional<bool> hidden_temporal_fields;
    std::optional<BwHcprRuntimeProperties> runtime_properties;  // <partProviderRuntimeProperties>
    std::vector<BwElementDetail> temporal_elements;  // of the input's temporal join
    std::vector<BwElementDetail> technical_elements;
};

struct BwHcprJoin {
    std::string join_type;    // inner, leftOuter, ...
    std::string cardinality;  // CN_1, C1_1, ...
    std::string left_input;
    std::string right_input;
    std::map<std::string, std::string> properties;  // joinType, cardinality, ...
    std::vector<std::string> left_fields;
    std::vector<std::string> right_fields;
};

struct BwHcprNode {
    std::string name;
    std::string type;  // union, join, or what SAP calls it
    std::vector<BwHcprJoin> joins;
    std::map<std::string, std::string> properties;
    std::vector<BwElementDetail> elements;
    std::vector<BwHcprInput> inputs;
};

// The temporal join: which fields carry the validity of an input, which inputs
// are time dependent, and how the key date is derived.
struct BwHcprTemporalFieldObject {
    std::string name;
    std::string field;
    std::string input;
    std::string reference_object;
    std::string reference_alias;
    std::string additional_field;
};

struct BwHcprTemporalJoinProvider {
    std::string input;
    std::string base_name;
};

struct BwHcprShift {
    std::string day;
    std::string to_special;
};

struct BwHcprTemporalOperand {
    std::string input;
    std::string temporal_argument;
    std::string compounded_temporal_argument;
    std::string key_date_derivation_type;
    std::optional<BwHcprShift> shift;
};

struct BwHcprDimension {
    std::string name;
    std::optional<BwLocalizedText> descriptions;
    std::optional<BwLocalizedText> end_user_texts;
    std::vector<std::string> child;  // the fields of the dimension
};

// <requiredEntity>: what the view needs of its parts, field by field.
struct BwHcprRequiredEntity {
    std::string schema_version;
    std::string name;
    std::string physical_schema_name;
    std::optional<bool> read_only;
    std::optional<bool> with_hana_model;
    std::optional<bool> with_column_view;
    std::optional<bool> planning_enabled;
    std::string field_name_prefix;
    std::string virtual_navigation_attributes;
    std::string setable_runtime_properties;
    std::optional<BwLocalizedText> end_user_texts;
    std::vector<std::string> key_element;
    std::vector<BwHcprDimension> dimensions;
    std::vector<BwElementDetail> elements;
    std::optional<BwTlogoProperties> tlogo_properties;
};

struct BwHcprDetail {
    std::string name;
    std::string description;
    std::string package_name;
    std::string info_area;
    std::string media_type;  // the document format that was served
    std::vector<std::pair<std::string, std::string>> settings;  // root attributes
    BwObjectHeader header;
    std::string raw_xml;  // the document as served
    // Temporal join (RSO_COMPOSITE_VIEW_ST113): which fields carry the validity,
    // which inputs are time dependent, and how the key date is derived.
    std::vector<BwHcprTemporalFieldObject> temporal_field_objects;
    std::vector<BwHcprTemporalJoinProvider> temporal_join_providers;
    std::vector<BwHcprTemporalOperand> temporal_operands;
    std::vector<BwHcprDimension> dimensions;
    std::vector<BwElementDetail> global_temporal_elements;
    // The root attributes, typed (`settings` holds them as written).
    std::string schema_version;
    std::string name_qualifier;
    std::string object_type;
    std::string data_category;
    std::string deployment_schema_name;
    std::string physical_schema_name;
    std::string field_name_prefix;
    std::optional<bool> read_only;
    std::optional<bool> with_hana_model;
    std::optional<bool> client_dependent;
    std::optional<bool> stackable;
    std::optional<bool> temporal_join;
    std::optional<bool> left_outer_on_condition;
    std::optional<bool> additional_grouping_before_join;
    std::optional<bool> visible_audit_characteristics;
    std::optional<bool> mpro_compatibility_mode;
    std::optional<BwLocalizedText> descriptions;
    std::optional<BwLocalizedText> end_user_texts;
    std::optional<BwHcprRuntimeProperties> runtime_properties;
    std::optional<BwTlogoProperties> tlogo_properties;
    std::optional<BwHcprRequiredEntity> required_entity;
    std::map<std::string, std::string> extra;  // whatever else the view holds
    std::string default_node;  // as the document names it
    std::string fields_node;   // the default node, or the last one if there is no such node
    std::vector<BwHcprNode> nodes;
    std::vector<BwElementDetail> fields;  // those of fields_node
    std::vector<std::string> warnings;
    BwUnknownParts unknown_parts;
};

// Parse a CompositeProvider document already read.
[[nodiscard]] Result<BwHcprDetail, Error> ParseBwCompositeProvider(
    const std::string& xml, const std::string& name, const std::string& version = "a");

[[nodiscard]] Result<BwHcprDetail, Error> BwReadCompositeProviderDetail(
    IAdtSession& session,
    const std::string& name,
    const std::string& version = "a",
    const std::string& content_type = "");

}  // namespace erpl_adt

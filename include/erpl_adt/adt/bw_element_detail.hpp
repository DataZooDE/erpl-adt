#pragma once

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace erpl_adt {

// Parts of a BW document that this version does not know, by their path below
// the root element ("viewNode.element@new"). What they hold is in the `extra`
// map of the definition.
struct BwUnknownParts {
    std::vector<std::string> paths;  // the first kMaxPaths distinct ones
    int count = 0;                   // of all distinct ones
    static constexpr std::size_t kMaxPaths = 20;
};

// Aggregation that differs from the standard one along some characteristic.
struct BwExceptionAggregation {
    std::string type;                // AV0, LAS, MIN, ...
    std::string ref_characteristic;  // the first one
    std::vector<std::string> ref_characteristics;  // all of them
    bool exclude = false;
};

// <inlineType>: the ABAP type behind a field.
struct BwInlineType {
    std::string name;  // CHAR, DEC, CURR, ...
    std::string data_element_name;
    std::string primitive_type;
    std::string global_element_name;
    std::string semantic_type;
    std::optional<int> length;
    std::optional<int> precision;
    std::optional<int> scale;
};

// <descriptions>, <endUserTexts>, <description>: one text of an element.
struct BwLocalizedText {
    std::string text_type;
    std::string label;
    std::string quick_info;
};

// An atom link: where a part can be fetched.
struct BwAtomLink {
    std::string href;
    std::string rel;
    std::string hreflang;
    std::string title;
    std::string length;
};

// <localProperties>: what a provider sets for itself.
struct BwLocalProperties {
    std::string kind;  // the xsi:type: LocalKeyfigureProperties, ...
    std::optional<BwLocalizedText> descriptions;
    std::optional<BwLocalizedText> end_user_texts;
    std::optional<BwInlineType> inline_type;
    std::string document_property;
    std::string display;
    std::string selection;
    std::string filter_value_selection_mode;
    std::string authorization_relevant;
    std::optional<bool> referential_integrity;
    std::optional<int> digits_to_display;
    std::optional<int> decimal_places;
};

// A navigation attribute a provider offers for one of its characteristics.
struct BwNavigationAttribute {
    std::string info_object;  // the attribute alone
    std::string alias;    // <characteristic>__<attribute>, or the name the provider gives it
    std::string display;
    std::string description;
    std::string info_object_type;
    std::string filter_value_selection;
    std::string compounding_parent;
    std::optional<BwLocalizedText> descriptions;
    std::optional<BwLocalizedText> end_user_texts;
    std::optional<BwLocalProperties> local_properties;
};

// <Parameter>: an element the user of a view fills in.
struct BwParameterValue {
    std::string value;
    std::string value_int;
};

struct BwDefaultExpression {
    std::optional<bool> nil;
    std::string language;
    std::string formula;
};

struct BwElementParameter {
    std::optional<bool> mandatory;
    std::optional<bool> multiple_selections;
    std::optional<BwParameterValue> default_value;
    std::optional<BwDefaultExpression> default_expression;
};

// <restriction>: the values an element is limited to.
struct BwValueFilter {
    std::string value;
    std::string value_int;
};

struct BwElementRestriction {
    std::string element;  // what is restricted, as the document refers to it
    std::vector<BwValueFilter> value_filters;
};

// <consumptionViewProperties>: how the element looks to a query.
struct BwConsumptionViewProperties {
    std::string value;  // the element's text
    std::string object_type;
    std::string meta_object;
    std::string field_name;
    std::string sid_conversion_type;
    std::optional<bool> ods_only;
    std::optional<bool> non_cumulative;
    std::optional<bool> high_cardinality;
};

// <fieldProperties>: a field of a DataSource or of a transformation.
struct BwElementFieldProperties {
    std::string conversion_exit_source;
    std::string selection_direct;
    std::string selection_options;
    std::string selection_type;
    std::optional<int> output_length;
    std::optional<int> position;
    std::optional<bool> transfer;
    std::optional<bool> transfer_not_allowed;
};

// Who made and last changed an object, as its tlogoProperties say.
struct BwObjectHeader {
    std::string created_by;
    std::string created_at;
    std::string changed_by;
    std::string changed_at;
};

// How one field of an InfoProvider behaves (ADSO, INFOPROV, HCPR).
struct BwElementDetail {
    std::string name;
    std::string info_object;
    std::string description;
    std::string role;  // characteristic, time_characteristic, unit, key_figure,
                       // navigation_attribute, technical
    bool is_key = false;
    std::string aggregation;
    std::string unit_element;
    std::string fixed_unit;
    std::string fixed_currency;
    std::vector<std::string> compounding;
    std::vector<BwNavigationAttribute> nav_attributes;
    std::string base_iobj;
    bool time_dependent = false;
    std::string conversion_routine;
    std::string data_type;
    int length = 0;
    int precision = 0;
    int scale = 0;
    std::optional<int> decimals;  // decimal places shown
    std::string dimension;
    bool non_cumulative = false;

    std::optional<BwInlineType> inline_type;
    std::optional<BwLocalizedText> description_text;  // <description>
    std::optional<BwLocalizedText> descriptions;
    std::optional<BwLocalizedText> end_user_texts;
    std::optional<BwLocalProperties> local_properties;
    std::optional<BwElementParameter> parameter;
    std::optional<BwElementRestriction> restriction;
    std::optional<BwConsumptionViewProperties> consumption_view_properties;
    std::optional<BwElementFieldProperties> field_properties;
    std::vector<BwAtomLink> links;
    std::string conversion_type;
    std::string sid_determination_mode;
    std::string sid_keyfigure;
    std::string uuid;
    std::string association_last_changed;
    std::string association_type;
    std::string semantic_description_type;
    std::string semantics;
    std::string short_description;
    std::string temporal_join_field;
    std::string fixed_unit_int_value;
    std::optional<bool> association_valid;
    std::optional<bool> hidden;
    std::optional<bool> lower_case;
    std::optional<bool> navigational_attribute;
    std::optional<bool> forced_group_by;
    std::optional<bool> staging_only_field;
    std::optional<bool> use_short_description;
    std::optional<int> output_length;
    // The fields of a transformation's structure (TransformationElement).
    std::optional<bool> aggregation_can_be_overwritten;
    std::optional<bool> grouped_extraction;
    std::optional<bool> perform_master_data_check;
    std::string aggregation_type;
    std::string default_aggregation_type;
    std::string int_type;
    std::string master_data_check_object_name;
    std::string master_data_check_object_type;
    std::string transfer_routine;
    std::optional<int> posit;

    std::map<std::string, std::string> extra;  // attributes without a member
};

}  // namespace erpl_adt

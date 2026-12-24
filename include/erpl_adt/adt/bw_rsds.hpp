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

namespace erpl_adt {

struct BwRsdsField {
    std::string segment_id;
    std::string name;
    std::string description;
    std::string data_type;
    int length = 0;
    int decimals = 0;
    bool key = false;
    int position = 0;
    int output_length = 0;
    std::optional<bool> transfer;
    std::string conversion_routine;
    std::map<std::string, std::string> properties;  // the other field properties
    std::map<std::string, std::string> extra;       // what the element does not know
    BwElementDetail element;                        // the field as a BW element
};

// <genericProperty attribute="..." value="..."/>
struct BwRsdsGenericProperty {
    std::string attribute;
    std::string value;
};

struct BwRsdsDeltaProperties {
    std::string delta;
    std::optional<bool> zero_downtime;
    std::optional<bool> init_without_data;
    std::optional<bool> real_time;
};

struct BwRsdsGenericDeltaProperties {
    std::string gen_delta_field;  // as the document refers to it
    std::string gen_delta_type;
    std::string time_zone;
    std::string upper_bound;
    std::string lower_bound;
};

struct BwRsdsConversionProperties {
    std::string thousand_separator;
    std::string decimal_character;
    std::string conversion_language;
};

struct BwRsdsContentInfo {
    std::string content_version;
    std::string content_type;
};

struct BwRsdsTechnicalHeaderInfo {
    std::string size_category_psa;
    std::string data_class_psa;
    std::string application_structure;
    std::string character_structure;
    std::string generated_program;
    std::string primary_segment_id;
    std::vector<BwAtomLink> adt_link;
};

struct BwRsdsTechnicalSegmentInfo {
    std::string psa_version;
    std::string psa_name;
    std::string psa_technical_name;
    std::string character_structure;
    std::string application_structure;
    std::vector<BwAtomLink> adt_link;
};

struct BwRsdsSegment {
    std::string id;
    std::string description;
    std::string language_field;
    std::string date_from_field;
    std::string date_to_field;
    std::optional<BwLocalizedText> description_text;
    std::optional<BwRsdsTechnicalSegmentInfo> technical_segment_info;  // PSA, structures
};

struct BwRsdsDetail {
    BwObjectHeader header;
    std::string raw_xml;  // the document as served
    std::string name;
    std::string description;
    std::string source_system;
    std::string package_name;
    std::vector<BwRsdsField> fields;
    std::vector<std::string> warnings;  // what the answer should have held but did not
    std::string media_type;  // the document format that was served
    std::string source_system_name;  // as the document says
    std::string type;                // TRAN, ATTR, TEXT, HIER
    std::string application_component;
    std::string delta_process;
    std::vector<std::pair<std::string, std::string>> settings;  // root attributes
    // The root attributes, typed (`settings` holds them as written).
    std::string document_source_system;  // @sourceSystem
    std::string data_reconciliation;
    std::string duplicate_records;
    std::string hybrid_access;
    std::string direct_access;
    std::string opening_balance;
    std::optional<bool> extended_table;
    std::optional<bool> psa_in_char_format;
    std::optional<BwLocalizedText> description_text;
    std::optional<BwRsdsDeltaProperties> delta_properties;
    std::optional<BwRsdsGenericDeltaProperties> generic_delta_properties;
    std::optional<BwRsdsConversionProperties> conversion_properties;
    std::optional<BwRsdsContentInfo> content_info;
    std::optional<BwRsdsTechnicalHeaderInfo> technical_header_info;
    std::vector<BwRsdsGenericProperty> generic_property;
    std::optional<BwTlogoProperties> tlogo_properties;
    std::map<std::string, std::string> adapter;  // its attributes and properties
    std::vector<BwRsdsSegment> segments;
    BwUnknownParts unknown_parts;
    std::map<std::string, std::string> extra;  // unknown parts and their values
};

// Parse a DataSource document already read.
[[nodiscard]] Result<BwRsdsDetail, Error> ParseBwRsds(
    const std::string& xml, const std::string& name,
    const std::string& source_system = "", const std::string& version = "a");

[[nodiscard]] Result<BwRsdsDetail, Error> BwReadRsdsDetail(
    IAdtSession& session,
    const std::string& name,
    const std::string& source_system,
    const std::string& version = "a",
    const std::string& content_type = "");

}  // namespace erpl_adt


#pragma once

#include <erpl_adt/adt/bw_element_detail.hpp>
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

struct BwRsdsSegment {
    std::string id;
    std::string description;
    std::string language_field;
    std::string date_from_field;
    std::string date_to_field;
    std::map<std::string, std::string> technical;  // PSA and structure names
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
    std::map<std::string, std::string> delta_properties;
    std::map<std::string, std::string> generic_delta;
    std::map<std::string, std::string> conversion_properties;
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


#pragma once

#include <erpl_adt/adt/bw_element_detail.hpp>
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
    std::string type;                     // xsi:type without prefix
    std::map<std::string, std::string> extra;
};

struct BwHcprInput {
    std::string name;
    std::string alias;          // e.g. U1.ADSO.1
    std::string provider;       // part provider, or node name
    std::string provider_type;  // from the alias, or NODE; empty if unknown
    std::vector<BwHcprMapping> mappings;
    std::map<std::string, std::string> extra;
    std::map<std::string, std::string> runtime_properties;  // <partProviderRuntimeProperties>
    std::vector<BwElementDetail> temporal_elements;  // of the input's temporal join
    std::vector<BwElementDetail> technical_elements;
};

struct BwHcprJoin {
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
    std::vector<std::map<std::string, std::string>> temporal_field_objects;
    std::vector<std::map<std::string, std::string>> temporal_join_providers;
    std::vector<std::map<std::string, std::string>> temporal_operands;
    std::vector<std::map<std::string, std::string>> dimensions;
    std::vector<BwElementDetail> global_temporal_elements;
    // <requiredEntity>: what the view needs of its parts, field by field.
    std::vector<BwElementDetail> required_entity_elements;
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

#pragma once

#include <erpl_adt/adt/bw_element_detail.hpp>
#include <erpl_adt/adt/bw_iobj_detail.hpp>
#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <map>
#include <optional>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// InfoObject definition: how a characteristic or key figure behaves.
// Every `extra` holds attributes that have no member, so that what a newer
// release adds is not lost.
// ---------------------------------------------------------------------------
namespace erpl_adt {

struct BwObjectText {
    std::string language;
    std::string short_text;
    std::string long_text;
};

struct BwStockCoverage {
    std::string calculation_type;
    int periods = 0;
    std::string stock_keyfigure;
    std::string demand_keyfigure;
    std::string time_granularity;
};

struct BwMasterDataProperties {
    bool enabled = false;
    std::map<std::string, std::string> tables;  // role (masterDataTable, ...) -> table
};

struct BwTextProperties {
    bool enabled = false;
    bool language_dependent = false;
    bool time_dependent = false;
    bool short_text = false;
    bool medium_text = false;
    bool long_text = false;
};

struct BwHierarchyProperties {
    bool enabled = false;
    bool version_dependent = false;
    std::string time_dependency;
    bool intervals = false;
    bool reverse_sign = false;
};

struct BwIobjAttribute {
    std::string name;
    std::string type;      // NAV or DIS
    bool time_dependent = false;
    std::string nav_name;  // <iobj>__<attribute>
    int order = 0;         // position in the F4 help
    std::map<std::string, std::string> extra;
    BwIobjRef reference;  // everything else <attributeN> says
};

struct BwInfoObjectDetail {
    // Common
    std::string name;
    std::string iobj_type;  // CHA, KYF, TIM, UNI, DPA, XXL
    std::string subtype;    // xsi:type without prefix
    std::string description;
    std::string short_description;
    std::string data_type;
    int length = 0;
    int precision = 0;
    int scale = 0;
    int output_length = 0;
    std::string conversion_routine;
    std::string field_name;
    std::string data_element;
    std::vector<BwObjectText> texts;
    std::string info_area;
    std::string created_by;
    std::string created_at;
    std::string changed_by;
    std::string changed_at;

    // Key figure
    std::string keyfigure_type;
    std::string aggregation;
    BwExceptionAggregation exception_aggregation;
    std::string unit_iobj;
    std::string fixed_unit;
    std::string fixed_currency;
    std::optional<int> decimals;
    std::string inventory_type;  // as SAP sends it: 0, 1, 2
    std::string inventory;       // cumulative, noncumulative_value_change, ..._inflow_outflow
    std::string inflow;
    std::string outflow;
    std::string value_change;    // delta key figure of a non-cumulative with value change
    std::optional<BwStockCoverage> stock_coverage;

    // Characteristic
    std::vector<std::string> compounding;
    std::string reference_iobj;
    BwMasterDataProperties master_data;
    BwTextProperties text_properties;
    BwHierarchyProperties hierarchies;
    std::vector<BwIobjAttribute> attributes;
    std::string master_data_access;
    std::string master_data_read_class;  // supplies the master data instead of tables

    BwIobjOptions options;

    std::map<std::string, std::string> extra;  // "attr" or "element@attr"
    std::string media_type;                    // the document format that was served
    std::string package_name;
    std::string raw_xml;  // the document as served
    std::vector<std::string> warnings;
    BwUnknownParts unknown_parts;
};

// Whether the document said what kind of InfoObject this is. Without that,
// nothing in it can be taken as the definition.
[[nodiscard]] inline bool BwInfoObjectRecognised(const BwInfoObjectDetail& d) {
    return !d.iobj_type.empty() && !d.data_type.empty();
}

// Parse an InfoObject document already read.
[[nodiscard]] Result<BwInfoObjectDetail, Error> ParseBwInfoObject(
    const std::string& xml, const std::string& name, const std::string& version = "a");

[[nodiscard]] Result<BwInfoObjectDetail, Error> BwReadInfoObjectDetail(
    IAdtSession& session,
    const std::string& name,
    const std::string& version = "a",
    const std::string& content_type = "");

}  // namespace erpl_adt

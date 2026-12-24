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

// A navigation attribute a provider offers for one of its characteristics.
struct BwNavigationAttribute {
    std::string info_object;  // the attribute alone
    std::string alias;    // <characteristic>__<attribute>, or the name the provider gives it
    std::string display;
    std::string description;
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
    std::map<std::string, std::string> extra;  // attributes without a member
};

}  // namespace erpl_adt

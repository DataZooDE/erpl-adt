#pragma once

#include <erpl_adt/adt/bw_element_detail.hpp>

#include <optional>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// <tlogoProperties>: the ADT core attributes of a BW object, its package and
// container, links and template. CompositeProvider, DataSource and
// transformation documents share it.
// ---------------------------------------------------------------------------
namespace erpl_adt {

// <packageRef>, <containerRef>: a reference to another ADT object.
struct BwAdtObjectRef {
    std::string uri;
    std::string type;
    std::string name;
    std::string parent_uri;
    std::string package_name;
    std::string description;
};

struct BwAdtProperty {
    std::string key;
    std::string value;
};

struct BwAdtTemplate {
    std::string name;
    std::vector<BwAdtProperty> properties;  // <adtProperty>
};

struct BwTlogoProperties {
    std::string responsible;
    std::string master_language;
    std::string master_system;
    std::string abap_language_version;
    std::string name;
    std::string changed_at;
    std::string version;
    std::string created_at;
    std::string changed_by;
    std::string created_by;
    std::string description;
    std::string description_text_limit;
    std::string language;
    std::string info_area;
    std::string application_component;
    std::string object_version;
    std::string object_status;
    std::string content_state;
    std::optional<BwAdtObjectRef> container_ref;
    std::optional<BwAdtObjectRef> package_ref;
    std::vector<BwAtomLink> links;
    std::optional<BwAdtTemplate> adt_template;
};

}  // namespace erpl_adt

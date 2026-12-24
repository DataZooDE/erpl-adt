#pragma once

#include <erpl_adt/adt/bw_element_detail.hpp>

#include <nlohmann/json.hpp>

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace tinyxml2 {
class XMLElement;
}

// <tlogoProperties>: the ADT core data of a modeling object. Shared by the
// documents of all BW object types.
namespace erpl_adt {

// <packageRef>, <containerRef>
struct BwAdtRef {
    std::string uri;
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
    std::vector<BwAdtProperty> properties;
};

struct BwTlogoProperties {
    std::string responsible;
    std::string master_language;
    std::string master_system;
    std::string abap_language_version;
    std::string name;
    std::string description;
    std::string language;
    std::string version;
    std::string created_at;
    std::string created_by;
    std::string changed_at;
    std::string changed_by;
    std::optional<int> description_text_limit;
    std::string info_area;
    std::string application_component;
    std::string object_version;
    std::string object_status;
    std::string content_state;
    std::optional<BwAdtRef> container_ref;
    std::optional<BwAdtRef> package_ref;
    std::vector<BwAtomLink> links;
    std::optional<BwAdtTemplate> adt_template;
};

// The <tlogoProperties> below `root`, if there is one. A value that is not the
// number its member expects goes to `extra`.
[[nodiscard]] std::optional<BwTlogoProperties> ReadBwTlogoProperties(
    const tinyxml2::XMLElement* root, std::map<std::string, std::string>& extra);

[[nodiscard]] nlohmann::json BwTlogoPropertiesToJson(const BwTlogoProperties& properties);

}  // namespace erpl_adt

#pragma once

#include "atom_parser.hpp"
#include "xml_utils.hpp"

#include <nlohmann/json.hpp>
#include <tinyxml2.h>

#include <charconv>
#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>

// Table driven reading of a schema class into a struct and writing it as JSON:
// one table row names the XML part, the JSON key and the member, so that the two
// directions cannot drift apart.
namespace erpl_adt::bw_typed {

template <typename T>
struct Field {
    // "@name": an attribute; "name": the text of a child element.
    const char* xml;
    const char* json;
    std::variant<std::string T::*, std::optional<bool> T::*, std::optional<int> T::*> member;
};

using Extra = std::map<std::string, std::string>;

// A value that is not the boolean or number its member expects stays in `extra`.
inline std::optional<bool> Bool(const std::string& value, const std::string& key, Extra& extra) {
    if (value == "true") return true;
    if (value == "false") return false;
    if (!value.empty()) extra[key] = value;
    return std::nullopt;
}

inline std::optional<int> Int(const std::string& value, const std::string& key, Extra& extra) {
    int number = 0;
    const char* end = value.data() + value.size();
    const auto result = std::from_chars(value.data(), end, number);
    if (result.ec == std::errc() && result.ptr == end) return number;
    if (!value.empty()) extra[key] = value;
    return std::nullopt;
}

// An attribute by its local name: documents write tlogo attributes with a prefix.
inline std::string AttrOf(const tinyxml2::XMLElement* element, const char* name) {
    auto value = xml_utils::Attr(element, name);
    if (!value.empty() || element == nullptr) return value;
    for (const auto* a = element->FirstAttribute(); a != nullptr; a = a->Next()) {
        const std::string_view qualified = a->Name();
        // xsi:type and namespace declarations are XML, not data.
        if (qualified.rfind("xsi:", 0) == 0 || qualified.rfind("xmlns", 0) == 0) continue;
        if (atom_parser::LocalName(a->Name()) == std::string_view(name)) return a->Value();
    }
    return value;
}

// Reads `fields` of `element` into `target`. `prefix` starts the `extra` keys.
template <typename T, typename Fields>
void Read(const tinyxml2::XMLElement* element, T& target, const Fields& fields, Extra& extra,
          const std::string& prefix) {
    if (element == nullptr) return;
    for (const auto& field : fields) {
        const bool attribute = field.xml[0] == '@';
        const char* name = attribute ? field.xml + 1 : field.xml;
        const auto value = attribute ? AttrOf(element, name)
                                     : atom_parser::ChildTextByLocalName(element, name);
        if (value.empty()) continue;
        const auto key = prefix + (attribute ? "@" : ".") + name;
        std::visit(
            [&](auto member) {
                auto& slot = target.*member;
                using Slot = std::decay_t<decltype(slot)>;
                if constexpr (std::is_same_v<Slot, std::string>) {
                    slot = value;
                } else if constexpr (std::is_same_v<Slot, std::optional<bool>>) {
                    slot = Bool(value, key, extra);
                } else {
                    slot = Int(value, key, extra);
                }
            },
            field.member);
    }
}

// Writes the members that say something; a key already set is left alone.
template <typename T, typename Fields>
void Write(const T& source, nlohmann::json& j, const Fields& fields) {
    for (const auto& field : fields) {
        if (j.contains(field.json)) continue;
        std::visit(
            [&](auto member) {
                const auto& slot = source.*member;
                using Slot = std::decay_t<decltype(slot)>;
                if constexpr (std::is_same_v<Slot, std::string>) {
                    if (!slot.empty()) j[field.json] = slot;
                } else {
                    if (slot.has_value()) j[field.json] = *slot;
                }
            },
            field.member);
    }
}

// The children of `parent` with this local name.
inline std::vector<const tinyxml2::XMLElement*> Children(const tinyxml2::XMLElement* parent,
                                                         std::string_view name) {
    std::vector<const tinyxml2::XMLElement*> found;
    if (parent == nullptr) return found;
    for (auto* child = parent->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (atom_parser::HasLocalName(child, name)) found.push_back(child);
    }
    return found;
}

}  // namespace erpl_adt::bw_typed

#pragma once

#include "atom_parser.hpp"
#include "xml_utils.hpp"

#include <erpl_adt/adt/bw_element_detail.hpp>
#include <erpl_adt/adt/bw_tlogo.hpp>

#include <tinyxml2.h>

#include <algorithm>
#include <initializer_list>
#include <iterator>
#include <map>
#include <optional>
#include <string>
#include <string_view>

// Parts that all BW modeling documents share, because the backend writes them
// with the same simple transformation (RSO_BW_ENTITY_ST1xx: elementBody,
// inline_type, entity_properties, keys). Measured on an active ADSO, read from
// the transformation source for DataSources (RSO_RES_RSDS_ST10).
namespace erpl_adt::bw_element {

// Label of a text element such as <endUserTexts label="..."/>.
inline std::string Label(const tinyxml2::XMLElement* parent, std::string_view local_name) {
    return xml_utils::Attr(atom_parser::FirstChildByLocalName(parent, local_name), "label");
}

// InfoObject based elements carry the InfoObject's text in endUserTexts; a
// plain field has its text in its local properties.
inline std::string Description(const tinyxml2::XMLElement* element) {
    auto text = Label(atom_parser::FirstChildByLocalName(element, "localProperties"),
                      "descriptions");
    if (text.empty()) text = Label(element, "endUserTexts");
    if (text.empty()) text = Label(element, "description");
    return text;
}

// <inlineType name="DEC" precision="13" scale="3"/>, <inlineType name="CHAR" length="10"/>
template <typename Field>
void ReadInlineType(const tinyxml2::XMLElement* element, Field& field) {
    const auto* type = atom_parser::FirstChildByLocalName(element, "inlineType");
    if (type == nullptr) return;
    field.data_type = xml_utils::Attr(type, "name");
    field.length = xml_utils::AttrIntOr(type, "length",
                                        xml_utils::AttrIntOr(type, "precision", 0));
    field.decimals = xml_utils::AttrIntOr(type, "scale", 0);
}

// <keyElement>#///DOCNO</keyElement>: is `name` among the references?
inline bool IsReferenced(const tinyxml2::XMLElement* parent, std::string_view reference_tag,
                         const std::string& name) {
    std::string suffix = "/" + name;
    std::replace(suffix.begin() + 1, suffix.end(), '$', '/');
    for (auto* child = parent->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (!atom_parser::HasLocalName(child, reference_tag) || child->GetText() == nullptr) {
            continue;
        }
        std::string reference = child->GetText();
        std::replace(reference.begin(), reference.end(), '$', '/');
        if (reference.size() >= suffix.size() &&
            reference.compare(reference.size() - suffix.size(), suffix.size(), suffix) == 0) {
            return true;
        }
    }
    return false;
}

// <tlogoProperties><adtcore:packageRef adtcore:name="$TMP"/></tlogoProperties>
inline std::string PackageName(const tinyxml2::XMLElement* root) {
    const auto* package = atom_parser::FirstChildByLocalName(
        atom_parser::FirstChildByLocalName(root, "tlogoProperties"), "packageRef");
    return xml_utils::AttrAny(package, "adtcore:name", "adtCore:name");
}

inline bool IsActiveVersion(const std::string& version) {
    return version == "a" || version == "A";
}

// References between parts of one BW document are fragments such as
// "#///0CALDAY", with '/' inside the name written as '$'.
inline std::string NameFromReference(std::string value) {
    if (value.empty() || value[0] != '#') return value;
    value.erase(0, value.rfind('/') + 1);
    std::replace(value.begin(), value.end(), '$', '/');
    return value;
}

inline BwObjectHeader ReadHeader(const tinyxml2::XMLElement* root) {
    const auto* properties = atom_parser::FirstChildByLocalName(root, "tlogoProperties");
    BwObjectHeader header;
    header.created_by = atom_parser::AttrByLocalName(properties, "createdBy");
    header.created_at = atom_parser::AttrByLocalName(properties, "createdAt");
    header.changed_by = atom_parser::AttrByLocalName(properties, "changedBy");
    header.changed_at = atom_parser::AttrByLocalName(properties, "changedAt");
    return header;
}

// Everything below an element as "path" (text) and "path@attribute" entries, so
// that parts without a member of their own are not lost. Repeated children are
// numbered: "a.b", "a.b[2]".
inline void Flatten(const tinyxml2::XMLElement* element, const std::string& path,
                    std::map<std::string, std::string>& out) {
    if (element == nullptr) return;
    for (const auto* attr = element->FirstAttribute(); attr != nullptr; attr = attr->Next()) {
        const std::string_view name = attr->Name();
        if (name == "xmlns" || name.rfind("xmlns:", 0) == 0) continue;
        out[path + "@" + std::string(atom_parser::LocalName(name))] = attr->Value();
    }
    if (element->GetText() != nullptr) out[path] = element->GetText();
    std::map<std::string, int> seen;
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        const std::string name(atom_parser::LocalName(child->Name()));
        const int n = ++seen[name];
        Flatten(child,
                (path.empty() ? "" : path + ".") + name +
                    (n > 1 ? "[" + std::to_string(n) + "]" : ""),
                out);
    }
}

// The child elements `handled` does not name, flattened under `prefix`, so that
// what a newer release (or this reader) has no member for is not lost. The names
// include what is left out on purpose, such as atom links.
template <typename Handled>
void KeepUnknownChildren(const tinyxml2::XMLElement* element, const Handled& handled,
                         std::map<std::string, std::string>& extra,
                         const std::string& prefix = "") {
    if (element == nullptr) return;
    std::map<std::string, int> seen;
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        const std::string name(atom_parser::LocalName(child->Name()));
        if (std::find(handled.begin(), handled.end(), name) != handled.end()) continue;
        const int n = ++seen[name];
        Flatten(child, prefix + name + (n > 1 ? "[" + std::to_string(n) + "]" : ""), extra);
    }
}

// xsi:type without prefixes, whatever prefix the release binds to the schema
// namespace: xsi:type="iobj:Keyfigure" -> "Keyfigure".
inline std::string XsiType(const tinyxml2::XMLElement* element) {
    if (element == nullptr) return "";
    for (const auto* attr = element->FirstAttribute(); attr != nullptr; attr = attr->Next()) {
        const std::string_view name = attr->Name();
        if (name.find(':') != std::string_view::npos && atom_parser::LocalName(name) == "type") {
            return std::string(atom_parser::LocalName(attr->Value()));
        }
    }
    return "";
}

// Attributes that have no member of their own, so that nothing a newer release
// adds is lost. Namespace declarations and prefixed attributes are left out.
// Keys are "<prefix><attribute>".
template <typename Known>
void KeepUnknownAttributes(const tinyxml2::XMLElement* element, const Known& known,
                           std::map<std::string, std::string>& extra,
                           const std::string& prefix = "") {
    if (element == nullptr) return;
    for (const auto* attr = element->FirstAttribute(); attr != nullptr; attr = attr->Next()) {
        const std::string_view name = attr->Name();
        if (name.find(':') != std::string_view::npos || name == "xmlns") continue;
        if (std::find(known.begin(), known.end(), name) != known.end()) continue;
        extra[prefix + std::string(name)] = attr->Value();
    }
}

// The attributes of the data, not of XML itself. Those in `known` are left out.
inline std::map<std::string, std::string> DataAttributes(
    const tinyxml2::XMLElement* element,
    std::initializer_list<std::string_view> known = {}) {
    std::map<std::string, std::string> attributes;
    KeepUnknownAttributes(element, known, attributes);
    return attributes;
}

// Drop namespace declarations and prefixed attributes from a map of attributes.
inline void EraseXmlAttributes(std::map<std::string, std::string>& attributes) {
    for (auto it = attributes.begin(); it != attributes.end();) {
        const bool xml = it->first.rfind("xmlns", 0) == 0 ||
                         it->first.find(':') != std::string::npos;
        it = xml ? attributes.erase(it) : std::next(it);
    }
}

// A value that is not a boolean or a number stays in `extra` under `key`.
[[nodiscard]] std::optional<bool> OptBool(const std::string& value, const std::string& key,
                                          std::map<std::string, std::string>& extra);
[[nodiscard]] std::optional<int> OptInt(const std::string& value, const std::string& key,
                                        std::map<std::string, std::string>& extra);

// <descriptions>, <endUserTexts>, <description> below `parent`.
[[nodiscard]] std::optional<BwLocalizedText> LocalizedText(const tinyxml2::XMLElement* parent,
                                                           std::string_view tag);

[[nodiscard]] BwAtomLink ParseAtomLink(const tinyxml2::XMLElement* element);

// The <tlogoProperties> below `parent`.
[[nodiscard]] std::optional<BwTlogoProperties> ParseTlogo(const tinyxml2::XMLElement* parent);

// The same, without the timestamps of an object no user has touched: a generated
// object is stamped with the time of the request, and kept, it would differ on
// every read.
[[nodiscard]] inline std::optional<BwTlogoProperties> ParseStoredTlogo(
    const tinyxml2::XMLElement* parent) {
    auto tlogo = ParseTlogo(parent);
    if (tlogo && tlogo->created_by.empty() && tlogo->changed_by.empty()) {
        tlogo->created_at.clear();
        tlogo->changed_at.clear();
    }
    return tlogo;
}

// One <element> of an ADSO, InfoProvider or CompositeProvider document. `root`
// holds the <keyElement> references.
[[nodiscard]] BwElementDetail ParseBwElement(const tinyxml2::XMLElement* element,
                                             const tinyxml2::XMLElement* root);

// The documents whose names are known, see scripts/gen_bw_known_names.py.
enum class BwDocument {
    InfoObject,
    Adso,
    CompositeProvider,
    Query,
    DataSource,
    Transformation,
    Dtp,
};

// Sorted "element@attribute" and "element/child" entries.
struct KnownNames {
    const std::string_view* begin;
    const std::string_view* end;
};
[[nodiscard]] KnownNames KnownNamesOf(BwDocument document);

// Every part of the document below `root` that `document` does not know: its
// path goes to `unknown`, what it holds to `extra`.
void FindUnknownParts(const tinyxml2::XMLElement* root, BwDocument document,
                      BwUnknownParts& unknown, std::map<std::string, std::string>& extra);

}  // namespace erpl_adt::bw_element

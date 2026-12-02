#pragma once

#include "atom_parser.hpp"
#include "xml_utils.hpp"

#include <tinyxml2.h>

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
    const std::string suffix = "/" + name;
    for (auto* child = parent->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (!atom_parser::HasLocalName(child, reference_tag) || child->GetText() == nullptr) {
            continue;
        }
        const std::string reference = child->GetText();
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

}  // namespace erpl_adt::bw_element

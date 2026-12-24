#include <erpl_adt/adt/bw_hcpr.hpp>

#include "adt_utils.hpp"
#include "atom_parser.hpp"
#include "bw_element.hpp"
#include "bw_read.hpp"
#include "xml_utils.hpp"
#include <erpl_adt/adt/bw_media_types.hpp>
#include <erpl_adt/adt/bw_object_path.hpp>
#include <tinyxml2.h>

#include <cctype>
#include <initializer_list>
#include <string_view>

namespace erpl_adt {

namespace {

using Element = tinyxml2::XMLElement;
using Names = std::initializer_list<std::string_view>;
using atom_parser::FirstChildByLocalName;
using atom_parser::HasLocalName;
using xml_utils::Attr;

// "Union" -> union, "JoinNode" -> join.
std::string NodeType(const Element* node) {
    auto type = adt_utils::Lower(bw_element::XsiType(node));
    if (type.size() > 4 && type.compare(type.size() - 4, 4, "node") == 0) {
        type.erase(type.size() - 4);
    }
    return type;
}

// "U1.ADSO.1" -> ADSO
std::string TypeFromAlias(const std::string& alias) {
    const auto last = alias.rfind('.');
    if (last == std::string::npos || last == 0) return "";
    const auto first = alias.rfind('.', last - 1);
    if (first == std::string::npos) return "";
    return alias.substr(first + 1, last - first - 1);
}

BwHcprMapping ParseMapping(const Element* element) {
    BwHcprMapping mapping;
    mapping.target = Attr(element, "targetName");
    mapping.source = Attr(element, "sourceName");
    mapping.type = bw_element::XsiType(element);
    for (const char* name : {"value", "constantValue"}) {
        if (const auto* value = element->Attribute(name)) {
            mapping.constant = value;
        } else if (const auto* child = FirstChildByLocalName(element, name)) {
            mapping.constant = child->GetText() != nullptr ? child->GetText() : "";
        }
        if (mapping.constant.has_value()) break;
    }
    bw_element::KeepUnknownAttributes(
        element, Names{"targetName", "sourceName", "value", "constantValue", "null"},
        mapping.extra);
    mapping.is_null = Attr(element, "null") == "true";
    return mapping;
}

BwHcprInput ParseInput(const Element* element, const Element* root, const std::string& node,
                       std::vector<std::string>& warnings) {
    BwHcprInput input;
    input.name = Attr(element, "name");
    input.alias = Attr(element, "alias");
    bw_element::KeepUnknownAttributes(element, Names{"name", "alias"}, input.extra);

    // <entity>ZSDR01.composite#//</entity> for a part provider; another node of
    // this document is <viewNode>#///J1</viewNode> (RSO_COMPOSITE_VIEW_ST113).
    auto entity = atom_parser::ChildTextByLocalName(element, "viewNode");
    if (entity.empty()) entity = atom_parser::ChildTextByLocalName(element, "entity");
    if (!entity.empty() && entity[0] == '#') {
        input.provider = bw_element::NameFromReference(entity);
        input.provider_type = "NODE";
    } else {
        const auto end = entity.find(".composite");
        input.provider = entity.substr(0, end != std::string::npos ? end : entity.find('#'));
        for (auto& c : input.provider) {
            if (c == '$') c = '/';
        }
        input.provider_type = TypeFromAlias(input.alias);
    }
    if (input.provider.empty()) input.provider = input.name;

    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (HasLocalName(child, "partProviderRuntimeProperties")) {
            bw_element::Flatten(child, "", input.runtime_properties);
        } else if (HasLocalName(child, "temporalElement")) {
            input.temporal_elements.push_back(bw_element::ParseBwElement(child, root));
        } else if (HasLocalName(child, "technicalElement")) {
            input.technical_elements.push_back(bw_element::ParseBwElement(child, root));
        } else if (!HasLocalName(child, "mapping") && !HasLocalName(child, "entity") &&
                   !HasLocalName(child, "viewNode")) {
            bw_element::Flatten(child, std::string(atom_parser::LocalName(child->Name())),
                                input.extra);
        }
        if (!HasLocalName(child, "mapping")) continue;
        auto mapping = ParseMapping(child);
        if (mapping.target.empty() ||
            (mapping.source.empty() && !mapping.constant && !mapping.is_null)) {
            warnings.push_back("node " + node + ", input " + input.name + ": mapping " +
                               mapping.type + " to '" + mapping.target + "' not understood");
        }
        input.mappings.push_back(std::move(mapping));
    }
    return input;
}

BwHcprJoin ParseJoin(const Element* element) {
    BwHcprJoin join;
    bw_element::KeepUnknownAttributes(element, Names{}, join.properties);
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        const std::string text = child->GetText() != nullptr ? child->GetText() : "";
        if (HasLocalName(child, "leftElementName")) {
            join.left_fields.push_back(bw_element::NameFromReference(text));
        } else if (HasLocalName(child, "rightElementName")) {
            join.right_fields.push_back(bw_element::NameFromReference(text));
        } else {
            join.properties[std::string(atom_parser::LocalName(child->Name()))] = text;
        }
    }
    return join;
}

BwHcprNode ParseNode(const Element* element, const Element* root,
                     std::vector<std::string>& warnings) {
    BwHcprNode node;
    node.name = Attr(element, "name");
    node.type = NodeType(element);
    bw_element::KeepUnknownAttributes(element, Names{"name"}, node.properties);
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (HasLocalName(child, "element")) {
            node.elements.push_back(bw_element::ParseBwElement(child, root));
        } else if (HasLocalName(child, "input")) {
            node.inputs.push_back(ParseInput(child, root, node.name, warnings));
        } else if (HasLocalName(child, "join")) {
            node.joins.push_back(ParseJoin(child));
        } else if (!HasLocalName(child, "endUserTexts") &&
                   !HasLocalName(child, "description")) {
            warnings.push_back("node " + node.name + ": <" + child->Name() +
                               "> not understood");
        }
    }
    if (node.type == "join" && node.joins.empty()) {
        warnings.push_back("node " + node.name + ": no join condition recognised");
    }
    return node;
}

}  // namespace

Result<BwHcprDetail, Error> ParseBwCompositeProvider(const std::string& xml,
                                                     const std::string& name,
                                                     const std::string& version) {
    tinyxml2::XMLDocument doc;
    if (auto parse_error = adt_utils::ParseXmlOrError(
            doc, xml, "BwReadCompositeProviderDetail", "", "Failed to parse HCPR XML")) {
        return Result<BwHcprDetail, Error>::Err(std::move(*parse_error));
    }
    const auto* root = doc.RootElement();
    if (root == nullptr || !HasLocalName(root, "compositeView")) {
        return Result<BwHcprDetail, Error>::Err(Error{
            "BwReadCompositeProviderDetail", "", std::nullopt,
            "SAP's answer for " + name + " is not a <compositeView> document", std::nullopt,
            ErrorCategory::Internal});
    }

    BwHcprDetail d;
    d.name = name;
    d.description = bw_element::Label(root, "endUserTexts");
    d.package_name = bw_element::PackageName(root);
    const auto* properties = FirstChildByLocalName(root, "tlogoProperties");
    d.info_area = atom_parser::ChildTextByLocalName(properties, "infoArea");
    if (d.description.empty()) {
        d.description = atom_parser::AttrByLocalName(properties, "description");
    }
    for (const auto* attr = root->FirstAttribute(); attr != nullptr; attr = attr->Next()) {
        const std::string_view key = attr->Name();
        if (key.find(':') != std::string_view::npos || key == "xmlns" || key == "name") continue;
        d.settings.emplace_back(std::string(key), attr->Value());
    }
    d.default_node = bw_element::NameFromReference(Attr(root, "defaultNode"));

    for (auto* child = root->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        const auto flattened = [child]() {
            std::map<std::string, std::string> values;
            bw_element::Flatten(child, "", values);
            // "@name" reads better as "name" for the element's own attributes.
            std::map<std::string, std::string> named;
            for (auto& [key, value] : values) {
                named[!key.empty() && key[0] == '@' ? key.substr(1) : key] = value;
            }
            return named;
        };
        if (HasLocalName(child, "viewNode")) {
            d.nodes.push_back(ParseNode(child, root, d.warnings));
        } else if (HasLocalName(child, "temporalFieldObject")) {
            d.temporal_field_objects.push_back(flattened());
        } else if (HasLocalName(child, "temporalJoinProvider")) {
            d.temporal_join_providers.push_back(flattened());
        } else if (HasLocalName(child, "temporalOperand")) {
            d.temporal_operands.push_back(flattened());
        } else if (HasLocalName(child, "dimension")) {
            d.dimensions.push_back(flattened());
        } else if (HasLocalName(child, "globalTemporalElement")) {
            d.global_temporal_elements.push_back(bw_element::ParseBwElement(child, root));
        } else if (HasLocalName(child, "requiredEntity")) {
            for (auto* el = child->FirstChildElement(); el != nullptr;
                 el = el->NextSiblingElement()) {
                if (HasLocalName(el, "element")) {
                    d.required_entity_elements.push_back(
                        bw_element::ParseBwElement(el, child));
                }
            }
        } else if (!HasLocalName(child, "endUserTexts") &&
                   !HasLocalName(child, "tlogoProperties")) {
            bw_element::Flatten(child, std::string(atom_parser::LocalName(child->Name())),
                                d.extra);
        }
    }
    d.header = bw_element::ReadHeader(root);
    bw_element::FindUnknownParts(root, bw_element::BwDocument::CompositeProvider, d.unknown_parts,
                                 d.extra);

    const BwHcprNode* top = nullptr;
    for (const auto& node : d.nodes) {
        if (node.name == d.default_node) top = &node;
    }
    if (top == nullptr && !d.nodes.empty()) {
        top = &d.nodes.back();
        if (!d.default_node.empty()) {
            d.warnings.push_back("HCPR " + name + ": default node " + d.default_node +
                                 " not found; fields are those of " + top->name);
        }
    }
    if (top != nullptr) {
        d.fields_node = top->name;
        d.fields = top->elements;
    }

    if (bw_element::IsActiveVersion(version) && d.nodes.empty()) {
        d.warnings.push_back("HCPR " + name + ": no view node recognised in SAP's answer");
    }
    return Result<BwHcprDetail, Error>::Ok(std::move(d));
}

Result<BwHcprDetail, Error> BwReadCompositeProviderDetail(IAdtSession& session,
                                                          const std::string& name,
                                                          const std::string& version,
                                                          const std::string& content_type) {
    std::string media_type;
    auto xml = bw_read::GetXml(
        session, BwObjectPath("HCPR", name, version),
        bw_read::Accepts(session, "HCPR", content_type, {BwDefaultMediaType("HCPR")}),
        "BwReadCompositeProviderDetail", "BW object", "HCPR " + name, &media_type);
    if (xml.IsErr()) {
        return Result<BwHcprDetail, Error>::Err(std::move(xml).Error());
    }
    auto detail = ParseBwCompositeProvider(xml.Value(), name, version);
    if (detail.IsErr()) return detail;
    auto value = std::move(detail).Value();
    value.media_type = media_type;
    value.raw_xml = xml.Value();
    return Result<BwHcprDetail, Error>::Ok(std::move(value));
}

}  // namespace erpl_adt

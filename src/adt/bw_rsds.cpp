#include <erpl_adt/adt/bw_rsds.hpp>

#include "adt_utils.hpp"
#include "atom_parser.hpp"
#include "bw_element.hpp"
#include "bw_read.hpp"
#include "xml_utils.hpp"
#include <erpl_adt/adt/bw_media_types.hpp>
#include <erpl_adt/core/url.hpp>
#include <tinyxml2.h>

#include <algorithm>
#include <initializer_list>
#include <string>
#include <string_view>

namespace erpl_adt {

namespace {

std::string BuildRsdsPath(const std::string& name, const std::string& source_system,
                          const std::string& version) {
    return "/sap/bw/modeling/rsds/" + UrlEncode(name) + "/" + UrlEncode(source_system) +
           "/" + UrlEncode(version);
}

using Element = tinyxml2::XMLElement;
using atom_parser::FirstChildByLocalName;
using atom_parser::HasLocalName;
using xml_utils::Attr;

using bw_element::DataAttributes;

// A reference to a field of a segment; the backend writes '/' as '$'.
std::string FieldName(std::string value) {
    value = bw_element::NameFromReference(std::move(value));
    std::replace(value.begin(), value.end(), '$', '/');
    return value;
}

std::map<std::string, std::string> Adapter(const Element* element) {
    auto adapter = DataAttributes(element);
    if (element == nullptr) return adapter;
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (!HasLocalName(child, "genericProperty")) continue;
        const auto key = Attr(child, "attribute");
        if (!key.empty()) adapter.emplace(key, Attr(child, "value"));
    }
    return adapter;
}

BwRsdsField ParseField(const Element* el, const Element* segment) {
    BwRsdsField field;
    field.segment_id = Attr(segment, "ID");
    field.name = Attr(el, "name");
    field.description = bw_element::Description(el);
    bw_element::ReadInlineType(el, field);
    field.key = bw_element::IsReferenced(segment, "keyField", field.name);
    field.name = FieldName(field.name);
    field.conversion_routine = Attr(el, "conversionRoutine");
    field.element = bw_element::ParseBwElement(el, segment);
    field.element.is_key = field.key;
    field.element.name = field.name;
    field.extra = field.element.extra;

    const auto* properties = FirstChildByLocalName(el, "fieldProperties");
    field.position = xml_utils::AttrIntOr(properties, "position", 0);
    field.output_length = xml_utils::AttrIntOr(properties, "outputLength", 0);
    const auto transfer = Attr(properties, "transfer");
    if (!transfer.empty()) field.transfer = transfer == "true";
    field.properties = DataAttributes(properties, {"position", "outputLength", "transfer"});
    return field;
}

}  // namespace

Result<BwRsdsDetail, Error> ParseBwRsds(const std::string& xml, const std::string& name,
                                        const std::string& source_system,
                                        const std::string& version) {
    tinyxml2::XMLDocument doc;
    if (auto parse_error = adt_utils::ParseXmlOrError(
            doc, xml, "BwReadRsdsDetail", "", "Failed to parse RSDS XML")) {
        return Result<BwRsdsDetail, Error>::Err(std::move(*parse_error));
    }

    const auto* root = doc.RootElement();
    if (!root) {
        return Result<BwRsdsDetail, Error>::Err(Error{
            "BwReadRsdsDetail", "", std::nullopt, "Empty RSDS response",
            std::nullopt, ErrorCategory::NotFound});
    }

    if (!HasLocalName(root, "dataSource")) {
        return Result<BwRsdsDetail, Error>::Err(Error{
            "BwReadRsdsDetail", "", std::nullopt,
            std::string("SAP's answer is not a <dataSource> document but <") +
                root->Name() + ">",
            std::nullopt, ErrorCategory::Internal});
    }

    // Shape: the backend's simple transformation RSO_RES_RSDS_ST10. The trial
    // system has no DataSource to capture.
    BwRsdsDetail detail;
    detail.name = name;
    detail.source_system_name = Attr(root, "sourceSystemName");
    detail.source_system =
        source_system.empty() ? detail.source_system_name : source_system;
    detail.type = Attr(root, "type");
    detail.application_component = Attr(root, "applicationComponent");
    for (const auto* attr = root->FirstAttribute(); attr != nullptr; attr = attr->Next()) {
        const std::string_view key = attr->Name();
        if (key.find(':') != std::string_view::npos || key == "xmlns" || key == "name") continue;
        detail.settings.emplace_back(std::string(key), attr->Value());
    }
    detail.description = bw_element::Label(root, "description");
    detail.package_name = bw_element::PackageName(root);
    detail.header = bw_element::ReadHeader(root);
    detail.delta_properties = DataAttributes(FirstChildByLocalName(root, "deltaProperties"));
    const auto delta = detail.delta_properties.find("delta");
    if (delta != detail.delta_properties.end()) detail.delta_process = delta->second;
    detail.generic_delta =
        DataAttributes(FirstChildByLocalName(root, "genericDeltaProperties"));
    detail.conversion_properties =
        DataAttributes(FirstChildByLocalName(root, "conversionProperties"));
    detail.adapter = Adapter(FirstChildByLocalName(root, "adapter"));

    for (auto* element = root->FirstChildElement(); element;
         element = element->NextSiblingElement()) {
        if (!HasLocalName(element, "segment")) continue;
        BwRsdsSegment segment;
        segment.id = Attr(element, "ID");
        segment.description = bw_element::Label(element, "description");
        segment.language_field = FieldName(Attr(element, "languageField"));
        segment.date_from_field = FieldName(Attr(element, "dateFromField"));
        segment.date_to_field = FieldName(Attr(element, "dateToField"));
        segment.technical =
            DataAttributes(FirstChildByLocalName(element, "technicalSegmentInfo"));
        detail.segments.push_back(std::move(segment));
        for (auto* el = element->FirstChildElement(); el; el = el->NextSiblingElement()) {
            if (!HasLocalName(el, "field") || Attr(el, "name").empty()) continue;
            detail.fields.push_back(ParseField(el, element));
        }
    }

    bw_element::FindUnknownParts(root, bw_element::BwDocument::DataSource, detail.unknown_parts,
                                 detail.extra);

    if (detail.fields.empty() && bw_element::IsActiveVersion(version)) {
        detail.warnings.push_back("RSDS " + name +
            ": no fields recognised in SAP's answer, although an active DataSource "
            "has some");
    }

    return Result<BwRsdsDetail, Error>::Ok(std::move(detail));
}

Result<BwRsdsDetail, Error> BwReadRsdsDetail(
    IAdtSession& session, const std::string& name,
    const std::string& source_system, const std::string& version,
    const std::string& content_type) {
    if (name.empty()) {
        return Result<BwRsdsDetail, Error>::Err(Error{
            "BwReadRsdsDetail", "", std::nullopt, "name must not be empty",
            std::nullopt, ErrorCategory::Validation});
    }
    if (source_system.empty()) {
        return Result<BwRsdsDetail, Error>::Err(Error{
            "BwReadRsdsDetail", "", std::nullopt,
            "source_system must not be empty", std::nullopt,
            ErrorCategory::Validation});
    }

    auto path = BuildRsdsPath(name, source_system, version);
    std::string media_type;
    auto xml_result = bw_read::GetXml(
        session, path,
        bw_read::Accepts(session, "RSDS", content_type, {BwDefaultMediaType("RSDS")}),
        "BwReadRsdsDetail", "BW DataSource", "RSDS " + name + " (" + source_system + ")", &media_type);
    if (xml_result.IsErr()) {
        return Result<BwRsdsDetail, Error>::Err(std::move(xml_result).Error());
    }

    auto detail = ParseBwRsds(xml_result.Value(), name, source_system, version);
    if (detail.IsErr()) return detail;
    auto value = std::move(detail).Value();
    value.media_type = media_type;
    value.raw_xml = xml_result.Value();
    return Result<BwRsdsDetail, Error>::Ok(std::move(value));
}

}  // namespace erpl_adt


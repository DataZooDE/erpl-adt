#include <erpl_adt/adt/bw_rsds.hpp>

#include "adt_utils.hpp"
#include "atom_parser.hpp"
#include "bw_element.hpp"
#include "bw_read.hpp"
#include "bw_rsds_tables.hpp"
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

std::vector<BwAtomLink> Links(const Element* element) {
    std::vector<BwAtomLink> links;
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (HasLocalName(child, "adtLink")) links.push_back(bw_element::ParseAtomLink(child));
    }
    return links;
}

std::vector<BwRsdsGenericProperty> GenericProperties(const Element* element) {
    std::vector<BwRsdsGenericProperty> properties;
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (!HasLocalName(child, "genericProperty")) continue;
        properties.push_back({Attr(child, "attribute"), Attr(child, "value")});
    }
    return properties;
}

template <typename Owner, typename Texts>
void ReadTexts(const Element* element, const Texts& texts, Owner& out) {
    for (const auto& a : texts) out.*(a.member) = Attr(element, a.xml);
}

template <typename Owner, typename Flags>
void ReadFlags(const Element* element, const std::string& path, const Flags& flags, Owner& out,
               std::map<std::string, std::string>& extra) {
    for (const auto& a : flags) {
        out.*(a.member) = bw_element::OptBool(Attr(element, a.xml), path + "@" + a.xml, extra);
    }
}

BwRsdsSegmentMapping ParseSegmentMapping(const Element* element,
                                         std::map<std::string, std::string>& extra) {
    BwRsdsSegmentMapping mapping;
    mapping.id = Attr(element, "ID");
    mapping.external_id = Attr(element, "externalID");
    mapping.generic_property = GenericProperties(element);
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (HasLocalName(child, "artefactHANA")) {
            mapping.artefact_hana = BwRsdsArtefactHana{Attr(child, "semantics"),
                                                       Attr(child, "category"),
                                                       Attr(child, "name"), Attr(child, "status")};
        }
        if (!HasLocalName(child, "fieldMapping")) continue;
        const std::string path = "adapter.segmentMapping.fieldMapping";
        BwRsdsFieldMapping field;
        ReadTexts(child, bw_rsds::kFieldMappingTexts, field);
        ReadFlags(child, path, bw_rsds::kFieldMappingFlags, field, extra);
        for (const auto& a : bw_rsds::kFieldMappingInts) {
            field.*(a.member) = bw_element::OptInt(Attr(child, a.xml), path + "@" + a.xml, extra);
        }
        field.generic_property = GenericProperties(child);
        mapping.field_mapping.push_back(std::move(field));
    }
    return mapping;
}

std::optional<BwRsdsAdapter> ParseAdapter(const Element* element,
                                          std::map<std::string, std::string>& extra) {
    if (element == nullptr) return std::nullopt;
    BwRsdsAdapter adapter;
    adapter.kind = bw_element::XsiType(element);
    ReadTexts(element, bw_rsds::kAdapterTexts, adapter);
    ReadFlags(element, "adapter", bw_rsds::kAdapterFlags, adapter, extra);
    adapter.generic_property = GenericProperties(element);
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (HasLocalName(child, "segmentMapping")) {
            adapter.segment_mapping.push_back(ParseSegmentMapping(child, extra));
        }
        if (!HasLocalName(child, "admissibleAttributes")) continue;
        for (auto* a = child->FirstChildElement(); a != nullptr; a = a->NextSiblingElement()) {
            adapter.admissible_attributes[std::string(atom_parser::LocalName(a->Name()))] =
                a->GetText() != nullptr ? a->GetText() : "";
        }
    }
    return adapter;
}

// The root attributes and the blocks below the root, apart from the segments
// and the adapter.
void ReadRoot(const Element* root, BwRsdsDetail& d) {
    const auto flag = [&](const Element* element, const char* name, const char* key) {
        return bw_element::OptBool(Attr(element, name), key, d.extra);
    };
    d.document_source_system = Attr(root, "sourceSystem");
    d.data_reconciliation = Attr(root, "dataReconciliation");
    d.duplicate_records = Attr(root, "duplicateRecords");
    d.hybrid_access = Attr(root, "hybridAccess");
    d.direct_access = Attr(root, "directAccess");
    d.opening_balance = Attr(root, "openingBalance");
    d.extended_table = flag(root, "extendedTable", "extendedTable");
    d.psa_in_char_format = flag(root, "psaInCharFormat", "psaInCharFormat");
    d.description_text = bw_element::LocalizedText(root, "description");
    d.tlogo_properties = bw_element::ParseTlogo(root);
    d.generic_property = GenericProperties(root);

    if (const auto* e = FirstChildByLocalName(root, "deltaProperties")) {
        BwRsdsDeltaProperties p;
        p.delta = Attr(e, "delta");
        p.zero_downtime = flag(e, "zeroDowntime", "deltaProperties@zeroDowntime");
        p.init_without_data = flag(e, "initWithoutData", "deltaProperties@initWithoutData");
        p.real_time = flag(e, "realTime", "deltaProperties@realTime");
        d.delta_process = p.delta;
        d.delta_properties = std::move(p);
    }
    if (const auto* e = FirstChildByLocalName(root, "genericDeltaProperties")) {
        d.generic_delta_properties = BwRsdsGenericDeltaProperties{
            Attr(e, "genDeltaField"), Attr(e, "genDeltaType"), Attr(e, "timeZone"),
            Attr(e, "upperBound"), Attr(e, "lowerBound")};
    }
    if (const auto* e = FirstChildByLocalName(root, "conversionProperties")) {
        d.conversion_properties = BwRsdsConversionProperties{
            Attr(e, "thousandSeparator"), Attr(e, "decimalCharacter"),
            Attr(e, "conversionLanguage")};
    }
    if (const auto* e = FirstChildByLocalName(root, "contentInfo")) {
        d.content_info = BwRsdsContentInfo{Attr(e, "contentVersion"), Attr(e, "contentType")};
    }
    if (const auto* e = FirstChildByLocalName(root, "technicalHeaderInfo")) {
        d.technical_header_info = BwRsdsTechnicalHeaderInfo{
            Attr(e, "sizeCategoryPsa"),      Attr(e, "dataClassPsa"),
            Attr(e, "applicationStructure"), Attr(e, "characterStructure"),
            Attr(e, "generatedProgram"),     Attr(e, "primarySegmentID"),
            Links(e)};
    }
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
    ReadRoot(root, detail);
    detail.adapter = ParseAdapter(FirstChildByLocalName(root, "adapter"), detail.extra);

    for (auto* element = root->FirstChildElement(); element;
         element = element->NextSiblingElement()) {
        if (!HasLocalName(element, "segment")) continue;
        BwRsdsSegment segment;
        segment.id = Attr(element, "ID");
        segment.description = bw_element::Label(element, "description");
        segment.language_field = FieldName(Attr(element, "languageField"));
        segment.date_from_field = FieldName(Attr(element, "dateFromField"));
        segment.date_to_field = FieldName(Attr(element, "dateToField"));
        segment.description_text = bw_element::LocalizedText(element, "description");
        if (const auto* e = FirstChildByLocalName(element, "technicalSegmentInfo")) {
            segment.technical_segment_info = BwRsdsTechnicalSegmentInfo{
                Attr(e, "psaVersion"),         Attr(e, "psaName"),
                Attr(e, "psaTechnicalName"),   Attr(e, "characterStructure"),
                Attr(e, "applicationStructure"), Links(e)};
        }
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


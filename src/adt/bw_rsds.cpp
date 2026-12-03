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
#include <string>

namespace erpl_adt {

namespace {

std::string BuildRsdsPath(const std::string& name, const std::string& source_system,
                          const std::string& version) {
    return "/sap/bw/modeling/rsds/" + UrlEncode(name) + "/" + UrlEncode(source_system) +
           "/" + UrlEncode(version);
}

}  // namespace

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
    auto xml_result = bw_read::GetXml(
        session, path, {content_type.empty() ? BwDefaultMediaType("RSDS") : content_type},
        "BwReadRsdsDetail", "BW DataSource", "RSDS " + name + " (" + source_system + ")");
    if (xml_result.IsErr()) {
        return Result<BwRsdsDetail, Error>::Err(std::move(xml_result).Error());
    }

    tinyxml2::XMLDocument doc;
    const auto& xml = xml_result.Value();
    if (auto parse_error = adt_utils::ParseXmlOrError(
            doc, xml, "BwReadRsdsDetail", path, "Failed to parse RSDS XML")) {
        return Result<BwRsdsDetail, Error>::Err(std::move(*parse_error));
    }

    const auto* root = doc.RootElement();
    if (!root) {
        return Result<BwRsdsDetail, Error>::Err(Error{
            "BwReadRsdsDetail", path, std::nullopt, "Empty RSDS response",
            std::nullopt, ErrorCategory::NotFound});
    }

    if (!atom_parser::HasLocalName(root, "dataSource")) {
        return Result<BwRsdsDetail, Error>::Err(Error{
            "BwReadRsdsDetail", path, std::nullopt,
            std::string("SAP's answer is not a <dataSource> document but <") +
                root->Name() + ">",
            std::nullopt, ErrorCategory::Internal});
    }

    // Shape: the backend's simple transformation RSO_RES_RSDS_ST10. The trial
    // system has no DataSource to capture.
    BwRsdsDetail detail;
    detail.name = name;
    detail.source_system = source_system;
    detail.description = bw_element::Label(root, "description");
    detail.package_name = bw_element::PackageName(root);

    for (auto* segment = root->FirstChildElement(); segment;
         segment = segment->NextSiblingElement()) {
        if (!atom_parser::HasLocalName(segment, "segment")) {
            continue;
        }
        for (auto* el = segment->FirstChildElement(); el; el = el->NextSiblingElement()) {
            if (!atom_parser::HasLocalName(el, "field")) continue;
            BwRsdsField field;
            field.segment_id = xml_utils::Attr(segment, "ID");
            field.name = xml_utils::Attr(el, "name");
            if (field.name.empty()) continue;
            field.description = bw_element::Description(el);
            bw_element::ReadInlineType(el, field);
            field.key = bw_element::IsReferenced(segment, "keyField", field.name);
            // The backend writes '/' in a field name as '$'.
            std::replace(field.name.begin(), field.name.end(), '$', '/');
            detail.fields.push_back(std::move(field));
        }
    }

    if (detail.fields.empty() && bw_element::IsActiveVersion(version)) {
        detail.warnings.push_back("RSDS " + name +
            ": no fields recognised in SAP's answer, although an active DataSource "
            "has some");
    }

    return Result<BwRsdsDetail, Error>::Ok(std::move(detail));
}

}  // namespace erpl_adt


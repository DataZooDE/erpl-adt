#include <erpl_adt/adt/bw_xref.hpp>

#include "adt_utils.hpp"
#include "atom_parser.hpp"
#include "xml_utils.hpp"
#include <erpl_adt/adt/bw_hints.hpp>
#include <erpl_adt/core/url.hpp>
#include <tinyxml2.h>

#include <string>

namespace erpl_adt {

namespace {

const char* kBwXrefPath = "/sap/bw/modeling/repo/is/xref";

// The discovery template does not list maxSize, but CL_RSO_RES_IS_XREF reads it
// ($top, sent before, has no effect).
std::string WithLimit(std::string url, const BwXrefOptions& options) {
    if (options.max_results > 0) {
        url += (url.find('?') == std::string::npos ? "?" : "&");
        url += "maxSize=" + std::to_string(options.max_results);
    }
    return url;
}

std::string BuildXrefUrl(const BwXrefOptions& options) {
    if (options.endpoint_override.has_value() &&
        !options.endpoint_override->empty()) {
        return WithLimit(*options.endpoint_override, options);
    }

    std::string url = std::string(kBwXrefPath) +
        "?objectType=" + UrlEncode(options.object_type) +
        "&objectName=" + UrlEncode(options.object_name);
    if (options.object_version.has_value()) {
        url += "&objectVersion=" + UrlEncode(*options.object_version);
    }
    if (options.association.has_value()) {
        url += "&association=" + UrlEncode(*options.association);
    }
    if (options.associated_object_type.has_value()) {
        url += "&associatedObjectType=" + UrlEncode(*options.associated_object_type);
    }
    return WithLimit(std::move(url), options);
}

std::string AssociationLabel(const std::string& code) {
    if (code == "001") return "Used by";
    if (code == "002") return "Uses";
    if (code == "003") return "Depends on";
    if (code == "004") return "Required by";
    if (code == "005") return "Part of";
    if (code == "006") return "Contains";
    return code;
}

Result<BwXrefResponse, Error> ParseXrefResponse(
    std::string_view xml) {
    tinyxml2::XMLDocument doc;
    if (auto parse_error = adt_utils::ParseXmlOrError(
            doc, xml, "BwGetXrefs", kBwXrefPath,
            "Failed to parse BW xref response XML")) {
        return Result<BwXrefResponse, Error>::Err(
            std::move(*parse_error));
    }

    auto* root = doc.RootElement();
    if (!atom_parser::HasLocalName(root, "feed")) {
        // A logon page answers HTTP 200 too; it is not a list without entries.
        return Result<BwXrefResponse, Error>::Err(Error{
            "BwGetXrefs", kBwXrefPath, std::nullopt,
            std::string("The answer is no Atom feed, its root is ") +
                (root != nullptr ? "<" + std::string(root->Name()) + ">" : "missing"),
            std::nullopt, ErrorCategory::Internal});
    }

    BwXrefResponse response;
    response.feed_incomplete =
        xml_utils::AttrAny(root, "bwModel:feedIncomplete", "feedIncomplete") == "true";

    // Atom feed: <feed> -> <entry> elements
    for (auto* entry = root->FirstChildElement(); entry;
         entry = entry->NextSiblingElement()) {
        const char* entry_name = entry->Name();
        if (!entry_name) continue;

        std::string name_str(entry_name);
        bool is_entry = (name_str == "entry" ||
                         name_str.find(":entry") != std::string::npos);
        if (!is_entry) continue;

        BwXrefEntry r;

        for (auto* child = entry->FirstChildElement(); child;
             child = child->NextSiblingElement()) {
            const char* child_name = child->Name();
            if (!child_name) continue;
            std::string cn(child_name);

            if (cn == "title" || cn.find(":title") != std::string::npos) {
                if (child->GetText()) r.description = child->GetText();
            } else if (cn == "id" || cn.find(":id") != std::string::npos) {
                if (child->GetText()) r.uri = child->GetText();
            } else if (cn == "content" || cn.find(":content") != std::string::npos) {
                auto* props = child->FirstChildElement();
                if (props) {
                    r.name = xml_utils::AttrAny(props, "bwModel:objectName", "objectName");
                    r.type = xml_utils::AttrAny(props, "bwModel:objectType", "objectType");
                    r.subtype = xml_utils::AttrAny(props, "bwModel:objectSubtype", "objectSubtype");
                    r.version = xml_utils::AttrAny(props, "bwModel:objectVersion", "objectVersion");
                    r.status = xml_utils::AttrAny(props, "bwModel:objectStatus", "objectStatus");
                    r.association_type = xml_utils::AttrAny(props, "bwModel:associationType", "associationType");
                    if (r.description.empty()) {
                        r.description = xml_utils::AttrAny(props, "bwModel:objectDesc", "objectDesc");
                    }
                }
            } else if (cn == "link" || cn.find(":link") != std::string::npos) {
                const char* rel = child->Attribute("rel");
                if (rel && std::string(rel) == "self") {
                    const char* href = child->Attribute("href");
                    if (href && r.uri.empty()) r.uri = href;
                }
            }
        }

        if (!r.name.empty()) {
            r.association_label = AssociationLabel(r.association_type);
            response.entries.push_back(std::move(r));
        }
    }

    return Result<BwXrefResponse, Error>::Ok(std::move(response));
}

} // anonymous namespace

Result<BwXrefResponse, Error> BwGetXrefsDetailed(
    IAdtSession& session,
    const BwXrefOptions& options) {
    if (options.object_type.empty()) {
        return Result<BwXrefResponse, Error>::Err(Error{
            "BwGetXrefs", kBwXrefPath, std::nullopt,
            "Object type must not be empty", std::nullopt});
    }
    if (options.object_name.empty()) {
        return Result<BwXrefResponse, Error>::Err(Error{
            "BwGetXrefs", kBwXrefPath, std::nullopt,
            "Object name must not be empty", std::nullopt});
    }

    auto url = BuildXrefUrl(options);

    HttpHeaders headers;
    headers["Accept"] = "application/atom+xml";

    auto response = session.Get(url, headers);
    if (response.IsErr()) {
        return Result<BwXrefResponse, Error>::Err(
            std::move(response).Error());
    }

    const auto& http = response.Value();
    if (http.status_code != 200) {
        auto error = Error::FromHttpStatus("BwGetXrefs", url, http.status_code, http.body);
        AddBwHint(error);
        return Result<BwXrefResponse, Error>::Err(std::move(error));
    }

    auto parsed = ParseXrefResponse(http.body);
    if (parsed.IsErr()) return parsed;
    auto found = std::move(parsed).Value();
    // Another release may not know maxSize either.
    const auto limit = static_cast<size_t>(options.max_results > 0 ? options.max_results : 0);
    if (limit > 0 && found.entries.size() > limit) {
        found.entries.resize(limit);
        found.feed_incomplete = true;
    }
    return Result<BwXrefResponse, Error>::Ok(std::move(found));
}

Result<std::vector<BwXrefEntry>, Error> BwGetXrefs(
    IAdtSession& session,
    const BwXrefOptions& options) {
    return BwGetXrefsDetailed(session, options).Map(
        [](BwXrefResponse&& found) { return std::move(found.entries); });
}

} // namespace erpl_adt

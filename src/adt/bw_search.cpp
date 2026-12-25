#include <erpl_adt/adt/bw_search.hpp>

#include "atom_parser.hpp"
#include "adt_utils.hpp"
#include "xml_utils.hpp"
#include <erpl_adt/adt/bw_hints.hpp>
#include <erpl_adt/core/url.hpp>
#include <tinyxml2.h>

#include <algorithm>
#include <cctype>
#include <map>
#include <regex>
#include <string>

namespace erpl_adt {

namespace {

const char* kBwSearchPath = "/sap/bw/modeling/repo/is/bwsearch";

void AppendParam(std::string& url, const char* name,
                  const std::optional<std::string>& value) {
    if (value.has_value()) {
        url += "&";
        url += name;
        url += "=";
        url += UrlEncode(*value);
    }
}

Error FilterError(const std::string& message) {
    return Error{"BwSearchObjects", kBwSearchPath, std::nullopt, message, std::nullopt,
                 ErrorCategory::Validation};
}

// "2020-01-31" or "20200131" to the first or last second of the day; a full
// timestamp stays as it is.
Result<void, Error> ToTimestamp(std::optional<std::string>& date, const char* time_of_day) {
    static const std::regex kTimestamp(R"(\d{4}-\d\d-\d\dT\d\d:\d\d:\d\dZ)");
    static const std::regex kDay(R"((\d{4})-?(\d\d)-?(\d\d))");
    if (!date.has_value() || std::regex_match(*date, kTimestamp)) {
        return Result<void, Error>::Ok();
    }
    std::smatch day;
    if (!std::regex_match(*date, day, kDay)) {
        return Result<void, Error>::Err(FilterError(
            "'" + *date + "' is not a date: use YYYY-MM-DD or YYYY-MM-DDThh:mm:ssZ"));
    }
    std::string value = day[1].str();
    value += "-" + day[2].str() + "-" + day[3].str() + "T" + time_of_day + "Z";
    date = value;
    return Result<void, Error>::Ok();
}

Result<void, Error> PreparePeriod(std::optional<std::string>& from,
                                  std::optional<std::string>& to) {
    auto result = ToTimestamp(from, "00:00:00");
    if (result.IsErr()) return result;
    result = ToTimestamp(to, "23:59:59");
    if (result.IsErr()) return result;
    // Without an upper limit the backend compares for equality.
    if (from.has_value() && !to.has_value()) to = "9999-12-31T23:59:59Z";
    return result;
}

std::string BuildSearchUrl(const BwSearchOptions& options) {
    if (options.endpoint_override.has_value() &&
        !options.endpoint_override->empty()) {
        return *options.endpoint_override;
    }

    std::string url = std::string(kBwSearchPath) +
        "?searchTerm=" + UrlEncode(options.query) +
        "&maxSize=" + std::to_string(options.max_results);
    AppendParam(url, "objectType", options.object_type);
    AppendParam(url, "objectSubType", options.object_sub_type);
    AppendParam(url, "objectStatus", options.object_status);
    AppendParam(url, "objectVersion", options.object_version);
    AppendParam(url, "changedBy", options.changed_by);
    AppendParam(url, "changedOnFrom", options.changed_on_from);
    AppendParam(url, "changedOnTo", options.changed_on_to);
    AppendParam(url, "createdBy", options.created_by);
    AppendParam(url, "createdOnFrom", options.created_on_from);
    AppendParam(url, "createdOnTo", options.created_on_to);
    AppendParam(url, "dependsOnObjectName", options.depends_on_name);
    AppendParam(url, "dependsOnObjectType", options.depends_on_type);
    AppendParam(url, "infoArea", options.info_area);
    if (options.search_in_description) {
        url += "&searchInDescription=true";
    }
    if (!options.search_in_name) {
        url += "&searchInName=false";
    }
    return url;
}

Result<BwSearchResponse, Error> ParseSearchResponse(
    std::string_view xml) {
    tinyxml2::XMLDocument doc;
    if (auto parse_error = adt_utils::ParseXmlOrError(
            doc, xml, "BwSearchObjects", kBwSearchPath,
            "Failed to parse BW search response XML")) {
        return Result<BwSearchResponse, Error>::Err(
            std::move(*parse_error));
    }

    auto* root = doc.RootElement();
    if (!atom_parser::HasLocalName(root, "feed")) {
        // A logon page answers HTTP 200 too; it is not a list without entries.
        return Result<BwSearchResponse, Error>::Err(Error{
            "BwSearchObjects", kBwSearchPath, std::nullopt,
            std::string("The answer is no Atom feed, its root is ") +
                (root != nullptr ? "<" + std::string(root->Name()) + ">" : "missing"),
            std::nullopt, ErrorCategory::Internal});
    }

    BwSearchResponse response;
    response.feed_incomplete =
        xml_utils::AttrAny(root, "bwModel:feedIncomplete", "feedIncomplete") == "true";

    // Atom feed: <feed> -> <entry> elements
    for (auto* entry = root->FirstChildElement(); entry;
         entry = entry->NextSiblingElement()) {
        if (!atom_parser::HasLocalName(entry, "entry")) continue;

        BwSearchResult r;

        r.description = atom_parser::ChildTextByLocalName(entry, "title");
        r.uri = atom_parser::ChildTextByLocalName(entry, "id");

        if (const auto* props = atom_parser::AtomEntryProperties(entry)) {
            r.name = xml_utils::AttrAny(props, "bwModel:objectName", "objectName");
            r.type = xml_utils::AttrAny(props, "bwModel:objectType", "objectType");
            r.subtype = xml_utils::AttrAny(props, "bwModel:objectSubtype", "objectSubtype");
            r.version = xml_utils::AttrAny(props, "bwModel:objectVersion", "objectVersion");
            r.status = xml_utils::AttrAny(props, "bwModel:objectStatus", "objectStatus");
            r.technical_name = xml_utils::AttrAny(props, "bwModel:technicalObjectName", "technicalObjectName");
            r.last_changed = xml_utils::AttrAny(props, "bwModel:lastChangedAt", "lastChangedAt");
            if (r.description.empty()) {
                r.description = xml_utils::AttrAny(props, "bwModel:objectDesc", "objectDesc");
            }
        }

        for (auto* child = entry->FirstChildElement(); child;
             child = child->NextSiblingElement()) {
            if (!atom_parser::HasLocalName(child, "link")) {
                continue;
            }
            const char* rel = child->Attribute("rel");
            if (rel && std::string(rel) == "self") {
                const char* href = child->Attribute("href");
                if (href && r.uri.empty()) {
                    r.uri = href;
                }
            }
        }

        if (!r.name.empty()) {
            response.results.push_back(std::move(r));
        }
    }

    return Result<BwSearchResponse, Error>::Ok(std::move(response));
}

} // anonymous namespace

Result<void, Error> BwPrepareSearchFilters(BwSearchOptions& options) {
    if (options.object_status.has_value()) {
        static const std::map<std::string, std::string> kStatus = {
            {"act", "active"},  {"active", "active"}, {"ina", "inactive"},
            {"inactive", "inactive"}, {"off", "off"}, {"prd", "productive"},
            {"productive", "productive"}};
        auto status = *options.object_status;
        std::transform(status.begin(), status.end(), status.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        const auto known = kStatus.find(status);
        if (known == kStatus.end()) {
            return Result<void, Error>::Err(FilterError(
                "Unknown status '" + *options.object_status +
                "': use active, inactive, off or productive"));
        }
        options.object_status = known->second;
    }

    if ((options.depends_on_name.has_value() || options.depends_on_type.has_value()) &&
        options.depends_on_type != "HAOB") {
        auto error = FilterError(
            "The BW search finds dependent objects of HANA objects (type HAOB) only; for other "
            "types it ignores the filter and returns everything");
        error.hint = "'erpl-adt bw xref " + options.depends_on_type.value_or("<type>") + " " +
                     options.depends_on_name.value_or("<name>") +
                     "' lists the objects that use a BW object.";
        return Result<void, Error>::Err(std::move(error));
    }

    auto result = PreparePeriod(options.changed_on_from, options.changed_on_to);
    if (result.IsErr()) return result;
    return PreparePeriod(options.created_on_from, options.created_on_to);
}

Result<BwSearchResponse, Error> BwSearchObjectsDetailed(
    IAdtSession& session,
    const BwSearchOptions& options) {
    if (options.query.empty()) {
        return Result<BwSearchResponse, Error>::Err(Error{
            "BwSearchObjects", kBwSearchPath, std::nullopt,
            "Search query must not be empty", std::nullopt});
    }

    auto url = BuildSearchUrl(options);

    HttpHeaders headers;
    headers["Accept"] = "application/atom+xml";

    auto response = session.Get(url, headers);
    if (response.IsErr()) {
        return Result<BwSearchResponse, Error>::Err(
            std::move(response).Error());
    }

    const auto& http = response.Value();
    // Object types the search does not index (process chains, hierarchies) end
    // in a short dump instead of an empty result.
    if (http.status_code == 500 && options.object_type.has_value() &&
        http.body.find("not activated") == std::string::npos &&
        (*options.object_type == "RSPC" || *options.object_type == "HIER" ||
         http.body.find("Invalid value in the dynamic table") != std::string::npos)) {
        Error error{"BwSearchObjects", kBwSearchPath, http.status_code,
                    "BW search on this system does not support the object type '" +
                        *options.object_type + "'",
                    std::nullopt, ErrorCategory::Validation};
        error.hint = "Search types include IOBJ, ADSO, TRFN, DTPA, CUBE, MPRO, HCPR, "
                     "RSDS and ELEM.";
        return Result<BwSearchResponse, Error>::Err(std::move(error));
    }
    if (http.status_code != 200) {
        auto error = Error::FromHttpStatus("BwSearchObjects", url, http.status_code, http.body);
        AddBwHint(error);
        return Result<BwSearchResponse, Error>::Err(std::move(error));
    }

    auto parsed = ParseSearchResponse(http.body);
    if (parsed.IsErr()) return parsed;
    auto found = std::move(parsed).Value();
    // With a version filter the backend asks for no more than maxSize objects
    // and cannot know that there are more: it never sets feedIncomplete then.
    if (options.object_version.has_value() && options.max_results > 0 &&
        found.results.size() >= static_cast<size_t>(options.max_results)) {
        found.feed_incomplete = true;
    }
    return Result<BwSearchResponse, Error>::Ok(std::move(found));
}

Result<std::vector<BwSearchResult>, Error> BwSearchObjects(
    IAdtSession& session,
    const BwSearchOptions& options) {
    auto response = BwSearchObjectsDetailed(session, options);
    if (response.IsErr()) {
        return Result<std::vector<BwSearchResult>, Error>::Err(response.Error());
    }
    return Result<std::vector<BwSearchResult>, Error>::Ok(
        std::move(response.Value().results));
}

} // namespace erpl_adt

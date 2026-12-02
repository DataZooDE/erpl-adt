#include <erpl_adt/adt/search.hpp>

#include "adt_utils.hpp"
#include "atom_parser.hpp"
#include <erpl_adt/core/url.hpp>
#include <tinyxml2.h>

#include <string>

namespace erpl_adt {

namespace {

const char* kSearchPath = "/sap/bc/adt/repository/informationsystem/search";

std::string BuildSearchUrl(const SearchOptions& options) {
    std::string url = std::string(kSearchPath) +
        "?operation=quickSearch&query=" + UrlEncode(options.query) +
        "&maxResults=" + std::to_string(options.max_results);
    if (options.object_type.has_value()) {
        url += "&objectType=" + UrlEncode(*options.object_type);
    }
    return url;
}

Result<std::vector<SearchResult>, Error> ParseSearchResponse(
    std::string_view xml) {
    return adt_utils::ParseXmlWithRoot<std::vector<SearchResult>>(
        xml, "SearchObjects", kSearchPath,
        "Failed to parse search response XML",
        [](const tinyxml2::XMLElement* root) {
            // Anything else with HTTP 200 (a logon page) is not "no hits".
            if (!atom_parser::HasLocalName(root, "objectReferences")) {
                return Result<std::vector<SearchResult>, Error>::Err(Error{
                    "SearchObjects", kSearchPath, std::nullopt,
                    std::string("The answer is no list of objects, its root is <") +
                        root->Name() + ">",
                    std::nullopt, ErrorCategory::Internal});
            }
            std::vector<SearchResult> results;

            // Iterate over all child elements (objectReference with ns prefix).
            for (auto* el = root->FirstChildElement(); el;
                 el = el->NextSiblingElement()) {
                SearchResult r;
                r.uri = atom_parser::AttrByLocalName(el, "uri");
                r.type = atom_parser::AttrByLocalName(el, "type");
                r.name = atom_parser::AttrByLocalName(el, "name");
                r.description = atom_parser::AttrByLocalName(el, "description");
                r.package_name = atom_parser::AttrByLocalName(el, "packageName");
                if (!r.name.empty()) {
                    results.push_back(std::move(r));
                }
            }

            return Result<std::vector<SearchResult>, Error>::Ok(std::move(results));
        });
}

} // anonymous namespace

Result<std::vector<SearchResult>, Error> SearchObjects(
    IAdtSession& session,
    const SearchOptions& options) {
    if (options.query.empty()) {
        return Result<std::vector<SearchResult>, Error>::Err(Error{
            "SearchObjects", kSearchPath, std::nullopt,
            "Search query must not be empty", std::nullopt});
    }

    auto url = BuildSearchUrl(options);
    auto response = session.Get(url);
    if (response.IsErr()) {
        return Result<std::vector<SearchResult>, Error>::Err(
            std::move(response).Error());
    }

    const auto& http = response.Value();
    if (http.status_code != 200) {
        return Result<std::vector<SearchResult>, Error>::Err(
            Error::FromHttpStatus("SearchObjects", url, http.status_code, http.body));
    }

    return ParseSearchResponse(http.body);
}

} // namespace erpl_adt

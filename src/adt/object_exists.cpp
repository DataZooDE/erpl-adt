#include <erpl_adt/adt/object_exists.hpp>

#include <erpl_adt/adt/search.hpp>
#include <erpl_adt/adt/source.hpp>
#include <erpl_adt/core/url.hpp>

#include "adt_utils.hpp"

namespace erpl_adt {

namespace {

// Does the repository search know an object with exactly this URI?
// A source URI (".../zfoo/source/main") is looked up by its object.
Result<bool, Error> FoundBySearch(IAdtSession& session, const std::string& given) {
    auto uri = given.substr(0, given.find_first_of("?#"));
    if (auto owner = DeriveObjectUriFromSourceUri(uri)) uri = std::move(*owner);
    const auto wanted = UrlDecode(uri);
    const auto slash = uri.find_last_of('/');
    SearchOptions options;
    options.query = UrlDecode(uri.substr(slash == std::string::npos ? 0 : slash + 1));
    options.max_results = 1000;
    auto hits = SearchObjects(session, options);
    if (hits.IsErr()) return Result<bool, Error>::Err(std::move(hits).Error());
    for (const auto& hit : hits.Value()) {
        if (adt_utils::IEquals(UrlDecode(hit.uri), wanted)) return Result<bool, Error>::Ok(true);
    }
    if (hits.Value().size() >= static_cast<size_t>(options.max_results)) {
        // The limit cuts before the list is sorted: the object can be missing here.
        return Result<bool, Error>::Err(Error{"EnsureObjectExists", uri, std::nullopt,
                                              "too many names match", std::nullopt,
                                              ErrorCategory::Internal});
    }
    return Result<bool, Error>::Ok(false);
}

}  // namespace

Result<void, Error> EnsureObjectExists(IAdtSession& session,
                                       const std::string& uri,
                                       const std::string& operation,
                                       const std::string& what) {
    HttpHeaders headers;
    headers["Accept"] = "application/*";

    auto response = session.Get(uri, headers);
    if (response.IsErr()) {
        // A transport failure is not evidence of absence.
        return Result<void, Error>::Err(std::move(response).Error());
    }

    const auto& http = response.Value();
    if (http.status_code == 200) {
        return Result<void, Error>::Ok();
    }
    if (http.status_code == 404) {
        auto error = Error::NotFound(operation, uri, what + " does not exist", http.body);
        if (error.not_found != NotFoundKind::ObjectMissing) {
            auto found = FoundBySearch(session, uri);
            if (found.IsErr()) {
                error.message = what + " was not found, and the repository search that could "
                                       "confirm it failed: " + found.Error().message;
                return Result<void, Error>::Err(std::move(error));
            }
            if (found.Value()) return Result<void, Error>::Ok();
            error.message = what + " does not exist";
            error.hint = std::nullopt;
            error.not_found = NotFoundKind::ObjectMissing;
        }
        error.hint = "Check the name and, for an object URI, that it is the "
                     "one 'search' returned.";
        return Result<void, Error>::Err(std::move(error));
    }

    // Anything else (403 on a protected object, 500, ...) is reported as it
    // came: the caller should see the real reason rather than "missing".
    return Result<void, Error>::Err(
        Error::FromHttpStatus(operation, uri, http.status_code, http.body));
}

}  // namespace erpl_adt

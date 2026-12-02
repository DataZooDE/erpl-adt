#pragma once

#include <erpl_adt/adt/bw_discovery.hpp>
#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <map>
#include <string>
#include <string_view>

namespace erpl_adt {

using BwTemplateParams = std::map<std::string, std::string>;

// Expand a BW/ADT URI template (RFC6570 subset: {var}, {?a,b,c}).
// A path variable without a value and a query parameter the template does not
// list are errors (Validation), not left out: a dropped filter would return
// more than was asked for.
[[nodiscard]] Result<std::string, Error> BwExpandUriTemplate(
    std::string_view uri_template,
    const BwTemplateParams& path_params,
    const BwTemplateParams& query_params);

// Resolve endpoint from already-fetched discovery and expand it.
// `rel` selects which of a type's templates to use ("self",
// "latest-version"); empty means "first match", the historical behaviour.
[[nodiscard]] Result<std::string, Error> BwResolveAndExpandEndpoint(
    const BwDiscoveryResult& discovery,
    const std::string& scheme,
    const std::string& term,
    const BwTemplateParams& path_params,
    const BwTemplateParams& query_params,
    const std::string& rel = "");

// Fetch discovery, resolve endpoint and expand it.
[[nodiscard]] Result<std::string, Error> BwDiscoverResolveAndExpandEndpoint(
    IAdtSession& session,
    const std::string& scheme,
    const std::string& term,
    const BwTemplateParams& path_params,
    const BwTemplateParams& query_params,
    const std::string& rel = "");

} // namespace erpl_adt

#include "bw_read.hpp"

#include "adt_utils.hpp"
#include <erpl_adt/adt/bw_discovery.hpp>
#include <erpl_adt/adt/bw_hints.hpp>

#include <algorithm>
#include <cctype>
#include <optional>
#include <regex>

namespace erpl_adt {
namespace bw_read {

namespace {

// Measured: 406 (RSO_RES_FRMW 013) and 415 (009) carry the served type in
// T100KEY-V1, once bare ("vnd.sap-bw-modeling.iobj-v2_3_0"), once complete.
// Variables hold 50 characters, so the end can be cut off, and SAP puts "..."
// into the middle of longer ones; those do not match.
std::optional<std::string> ServedMediaType(const std::string& body) {
    static const std::regex kServed(
        "key=\"T100KEY-V1\">(?:application/)?(vnd\\.sap[.-][a-z.-]*[a-z]-v\\d+_\\d+_\\d+)(?:\\+x?m?l?)?<");
    std::smatch match;
    if (!std::regex_search(body, match, kServed) ||
        match[1].str().find("..") != std::string::npos) {
        return std::nullopt;
    }
    return "application/" + match[1].str() + "+xml";
}

// The vendor media type SAP put on its answer, without parameters.
std::string ContentTypeOf(const HttpResponse& http) {
    const auto value = adt_utils::FindHeaderValueCi(http.headers, "content-type");
    if (!value.has_value()) return "";
    const auto type = value->substr(0, value->find_first_of("; "));
    return type.find("/vnd.") != std::string::npos ? type : "";
}

// The versioned vendor type discovery announces for `tlogo`, or empty. A
// backend that answers without a discovery document is not asked again; a
// failed connection is, later.
std::string Announced(IAdtSession& session, const std::string& tlogo) {
    auto* cache = session.DiscoveryCache();
    if (cache == nullptr) return "";
    {
        std::lock_guard<std::mutex> lock(cache->mutex);
        if (cache->refused) return "";
    }
    auto discovery = BwDiscover(session);
    if (discovery.IsErr()) {
        if (discovery.Error().http_status.has_value()) {
            std::lock_guard<std::mutex> lock(cache->mutex);
            cache->refused = true;
        }
        return "";
    }
    auto term = adt_utils::Lower(tlogo);
    if (term == "infoprov") term = "infoprovider";
    auto type = BwResolveContentType(discovery.Value(), term);
    const bool versioned = type.find("/vnd.") != std::string::npos &&
                           type.find("-v") != std::string::npos;
    return versioned ? type : "";
}

} // anonymous namespace

std::vector<std::string> Accepts(IAdtSession& session, const std::string& tlogo,
                                 const std::string& override_type,
                                 std::vector<std::string> defaults) {
    const auto announced = Announced(session, tlogo);
    // A caller that passes on what discovery said keeps the built-in fallback.
    if (!override_type.empty() && override_type != announced) return {override_type};
    if (!announced.empty()) {
        defaults.erase(std::remove(defaults.begin(), defaults.end(), announced), defaults.end());
        defaults.insert(defaults.begin(), announced);
    }
    return defaults;
}

Error NotFound(const std::string& operation, const std::string& path,
               const std::string& kind, const std::string& name,
               const std::string& body) {
    auto error = Error::NotFound(operation, path, kind + " not found: " + name, body);
    const bool explained = error.sap_error.has_value() && !error.html_page;
    if (error.not_found != NotFoundKind::Unknown || explained) return error;

    error.message = "HTTP 404 for " + kind + " " + name + "; this does not prove that it is missing";
    AddBwHint(error);
    return error;
}

Result<std::string, Error> GetXml(IAdtSession& session, const std::string& path,
                                  std::vector<std::string> accepts,
                                  const std::string& operation, const std::string& kind,
                                  const std::string& name, std::string* served_type) {
    bool learned = false;
    for (size_t i = 0;; ++i) {
        HttpHeaders headers;
        headers["Accept"] = accepts.at(i);
        auto response = session.Get(path, headers);
        if (response.IsErr()) {
            auto error = std::move(response).Error();
            AddBwHint(error);
            return Result<std::string, Error>::Err(std::move(error));
        }
        const auto& http = response.Value();
        if (http.status_code == 200) {
            if (served_type != nullptr) {
                const auto declared = ContentTypeOf(http);
                *served_type = declared.empty() ? accepts.at(i) : declared;
            }
            return Result<std::string, Error>::Ok(http.body);
        }
        if (http.status_code == 404) {
            return Result<std::string, Error>::Err(NotFound(operation, path, kind, name, http.body));
        }

        const bool refused = http.status_code == 406 || http.status_code == 415;
        if (refused) {
            const auto served = ServedMediaType(http.body);
            if (served && !learned &&
                std::find(accepts.begin(), accepts.end(), *served) == accepts.end()) {
                learned = true;
                accepts.insert(accepts.begin() + static_cast<std::ptrdiff_t>(i) + 1, *served);
            }
            if (i + 1 < accepts.size()) continue;
        }

        auto error = Error::FromHttpStatus(operation, path, http.status_code, http.body);
        if (refused) {
            std::string tried;
            for (const auto& accept : accepts) tried += (tried.empty() ? "" : ", ") + accept;
            error.hint = "The backend refused these media types (Accept): " + tried +
                         ". 'erpl-adt bw discover' lists the versions it serves.";
        }
        AddBwHint(error);
        return Result<std::string, Error>::Err(std::move(error));
    }
}

} // namespace bw_read
} // namespace erpl_adt

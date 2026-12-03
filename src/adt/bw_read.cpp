#include "bw_read.hpp"

#include <erpl_adt/adt/bw_hints.hpp>

#include <algorithm>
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

} // anonymous namespace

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
                                  const std::string& name) {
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
        if (http.status_code == 200) return Result<std::string, Error>::Ok(http.body);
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

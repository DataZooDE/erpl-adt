#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <string>
#include <vector>

namespace erpl_adt {
namespace bw_read {

// The error for a 404 of the BW Modeling API. `kind` and `name` say what was asked
// for ("BW object", "ADSO ZX"); "not found" is claimed only if the application said so.
[[nodiscard]] Error NotFound(const std::string& operation, const std::string& path,
                             const std::string& kind, const std::string& name,
                             const std::string& body);

// GET one BW object definition. Tries the media types in `accepts` in turn
// while the backend refuses them (406, 415). A refusal names the type the
// backend serves; that one is tried next, so a version we do not know works.
[[nodiscard]] Result<std::string, Error> GetXml(IAdtSession& session,
                                                const std::string& path,
                                                std::vector<std::string> accepts,
                                                const std::string& operation,
                                                const std::string& kind,
                                                const std::string& name);

} // namespace bw_read
} // namespace erpl_adt

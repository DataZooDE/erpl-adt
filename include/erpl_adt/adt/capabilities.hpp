#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace erpl_adt {
enum class CapabilityStatus { Usable, Unavailable, Forbidden, Unsupported, Unknown };
struct CapabilityEvidence {
    std::string id;
    bool advertised = false;
    CapabilityStatus status = CapabilityStatus::Unknown;
    std::optional<int> http_status;
    std::string detail;
};

// At most three GET probes using the caller's existing session/timeouts. No
// discovery-supplied URI is followed, and no response payload enters the report.
[[nodiscard]] std::vector<CapabilityEvidence> ProbeCapabilities(
    IAdtSession& session, std::string_view discovery_xml);
[[nodiscard]] const char* CapabilityStatusName(CapabilityStatus status);
}  // namespace erpl_adt

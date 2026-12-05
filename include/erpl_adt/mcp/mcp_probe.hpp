#pragma once

#include <erpl_adt/core/result.hpp>
#include <erpl_adt/core/types.hpp>
#include <nlohmann/json.hpp>
#include <chrono>
#include <optional>
#include <string>
#include <vector>

namespace erpl_adt {
using ProbeDeadline = std::chrono::steady_clock::time_point;
// Credential: the server started but has no SAP credential in its environment.
enum class McpProbeFailure { Timeout, Closed, Protocol, Sap, Credential };
enum class McpProbeStage { Initialize, Discovery, ObjectRead };

// Implementations apply the same absolute deadline to all pipe operations.
// They own and reap the child process, including on early protocol failures.
// Discard stderr (it can contain secrets), bound reply sizes and notification
// counts, and keep stdout reserved for newline-delimited JSON-RPC messages.
// The child inherits the verifier's environment, not a GUI client's environment.
class IMcpProbeChannel {
public:
    virtual ~IMcpProbeChannel() = default;
    virtual Result<nlohmann::json, McpProbeFailure> Request(
        const nlohmann::json& request, ProbeDeadline deadline) = 0;
    virtual Result<void, McpProbeFailure> Notify(
        const nlohmann::json& message, ProbeDeadline deadline) = 0;
};
struct McpProbeCheck {
    McpProbeStage stage = McpProbeStage::Initialize;
    bool passed = false;
    std::optional<McpProbeFailure> failure;
    std::string message;
};
struct McpProbeReport {
    std::vector<McpProbeCheck> checks;
    [[nodiscard]] bool Success() const;
};
// Only read-only SAP operations are sent; peer payloads never enter the report.
[[nodiscard]] McpProbeReport VerifyMcp(
    IMcpProbeChannel& channel, const ObjectUri& object, ProbeDeadline deadline);
} // namespace erpl_adt

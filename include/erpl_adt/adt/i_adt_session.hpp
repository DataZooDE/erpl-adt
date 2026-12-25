#pragma once

#include <erpl_adt/core/result.hpp>

#include <chrono>
#include <optional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// HttpHeaders — ordered key-value pairs for HTTP headers.
// Using a map so lookups are straightforward. Header names are case-sensitive
// in this representation; callers normalise as needed.
// ---------------------------------------------------------------------------
using HttpHeaders = std::map<std::string, std::string>;

// ---------------------------------------------------------------------------
// HttpResponse — the result of an HTTP request.
// ---------------------------------------------------------------------------
struct HttpResponse {
    int status_code = 0;
    HttpHeaders headers;
    std::string body;
};

// ---------------------------------------------------------------------------
// PollStatus — the state of an async ADT operation.
// ---------------------------------------------------------------------------
enum class PollStatus {
    Running,
    Completed,
    Failed,
};

// ---------------------------------------------------------------------------
// PollResult — returned by PollUntilComplete.
// ---------------------------------------------------------------------------
struct PollResult {
    PollStatus status = PollStatus::Running;
    std::string body;
    std::chrono::milliseconds elapsed{0};
};

// ---------------------------------------------------------------------------
// BwDiscoveryCache — the BW discovery document of one session. It names the
// media type versions this backend serves, so it is read once and reused.
// ---------------------------------------------------------------------------
struct BwDiscoveryResult;

struct BwDiscoveryCache {
    std::mutex mutex;
    std::shared_ptr<const BwDiscoveryResult> result;
    bool refused = false;  // the backend answered, but without a document
};

// ---------------------------------------------------------------------------
// IAdtSession — abstract HTTP session interface for ADT operations.
//
// All ADT operation modules (packages, abapgit, activation) depend on this
// interface rather than a concrete HTTP client. This enables offline testing
// via MockAdtSession.
//
// Methods return Result<T, Error> — never throw on expected failures.
// ---------------------------------------------------------------------------
class IAdtSession {
public:
    virtual ~IAdtSession() = default;

    // Non-copyable, non-movable (polymorphic base).
    IAdtSession(const IAdtSession&) = delete;
    IAdtSession& operator=(const IAdtSession&) = delete;
    IAdtSession(IAdtSession&&) = delete;
    IAdtSession& operator=(IAdtSession&&) = delete;

    // -- HTTP verbs ----------------------------------------------------------

    // The user this session authenticates as. Some routes need it as a
    // parameter (the BW application log filters by user), and without it here
    // only the CLI could supply a default — which is how the MCP tool ended up
    // broken while the CLI worked.
    //
    // Not LogonUser(): windows.h defines that as a macro expanding to
    // LogonUserA, and httplib pulls windows.h in on the MSVC build.
    [[nodiscard]] virtual std::string LogonUserName() const = 0;

    [[nodiscard]] virtual Result<HttpResponse, Error> Get(
        std::string_view path,
        const HttpHeaders& headers = {}) = 0;

    [[nodiscard]] virtual Result<HttpResponse, Error> Post(
        std::string_view path,
        std::string_view body,
        std::string_view content_type,
        const HttpHeaders& headers = {}) = 0;

    [[nodiscard]] virtual Result<HttpResponse, Error> Put(
        std::string_view path,
        std::string_view body,
        std::string_view content_type,
        const HttpHeaders& headers = {}) = 0;

    [[nodiscard]] virtual Result<HttpResponse, Error> Delete(
        std::string_view path,
        const HttpHeaders& headers = {}) = 0;

    // Where BwDiscover keeps its answer. nullptr (the default) means this
    // session does not negotiate BW media types on its own.
    // The cache belongs to the outermost session, the one callers hold: a
    // wrapper around a session returns a cache of its own, not the wrapped
    // one's. A new session type that does not override this negotiates nothing,
    // it falls back to the built-in types and what a 406 answer names.
    [[nodiscard]] virtual BwDiscoveryCache* DiscoveryCache() { return nullptr; }

    // How long the following requests wait for an answer; nullopt goes back to
    // the session's own limit (--timeout). A session that cannot change it
    // ignores this.
    virtual void SetReadTimeout(std::optional<std::chrono::seconds> /*timeout*/) {}

    // -- Stateful session ----------------------------------------------------
    // Stateful sessions maintain a SAP context ID across requests, required
    // for operations like object locking.

    virtual void SetStateful(bool enabled) = 0;
    [[nodiscard]] virtual bool IsStateful() const = 0;

    // -- CSRF ----------------------------------------------------------------

    [[nodiscard]] virtual Result<std::string, Error> FetchCsrfToken() = 0;

    // HTTP sessions may persist cookies between CLI invocations. Other
    // transports reject persistence instead of pretending to restore a handle.
    [[nodiscard]] virtual Result<void, Error> SaveSession(const std::string& path) const = 0;
    [[nodiscard]] virtual Result<void, Error> LoadSession(const std::string& path) = 0;

    // Invoked only between independent operations, never within a workflow.
    // Returns true if identity/session state was invalidated or recovery failed.
    // Lazy adapters may defer recovery until the next SAP operation; false
    // then means no invalidation has occurred yet, not that credentials were checked.
    virtual bool RecoverForNextOperation() = 0;

    // -- Async polling -------------------------------------------------------

    [[nodiscard]] virtual Result<PollResult, Error> PollUntilComplete(
        std::string_view location_url,
        std::chrono::seconds timeout) = 0;

protected:
    IAdtSession() = default;
};

} // namespace erpl_adt

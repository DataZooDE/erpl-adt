#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/types.hpp>
#include <erpl_adt/core/http_proxy.hpp>
#include <erpl_adt/core/kerberos_principal.hpp>
#include <erpl_adt/core/negotiate_policy.hpp>

#include <chrono>
#include <memory>
#include <optional>
#include <string>

namespace erpl_adt {
namespace detail { class IHttpTransportFactory; class INegotiateContextFactory; }

// The per-request read timeout, in seconds, when --timeout says nothing.
// One constant, because two of them drifted: the session defaulted to 120s
// while AppConfig::timeout_seconds documented 600, and since both CLI entry
// points assign read_timeout only when --timeout is passed, 120s was what
// every call actually got. ABAP that runs longer keeps running server-side
// and completes, so giving up early reports a failure for work that
// succeeded (issue #42).
inline constexpr int kDefaultReadTimeoutSeconds = 600;

// ---------------------------------------------------------------------------
// AdtSessionOptions — configuration for the ADT HTTP session.
// ---------------------------------------------------------------------------
struct AdtSessionOptions {
    HttpProxyOptions proxy;
    std::optional<KerberosServicePrincipal> kerberos_principal;
    NegotiateServerAuth negotiate_server_auth = NegotiateServerAuth::KerberosMutual;
    std::optional<std::string> negotiate_expected_user;
    std::chrono::seconds connect_timeout{30};
    std::chrono::seconds read_timeout{kDefaultReadTimeoutSeconds};
    bool disable_tls_verify = false;
    // Diagnostics must observe a forbidden GET without fetching a CSRF token.
    // Normal command behavior keeps the existing automatic retry.
    bool retry_csrf_on_get = true;
    // PEM client identity selects certificate authentication; Basic is disabled.
    std::optional<std::string> client_certificate_path;
    std::optional<std::string> client_key_path;
    std::optional<std::string> ca_certificate_path;
    // Explicit SHA-1 thumbprint in Windows CurrentUser\\MY; key stays in its provider.
    std::optional<std::string> windows_certificate_thumbprint;
    std::chrono::seconds poll_interval{2};
    // SAP logon language for the connection. Sent as the Accept-Language
    // header (SAP maps it to the logon language). Defaults to English (EN)
    // when unset.
    std::optional<SapLanguage> language;
};

// ---------------------------------------------------------------------------
// AdtSession — concrete IAdtSession implementation using cpp-httplib.
//
// Uses pimpl to avoid leaking httplib into the public header. The Impl
// struct is defined in the .cpp file.
//
// Features:
//   - Basic Auth or HTTPS PEM client certificate authentication
//   - CSRF token lifecycle (fetch, cache, retry on 403)
//   - SAP headers: sap-client, Accept-Language
//   - Cookie jar: shared session policy across HTTP transports
//   - Async polling: PollUntilComplete for 202 responses
//   - TLS: optional disable for self-signed certs
// ---------------------------------------------------------------------------
class AdtSession : public IAdtSession {
public:
    [[nodiscard]] BwDiscoveryCache* DiscoveryCache() override { return &discovery_cache_; }
    AdtSession(const std::string& host,
               uint16_t port,
               bool use_https,
               const std::string& user,
               const std::string& password,
               const SapClient& sap_client,
               const AdtSessionOptions& options = {},
               std::shared_ptr<detail::IHttpTransportFactory> transport_factory = {},
               std::shared_ptr<detail::INegotiateContextFactory> negotiate_factory = {});

    ~AdtSession() override;

    // Non-copyable, non-movable (polymorphic base deletes move/copy).
    AdtSession(const AdtSession&) = delete;
    AdtSession& operator=(const AdtSession&) = delete;
    AdtSession(AdtSession&&) = delete;
    AdtSession& operator=(AdtSession&&) = delete;

    // -- IAdtSession implementation ------------------------------------------

    [[nodiscard]] std::string LogonUserName() const override;

    void SetReadTimeout(std::optional<std::chrono::seconds> timeout) override;

    [[nodiscard]] Result<HttpResponse, Error> Get(
        std::string_view path,
        const HttpHeaders& headers = {}) override;

    [[nodiscard]] Result<HttpResponse, Error> Post(
        std::string_view path,
        std::string_view body,
        std::string_view content_type,
        const HttpHeaders& headers = {}) override;

    [[nodiscard]] Result<HttpResponse, Error> Put(
        std::string_view path,
        std::string_view body,
        std::string_view content_type,
        const HttpHeaders& headers = {}) override;

    [[nodiscard]] Result<HttpResponse, Error> Delete(
        std::string_view path,
        const HttpHeaders& headers = {}) override;

    void SetStateful(bool enabled) override;
    [[nodiscard]] bool IsStateful() const override;

    [[nodiscard]] Result<std::string, Error> FetchCsrfToken() override;

    [[nodiscard]] Result<PollResult, Error> PollUntilComplete(
        std::string_view location_url,
        std::chrono::seconds timeout) override;

    // -- Session persistence (concrete class only, not on IAdtSession) --------

    /// Save session state (CSRF token, context ID, cookies) to a JSON file.
    [[nodiscard]] Result<void, Error> SaveSession(const std::string& path) const override;

    /// Load session state from a previously saved JSON file.
    [[nodiscard]] Result<void, Error> LoadSession(const std::string& path) override;

    /// Clear cached session state (CSRF tokens, cookies, context ID).
    /// Call before retrying after a "Session not found" error.
    void ResetStatefulSession();

    // Called only between independent operations; failed logoff preserves the latch.
    bool RecoverForNextOperation() override;

private:
    BwDiscoveryCache discovery_cache_;
    struct Impl;
    // Logs off on the server (ends the logon and any stateful context).
    bool EndServerSession();

    std::unique_ptr<Impl> impl_;
};

} // namespace erpl_adt

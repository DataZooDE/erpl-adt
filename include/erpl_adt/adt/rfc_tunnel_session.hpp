#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <memory>
#include <optional>

namespace erpl_adt {

// The RFC connection owns the ABAP context. Implementations must never replay
// a failed invocation: a mutation may already have executed in SAP.
class IRfcTunnelClient {
public:
    virtual ~IRfcTunnelClient() = default;
    // Establish authentication before a caller decides whether an operation is safe.
    [[nodiscard]] virtual Result<void, Error> EnsureConnected() = 0;
    [[nodiscard]] virtual Result<HttpResponse, Error> Execute(
        std::string_view method, std::string_view path, std::string_view body,
        const HttpHeaders& headers) = 0;
    [[nodiscard]] virtual std::string AuthenticatedUser() const = 0;
    virtual void Close() = 0;
    // How long the following calls may take before they are cancelled; nullopt
    // leaves the connection's own limit.
    virtual void SetReadTimeout(std::optional<std::chrono::seconds> /*timeout*/) {}
};

// Parameter names use the NW RFC ABI spelling. Connection validation and
// authentication policy belong to the application session factory.
[[nodiscard]] Result<std::unique_ptr<IRfcTunnelClient>, Error> CreateRfcTunnelClient(
    const std::map<std::string, std::string>& parameters);

class RfcTunnelSession final : public IAdtSession {
public:
    [[nodiscard]] BwDiscoveryCache* DiscoveryCache() override { return &discovery_cache_; }
    explicit RfcTunnelSession(std::unique_ptr<IRfcTunnelClient> client,
                             std::chrono::seconds poll_interval = std::chrono::seconds{2},
                             std::string expected_user = {});
    ~RfcTunnelSession() override;
    [[nodiscard]] std::string LogonUserName() const override;
    [[nodiscard]] Result<HttpResponse, Error> Get(std::string_view path,
        const HttpHeaders& headers = {}) override;
    [[nodiscard]] Result<HttpResponse, Error> Post(std::string_view path,
        std::string_view body, std::string_view content_type,
        const HttpHeaders& headers = {}) override;
    [[nodiscard]] Result<HttpResponse, Error> Put(std::string_view path,
        std::string_view body, std::string_view content_type,
        const HttpHeaders& headers = {}) override;
    [[nodiscard]] Result<HttpResponse, Error> Delete(std::string_view path,
        const HttpHeaders& headers = {}) override;
    void SetStateful(bool enabled) override;
    void SetReadTimeout(std::optional<std::chrono::seconds> timeout) override;
    [[nodiscard]] bool IsStateful() const override;
    bool RecoverForNextOperation() override;
    [[nodiscard]] Result<void, Error> SaveSession(const std::string& path) const override;
    [[nodiscard]] Result<void, Error> LoadSession(const std::string& path) override;
    [[nodiscard]] Result<std::string, Error> FetchCsrfToken() override;
    [[nodiscard]] Result<PollResult, Error> PollUntilComplete(std::string_view location_url,
        std::chrono::seconds timeout) override;
private:
    BwDiscoveryCache discovery_cache_;
    [[nodiscard]] Result<void, Error> EnsureIdentity() const;
    [[nodiscard]] Result<HttpResponse, Error> Request(std::string_view method,
        std::string_view path, std::string_view body, std::string_view content_type,
        const HttpHeaders& headers);
    std::unique_ptr<IRfcTunnelClient> client_;
    mutable std::string authenticated_user_;
    const std::string expected_user_;
    std::chrono::seconds poll_interval_;
    bool stateful_ = false;
    mutable std::optional<Error> terminal_error_;
};
} // namespace erpl_adt

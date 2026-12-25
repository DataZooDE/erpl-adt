#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/config/session_factory.hpp>
#include <erpl_adt/core/result.hpp>

#include <functional>
#include <memory>
#include <string>

namespace erpl_adt {

// An MCP server started by a GUI client often lacks the credential its profile
// names (a password variable the app did not inherit, a locked keychain). Exiting
// at startup shows up in the client only as "server failed". This session lets
// the server start and turns the missing credential into the error of each SAP
// request instead, which the client displays. Each request tries again, so a
// credential store unlocked in the meantime is picked up without a restart.
class DeferredCredentialSession final : public IAdtSession {
public:
    [[nodiscard]] BwDiscoveryCache* DiscoveryCache() override { return &discovery_cache_; }
    using Factory = std::function<Result<std::unique_ptr<IAdtSession>, Error>()>;

    // `user` is the configured SAP user, returned by LogonUserName() before the
    // first session exists: callers use it to build requests (BW log filters).
    DeferredCredentialSession(Factory factory, std::string user);

    [[nodiscard]] std::string LogonUserName() const override;
    [[nodiscard]] Result<HttpResponse, Error> Get(std::string_view path,
                                                  const HttpHeaders& headers) override;
    [[nodiscard]] Result<HttpResponse, Error> Post(std::string_view path, std::string_view body,
                                                   std::string_view content_type,
                                                   const HttpHeaders& headers) override;
    [[nodiscard]] Result<HttpResponse, Error> Put(std::string_view path, std::string_view body,
                                                  std::string_view content_type,
                                                  const HttpHeaders& headers) override;
    [[nodiscard]] Result<HttpResponse, Error> Delete(std::string_view path,
                                                     const HttpHeaders& headers) override;
    void SetStateful(bool enabled) override;
    void SetReadTimeout(std::optional<std::chrono::seconds> timeout) override;
    [[nodiscard]] bool IsStateful() const override;
    [[nodiscard]] Result<std::string, Error> FetchCsrfToken() override;
    [[nodiscard]] Result<void, Error> SaveSession(const std::string& path) const override;
    [[nodiscard]] Result<void, Error> LoadSession(const std::string& path) override;
    bool RecoverForNextOperation() override;
    [[nodiscard]] Result<PollResult, Error> PollUntilComplete(std::string_view location_url,
                                                              std::chrono::seconds timeout) override;

private:
    BwDiscoveryCache discovery_cache_;
    [[nodiscard]] Result<IAdtSession*, Error> Inner();

    Factory factory_;
    std::string user_;
    std::unique_ptr<IAdtSession> inner_;
    bool stateful_ = false;
    std::optional<std::chrono::seconds> read_timeout_;
};

// The factory reports a missing credential with MissingCredentialError and any
// other failure as it is; the session passes both on unchanged.
//
// The message an MCP client shows when the credential could not be resolved,
// with a hint chosen by the cause (ClassifyCredentialGap).
[[nodiscard]] Error MissingCredentialError(const Error& cause);

// The factory a deferred MCP server uses: resolve the configuration again; a
// changeable credential failure becomes MissingCredentialError, any other
// failure stays as it is; a destination or user other than the one the server
// started with is refused (the tools were registered for that one).
using SessionResolver = std::function<Result<SessionConfiguration, Error>()>;
using SessionCreator = std::function<Result<std::unique_ptr<IAdtSession>, Error>(const SessionConfiguration&)>;
[[nodiscard]] DeferredCredentialSession::Factory PinnedSessionFactory(
    const ConnectionConfig& started, SessionResolver resolve, SessionCreator create);

} // namespace erpl_adt

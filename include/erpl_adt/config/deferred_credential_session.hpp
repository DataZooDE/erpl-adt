#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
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
    using Factory = std::function<Result<std::unique_ptr<IAdtSession>, Error>()>;

    explicit DeferredCredentialSession(Factory factory);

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
    [[nodiscard]] bool IsStateful() const override;
    [[nodiscard]] Result<std::string, Error> FetchCsrfToken() override;
    [[nodiscard]] Result<void, Error> SaveSession(const std::string& path) const override;
    [[nodiscard]] Result<void, Error> LoadSession(const std::string& path) override;
    bool RecoverForNextOperation() override;
    [[nodiscard]] Result<PollResult, Error> PollUntilComplete(std::string_view location_url,
                                                              std::chrono::seconds timeout) override;

private:
    [[nodiscard]] Result<IAdtSession*, Error> Inner();

    Factory factory_;
    std::unique_ptr<IAdtSession> inner_;
    bool stateful_ = false;
};

// The message an MCP client shows when the credential could not be resolved.
[[nodiscard]] Error MissingCredentialError(const Error& cause);

} // namespace erpl_adt

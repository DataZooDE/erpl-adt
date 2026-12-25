#include <erpl_adt/config/deferred_credential_session.hpp>
#include <erpl_adt/config/session_factory.hpp>
#include <erpl_adt/config/connection_destination.hpp>

#include <utility>

namespace erpl_adt {

Error MissingCredentialError(const Error& cause) {
    Error error = cause;
    error.operation = "MCP credentials";
    error.category = ErrorCategory::Authentication;
    error.message = "The MCP server has no SAP credential: " + cause.message;
    switch (ClassifyCredentialGap(cause)) {
        case CredentialGap::StoreLocked:
            error.hint = "Unlock the OS credential store. The server tries again on the next tool call; "
                         "no restart is needed.";
            break;
        case CredentialGap::StoreUnavailable:
            error.hint = "The server cannot reach the OS credential store from the MCP client's environment. "
                         "On Linux the client must pass DBUS_SESSION_BUS_ADDRESS on (Codex: list it in env_vars; "
                         "erpl-adt setup mcp --client codex does that). The server tries again on the next tool call.";
            break;
        default:
            error.hint =
                "An MCP client started from a desktop menu or by Codex does not pass terminal variables on. "
                "Store the password with erpl-adt profile enroll and use erpl-adt setup mcp --named-profile NAME, "
                "or start the client with the variable set and restart it.";
    }
    return error;
}

DeferredCredentialSession::DeferredCredentialSession(Factory factory, std::string user)
    : factory_(std::move(factory)), user_(std::move(user)) {}

namespace {
std::string Pin(const ConnectionConfig& connection) {
    return ConnectionDestinationKey(connection, *connection.client) + "|" + connection.user;
}
} // namespace

DeferredCredentialSession::Factory PinnedSessionFactory(const ConnectionConfig& started, SessionResolver resolve,
                                                        SessionCreator create) {
    return [pinned = Pin(started), resolve = std::move(resolve), create = std::move(create)]()
               -> Result<std::unique_ptr<IAdtSession>, Error> {
        using Created = Result<std::unique_ptr<IAdtSession>, Error>;
        auto resolved = resolve();
        if (resolved.IsErr()) {
            if (ClassifyCredentialGap(resolved.Error()) == CredentialGap::None) return Created::Err(resolved.Error());
            return Created::Err(MissingCredentialError(resolved.Error()));
        }
        if (Pin(resolved.Value().connection) != pinned) {
            Error changed;
            changed.operation = "MCP credentials";
            changed.category = ErrorCategory::Validation;
            changed.message = "The SAP destination or user changed since the MCP server started.";
            changed.hint = "Restart the MCP client so that the server starts with the new configuration.";
            return Created::Err(std::move(changed));
        }
        return create(resolved.Value());
    };
}

Result<IAdtSession*, Error> DeferredCredentialSession::Inner() {
    if (!inner_) {
        auto created = factory_();
        if (created.IsErr()) return Result<IAdtSession*, Error>::Err(created.Error());
        inner_ = std::move(created).Value();
        inner_->SetStateful(stateful_);
        inner_->SetReadTimeout(read_timeout_);
    }
    return Result<IAdtSession*, Error>::Ok(inner_.get());
}

std::string DeferredCredentialSession::LogonUserName() const {
    return inner_ ? inner_->LogonUserName() : user_;
}

Result<HttpResponse, Error> DeferredCredentialSession::Get(std::string_view path, const HttpHeaders& headers) {
    auto inner = Inner();
    if (inner.IsErr()) return Result<HttpResponse, Error>::Err(inner.Error());
    return inner.Value()->Get(path, headers);
}

Result<HttpResponse, Error> DeferredCredentialSession::Post(std::string_view path, std::string_view body,
                                                            std::string_view content_type,
                                                            const HttpHeaders& headers) {
    auto inner = Inner();
    if (inner.IsErr()) return Result<HttpResponse, Error>::Err(inner.Error());
    return inner.Value()->Post(path, body, content_type, headers);
}

Result<HttpResponse, Error> DeferredCredentialSession::Put(std::string_view path, std::string_view body,
                                                           std::string_view content_type,
                                                           const HttpHeaders& headers) {
    auto inner = Inner();
    if (inner.IsErr()) return Result<HttpResponse, Error>::Err(inner.Error());
    return inner.Value()->Put(path, body, content_type, headers);
}

Result<HttpResponse, Error> DeferredCredentialSession::Delete(std::string_view path, const HttpHeaders& headers) {
    auto inner = Inner();
    if (inner.IsErr()) return Result<HttpResponse, Error>::Err(inner.Error());
    return inner.Value()->Delete(path, headers);
}

void DeferredCredentialSession::SetStateful(bool enabled) {
    stateful_ = enabled;
    if (inner_) inner_->SetStateful(enabled);
}

void DeferredCredentialSession::SetReadTimeout(std::optional<std::chrono::seconds> timeout) {
    read_timeout_ = timeout;
    if (inner_) inner_->SetReadTimeout(timeout);
}

bool DeferredCredentialSession::IsStateful() const {
    return inner_ ? inner_->IsStateful() : stateful_;
}

Result<std::string, Error> DeferredCredentialSession::FetchCsrfToken() {
    auto inner = Inner();
    if (inner.IsErr()) return Result<std::string, Error>::Err(inner.Error());
    return inner.Value()->FetchCsrfToken();
}

Result<void, Error> DeferredCredentialSession::SaveSession(const std::string& path) const {
    if (!inner_) {
        Error error;
        error.operation = "SaveSession";
        error.category = ErrorCategory::Internal;
        error.message = "No SAP session exists yet: the credential has not been resolved.";
        return Result<void, Error>::Err(std::move(error));
    }
    return inner_->SaveSession(path);
}

Result<void, Error> DeferredCredentialSession::LoadSession(const std::string& path) {
    auto inner = Inner();
    if (inner.IsErr()) return Result<void, Error>::Err(inner.Error());
    return inner.Value()->LoadSession(path);
}

bool DeferredCredentialSession::RecoverForNextOperation() {
    // Nothing to invalidate before the first session exists.
    return inner_ ? inner_->RecoverForNextOperation() : false;
}

Result<PollResult, Error> DeferredCredentialSession::PollUntilComplete(std::string_view location_url,
                                                                       std::chrono::seconds timeout) {
    auto inner = Inner();
    if (inner.IsErr()) return Result<PollResult, Error>::Err(inner.Error());
    return inner.Value()->PollUntilComplete(location_url, timeout);
}

} // namespace erpl_adt

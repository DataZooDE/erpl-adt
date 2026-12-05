#include <erpl_adt/config/deferred_credential_session.hpp>

#include <utility>

namespace erpl_adt {

Error MissingCredentialError(const Error& cause) {
    Error error = cause;
    error.operation = "MCP credentials";
    error.category = ErrorCategory::Authentication;
    error.message = "The MCP server has no SAP credential: " + cause.message;
    error.hint =
        "An MCP client started from a desktop menu or by Codex does not pass terminal variables on. "
        "Use a profile with a stored password (erpl-adt profile enroll, then erpl-adt setup mcp --named-profile NAME), "
        "or start the client with the variable set and restart it. The server tries again on the next tool call.";
    return error;
}

DeferredCredentialSession::DeferredCredentialSession(Factory factory)
    : factory_(std::move(factory)) {}

Result<IAdtSession*, Error> DeferredCredentialSession::Inner() {
    if (!inner_) {
        auto created = factory_();
        if (created.IsErr()) return Result<IAdtSession*, Error>::Err(MissingCredentialError(created.Error()));
        inner_ = std::move(created).Value();
        inner_->SetStateful(stateful_);
    }
    return Result<IAdtSession*, Error>::Ok(inner_.get());
}

std::string DeferredCredentialSession::LogonUserName() const {
    return inner_ ? inner_->LogonUserName() : std::string();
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

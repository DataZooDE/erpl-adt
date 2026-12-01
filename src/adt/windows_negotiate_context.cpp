#include "windows_negotiate_context.hpp"
#include "windows_sspi.hpp"
#if defined(_WIN32)
#ifndef SECURITY_WIN32
#define SECURITY_WIN32
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <security.h>
#include <array>
#include <cstddef>
#include <cstring>
#include <cwchar>
#include <iomanip>
#include <sstream>

namespace erpl_adt::detail {
namespace {
using ContextResult = Result<std::unique_ptr<INegotiateSecurityContext>, Error>;
Error Failure(const std::string& message) {
    Error error;
    error.category = ErrorCategory::Authentication;
    error.operation = "Negotiate";
    error.message = message;
    error.hint = "Use a Windows logon session with Kerberos credentials and check the exact HTTP principal, KDC reachability and clock. The Kerberos package is required; no NTLM, password prompt or delegation fallback is used.";
    return error;
}
Error StatusError(SECURITY_STATUS status, const char* phase) {
    std::string message;
    switch (status) {
    case SEC_E_NO_CREDENTIALS: case SEC_E_UNKNOWN_CREDENTIALS:
        message = "Kerberos credentials are unavailable in the current Windows logon session"; break;
    case SEC_E_NO_AUTHENTICATING_AUTHORITY:
        message = "Windows cannot reach a Kerberos authenticating authority"; break;
    case SEC_E_TARGET_UNKNOWN: case SEC_E_WRONG_PRINCIPAL:
        message = "Kerberos service principal was not found or did not match"; break;
    case SEC_E_CONTEXT_EXPIRED:
        message = "Kerberos security context has expired"; break;
    case SEC_E_BAD_BINDINGS:
        message = "Kerberos TLS channel binding was rejected"; break;
    case SEC_E_INVALID_TOKEN:
        message = "Kerberos token or context parameters are invalid"; break;
    case SEC_E_MESSAGE_ALTERED:
        message = "Kerberos server proof is invalid"; break;
    case SEC_E_TIME_SKEW:
        message = "Kerberos client and server clocks differ"; break;
    case SEC_E_BUFFER_TOO_SMALL:
        message = "Kerberos token exceeds the supported buffer size"; break;
    case SEC_E_INSUFFICIENT_MEMORY:
        message = "Windows could not allocate Kerberos security resources"; break;
    case SEC_E_LOGON_DENIED:
        message = "Windows Kerberos logon was denied"; break;
    default: message = "Windows Kerberos authentication failed"; break;
    }
    std::ostringstream code;
    code << std::hex << std::setw(8) << std::setfill('0') << static_cast<unsigned long>(status);
    return Failure(message + " during " + phase + " (SSPI status=0x" + code.str() + ")");
}
class SspiApi final : public ISspi {
public:
    SspiApi() : module_(LoadLibraryExW(L"secur32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)) {
        if (!module_) return;
        const auto address = GetProcAddress(module_, "InitSecurityInterfaceW");
        if (!address) return;
        decltype(&::InitSecurityInterfaceW) initialize = nullptr;
        static_assert(sizeof(initialize) == sizeof(address));
        std::memcpy(&initialize, &address, sizeof(initialize));
        functions = initialize();
    }
    ~SspiApi() override { if (module_) FreeLibrary(module_); }
    SspiApi(const SspiApi&) = delete;
    SspiApi& operator=(const SspiApi&) = delete;
    bool Available() const override {
        return functions && functions->QuerySecurityPackageInfoW && functions->FreeContextBuffer &&
            functions->AcquireCredentialsHandleW && functions->FreeCredentialsHandle &&
            functions->InitializeSecurityContextW && functions->DeleteSecurityContext &&
            functions->QueryContextAttributesW;
    }
    SECURITY_STATUS QuerySecurityPackageInfoW(SEC_WCHAR* name, PSecPkgInfoW* info) override {
        return functions->QuerySecurityPackageInfoW(name, info);
    }
    SECURITY_STATUS FreeContextBuffer(PVOID buffer) override {
        return functions->FreeContextBuffer(buffer);
    }
    SECURITY_STATUS AcquireCredentialsHandleW(SEC_WCHAR* principal, SEC_WCHAR* package,
        ULONG use, PLUID logon, PVOID auth, SEC_GET_KEY_FN key, PVOID key_arg,
        PCredHandle credential, PTimeStamp expiry) override {
        return functions->AcquireCredentialsHandleW(principal, package, use, logon, auth,
                                                   key, key_arg, credential, expiry);
    }
    SECURITY_STATUS FreeCredentialsHandle(PCredHandle credential) override {
        return functions->FreeCredentialsHandle(credential);
    }
    SECURITY_STATUS DeleteSecurityContext(PCtxtHandle context) override {
        return functions->DeleteSecurityContext(context);
    }
    SECURITY_STATUS InitializeSecurityContextW(PCredHandle credential, PCtxtHandle old,
        SEC_WCHAR* target, ULONG request, ULONG reserved, ULONG representation,
        PSecBufferDesc input, ULONG reserved2, PCtxtHandle context, PSecBufferDesc output,
        PULONG attributes, PTimeStamp expiry) override {
        return functions->InitializeSecurityContextW(credential, old, target, request, reserved,
            representation, input, reserved2, context, output, attributes, expiry);
    }
    SECURITY_STATUS QueryContextAttributesW(PCtxtHandle context, ULONG attribute, PVOID buffer) override {
        return functions->QueryContextAttributesW(context, attribute, buffer);
    }
    PSecurityFunctionTableW functions = nullptr;
private:
    HMODULE module_ = nullptr;
};
Result<void, Error> CheckKerberos(ISspi& api) {
    if (!api.Available()) return Result<void, Error>::Err(Failure("Windows SSPI runtime is unavailable"));
    PSecPkgInfoW info = nullptr;
    std::wstring package = L"Kerberos";
    const auto status = api.QuerySecurityPackageInfoW(package.data(), &info);
    const bool valid = status == SEC_E_OK && info && info->Name &&
        std::wcscmp(info->Name, L"Kerberos") == 0 && info->cbMaxToken > 0;
    if (info) api.FreeContextBuffer(info);
    if (!valid) return Result<void, Error>::Err(Failure("Native Windows Kerberos package is unavailable"));
    return Result<void, Error>::Ok();
}
struct BoundEndpoint final {
    SEC_CHANNEL_BINDINGS header{};
    std::array<char, 85> data{};
};
static_assert(sizeof(SEC_CHANNEL_BINDINGS) == 32);
static_assert(offsetof(BoundEndpoint, data) == sizeof(SEC_CHANNEL_BINDINGS));

class WindowsContext final : public INegotiateSecurityContext {
public:
    WindowsContext(std::shared_ptr<ISspi> api, const std::string& principal,
                   const std::string& digest, KerberosContextMode mode)
        : api_(std::move(api)), target_(principal.begin(), principal.end()), mode_(mode) {
        const std::string binding = "tls-server-end-point:" + digest;
        std::memcpy(binding_.data.data(), binding.data(), binding.size());
        binding_.header.dwApplicationDataOffset = static_cast<ULONG>(offsetof(BoundEndpoint, data));
        binding_.header.cbApplicationDataLength = static_cast<ULONG>(binding.size());
        binding_size_ = static_cast<ULONG>(sizeof(SEC_CHANNEL_BINDINGS) + binding.size());
        SecInvalidateHandle(&credential_);
        SecInvalidateHandle(&context_);
    }
    ~WindowsContext() override { Release(); }
    WindowsContext(const WindowsContext&) = delete;
    WindowsContext& operator=(const WindowsContext&) = delete;
    Result<void, Error> Initialize() {
        std::wstring package = L"Kerberos";
        TimeStamp expiry{};
        const auto status = api_->AcquireCredentialsHandleW(nullptr, package.data(),
            SECPKG_CRED_OUTBOUND, nullptr, nullptr, nullptr, nullptr, &credential_, &expiry);
        if (status != SEC_E_OK) return Result<void, Error>::Err(StatusError(status, "AcquireCredentialsHandle"));
        credential_valid_ = true;
        return Result<void, Error>::Ok();
    }
    Result<SecurityContextStep, Error> Step(std::optional<std::string_view> server_token) override {
        using StepResult = Result<SecurityContextStep, Error>;
        const auto fail = [&](Error error) {
            terminal_ = true;
            Release();
            return StepResult::Err(std::move(error));
        };
        if (terminal_ || calls_ >= 2 || ((calls_ == 0) == server_token.has_value()) ||
            (server_token && (server_token->empty() || server_token->size() > 49152)))
            return fail(Failure("Invalid or completed Kerberos security-context exchange"));
        ++calls_;
        std::string input = server_token ? std::string(*server_token) : std::string{};
        std::array<SecBuffer, 2> inputs{};
        inputs[0].BufferType = SECBUFFER_CHANNEL_BINDINGS;
        inputs[0].cbBuffer = binding_size_;
        inputs[0].pvBuffer = &binding_;
        inputs[1].BufferType = SECBUFFER_TOKEN;
        inputs[1].cbBuffer = static_cast<ULONG>(input.size());
        inputs[1].pvBuffer = input.data();
        SecBufferDesc in{};
        in.ulVersion = SECBUFFER_VERSION;
        in.cBuffers = server_token ? 2UL : 1UL;
        in.pBuffers = inputs.data();
        std::array<char, 49152> bytes{};
        SecBuffer output{};
        output.BufferType = SECBUFFER_TOKEN;
        output.cbBuffer = static_cast<ULONG>(bytes.size());
        output.pvBuffer = bytes.data();
        SecBufferDesc out{};
        out.ulVersion = SECBUFFER_VERSION;
        out.cBuffers = 1;
        out.pBuffers = &output;
        const bool mutual = mode_ == KerberosContextMode::MutualSpnego;
        const ULONG requested = ISC_REQ_CONNECTION | ISC_REQ_REPLAY_DETECT | ISC_REQ_SEQUENCE_DETECT |
            (mutual ? ISC_REQ_MUTUAL_AUTH : 0UL);
        ULONG attributes = 0;
        TimeStamp expiry{};
        const auto status = api_->InitializeSecurityContextW(&credential_,
            context_valid_ ? &context_ : nullptr, target_.data(), requested, 0,
            SECURITY_NATIVE_DREP, &in, 0, &context_, &out, &attributes, &expiry);
        if ((status >= 0) && SecIsValidHandle(&context_)) context_valid_ = true;
        if (status != SEC_E_OK && status != SEC_I_CONTINUE_NEEDED) return fail(StatusError(status, server_token ? "InitializeSecurityContext server proof" :
                                                "InitializeSecurityContext initial token"));
        if (!context_valid_ || (attributes & (ISC_RET_DELEGATE | ISC_RET_USED_DCE_STYLE)) ||
            output.cbBuffer > bytes.size() || output.pvBuffer != bytes.data() ||
            output.BufferType != SECBUFFER_TOKEN)
            return fail(Failure("SSPI returned an invalid context, delegation or token buffer"));
        const bool complete = status == SEC_E_OK;
        bool proved = false;
        if (complete) {
            SecPkgContext_PackageInfoW package{};
            const auto package_status = api_->QueryContextAttributesW(&context_, SECPKG_ATTR_PACKAGE_INFO, &package);
            const bool kerberos = package_status == SEC_E_OK && package.PackageInfo && package.PackageInfo->Name &&
                std::wcscmp(package.PackageInfo->Name, L"Kerberos") == 0;
            if (package.PackageInfo) api_->FreeContextBuffer(package.PackageInfo);
            if (!kerberos) return fail(Failure("SSPI did not establish the Kerberos package"));
            SecPkgContext_Flags flags{};
            if (api_->QueryContextAttributesW(&context_, SECPKG_ATTR_FLAGS, &flags) != SEC_E_OK ||
                (flags.Flags & (ISC_RET_DELEGATE | ISC_RET_USED_DCE_STYLE)))
                return fail(Failure("SSPI context security attributes could not be verified"));
            proved = server_token.has_value() && (attributes & ISC_RET_MUTUAL_AUTH) &&
                (flags.Flags & ISC_RET_MUTUAL_AUTH);
        }
        if (mutual && ((server_token && (!complete || !proved)) || (!server_token && complete)))
            return fail(Failure("SSPI did not establish Kerberos mutual authentication"));
        if (!mutual && (!complete || server_token || (attributes & ISC_RET_MUTUAL_AUTH)))
            return fail(Failure("SSPI did not complete the explicit TLS-authenticated exchange"));
        if (!server_token && output.cbBuffer == 0) return fail(Failure("SSPI returned no initial Kerberos token"));
        SecurityContextStep step;
        step.state = complete ? SecurityContextState::Complete : SecurityContextState::Continue;
        step.output_token.assign(bytes.data(), output.cbBuffer);
        step.mechanism = complete ? SecurityMechanism::Kerberos : SecurityMechanism::Unknown;
        step.mutual_authenticated = proved;
        if (complete) { terminal_ = true; Release(); }
        return StepResult::Ok(std::move(step));
    }
private:
    void Release() {
        if (context_valid_) { api_->DeleteSecurityContext(&context_); context_valid_ = false; }
        if (credential_valid_) { api_->FreeCredentialsHandle(&credential_); credential_valid_ = false; }
    }
    std::shared_ptr<ISspi> api_;
    std::wstring target_;
    KerberosContextMode mode_;
    BoundEndpoint binding_{};
    ULONG binding_size_ = 0;
    CredHandle credential_{};
    CtxtHandle context_{};
    bool credential_valid_ = false;
    bool context_valid_ = false;
    bool terminal_ = false;
    unsigned int calls_ = 0;
};
} // namespace
Result<void, Error> CheckWindowsNegotiateSupport() {
    SspiApi api;
    return CheckKerberos(api);
}
ContextResult CreateWindowsNegotiateContext(const std::string& principal, const std::string& digest,
                                           KerberosContextMode mode) {
    return CreateWindowsNegotiateContextWith(std::make_shared<SspiApi>(), principal, digest, mode);
}
ContextResult CreateWindowsNegotiateContextWith(std::shared_ptr<ISspi> api, const std::string& principal,
                                               const std::string& digest, KerberosContextMode mode) {
    if (!api || digest.empty() || digest.size() > 64 ||
        (mode != KerberosContextMode::MutualSpnego && mode != KerberosContextMode::TlsAuthenticatedKerberos))
        return ContextResult::Err(Failure("Invalid Kerberos TLS endpoint digest or context mode"));
    const auto supported = CheckKerberos(*api);
    if (supported.IsErr()) return ContextResult::Err(supported.Error());
    auto context = std::make_unique<WindowsContext>(std::move(api), principal, digest, mode);
    const auto initialized = context->Initialize();
    if (initialized.IsErr()) return ContextResult::Err(initialized.Error());
    std::unique_ptr<INegotiateSecurityContext> result = std::move(context);
    return ContextResult::Ok(std::move(result));
}
} // namespace erpl_adt::detail
#endif

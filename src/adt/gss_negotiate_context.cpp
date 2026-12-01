#include "gss_negotiate_context.hpp"
#include "windows_negotiate_context.hpp"
#include <array>
#include <cstring>
#include <cstdlib>

#if defined(__linux__) || defined(__APPLE__)
#include <dlfcn.h>
#include <gssapi/gssapi.h>
#include <gssapi/gssapi_ext.h>
#endif

namespace erpl_adt::detail {
namespace {
using ContextResult = Result<std::unique_ptr<INegotiateSecurityContext>, Error>;

Error ProviderError(const std::string& message) {
    Error error;
    error.category = ErrorCategory::Authentication;
    error.operation = "Negotiate";
    error.message = message;
    error.hint = "Check the process Kerberos ticket cache, exact HTTP service principal, clock and SAP service keytab. No password or client-keytab fallback is used.";
    return error;
}

#if defined(__linux__) || defined(__APPLE__)
class GssApi final {
public:
    GssApi() {
#if defined(__APPLE__)
        // macOS ships our static MIT implementation, which reads the platform
        // KCM/XCACHE collection through MIT's API: cache bridge. Do not bind
        // these symbols to Apple's incompatible GSS.framework implementation.
#define LOAD_GSS(name) name = &::name
#else
        library_ = dlopen("libgssapi_krb5.so.2", RTLD_NOW | RTLD_LOCAL);
        if (!library_) return;
#define LOAD_GSS(name) name = reinterpret_cast<decltype(name)>(dlsym(library_, #name))
#endif
        LOAD_GSS(gss_display_status);
        LOAD_GSS(gss_import_name);
        LOAD_GSS(gss_release_name);
        LOAD_GSS(gss_acquire_cred_from);
        LOAD_GSS(gss_release_cred);
        LOAD_GSS(gss_set_neg_mechs);
        LOAD_GSS(gss_init_sec_context);
        LOAD_GSS(gss_delete_sec_context);
        LOAD_GSS(gss_release_buffer);
#undef LOAD_GSS
    }
    ~GssApi() { if (library_) dlclose(library_); }
    GssApi(const GssApi&) = delete;
    GssApi& operator=(const GssApi&) = delete;
    bool Available() const {
        return gss_display_status && gss_import_name && gss_release_name && gss_acquire_cred_from &&
            gss_release_cred && gss_set_neg_mechs && gss_init_sec_context &&
            gss_delete_sec_context && gss_release_buffer;
    }
    decltype(&::gss_display_status) gss_display_status = nullptr;
    decltype(&::gss_import_name) gss_import_name = nullptr;
    decltype(&::gss_release_name) gss_release_name = nullptr;
    decltype(&::gss_acquire_cred_from) gss_acquire_cred_from = nullptr;
    decltype(&::gss_release_cred) gss_release_cred = nullptr;
    decltype(&::gss_set_neg_mechs) gss_set_neg_mechs = nullptr;
    decltype(&::gss_init_sec_context) gss_init_sec_context = nullptr;
    decltype(&::gss_delete_sec_context) gss_delete_sec_context = nullptr;
    decltype(&::gss_release_buffer) gss_release_buffer = nullptr;
private:
    decltype(dlopen(nullptr, 0)) library_ = nullptr;
};

class OutputBuffer final {
public:
    explicit OutputBuffer(const GssApi& api) : api_(api) {}
    ~OutputBuffer() { OM_uint32 minor = 0; api_.gss_release_buffer(&minor, &value); }
    OutputBuffer(const OutputBuffer&) = delete;
    OutputBuffer& operator=(const OutputBuffer&) = delete;
    gss_buffer_desc value{0, nullptr};
private:
    const GssApi& api_;
};

bool SameOid(const gss_OID value, const gss_OID_desc& expected) {
    return value && value->length == expected.length && value->elements &&
        std::memcmp(value->elements, expected.elements, expected.length) == 0;
}

class GssContext final : public INegotiateSecurityContext {
public:
    GssContext(std::shared_ptr<GssApi> api, const std::string& digest, KerberosContextMode mode)
        : api_(std::move(api)), binding_("tls-server-end-point:" + digest), mode_(mode) {}
    ~GssContext() override { Release(); }
    GssContext(const GssContext&) = delete;
    GssContext& operator=(const GssContext&) = delete;

    Result<bool, Error> Initialize(const std::string& principal) {
        OM_uint32 minor = 0;
        // Kerberos-principal name type: import the exact spelling, never a
        // host-based name that GSS may canonicalize through forward/reverse DNS.
        std::array<unsigned char, 10> name_bytes{0x2a,0x86,0x48,0x86,0xf7,0x12,0x01,0x02,0x02,0x01};
        gss_OID_desc name_type{static_cast<OM_uint32>(name_bytes.size()), name_bytes.data()};
        std::string name = principal; // GSS's input ABI uses a mutable pointer.
        gss_buffer_desc buffer{name.size(), name.data()};
        auto major = api_->gss_import_name(&minor, &buffer, &name_type, &target_);
        if (major != GSS_S_COMPLETE) return Result<bool, Error>::Err(StatusError(major, minor));
        gss_OID_set_desc mechanisms{1, &kerberos_};
        gss_OID_set_desc acquire_mechanisms{1,
            mode_ == KerberosContextMode::MutualSpnego ? &spnego_ : &kerberos_};
        // An existing user ticket is required. MIT's default client-keytab
        // acquisition/refresh must not silently switch to a machine identity.
        const char* configured_cache = std::getenv("KRB5CCNAME");
        const std::string explicit_file = configured_cache && configured_cache[0] == '/' ?
            "FILE:" + std::string(configured_cache) : std::string{};
        // MIT interprets a colon in a plain absolute filename as a cache type.
        // Select the same explicit file through the credential store, without
        // mutating process environment or falling back to another identity.
        std::array<gss_key_value_element_desc, 2> entries{{
            {"client_keytab", "FILE:/dev/null"}, {"ccache", explicit_file.c_str()}}};
        gss_key_value_set_desc store{explicit_file.empty() ? 1U : 2U, entries.data()};
        major = api_->gss_acquire_cred_from(&minor, GSS_C_NO_NAME, 0, &acquire_mechanisms,
            GSS_C_INITIATE, &store, &credential_, nullptr, nullptr);
        if (major != GSS_S_COMPLETE) return Result<bool, Error>::Err(StatusError(major, minor));
        if (mode_ == KerberosContextMode::MutualSpnego) {
            major = api_->gss_set_neg_mechs(&minor, credential_, &mechanisms);
            if (major != GSS_S_COMPLETE) return Result<bool, Error>::Err(StatusError(major, minor));
        }
        return Result<bool, Error>::Ok(true);
    }

    Result<SecurityContextStep, Error> Step(std::optional<std::string_view> server_token) override {
        using StepResult = Result<SecurityContextStep, Error>;
        const auto fail = [&](Error error) {
            terminal_ = true;
            Release();
            return StepResult::Err(std::move(error));
        };
        if (terminal_ || calls_ >= 5 || ((calls_ == 0) == server_token.has_value()) ||
            (server_token && (server_token->empty() || server_token->size() > 49152))) {
            return fail(ProviderError("Invalid or completed Kerberos security-context exchange"));
        }
        ++calls_;
        std::string input = server_token ? std::string(*server_token) : std::string{};
        gss_buffer_desc input_buffer{input.size(), input.data()};
        gss_channel_bindings_struct bindings{};
        bindings.initiator_addrtype = GSS_C_AF_UNSPEC;
        bindings.acceptor_addrtype = GSS_C_AF_UNSPEC;
        bindings.application_data.length = binding_.size();
        bindings.application_data.value = binding_.data();
        OutputBuffer output(*api_);
        OM_uint32 minor = 0;
        OM_uint32 flags = 0;
        gss_OID selected = GSS_C_NO_OID;
        const bool mutual = mode_ == KerberosContextMode::MutualSpnego;
        const OM_uint32 requested_flags = GSS_C_REPLAY_FLAG | GSS_C_SEQUENCE_FLAG |
            (mutual ? GSS_C_MUTUAL_FLAG : 0U);
        const auto major = api_->gss_init_sec_context(&minor, credential_, &context_, target_,
            mutual ? &spnego_ : &kerberos_, requested_flags,
            0, &bindings, server_token ? &input_buffer : GSS_C_NO_BUFFER,
            &selected, &output.value, &flags, nullptr);
        if (major != GSS_S_COMPLETE && major != GSS_S_CONTINUE_NEEDED) {
            return fail(StatusError(major, minor));
        }
        const bool kerberos = SameOid(selected, kerberos_);
        if ((selected && !kerberos && !SameOid(selected, spnego_)) ||
            (flags & GSS_C_DELEG_FLAG) != 0 || output.value.length > 49152) {
            return fail(ProviderError("Kerberos provider returned an unsupported mechanism, delegation or oversized token"));
        }
        SecurityContextStep step;
        step.state = major == GSS_S_COMPLETE ? SecurityContextState::Complete : SecurityContextState::Continue;
        step.mechanism = kerberos ? SecurityMechanism::Kerberos : SecurityMechanism::Unknown;
        step.mutual_authenticated = (flags & GSS_C_MUTUAL_FLAG) != 0;
        if (mutual && major == GSS_S_COMPLETE && (!server_token || !kerberos || !step.mutual_authenticated)) {
            return fail(ProviderError("Kerberos provider did not establish mutual authentication"));
        }
        if (!mutual && (major != GSS_S_COMPLETE || !kerberos || step.mutual_authenticated || server_token)) {
            return fail(ProviderError("Kerberos provider did not complete the explicit TLS-authenticated exchange"));
        }
        if (output.value.length != 0) {
            if (!output.value.value) return fail(ProviderError("Kerberos provider returned an invalid token buffer"));
            step.output_token.assign(static_cast<const char*>(output.value.value), output.value.length);
        }
        if (major == GSS_S_COMPLETE) { terminal_ = true; Release(); }
        return StepResult::Ok(std::move(step));
    }
private:
    Error StatusError(OM_uint32 major, OM_uint32 minor) const {
        std::string reason = "Kerberos credentials or negotiation failed";
        switch (GSS_ROUTINE_ERROR(major)) {
        case GSS_S_NO_CRED: reason = "Kerberos credentials are unavailable"; break;
        case GSS_S_CREDENTIALS_EXPIRED: reason = "Kerberos ticket has expired"; break;
        case GSS_S_CONTEXT_EXPIRED: reason = "Kerberos security context has expired"; break;
        case GSS_S_DEFECTIVE_TOKEN: reason = "Kerberos server token is malformed"; break;
        case GSS_S_BAD_MECH: reason = "Kerberos mechanism is unavailable or unsupported"; break;
        case GSS_S_BAD_NAME: reason = "Kerberos service principal is invalid"; break;
        case GSS_S_BAD_BINDINGS: reason = "Kerberos TLS channel binding was rejected"; break;
        case GSS_S_BAD_SIG: reason = "Kerberos server proof was invalid"; break;
        default: break;
        }
        // MIT's SPNEGO glue remaps mechanism minor codes per process. Resolve
        // them in the same provider, but never expose its arbitrary strings.
        // Recognized descriptions improve hints; localized/unknown ones retain
        // the generic diagnostic and original numeric codes.
        OM_uint32 message_context = 0;
        for (unsigned int i = 0; i < 4; ++i) {
            OM_uint32 ignored = 0;
            OutputBuffer description(*api_);
            if (api_->gss_display_status(&ignored, minor, GSS_C_MECH_CODE, GSS_C_NO_OID,
                &message_context, &description.value) != GSS_S_COMPLETE) break;
            if (description.value.value && description.value.length <= 4096) {
                const std::string_view text(static_cast<const char*>(description.value.value), description.value.length);
                if ((text.substr(0, 7) == "Server " && text.find("not found in Kerberos database") != std::string_view::npos)) {
                    reason = "Kerberos service principal was not found";
                } else if (text.find("Ticket expired") != std::string_view::npos) {
                    reason = "Kerberos ticket has expired";
                } else if (text.find("Cannot contact any KDC") != std::string_view::npos) {
                    reason = "Kerberos KDC is unreachable; check VPN and network access";
                } else if (text.find("Clock skew too great") != std::string_view::npos) {
                    reason = "Kerberos clock skew is too large";
                }
            }
            if (message_context == 0) break;
        }
        return ProviderError(reason + " (GSS major " + std::to_string(major) +
            ", process-local minor " + std::to_string(minor) + ")");
    }
    void Release() {
        OM_uint32 ignored = 0;
        if (context_ != GSS_C_NO_CONTEXT) api_->gss_delete_sec_context(&ignored, &context_, GSS_C_NO_BUFFER);
        if (credential_ != GSS_C_NO_CREDENTIAL) api_->gss_release_cred(&ignored, &credential_);
        if (target_ != GSS_C_NO_NAME) api_->gss_release_name(&ignored, &target_);
    }
    std::shared_ptr<GssApi> api_;
    std::string binding_;
    KerberosContextMode mode_;
    std::array<unsigned char, 9> kerberos_bytes_{0x2a,0x86,0x48,0x86,0xf7,0x12,0x01,0x02,0x02};
    std::array<unsigned char, 6> spnego_bytes_{0x2b,0x06,0x01,0x05,0x05,0x02};
    gss_OID_desc kerberos_{static_cast<OM_uint32>(kerberos_bytes_.size()), kerberos_bytes_.data()};
    gss_OID_desc spnego_{static_cast<OM_uint32>(spnego_bytes_.size()), spnego_bytes_.data()};
    gss_name_t target_ = GSS_C_NO_NAME;
    gss_cred_id_t credential_ = GSS_C_NO_CREDENTIAL;
    gss_ctx_id_t context_ = GSS_C_NO_CONTEXT;
    unsigned int calls_ = 0;
    bool terminal_ = false;
};
#endif
} // namespace

Result<void, Error> CheckGssNegotiateSupport() {
#if defined(__linux__) || defined(__APPLE__)
    GssApi api;
    if (!api.Available()) {
        auto error = ProviderError("MIT GSSAPI runtime is unavailable or lacks required Kerberos-only credential APIs");
        error.hint = "Install the system MIT Kerberos GSSAPI runtime (libgssapi_krb5.so.2) to use HTTP Negotiate.";
        return Result<void, Error>::Err(std::move(error));
    }
    return Result<void, Error>::Ok();
#elif defined(_WIN32)
    return CheckWindowsNegotiateSupport();
#else
    return Result<void, Error>::Err(ProviderError("HTTP Negotiate provider is not implemented for this platform yet"));
#endif
}

ContextResult CreateGssNegotiateContext(const std::string& principal, const std::string& tls_endpoint_digest,
                                      KerberosContextMode mode) {
    if (mode != KerberosContextMode::MutualSpnego && mode != KerberosContextMode::TlsAuthenticatedKerberos) {
        return ContextResult::Err(ProviderError("Unsupported Kerberos context mode"));
    }
    const auto at = principal.find('@');
    if (principal.size() > 512 || principal.compare(0, 5, "HTTP/") != 0 ||
        at == std::string::npos || at <= 5 || at + 1 == principal.size() ||
        principal.find('@', at + 1) != std::string::npos ||
        principal.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-_", 5) != at ||
        principal.substr(at + 1).find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-_") != std::string::npos ||
        tls_endpoint_digest.empty() || tls_endpoint_digest.size() > 64) {
        return ContextResult::Err(ProviderError("Kerberos requires an explicit HTTP/hostname@REALM principal and verified TLS endpoint digest"));
    }
#if defined(__linux__) || defined(__APPLE__)
    auto api = std::make_shared<GssApi>();
    if (!api->Available()) {
        auto error = ProviderError("MIT GSSAPI runtime is unavailable or lacks required Kerberos-only credential APIs");
        error.hint = "Install the system MIT Kerberos GSSAPI runtime (libgssapi_krb5.so.2) to use HTTP Negotiate.";
        return ContextResult::Err(std::move(error));
    }
    auto context = std::make_unique<GssContext>(std::move(api), tls_endpoint_digest, mode);
    const auto initialized = context->Initialize(principal);
    if (initialized.IsErr()) return ContextResult::Err(initialized.Error());
    std::unique_ptr<INegotiateSecurityContext> result = std::move(context);
    return ContextResult::Ok(std::move(result));
#elif defined(_WIN32)
    return CreateWindowsNegotiateContext(principal, tls_endpoint_digest, mode);
#else
    return ContextResult::Err(ProviderError("GSSAPI provider is not implemented for this platform yet"));
#endif
}
} // namespace erpl_adt::detail

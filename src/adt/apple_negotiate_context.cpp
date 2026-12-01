#include "apple_negotiate_context.hpp"
#if defined(__APPLE__)
#include <GSS/GSS.h>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <cstdlib>
#include <mutex>
#include <vector>

namespace erpl_adt::detail {
namespace {
using ContextResult = Result<std::unique_ptr<INegotiateSecurityContext>, Error>;
Error Failure(const std::string& message) {
    Error error;
    error.category = ErrorCategory::Authentication;
    error.operation = "Negotiate";
    error.message = message;
    error.hint = "Use an existing default Kerberos ticket and the exact HTTP principal. No keytab or password fallback is used. macOS caches failures; after renewing a FILE cache, restart a persistent MCP process if authentication still fails.";
    return error;
}
struct Credential final {
    explicit Credential(gss_cred_id_t handle) : value(handle) {}
    ~Credential() { OM_uint32 minor = 0; gss_release_cred(&minor, &value); }
    Credential(const Credential&) = delete;
    Credential& operator=(const Credential&) = delete;
    gss_cred_id_t value;
};
struct Name final {
    Name() = default;
    Name(const Name&) = delete;
    Name& operator=(const Name&) = delete;
    ~Name() { OM_uint32 minor = 0; if (value) gss_release_name(&minor, &value); }
    gss_name_t value = GSS_C_NO_NAME;
};
struct Mechanisms final {
    Mechanisms() = default;
    Mechanisms(const Mechanisms&) = delete;
    Mechanisms& operator=(const Mechanisms&) = delete;
    ~Mechanisms() { OM_uint32 minor = 0; if (value) gss_release_oid_set(&minor, &value); }
    gss_OID_set value = GSS_C_NO_OID_SET;
};
struct Buffer final {
    Buffer() = default;
    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;
    ~Buffer() { OM_uint32 minor = 0; gss_release_buffer(&minor, &value); }
    gss_buffer_desc value{0, nullptr};
};
bool Kerberos(gss_const_OID oid) {
    return oid && oid->elements && oid->length == gss_mech_krb5->length &&
        std::memcmp(oid->elements, gss_mech_krb5->elements, oid->length) == 0;
}
bool IsDefault(const Credential& credential) {
    OM_uint32 minor = 0;
    gss_buffer_set_t data = GSS_C_NO_BUFFER_SET;
    // Apple's default-credential OID compares names literally, so a plain
    // KRB5CCNAME path does not equal the same cache's FILE:-prefixed full name.
    // Query only that existing handle's name; never change the process default
    // or acquire another credential to make the alias work.
    const char* configured = std::getenv("KRB5CCNAME");
    const bool plain_path = configured && *configured &&
        (configured[0] == '/' || !std::strchr(configured, ':'));
    const std::string expected = plain_path ? "FILE:" + std::string(configured) : "default";
    const auto major = gss_inquire_cred_by_oid(&minor, credential.value,
        plain_path ? GSS_KRB5_COPY_CCACHE_X : GSS_C_CRED_GET_DEFAULT, &data);
    const bool match = major == GSS_S_COMPLETE && data && data->count == 1 &&
        data->elements[0].length == expected.size() && data->elements[0].value &&
        std::memcmp(data->elements[0].value, expected.data(), expected.size()) == 0;
    if (data) gss_release_buffer_set(&minor, &data);
    return match;
}
struct Enumeration final {
    std::mutex mutex;
    std::condition_variable changed;
    bool complete = false;
    bool abandoned = false;
    bool overflow = false;
    std::vector<std::shared_ptr<Credential>> credentials;
};
Result<std::shared_ptr<Credential>, Error> DefaultCredential() {
    using CredentialsResult = Result<std::shared_ptr<Credential>, Error>;
    const auto state = std::make_shared<Enumeration>();
    OM_uint32 minor = 0;
    // Native enumeration creates cache-backed initiator handles without opening
    // client keytabs. The copied block owns state until the final callback.
    const auto major = gss_iter_creds(&minor, 0, gss_mech_krb5,
        ^(gss_iter_OID mechanism, gss_cred_id_t handle) {
            auto credential = handle ? std::make_shared<Credential>(handle) : nullptr;
            std::lock_guard<std::mutex> lock(state->mutex);
            if (!handle) {
                state->complete = true;
                state->changed.notify_all();
            } else if (!state->abandoned && Kerberos(mechanism)) {
                if (state->credentials.size() < 128) state->credentials.push_back(std::move(credential));
                else state->overflow = true;
            }
        });
    std::unique_lock<std::mutex> lock(state->mutex);
    if (major != GSS_S_COMPLETE || !state->changed.wait_for(lock, std::chrono::seconds(5),
                                                          [&] { return state->complete; })) {
        state->abandoned = true;
        return CredentialsResult::Err(Failure("macOS cached Kerberos credential enumeration failed or timed out"));
    }
    if (state->overflow) return CredentialsResult::Err(Failure("Too many cached Kerberos credentials to select safely"));
    auto credentials = std::move(state->credentials);
    state->abandoned = true;
    lock.unlock();
    std::shared_ptr<Credential> selected;
    for (const auto& credential : credentials) {
        if (!IsDefault(*credential)) continue;
        if (selected) return CredentialsResult::Err(Failure("Default Kerberos credential selection is ambiguous"));
        selected = credential;
    }
    if (!selected) return CredentialsResult::Err(Failure("Kerberos credentials are unavailable in the default cache"));
    return CredentialsResult::Ok(std::move(selected));
}
class AppleContext final : public INegotiateSecurityContext {
public:
    AppleContext(std::shared_ptr<Credential> credential, const std::string& digest, KerberosContextMode mode)
        : credential_(std::move(credential)), binding_("tls-server-end-point:" + digest), mode_(mode) {}
    ~AppleContext() override { Release(); }
    AppleContext(const AppleContext&) = delete;
    AppleContext& operator=(const AppleContext&) = delete;
    Result<void, Error> Initialize(const std::string& principal) {
        OM_uint32 minor = 0;
        OM_uint32 lifetime = 0;
        gss_cred_usage_t usage = GSS_C_BOTH;
        Mechanisms mechanisms;
        const auto major = gss_inquire_cred(&minor, credential_->value, &identity_.value,
                                           &lifetime, &usage, &mechanisms.value);
        if (major != GSS_S_COMPLETE || !lifetime || usage != GSS_C_INITIATE ||
            !mechanisms.value || mechanisms.value->count != 1 ||
            !Kerberos(&mechanisms.value->elements[0])) {
            return Result<void, Error>::Err(Failure("Default Kerberos ticket is expired or is not an exclusive initiator credential"));
        }
        std::string exact = principal;
        gss_buffer_desc buffer{exact.size(), exact.data()};
        if (gss_import_name(&minor, &buffer, GSS_KRB5_NT_PRINCIPAL_NAME, &target_.value) != GSS_S_COMPLETE)
            return Result<void, Error>::Err(Failure("Kerberos service principal could not be imported"));
        return Result<void, Error>::Ok();
    }
    Result<SecurityContextStep, Error> Step(std::optional<std::string_view> server_token) override {
        using StepResult = Result<SecurityContextStep, Error>;
        const auto fail = [&](const std::string& message) {
            terminal_ = true;
            Release();
            return StepResult::Err(Failure(message));
        };
        if (terminal_ || calls_ >= 2 || ((calls_ == 0) == server_token.has_value()) ||
            (server_token && (server_token->empty() || server_token->size() > 49152)))
            return fail("Invalid or completed Kerberos security-context exchange");
        ++calls_;
        if (!IsDefault(*credential_)) return fail("Default Kerberos credential changed during authentication");
        std::string input = server_token ? std::string(*server_token) : std::string{};
        gss_buffer_desc input_buffer{input.size(), input.data()};
        gss_channel_bindings_struct bindings{};
        bindings.initiator_addrtype = GSS_C_AF_UNSPEC;
        bindings.acceptor_addrtype = GSS_C_AF_UNSPEC;
        bindings.application_data.length = binding_.size();
        bindings.application_data.value = binding_.data();
        const bool mutual = mode_ == KerberosContextMode::MutualSpnego;
        const OM_uint32 requested = GSS_C_REPLAY_FLAG | GSS_C_SEQUENCE_FLAG | (mutual ? GSS_C_MUTUAL_FLAG : 0U);
        OM_uint32 minor = 0;
        OM_uint32 flags = 0;
        gss_OID mechanism = GSS_C_NO_OID;
        Buffer output;
        const auto major = gss_init_sec_context(&minor, credential_->value, &context_, target_.value,
            gss_mech_krb5, requested, 0, &bindings, server_token ? &input_buffer : GSS_C_NO_BUFFER,
            &mechanism, &output.value, &flags, nullptr);
        if (major != GSS_S_COMPLETE && major != GSS_S_CONTINUE_NEEDED)
            return fail("Native Kerberos authentication failed (GSS major=" + std::to_string(major) +
                        ", minor=" + std::to_string(minor) +
                        "); check ticket expiry, service principal, server proof and TLS channel binding");
        if (!Kerberos(mechanism) || (flags & GSS_C_DELEG_FLAG) || output.value.length > 49152 ||
            (output.value.length && !output.value.value))
            return fail("Kerberos provider returned an unsupported mechanism, delegation or invalid token");
        // Apple credential plugins can replace the selected credential. Never
        // release a token until the actual initiator matches the cached identity.
        Name actual;
        int equal = 0;
        int initiated = 0;
        if (gss_inquire_context(&minor, context_, &actual.value, nullptr, nullptr, nullptr,
                                nullptr, &initiated, nullptr) != GSS_S_COMPLETE || !initiated ||
            gss_compare_name(&minor, identity_.value, actual.value, &equal) != GSS_S_COMPLETE || !equal)
            return fail("Kerberos context identity differs from the selected cached identity");
        const bool completed = major == GSS_S_COMPLETE;
        const bool proved = (flags & GSS_C_MUTUAL_FLAG) != 0;
        if (mutual && ((server_token && (!completed || !proved)) || (!server_token && completed)))
            return fail("Kerberos provider did not establish mutual authentication");
        if (!mutual && (!completed || proved || server_token))
            return fail("Kerberos provider did not complete the explicit TLS-authenticated exchange");
        if (!server_token && !output.value.length) return fail("Kerberos provider returned no initial token");
        SecurityContextStep step;
        step.state = completed ? SecurityContextState::Complete : SecurityContextState::Continue;
        step.mechanism = SecurityMechanism::Kerberos;
        step.mutual_authenticated = proved;
        if (output.value.length) step.output_token.assign(static_cast<const char*>(output.value.value), output.value.length);
        if (completed) { terminal_ = true; Release(); }
        return StepResult::Ok(std::move(step));
    }
private:
    void Release() {
        OM_uint32 minor = 0;
        if (context_) gss_delete_sec_context(&minor, &context_, GSS_C_NO_BUFFER);
        credential_.reset();
    }
    std::shared_ptr<Credential> credential_;
    Name identity_;
    Name target_;
    std::string binding_;
    KerberosContextMode mode_;
    gss_ctx_id_t context_ = GSS_C_NO_CONTEXT;
    unsigned int calls_ = 0;
    bool terminal_ = false;
};
} // namespace
Result<void, Error> CheckAppleNegotiateSupport() {
    OM_uint32 minor = 0;
    Mechanisms mechanisms;
    if (gss_indicate_mechs(&minor, &mechanisms.value) == GSS_S_COMPLETE && mechanisms.value) {
        for (size_t i = 0; i < mechanisms.value->count; ++i)
            if (Kerberos(&mechanisms.value->elements[i])) return Result<void, Error>::Ok();
    }
    return Result<void, Error>::Err(Failure("Native macOS Kerberos mechanism is unavailable"));
}
ContextResult CreateAppleNegotiateContext(const std::string& principal, const std::string& digest,
                                         KerberosContextMode mode) {
    auto credential = DefaultCredential();
    if (credential.IsErr()) return ContextResult::Err(credential.Error());
    auto context = std::make_unique<AppleContext>(std::move(credential.Value()), digest, mode);
    const auto initialized = context->Initialize(principal);
    if (initialized.IsErr()) return ContextResult::Err(initialized.Error());
    std::unique_ptr<INegotiateSecurityContext> result = std::move(context);
    return ContextResult::Ok(std::move(result));
}
} // namespace erpl_adt::detail
#endif

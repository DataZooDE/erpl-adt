// Native SDK contract tests; these do not replace a real Kerberos logon test.
#include "../../src/adt/windows_sspi.hpp"
#include <cstring>
#include <cwchar>
#include <iostream>
#include <stdexcept>

using namespace erpl_adt::detail;
namespace {
void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
class FakeSspi final : public ISspi {
public:
    bool Available() const override { return available; }
    SECURITY_STATUS QuerySecurityPackageInfoW(SEC_WCHAR* name, PSecPkgInfoW* info) override {
        Require(std::wcscmp(name, L"Kerberos") == 0, "Wrong package requested");
        package.Name = package_name.data();
        package.cbMaxToken = max_token;
        *info = &package;
        return package_status;
    }
    SECURITY_STATUS FreeContextBuffer(PVOID buffer) override {
        Require(buffer == &package, "Unexpected package buffer");
        ++package_frees;
        return SEC_E_OK;
    }
    SECURITY_STATUS AcquireCredentialsHandleW(SEC_WCHAR* principal, SEC_WCHAR* name,
        ULONG use, PLUID logon, PVOID auth, SEC_GET_KEY_FN key, PVOID key_arg,
        PCredHandle credential, PTimeStamp expiry) override {
        Require(!principal && !logon && !auth && !key && !key_arg && expiry,
                "Credential acquisition supplied explicit identity or callback");
        Require(use == SECPKG_CRED_OUTBOUND && std::wcscmp(name, L"Kerberos") == 0,
                "Credential acquisition did not require outbound Kerberos");
        ++acquisitions;
        if (acquire_status == SEC_E_OK) { credential->dwLower = 101; credential->dwUpper = 102; }
        return acquire_status;
    }
    SECURITY_STATUS FreeCredentialsHandle(PCredHandle credential) override {
        if (credential->dwLower != 101 || credential->dwUpper != 102) {
            cleanup_valid = false; // Preserve failure evidence without throwing from a destructor.
            return SEC_E_INVALID_HANDLE;
        }
        ++credential_frees;
        return SEC_E_OK;
    }
    SECURITY_STATUS DeleteSecurityContext(PCtxtHandle context) override {
        if (context->dwLower != 201 || context->dwUpper != 202) {
            cleanup_valid = false;
            return SEC_E_INVALID_HANDLE;
        }
        ++context_frees;
        return SEC_E_OK;
    }
    SECURITY_STATUS InitializeSecurityContextW(PCredHandle credential, PCtxtHandle old,
        SEC_WCHAR* target, ULONG request, ULONG reserved, ULONG representation,
        PSecBufferDesc input, ULONG reserved2, PCtxtHandle context, PSecBufferDesc output,
        PULONG attributes, PTimeStamp expiry) override {
        Require(credential->dwLower == 101 && expiry && !reserved && !reserved2,
                "Invalid initialization arguments");
        Require(std::wcscmp(target, L"HTTP/test.example@EXAMPLE.TEST") == 0, "Target changed");
        Require(representation == SECURITY_NATIVE_DREP, "Wrong representation");
        const ULONG expected = ISC_REQ_CONNECTION | ISC_REQ_REPLAY_DETECT | ISC_REQ_SEQUENCE_DETECT |
            (tls ? 0UL : ISC_REQ_MUTUAL_AUTH);
        Require(request == expected, "Wrong requested security flags");
        Require((calls == 0) == (old == nullptr), "Wrong prior context");
        if (old) Require(old->dwLower == 201 && old->dwUpper == 202, "Prior context handle changed");
        Require(input->ulVersion == SECBUFFER_VERSION && input->cBuffers == (calls ? 2UL : 1UL),
                "Wrong input descriptor");
        const auto& binding = input->pBuffers[0];
        Require(binding.BufferType == SECBUFFER_CHANNEL_BINDINGS && binding.cbBuffer == 85,
                "Missing or wrong channel binding size");
        SEC_CHANNEL_BINDINGS header{};
        std::memcpy(&header, binding.pvBuffer, sizeof(header));
        Require(header.dwApplicationDataOffset == 32 && header.cbApplicationDataLength == 53 &&
                header.dwInitiatorAddrType == 0 && header.cbInitiatorLength == 0 &&
                header.dwInitiatorOffset == 0 && header.dwAcceptorAddrType == 0 &&
                header.cbAcceptorLength == 0 && header.dwAcceptorOffset == 0,
                "Invalid channel binding header");
        const std::string expected_binding = "tls-server-end-point:" + std::string(32, 'x');
        Require(std::memcmp(static_cast<const char*>(binding.pvBuffer) + 32,
                            expected_binding.data(), expected_binding.size()) == 0, "Binding bytes changed");
        if (calls) {
            Require(input->pBuffers[1].BufferType == SECBUFFER_TOKEN &&
                    input->pBuffers[1].cbBuffer == expected_input.size() &&
                    std::memcmp(input->pBuffers[1].pvBuffer, expected_input.data(), expected_input.size()) == 0,
                    "Server token changed");
        }
        Require(output->cBuffers == 1 && output->pBuffers[0].cbBuffer == 49152, "Wrong output bound");
        ++calls;
        const auto status = calls == 2 ? second_status : step_status;
        if (status < 0) return status;
        if (!omit_context) { context->dwLower = 201; context->dwUpper = 202; }
        *attributes = returned_flags | ((!tls && calls == 2 && !omit_returned_mutual) ? ISC_RET_MUTUAL_AUTH : 0UL);
        std::memcpy(output->pBuffers[0].pvBuffer, "token", 5);
        output->pBuffers[0].cbBuffer = oversize ? 49153 : 5;
        if (empty_output) output->pBuffers[0].cbBuffer = 0;
        if (wrong_pointer) output->pBuffers[0].pvBuffer = nullptr;
        if (wrong_type) output->pBuffers[0].BufferType = SECBUFFER_DATA;
        if (calls == 2) return second_status;
        return early_complete || (tls && !continue_tls) ? SEC_E_OK : SEC_I_CONTINUE_NEEDED;
    }
    SECURITY_STATUS QueryContextAttributesW(PCtxtHandle, ULONG attribute, PVOID buffer) override {
        Require(tls || early_complete || calls == 2, "Security queried before completion");
        ++queries;
        if (attribute == SECPKG_ATTR_PACKAGE_INFO) {
            if (wrong_final_package) package.Name = ntlm_name.data();
            static_cast<SecPkgContext_PackageInfoW*>(buffer)->PackageInfo = &package;
            return query_package_status;
        } else {
            Require(attribute == SECPKG_ATTR_FLAGS, "Unexpected security query");
            static_cast<SecPkgContext_Flags*>(buffer)->Flags = final_flags |
                (tls || omit_queried_mutual ? 0UL : ISC_RET_MUTUAL_AUTH);
            return query_flags_status;
        }
    }
    std::wstring package_name = L"Kerberos";
    std::wstring ntlm_name = L"NTLM";
    std::string expected_input = "proof";
    SecPkgInfoW package{};
    SECURITY_STATUS acquire_status = SEC_E_OK;
    SECURITY_STATUS step_status = SEC_E_OK;
    SECURITY_STATUS second_status = SEC_E_OK;
    SECURITY_STATUS package_status = SEC_E_OK, query_package_status = SEC_E_OK, query_flags_status = SEC_E_OK;
    ULONG returned_flags = 0;
    ULONG final_flags = 0, max_token = 49152;
    bool available = true, wrong_final_package = false, cleanup_valid = true;
    bool empty_output = false, wrong_pointer = false, wrong_type = false;
    bool tls = false;
    bool oversize = false;
    bool omit_returned_mutual = false, omit_queried_mutual = false;
    bool early_complete = false, continue_tls = false;
    bool omit_context = false;
    int calls = 0, queries = 0, acquisitions = 0, credential_frees = 0, context_frees = 0, package_frees = 0;
};
auto Create(const std::shared_ptr<FakeSspi>& api) {
    return CreateWindowsNegotiateContextWith(api, "HTTP/test.example@EXAMPLE.TEST", std::string(32, 'x'),
        api->tls ? KerberosContextMode::TlsAuthenticatedKerberos : KerberosContextMode::MutualSpnego);
}
void Run() {
    for (const bool tls : {false, true}) {
        auto api = std::make_shared<FakeSspi>();
        api->tls = tls;
        {
            auto context = Create(api);
            Require(context.IsOk(), "Context creation failed");
            auto first = context.Value()->Step(std::nullopt);
            Require(first.IsOk(), "First step failed");
            Require(first.Value().output_token == "token", "Output token changed");
            Require(first.Value().state == (tls ? SecurityContextState::Complete : SecurityContextState::Continue),
                    "Wrong first-step state");
            Require(first.Value().mechanism == (tls ? SecurityMechanism::Kerberos : SecurityMechanism::Unknown),
                    "Wrong first-step mechanism");
            Require(!first.Value().mutual_authenticated && !first.Value().delegated, "Unproved security claim");
            Require(api->cleanup_valid && api->queries == (tls ? 2 : 0), "Security query timing wrong");
            if (!tls) {
                const auto final = context.Value()->Step("proof");
                Require(final.IsOk(), "Mutual completion failed");
                Require(final.Value().state == SecurityContextState::Complete &&
                        final.Value().mechanism == SecurityMechanism::Kerberos &&
                        final.Value().mutual_authenticated && !final.Value().delegated &&
                        final.Value().output_token == "token", "Wrong completed security result");
            }
            Require(api->cleanup_valid && api->package_frees == 2, "Package information leaked");
            Require(api->cleanup_valid && api->credential_frees == 1 && api->context_frees == 1, "Completion leaked handles");
            Require(context.Value()->Step("proof").IsErr(), "Completed context reused");
            Require(api->cleanup_valid && api->calls == (tls ? 1 : 2), "Terminal step called SSPI");
        }
        Require(api->cleanup_valid && api->credential_frees == 1 && api->context_frees == 1, "Destructor double freed");
    }
    for (int scenario = 0; scenario < 8; ++scenario) {
        auto api = std::make_shared<FakeSspi>();
        api->omit_returned_mutual = scenario == 0;
        api->omit_queried_mutual = scenario == 1;
        api->early_complete = scenario == 2;
        api->second_status = scenario == 3 ? SEC_E_MESSAGE_ALTERED :
                             scenario == 4 ? SEC_E_BAD_BINDINGS :
                             scenario == 7 ? SEC_I_CONTINUE_NEEDED : SEC_E_OK;
        api->tls = scenario == 5 || scenario == 6;
        api->continue_tls = scenario == 5;
        api->returned_flags = scenario == 6 ? ISC_RET_MUTUAL_AUTH : 0UL;
        {
            auto context = Create(api);
            Require(context.IsOk(), "Negative setup failed");
            auto result = context.Value()->Step(std::nullopt);
            if (scenario < 2 || scenario == 3 || scenario == 4 || scenario == 7) {
                Require(result.IsOk(), "Mutual setup rejected before server proof");
                result = context.Value()->Step("proof");
            }
            Require(result.IsErr(), "Invalid proof/security policy accepted");
            Require(result.Error().category == erpl_adt::ErrorCategory::Authentication &&
                    result.Error().operation == "Negotiate", "Wrong failure classification");
            const auto diagnostic = result.Error().message + result.Error().hint.value_or("");
            Require(diagnostic.find("HTTP/test.example@EXAMPLE.TEST") == std::string::npos &&
                    diagnostic.find(std::string(32, 'x')) == std::string::npos &&
                    diagnostic.find("tls-server-end-point:") == std::string::npos,
                    "Failure disclosed sensitive context");
            if (scenario == 3 || scenario == 4) {
                Require(diagnostic.find("InitializeSecurityContext server proof") != std::string::npos &&
                        diagnostic.find(scenario == 3 ? "0x8009030f" : "0x80090346") != std::string::npos,
                        "Missing actionable server-proof status");
            }
        }
        Require(api->cleanup_valid && api->credential_frees == 1 && api->context_frees == 1, "Proof-failure cleanup wrong");
    }
    for (const auto failure : {SEC_E_INVALID_TOKEN, SEC_E_NO_CREDENTIALS}) {
        auto api = std::make_shared<FakeSspi>();
        api->step_status = failure;
        { auto context = Create(api); Require(context.IsOk(), "Creation failed");
          Require(context.Value()->Step(std::nullopt).IsErr(), "SSPI failure accepted"); }
        Require(api->cleanup_valid && api->context_frees == 0 && api->credential_frees == 1, "First-error cleanup wrong");
    }
    for (int scenario = 0; scenario < 5; ++scenario) {
        auto api = std::make_shared<FakeSspi>();
        api->available = scenario != 0;
        if (scenario == 1) api->package_name = L"NTLM";
        if (scenario == 2) api->max_token = 0;
        if (scenario == 3) api->package_status = SEC_E_SECPKG_NOT_FOUND;
        if (scenario == 4) api->acquire_status = SEC_E_NO_CREDENTIALS;
        Require(Create(api).IsErr(), "Invalid setup accepted");
        Require(api->cleanup_valid && api->calls == 0 && api->context_frees == 0 && api->credential_frees == 0,
                "Failed setup used or freed nonexistent handles");
        Require(api->cleanup_valid && api->package_frees == (scenario == 0 ? 0 : 1), "Setup package buffer leaked");
    }
    for (int scenario = 0; scenario < 5; ++scenario) {
        auto api = std::make_shared<FakeSspi>();
        api->wrong_final_package = scenario == 0;
        if (scenario == 1) api->query_package_status = SEC_E_INVALID_HANDLE;
        if (scenario == 2) api->query_flags_status = SEC_E_INVALID_HANDLE;
        if (scenario == 3) api->final_flags = ISC_RET_DELEGATE;
        if (scenario == 4) api->final_flags = ISC_RET_USED_DCE_STYLE;
        { auto context = Create(api); Require(context.IsOk(), "Creation failed");
          Require(context.Value()->Step(std::nullopt).IsOk(), "First step failed");
          Require(context.Value()->Step("proof").IsErr(), "Unverified completion accepted"); }
        Require(api->cleanup_valid && api->package_frees == 2 && api->context_frees == 1 && api->credential_frees == 1,
                "Final security-check failure leaked resources");
    }
    for (int scenario = 0; scenario < 4; ++scenario) {
        auto api = std::make_shared<FakeSspi>();
        api->empty_output = scenario == 0;
        api->wrong_pointer = scenario == 1;
        api->wrong_type = scenario == 2;
        api->omit_context = scenario == 3;
        { auto context = Create(api); Require(context.IsOk(), "Creation failed");
          Require(context.Value()->Step(std::nullopt).IsErr(), "Invalid output/context accepted");
          const auto calls = api->calls;
          const auto contexts = api->context_frees;
          const auto credentials = api->credential_frees;
          Require(context.Value()->Step("proof").IsErr(), "Failed context reused");
          Require(api->calls == calls && api->context_frees == contexts &&
                  api->credential_frees == credentials, "Failed context called SSPI or freed twice"); }
        Require(api->cleanup_valid && api->context_frees == (scenario == 3 ? 0 : 1) &&
                api->credential_frees == 1, "Output-error cleanup wrong");
    }
    for (int scenario = 0; scenario < 5; ++scenario) {
        auto api = std::make_shared<FakeSspi>();
        {
            auto context = Create(api); Require(context.IsOk(), "Creation failed");
            if (scenario != 0) Require(context.Value()->Step(std::nullopt).IsOk(), "First step failed");
            if (scenario == 4) {
                api->expected_input.assign(49152, 'a');
                Require(context.Value()->Step(api->expected_input).IsOk(), "Maximum input rejected");
            } else {
                const std::string token(scenario == 0 ? 5 : scenario == 3 ? 49153 : 0, 'a');
                const auto result = context.Value()->Step(scenario == 1 ? std::nullopt :
                    std::optional<std::string_view>(token));
                Require(result.IsErr(), "Invalid input sequence/size accepted");
                Require(api->cleanup_valid && api->calls == (scenario == 0 ? 0 : 1), "Invalid input reached SSPI");
            }
        }
        Require(api->cleanup_valid && api->credential_frees == 1 && api->context_frees == (scenario == 0 ? 0 : 1),
                "Input-validation cleanup wrong");
    }
    for (int scenario = 0; scenario < 3; ++scenario) {
        auto api = std::make_shared<FakeSspi>();
        api->oversize = scenario == 0;
        api->returned_flags = scenario == 1 ? ISC_RET_DELEGATE : 0UL;
        { auto context = Create(api); Require(context.IsOk(), "Creation failed");
          auto step = context.Value()->Step(std::nullopt);
          Require(scenario == 2 ? step.IsOk() : step.IsErr(), "Invalid result accepted"); }
        Require(api->cleanup_valid && api->context_frees == 1 && api->credential_frees == 1, "Failure/abandonment cleanup wrong");
    }
}
}
int main() {
    try { Run(); std::cout << "SSPI contract checks passed\n"; return 0; }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}

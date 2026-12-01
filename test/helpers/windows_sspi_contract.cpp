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
    bool Available() const override { return true; }
    SECURITY_STATUS QuerySecurityPackageInfoW(SEC_WCHAR* name, PSecPkgInfoW* info) override {
        Require(std::wcscmp(name, L"Kerberos") == 0, "Wrong package requested");
        package.Name = package_name.data();
        package.cbMaxToken = 49152;
        *info = &package;
        return SEC_E_OK;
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
        Require(credential->dwLower == 101 && credential->dwUpper == 102, "Wrong credential freed");
        ++credential_frees;
        return SEC_E_OK;
    }
    SECURITY_STATUS DeleteSecurityContext(PCtxtHandle context) override {
        Require(context->dwLower == 201 && context->dwUpper == 202, "Wrong context deleted");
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
            Require(input->pBuffers[1].BufferType == SECBUFFER_TOKEN && input->pBuffers[1].cbBuffer == 5 &&
                    std::memcmp(input->pBuffers[1].pvBuffer, "proof", 5) == 0, "Server token changed");
        }
        Require(output->cBuffers == 1 && output->pBuffers[0].cbBuffer == 49152, "Wrong output bound");
        ++calls;
        if (step_status < 0) return step_status;
        context->dwLower = 201; context->dwUpper = 202;
        *attributes = returned_flags | ((!tls && calls == 2) ? ISC_RET_MUTUAL_AUTH : 0UL);
        std::memcpy(output->pBuffers[0].pvBuffer, "token", 5);
        output->pBuffers[0].cbBuffer = oversize ? 49153 : 5;
        return tls || calls == 2 ? SEC_E_OK : SEC_I_CONTINUE_NEEDED;
    }
    SECURITY_STATUS QueryContextAttributesW(PCtxtHandle, ULONG attribute, PVOID buffer) override {
        Require(tls || calls == 2, "Security queried before completion");
        ++queries;
        if (attribute == SECPKG_ATTR_PACKAGE_INFO) {
            static_cast<SecPkgContext_PackageInfoW*>(buffer)->PackageInfo = &package;
        } else {
            Require(attribute == SECPKG_ATTR_FLAGS, "Unexpected security query");
            static_cast<SecPkgContext_Flags*>(buffer)->Flags = tls ? 0UL : ISC_RET_MUTUAL_AUTH;
        }
        return SEC_E_OK;
    }
    std::wstring package_name = L"Kerberos";
    SecPkgInfoW package{};
    SECURITY_STATUS acquire_status = SEC_E_OK;
    SECURITY_STATUS step_status = SEC_E_OK;
    ULONG returned_flags = 0;
    bool tls = false;
    bool oversize = false;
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
            Require(api->queries == (tls ? 2 : 0), "Security query timing wrong");
            if (!tls) Require(context.Value()->Step("proof").IsOk(), "Mutual completion failed");
            Require(api->credential_frees == 1 && api->context_frees == 1, "Completion leaked handles");
            Require(context.Value()->Step("proof").IsErr(), "Completed context reused");
        }
        Require(api->credential_frees == 1 && api->context_frees == 1, "Destructor double freed");
    }
    for (const auto failure : {SEC_E_INVALID_TOKEN, SEC_E_NO_CREDENTIALS}) {
        auto api = std::make_shared<FakeSspi>();
        api->step_status = failure;
        { auto context = Create(api); Require(context.IsOk(), "Creation failed");
          Require(context.Value()->Step(std::nullopt).IsErr(), "SSPI failure accepted"); }
        Require(api->context_frees == 0 && api->credential_frees == 1, "First-error cleanup wrong");
    }
    for (int scenario = 0; scenario < 3; ++scenario) {
        auto api = std::make_shared<FakeSspi>();
        api->oversize = scenario == 0;
        api->returned_flags = scenario == 1 ? ISC_RET_DELEGATE : 0UL;
        { auto context = Create(api); Require(context.IsOk(), "Creation failed");
          auto step = context.Value()->Step(std::nullopt);
          Require(scenario == 2 ? step.IsOk() : step.IsErr(), "Invalid result accepted"); }
        Require(api->context_frees == 1 && api->credential_frees == 1, "Failure/abandonment cleanup wrong");
    }
}
}
int main() {
    try { Run(); std::cout << "SSPI contract checks passed\n"; return 0; }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}

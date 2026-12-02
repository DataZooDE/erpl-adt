#pragma once
#if defined(_WIN32)
#ifndef SECURITY_WIN32
#define SECURITY_WIN32
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <security.h>
#include "gss_negotiate_context.hpp"

namespace erpl_adt::detail {
// Private SDK boundary. Object-local collaborators avoid global callback state.
class ISspi {
public:
    virtual ~ISspi() = default;
    virtual bool Available() const = 0;
    virtual SECURITY_STATUS QuerySecurityPackageInfoW(SEC_WCHAR*, PSecPkgInfoW*) = 0;
    virtual SECURITY_STATUS FreeContextBuffer(PVOID) = 0;
    virtual SECURITY_STATUS AcquireCredentialsHandleW(SEC_WCHAR*, SEC_WCHAR*, ULONG,
        PLUID, PVOID, SEC_GET_KEY_FN, PVOID, PCredHandle, PTimeStamp) = 0;
    virtual SECURITY_STATUS FreeCredentialsHandle(PCredHandle) = 0;
    virtual SECURITY_STATUS DeleteSecurityContext(PCtxtHandle) = 0;
    virtual SECURITY_STATUS InitializeSecurityContextW(PCredHandle, PCtxtHandle, SEC_WCHAR*,
        ULONG, ULONG, ULONG, PSecBufferDesc, ULONG, PCtxtHandle, PSecBufferDesc, PULONG, PTimeStamp) = 0;
    virtual SECURITY_STATUS QueryContextAttributesW(PCtxtHandle, ULONG, PVOID) = 0;
};
[[nodiscard]] Result<std::unique_ptr<INegotiateSecurityContext>, Error>
CreateWindowsNegotiateContextWith(std::shared_ptr<ISspi> api, const std::string& principal,
                                 const std::string& digest, KerberosContextMode mode);
}
#endif

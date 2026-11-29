#include <erpl_adt/config/profile_credential_store.hpp>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wincred.h>
#include <array>
#include <vector>

namespace erpl_adt {
namespace {
using Failure = CredentialStoreError;
using Secret = Result<std::string, Failure>;
using Status = Result<void, Failure>;
constexpr std::size_t kMaximumPayloadBytes = 2048;

Failure Classify(DWORD error) {
    switch (error) {
    case ERROR_NOT_FOUND: return Failure::Missing;
    case ERROR_ACCESS_DENIED: return Failure::Denied;
    case ERROR_INVALID_PARAMETER:
    case ERROR_INVALID_FLAGS:
    case ERROR_BAD_USERNAME: return Failure::Invalid;
    default: return Failure::Unavailable;
    }
}
std::wstring Target(const ProfileId& id) {
    // ProfileId is validated ASCII hex; this is not a general UTF-8 conversion.
    return L"de.datazoo.erpl-adt.profile/" + std::wstring(id.Value().begin(), id.Value().end());
}
struct CredentialDeleter {
    void operator()(CREDENTIALW* credential) const {
        if (credential->CredentialBlob && credential->CredentialBlobSize != 0)
            SecureZeroMemory(credential->CredentialBlob, credential->CredentialBlobSize);
        CredFree(credential);
    }
};
using Credential = std::unique_ptr<CREDENTIALW, CredentialDeleter>;

class WindowsCredentialStore final : public IProfileCredentialStore {
public:
    Secret Read(const ProfileId& id) override {
        const auto target = Target(id);
        PCREDENTIALW raw = nullptr;
        if (!CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &raw))
            return Secret::Err(Classify(GetLastError()));
        const Credential credential(raw);
        if (!credential || credential->Type != CRED_TYPE_GENERIC ||
            credential->Persist != CRED_PERSIST_LOCAL_MACHINE ||
            !credential->CredentialBlob || credential->CredentialBlobSize == 0 ||
            credential->CredentialBlobSize > kMaximumPayloadBytes)
            return Secret::Err(Failure::Invalid);
        return Secret::Ok(std::string(reinterpret_cast<const char*>(credential->CredentialBlob),
                                      credential->CredentialBlobSize));
    }
    Status Create(const ProfileId& id, std::string_view payload) override {
        if (payload.empty() || payload.size() > kMaximumPayloadBytes)
            return Status::Err(Failure::Invalid);
        auto target = Target(id);
        // Enrollment holds the profile write lock and owns a fresh random ID.
        // CredWrite overwrites existing targets, so refuse any pre-existing item,
        // including malformed ones, before attempting the write.
        PCREDENTIALW raw = nullptr;
        if (CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &raw)) {
            const Credential existing(raw);
            return Status::Err(Failure::Conflict);
        }
        const auto read_error = GetLastError();
        if (read_error != ERROR_NOT_FOUND) return Status::Err(Classify(read_error));
        std::vector<BYTE> bytes(payload.begin(), payload.end());
        std::wstring comment = L"erpl-adt connection credential";
        CREDENTIALW credential{};
        credential.Type = CRED_TYPE_GENERIC;
        credential.TargetName = target.data();
        credential.Comment = comment.data();
        credential.CredentialBlobSize = static_cast<DWORD>(bytes.size());
        credential.CredentialBlob = bytes.data();
        credential.Persist = CRED_PERSIST_LOCAL_MACHINE;
        const auto written = CredWriteW(&credential, 0);
        const auto write_error = written ? ERROR_SUCCESS : GetLastError();
        SecureZeroMemory(bytes.data(), bytes.size());
        return written ? Status::Ok() : Status::Err(Classify(write_error));
    }
    Status Remove(const ProfileId& id) override {
        const auto target = Target(id);
        if (!CredDeleteW(target.c_str(), CRED_TYPE_GENERIC, 0))
            return Status::Err(Classify(GetLastError()));
        return Status::Ok();
    }
};
}

Result<std::unique_ptr<IProfileCredentialStore>, CredentialStoreError>
CreateNativeProfileCredentialStore(const NativeCredentialStoreOptions& options) {
    using Store = Result<std::unique_ptr<IProfileCredentialStore>, Failure>;
    if (options.keychain) return Store::Err(Failure::Invalid);
    std::array<DWORD, CRED_TYPE_MAXIMUM> persistence{};
    if (!CredGetSessionTypes(static_cast<DWORD>(persistence.size()), persistence.data()))
        return Store::Err(Classify(GetLastError()));
    if (persistence[CRED_TYPE_GENERIC] < CRED_PERSIST_LOCAL_MACHINE)
        return Store::Err(Failure::Unavailable);
    return Store::Ok(std::make_unique<WindowsCredentialStore>());
}
}
#endif

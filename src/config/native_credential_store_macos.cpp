#include <erpl_adt/config/profile_credential_store.hpp>

#ifdef __APPLE__
#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>
#include <new>
#include <type_traits>

namespace erpl_adt {
namespace {
using Failure = CredentialStoreError;
using Status = Result<void, Failure>;
using Secret = Result<std::string, Failure>;
constexpr std::size_t kMaximumPayloadBytes = 2048;

template<class T> struct Release {
    void operator()(std::remove_pointer_t<T>* value) const { CFRelease(value); }
};
template<class T> using Owned = std::unique_ptr<std::remove_pointer_t<T>, Release<T>>;
template<class T> Owned<T> Adopt(T value) {
    if (!value) throw std::bad_alloc();
    return Owned<T>(value);
}
Failure Classify(OSStatus status) {
    switch (status) {
    case errSecItemNotFound: return Failure::Missing;
    case errSecDuplicateItem: return Failure::Conflict;
    case errSecNoAccessForItem:
    case errSecWrPerm:
    case errSecAuthFailed:
    case errSecInteractionNotAllowed:
    case errSecUserCanceled: return Failure::Denied;
    case errSecParam:
    case errSecDecode: return Failure::Invalid;
    default: return Failure::Unavailable;
    }
}

// File keychains support standalone CLI processes without provisioning-profile
// entitlements. SecItem performs CRUD; these legacy calls only select/check an
// existing keychain. No process-global search-list or interaction state changes.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
Status CheckInteractionPolicy() {
    Boolean allowed = true;
    if (SecKeychainGetUserInteractionAllowed(&allowed) != errSecSuccess || allowed)
        return Status::Err(Failure::Unavailable);
    return Status::Ok();
}
Result<Owned<SecKeychainRef>, Failure> OpenKeychain(const NativeCredentialStoreOptions& options) {
    SecKeychainRef raw = nullptr;
    const auto status = options.keychain
        ? SecKeychainOpen(options.keychain->c_str(), &raw)
        : SecKeychainCopyDefault(&raw);
    Owned<SecKeychainRef> keychain(raw);
    if (status != errSecSuccess) return Result<Owned<SecKeychainRef>, Failure>::Err(Classify(status));
    if (!keychain) return Result<Owned<SecKeychainRef>, Failure>::Err(Failure::Unavailable);
    return Result<Owned<SecKeychainRef>, Failure>::Ok(std::move(keychain));
}
Status CheckUnlocked(SecKeychainRef keychain) {
    const auto policy = CheckInteractionPolicy();
    if (policy.IsErr()) return policy;
    SecKeychainStatus flags = 0;
    const auto status = SecKeychainGetStatus(keychain, &flags);
    if (status != errSecSuccess) return Status::Err(Classify(status));
    return (flags & kSecUnlockStateStatus) != 0 ? Status::Ok() : Status::Err(Failure::Locked);
}
#pragma clang diagnostic pop

class KeychainStore final : public IProfileCredentialStore {
public:
    explicit KeychainStore(Owned<SecKeychainRef> keychain) : keychain_(std::move(keychain)) {}

    Secret Read(const ProfileId& id) override {
        const auto accessible = CheckUnlocked(keychain_.get());
        if (accessible.IsErr()) return Secret::Err(accessible.Error());
        auto query = Query(id, false);
        CFDictionarySetValue(query.get(), kSecMatchLimit, kSecMatchLimitOne);
        CFDictionarySetValue(query.get(), kSecReturnData, kCFBooleanTrue);
        CFTypeRef raw = nullptr;
        const auto status = SecItemCopyMatching(query.get(), &raw);
        Owned<CFTypeRef> result(raw);
        if (CheckInteractionPolicy().IsErr()) return Secret::Err(Failure::Unavailable);
        if (status != errSecSuccess) return Secret::Err(Classify(status));
        if (!result || CFGetTypeID(result.get()) != CFDataGetTypeID()) return Secret::Err(Failure::Invalid);
        const auto data = static_cast<CFDataRef>(result.get());
        const auto size = CFDataGetLength(data);
        if (size <= 0 || static_cast<std::size_t>(size) > kMaximumPayloadBytes)
            return Secret::Err(Failure::Invalid);
        const auto* bytes = CFDataGetBytePtr(data);
        if (!bytes) return Secret::Err(Failure::Invalid);
        return Secret::Ok(std::string(reinterpret_cast<const char*>(bytes), static_cast<std::size_t>(size)));
    }

    Status Create(const ProfileId& id, std::string_view payload) override {
        if (payload.empty() || payload.size() > kMaximumPayloadBytes) return Status::Err(Failure::Invalid);
        const auto accessible = CheckUnlocked(keychain_.get());
        if (accessible.IsErr()) return accessible;
        auto query = Query(id, true);
        const auto data = Adopt(CFDataCreate(kCFAllocatorDefault,
            reinterpret_cast<const UInt8*>(payload.data()), static_cast<CFIndex>(payload.size())));
        CFDictionarySetValue(query.get(), kSecValueData, data.get());
        const auto status = SecItemAdd(query.get(), nullptr);
        // A successful add can precede a policy violation. Enrollment already
        // treats errors as possibly-written and reports the ID if rollback is
        // prevented by the no-UI policy; never re-enable interaction for cleanup.
        if (CheckInteractionPolicy().IsErr()) return Status::Err(Failure::Unavailable);
        return status == errSecSuccess ? Status::Ok() : Status::Err(Classify(status));
    }

    Status Remove(const ProfileId& id) override {
        const auto accessible = CheckUnlocked(keychain_.get());
        if (accessible.IsErr()) return accessible;
        auto query = Query(id, false);
        const auto status = SecItemDelete(query.get());
        if (CheckInteractionPolicy().IsErr()) return Status::Err(Failure::Unavailable);
        return status == errSecSuccess ? Status::Ok() : Status::Err(Classify(status));
    }

private:
    Owned<CFMutableDictionaryRef> Query(const ProfileId& id, bool adding) const {
        auto query = Adopt(CFDictionaryCreateMutable(kCFAllocatorDefault, 0,
            &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks));
        const auto account = Adopt(CFStringCreateWithBytes(kCFAllocatorDefault,
            reinterpret_cast<const UInt8*>(id.Value().data()), static_cast<CFIndex>(id.Value().size()),
            kCFStringEncodingUTF8, false));
        CFDictionarySetValue(query.get(), kSecClass, kSecClassGenericPassword);
        // Explicit file-Keychain scope below uses the checked process policy.
        // The deprecated per-query UI flag is ignored by that legacy backend.
        CFDictionarySetValue(query.get(), kSecAttrService, CFSTR("de.datazoo.erpl-adt.profile"));
        CFDictionarySetValue(query.get(), kSecAttrAccount, account.get());
        if (adding) {
            CFDictionarySetValue(query.get(), kSecUseKeychain, keychain_.get());
            CFDictionarySetValue(query.get(), kSecAttrLabel, CFSTR("erpl-adt profile credential"));
        } else {
            auto scope = Adopt(CFArrayCreateMutable(kCFAllocatorDefault, 1, &kCFTypeArrayCallBacks));
            CFArrayAppendValue(scope.get(), keychain_.get());
            CFDictionarySetValue(query.get(), kSecMatchSearchList, scope.get());
        }
        return query;
    }
    Owned<SecKeychainRef> keychain_;
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
Result<void, CredentialStoreError> ConfigureNativeCredentialRuntime() {
    if (SecKeychainSetUserInteractionAllowed(false) != errSecSuccess)
        return Status::Err(Failure::Unavailable);
    return CheckInteractionPolicy();
}
#pragma clang diagnostic pop

Result<std::unique_ptr<IProfileCredentialStore>, CredentialStoreError>
CreateNativeProfileCredentialStore(const NativeCredentialStoreOptions& options) {
    using Store = Result<std::unique_ptr<IProfileCredentialStore>, CredentialStoreError>;
    if (options.keychain && !options.keychain->is_absolute()) return Store::Err(Failure::Invalid);
    const auto policy = CheckInteractionPolicy();
    if (policy.IsErr()) return Store::Err(policy.Error());
    auto keychain = OpenKeychain(options);
    if (keychain.IsErr()) return Store::Err(keychain.Error());
    return Store::Ok(std::make_unique<KeychainStore>(std::move(keychain).Value()));
}
}
#endif

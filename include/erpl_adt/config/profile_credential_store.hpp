#pragma once
#include <erpl_adt/config/profile_id.hpp>
#include <memory>
#include <filesystem>
#include <optional>

namespace erpl_adt {
enum class CredentialStoreError { Missing, Locked, Denied, Unavailable, Conflict, Invalid };

struct NativeCredentialStoreOptions {
    // macOS: constrain all operations to this keychain, without changing the
    // process or user's default/search list. Absent means the OS default.
    std::optional<std::filesystem::path> keychain;
};

class IProfileCredentialStore {
public:
    virtual ~IProfileCredentialStore() = default;
    [[nodiscard]] virtual Result<std::string, CredentialStoreError> Read(const ProfileId& id) = 0;
    // The caller owns a fresh random ID and serializes enrollment. Never replace
    // another enrollment's secret, including when a display name is reused.
    [[nodiscard]] virtual Result<void, CredentialStoreError> Create(
        const ProfileId& id, std::string_view payload) = 0;
    [[nodiscard]] virtual Result<void, CredentialStoreError> Remove(const ProfileId& id) = 0;
};

// Executable startup only: permanently disable macOS file-Keychain interaction
// before starting threads or loading providers. Other platforms are no-ops.
// Call only for commands that need native credentials. Library hosts must opt in
// before using the native factory; it never changes process interaction policy.
[[nodiscard]] Result<void, CredentialStoreError> ConfigureNativeCredentialRuntime();

// Uses the current OS user's credential store. Never prompts, unlocks a store,
// launches a service, or falls back to plaintext files.
[[nodiscard]] Result<std::unique_ptr<IProfileCredentialStore>, CredentialStoreError>
CreateNativeProfileCredentialStore(const NativeCredentialStoreOptions& options = {});
}

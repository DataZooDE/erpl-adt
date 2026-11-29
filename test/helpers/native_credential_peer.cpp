#include <erpl_adt/config/profile_credential_store.hpp>
#include <iostream>
#include <iterator>

using namespace erpl_adt;
namespace {
int Failure(CredentialStoreError error) {
    switch (error) {
    case CredentialStoreError::Missing: std::cout << "missing\n"; break;
    case CredentialStoreError::Locked: std::cout << "locked\n"; break;
    case CredentialStoreError::Denied: std::cout << "denied\n"; break;
    case CredentialStoreError::Unavailable: std::cout << "unavailable\n"; break;
    case CredentialStoreError::Conflict: std::cout << "conflict\n"; break;
    case CredentialStoreError::Invalid: std::cout << "invalid\n"; break;
    }
    return 1;
}
}
int main(int argc, char** argv) {
    if (argc != 3 && argc != 4) return 2;
    const auto id = ProfileId::Create(argv[2]);
    if (id.IsErr()) return 2;
    NativeCredentialStoreOptions options;
    if (argc == 4) options.keychain = std::filesystem::u8path(argv[3]);
    auto store = CreateNativeProfileCredentialStore(options);
    if (store.IsErr()) return Failure(store.Error());
    const std::string action = argv[1];
    if (action == "create") {
        const std::string payload{std::istreambuf_iterator<char>(std::cin), {}};
        const auto result = store.Value()->Create(id.Value(), payload);
        if (result.IsErr()) return Failure(result.Error());
    } else if (action == "remove") {
        const auto result = store.Value()->Remove(id.Value());
        if (result.IsErr()) return Failure(result.Error());
    } else if (action == "verify" || action == "read") {
        const auto result = store.Value()->Read(id.Value());
        if (result.IsErr()) return Failure(result.Error());
        if (action == "verify") {
            const std::string expected{std::istreambuf_iterator<char>(std::cin), {}};
            if (result.Value() != expected) { std::cout << "mismatch\n"; return 2; }
        }
    } else return 2;
    std::cout << "ok\n";
    return 0;
}

#include <erpl_adt/cli/mcp_arguments.hpp>
#include <erpl_adt/cli/native_credential_startup.hpp>
#include <erpl_adt/cli/command_router.hpp>
#include <erpl_adt/config/profile_store.hpp>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string_view>
#ifdef ERPL_ADT_TEST_WRAP_FSYNC
#include <cerrno>
#include <sys/stat.h>
extern "C" int __real_fsync(int descriptor);
extern "C" int __wrap_fsync(int descriptor) {
    const auto* failure = std::getenv("ERPL_ADT_TEST_FAIL_SYNC");
    struct stat information{};
    if (failure && fstat(descriptor, &information) == 0 &&
        ((std::string_view(failure) == "file" && S_ISREG(information.st_mode)) ||
         (std::string_view(failure) == "directory" && S_ISDIR(information.st_mode)))) {
        errno = EIO;
        return -1;
    }
    return __real_fsync(descriptor);
}
#endif
namespace {
class Credentials final : public erpl_adt::IProfileCredentialStore {
public:
    erpl_adt::Result<std::string, erpl_adt::CredentialStoreError> Read(const erpl_adt::ProfileId&) override {
        return erpl_adt::Result<std::string, erpl_adt::CredentialStoreError>::Ok("test-only-native-payload");
    }
    erpl_adt::Result<void, erpl_adt::CredentialStoreError> Create(const erpl_adt::ProfileId&, std::string_view) override {
        return erpl_adt::Result<void, erpl_adt::CredentialStoreError>::Err(erpl_adt::CredentialStoreError::Unavailable);
    }
    erpl_adt::Result<void, erpl_adt::CredentialStoreError> Remove(const erpl_adt::ProfileId&) override {
        std::cout << "native-remove-called\n";
        return erpl_adt::Result<void, erpl_adt::CredentialStoreError>::Ok();
    }
};
}
int main(int argc, char** argv) {
    if (argc >= 2 && std::string_view(argv[1]) == "--startup-probe") {
        const auto arguments = erpl_adt::CommandRouter::Parse(argc - 1, argv + 1);
        if (arguments.IsErr()) return 2;
        auto parsed = arguments.Value();
        if (parsed.group == "mcp") parsed.flags = erpl_adt::ParseMcpFlags(argc - 1, argv + 1);
        std::cout << (erpl_adt::NeedsNativeCredentialStartup(parsed) ? "required" : "not-required") << '\n';
        return 0;
    }
    if (argc != 3 && argc != 4) return 2;
    if (argc == 4 && std::string_view(argv[3]) != "remove") return 2;
    const auto name = erpl_adt::ProfileName::Create(argv[2]);
    if (name.IsErr()) return 2;
    erpl_adt::ConnectionConfig connection;
    connection.host = "test.example.invalid";
    connection.client = erpl_adt::SapClient::Create("001").Value();
    connection.user = "TEST";
    connection.password_env = "TEST_PASSWORD";
    Credentials credentials;
    erpl_adt::ProfileStore store(std::filesystem::u8path(argv[1]), credentials);
    const auto result = argc == 4 ? store.Remove(name.Value()) : store.Import(name.Value(), connection);
    if (result.IsErr()) { std::cerr << result.Error() << '\n'; return 1; }
    return 0;
}

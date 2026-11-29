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
int main(int argc, char** argv) {
    if (argc != 3) return 2;
    const auto name = erpl_adt::ProfileName::Create(argv[2]);
    if (name.IsErr()) return 2;
    erpl_adt::ConnectionConfig connection;
    connection.host = "test.example.invalid";
    connection.client = erpl_adt::SapClient::Create("001").Value();
    connection.user = "TEST";
    connection.password_env = "TEST_PASSWORD";
    erpl_adt::ProfileStore store(std::filesystem::u8path(argv[1]));
    const auto result = store.Import(name.Value(), connection);
    if (result.IsErr()) { std::cerr << result.Error() << '\n'; return 1; }
    return 0;
}

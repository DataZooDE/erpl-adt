#include <erpl_adt/config/atomic_private_file.hpp>
#include <openssl/rand.h>
#include <array>
#include <cerrno>
#include <cstdio>
#include <cstdint>
#include <memory>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif
namespace erpl_adt {
namespace {
namespace fs = std::filesystem;
using Status = Result<void, PrivateFileWriteError>;
fs::path Parent(const fs::path& path) {
    return path.parent_path().empty() ? fs::path(".") : path.parent_path();
}
Result<std::string, std::string> Identifier() {
    std::array<unsigned char, 16> bytes{};
    if (RAND_bytes(bytes.data(), static_cast<int>(bytes.size())) != 1)
        return Result<std::string, std::string>::Err("Cannot generate a profile identifier.");
    constexpr char digits[] = "0123456789abcdef";
    std::string result;
    for (const auto byte : bytes) { result += digits[byte >> 4]; result += digits[byte & 15]; }
    return Result<std::string, std::string>::Ok(std::move(result));
}
struct CloseFile { void operator()(FILE* file) const { std::fclose(file); } };
class TemporaryFile {
public:
    explicit TemporaryFile(fs::path path) : path_(std::move(path)) {}
    ~TemporaryFile() { if (owned_) { std::error_code ignored; fs::remove(path_, ignored); } }
    void Claim() { owned_ = true; }
    void Release() { owned_ = false; }
    const fs::path& Path() const { return path_; }
private:
    fs::path path_;
    bool owned_ = false;
};
#ifdef _WIN32
class WindowsHandle {
public:
    explicit WindowsHandle(HANDLE handle) : handle_(handle) {}
    ~WindowsHandle() { if (handle_ && handle_ != INVALID_HANDLE_VALUE) CloseHandle(handle_); }
    WindowsHandle(const WindowsHandle&) = delete;
    WindowsHandle& operator=(const WindowsHandle&) = delete;
    HANDLE Get() const { return handle_; }
    void Release() { handle_ = INVALID_HANDLE_VALUE; }
private:
    HANDLE handle_;
};
std::unique_ptr<FILE, CloseFile> OpenPrivateStream(TemporaryFile& temporary) {
    HANDLE token_handle = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token_handle)) return {};
    WindowsHandle token(token_handle);
    DWORD token_size = 0;
    if (GetTokenInformation(token.Get(), TokenUser, nullptr, 0, &token_size) ||
        GetLastError() != ERROR_INSUFFICIENT_BUFFER) return {};
    std::vector<unsigned char> token_data(token_size);
    if (!GetTokenInformation(token.Get(), TokenUser, token_data.data(), token_size, &token_size)) return {};
    const auto user = reinterpret_cast<const TOKEN_USER*>(token_data.data())->User.Sid;
    if (!IsValidSid(user)) return {};
    const DWORD acl_size = static_cast<DWORD>(sizeof(ACL) + sizeof(ACCESS_ALLOWED_ACE) - sizeof(DWORD)) + GetLengthSid(user);
    std::vector<unsigned char> acl_data(acl_size);
    const auto acl = reinterpret_cast<ACL*>(acl_data.data());
    SECURITY_DESCRIPTOR security{};
    if (!InitializeAcl(acl, acl_size, ACL_REVISION) ||
        !AddAccessAllowedAceEx(acl, ACL_REVISION, 0, FILE_ALL_ACCESS, user) ||
        !InitializeSecurityDescriptor(&security, SECURITY_DESCRIPTOR_REVISION) ||
        !SetSecurityDescriptorOwner(&security, user, FALSE) ||
        !SetSecurityDescriptorDacl(&security, TRUE, acl, FALSE) ||
        !SetSecurityDescriptorControl(&security, SE_DACL_PROTECTED, SE_DACL_PROTECTED)) return {};
    SECURITY_ATTRIBUTES attributes{};
    attributes.nLength = static_cast<DWORD>(sizeof(attributes));
    attributes.lpSecurityDescriptor = &security;
    // Protect the temporary file at creation, before any password is written.
    WindowsHandle handle(CreateFileW(temporary.Path().c_str(), GENERIC_WRITE, 0, &attributes,
                                    CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr));
    if (handle.Get() == INVALID_HANDLE_VALUE) return {};
    temporary.Claim();
    const int descriptor = _open_osfhandle(reinterpret_cast<std::intptr_t>(handle.Get()), _O_WRONLY | _O_BINARY | _O_NOINHERIT);
    if (descriptor < 0) return {};
    handle.Release(); // The CRT descriptor now owns the Windows handle.
    std::unique_ptr<FILE, CloseFile> file(_fdopen(descriptor, "wb"));
    if (!file) _close(descriptor);
    return file;
}
#endif
}
Result<void, PrivateFileWriteError> AtomicWritePrivateFile(const std::filesystem::path& path,
                                                         std::string_view contents) {
    auto replacement = FileReplacement::Unchanged;
    const auto fail = [&](const std::string& message) {
        PrivateFileWriteError failure;
        failure.message = message;
        failure.replacement = replacement;
        return Status::Err(std::move(failure));
    };
    const auto id = Identifier();
    if (id.IsErr()) return fail(id.Error());
    std::error_code error;
    const auto parent = Parent(path);
    TemporaryFile temporary(parent / (".profiles-" + id.Value() + ".tmp"));
#ifdef _WIN32
    auto file = OpenPrivateStream(temporary);
#else
    int descriptor;
    do { descriptor = open(temporary.Path().c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW, 0600); }
    while (descriptor < 0 && errno == EINTR);
    if (descriptor < 0) return fail("Cannot create private temporary profile storage.");
    temporary.Claim();
    std::unique_ptr<FILE, CloseFile> file(fdopen(descriptor, "wb"));
    if (!file) { close(descriptor); return fail("Cannot open temporary profile stream."); }
#endif
    if (!file) return fail("Cannot create temporary profile storage.");
    temporary.Claim();
    if (std::fwrite(contents.data(), 1, contents.size(), file.get()) != contents.size() || std::fflush(file.get()) != 0)
        return fail("Cannot write complete profile storage.");
    int synced;
#ifdef _WIN32
    do { synced = _commit(_fileno(file.get())); } while (synced != 0 && errno == EINTR);
#else
    do { synced = fsync(fileno(file.get())); } while (synced != 0 && errno == EINTR);
#endif
    if (synced != 0) return fail("Cannot synchronize profile storage; existing data was not changed.");
    if (std::fclose(file.release()) != 0) return fail("Cannot close profile storage.");
    const auto target_state = fs::symlink_status(path, error);
    if (!error && fs::is_directory(target_state)) return fail("Cannot replace a directory with private storage.");
    error.clear();
    // A failed rename can already have installed the new file on a remote
    // filesystem or after a write-through error. Never infer non-commit from
    // the syscall error alone.
    replacement = FileReplacement::Uncertain;
#ifdef _WIN32
    if (!MoveFileExW(temporary.Path().c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return fail("Cannot install profile storage atomically.");
#else
    fs::rename(temporary.Path(), path, error);
    if (error) return fail("Cannot install profile storage atomically.");
#endif
    replacement = FileReplacement::Replaced;
    temporary.Release();
#ifndef _WIN32
    int directory;
    do { directory = open(parent.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC); }
    while (directory < 0 && errno == EINTR);
    if (directory < 0) return fail("Profile storage replaced, but directory synchronization failed; reread before retrying.");
    do { synced = fsync(directory); } while (synced != 0 && errno == EINTR);
    const auto closed = close(directory);
    if (synced != 0 || closed != 0)
        return fail("Profile storage replaced, but directory synchronization failed; reread before retrying.");
#endif
    return Status::Ok();
}
}

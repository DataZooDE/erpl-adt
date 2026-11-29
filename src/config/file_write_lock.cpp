#include <erpl_adt/config/file_write_lock.hpp>
#include <cerrno>
#include <optional>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
namespace erpl_adt {
namespace {
namespace fs = std::filesystem;
using Status = Result<void, std::string>;
fs::path Parent(const fs::path& path) {
    return path.parent_path().empty() ? fs::path(".") : path.parent_path();
}
Status PrepareDirectory(const fs::path& path) {
    std::error_code error;
    const auto parent = Parent(path);
    const bool created = fs::create_directories(parent, error);
    if (error) return Status::Err("Cannot create the storage directory.");
#ifndef _WIN32
    if (created) fs::permissions(parent, fs::perms::owner_all, error);
    if (error) return Status::Err("Cannot protect the storage directory.");
#else
    static_cast<void>(created);
#endif
    return Status::Ok();
}
// A separate, persistent lock inode protects the complete read/modify/replace
// transaction. Never remove it: unlinking allows two writers to lock different
// inodes for the same store. Closing the handle releases a crashed writer's lock.
class WriteLock final : public FileWriteLock {
public:
    WriteLock() = default;
    WriteLock(const WriteLock&) = delete;
    WriteLock& operator=(const WriteLock&) = delete;
    ~WriteLock() override {
        if (handle_) {
#ifdef _WIN32
            if (locked_) {
                OVERLAPPED overlap{};
                UnlockFileEx(*handle_, 0, 1, 0, &overlap);
            }
            CloseHandle(*handle_);
#else
            close(*handle_);
#endif
        }
    }
    static Result<std::unique_ptr<WriteLock>, std::string> Acquire(const fs::path& path) {
        using Lock = Result<std::unique_ptr<WriteLock>, std::string>;
        const auto prepared = PrepareDirectory(path);
        if (prepared.IsErr()) return Lock::Err(prepared.Error());
        auto lock_path = path;
        lock_path += ".lock";
        auto lock = std::make_unique<WriteLock>();
#ifdef _WIN32
        const auto handle = CreateFileW(lock_path.c_str(), GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        if (handle == INVALID_HANDLE_VALUE) return Lock::Err("Cannot open storage lock.");
        lock->handle_ = handle;
        BY_HANDLE_FILE_INFORMATION information{};
        if (!GetFileInformationByHandle(handle, &information) ||
            (information.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)))
            return Lock::Err("Storage lock must be a regular file.");
        OVERLAPPED overlap{};
        if (!LockFileEx(handle, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 1, 0, &overlap)) {
            return Lock::Err(GetLastError() == ERROR_LOCK_VIOLATION ?
                "Storage is busy; retry after the other writer finishes." :
                "Cannot lock storage on this filesystem; check filesystem support and permissions.");
        }
        lock->locked_ = true;
#else
        int descriptor;
        do { descriptor = open(lock_path.c_str(), O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600); }
        while (descriptor < 0 && errno == EINTR);
        if (descriptor < 0) return Lock::Err("Cannot open storage lock.");
        lock->handle_ = descriptor;
        struct stat information{};
        if (fstat(descriptor, &information) != 0 || !S_ISREG(information.st_mode))
            return Lock::Err("Storage lock must be a regular file.");
        int locked;
        do { locked = flock(descriptor, LOCK_EX | LOCK_NB); } while (locked != 0 && errno == EINTR);
        if (locked != 0) return Lock::Err(errno == EWOULDBLOCK || errno == EAGAIN ?
            "Storage is busy; retry after the other writer finishes." :
            "Cannot lock storage on this filesystem; check filesystem support and permissions.");
#endif
        return Lock::Ok(std::move(lock));
    }
private:
#ifdef _WIN32
    std::optional<HANDLE> handle_;
    bool locked_ = false;
#else
    std::optional<int> handle_;
#endif
};
}
Result<std::unique_ptr<FileWriteLock>, std::string> AcquireFileWriteLock(const std::filesystem::path& path) {
    using Lock = Result<std::unique_ptr<FileWriteLock>, std::string>;
    auto acquired = WriteLock::Acquire(path);
    if (acquired.IsErr()) return Lock::Err(acquired.Error());
    return Lock::Ok(std::move(acquired).Value());
}
}

#pragma once
#include <erpl_adt/core/result.hpp>
#include <filesystem>
#include <memory>

namespace erpl_adt {
// Keeps a persistent sibling .lock file locked until destruction. Acquisition
// is nonblocking; all cooperating writers must hold this lease through commit.
class FileWriteLock {
public:
    virtual ~FileWriteLock() = default;
};
[[nodiscard]] Result<std::unique_ptr<FileWriteLock>, std::string> AcquireFileWriteLock(
    const std::filesystem::path& path);
}

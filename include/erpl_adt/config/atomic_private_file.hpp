#pragma once
#include <erpl_adt/core/result.hpp>
#include <filesystem>
#include <string_view>

namespace erpl_adt {
enum class FileReplacement { Unchanged, Replaced, Uncertain };
struct PrivateFileWriteError {
    std::string message;
    FileReplacement replacement = FileReplacement::Unchanged;
};
class IPrivateFileWriter {
public:
    virtual ~IPrivateFileWriter() = default;
    [[nodiscard]] virtual Result<void, PrivateFileWriteError> Write(
        const std::filesystem::path& path, std::string_view contents) = 0;
};
// Caller holds the destination's FileWriteLock. Replaced/Uncertain failures
// require retaining dependencies that the destination may now reference.
[[nodiscard]] Result<void, PrivateFileWriteError> AtomicWritePrivateFile(
    const std::filesystem::path& path, std::string_view contents);
}

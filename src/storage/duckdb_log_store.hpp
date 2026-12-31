#pragma once

#include <erpl_adt/storage/log_store.hpp>

namespace erpl_adt::log_store {

[[nodiscard]] Error StoreError(const std::filesystem::path& path, const std::string& message,
                               ErrorCategory category = ErrorCategory::Internal);

// An existing file that cannot be continued.
[[nodiscard]] Error NoExport(const std::filesystem::path& path, const std::string& why);

// Moves the carried ids from the checkpoint into the state.
void TakeCarried(LogState& state);

void OwnerOnly(const std::filesystem::path& path);

// A new file is written under this name and then put in its place.
[[nodiscard]] std::filesystem::path NewPath(const std::filesystem::path& path);
[[nodiscard]] Result<void, Error> Place(const std::filesystem::path& fresh,
                                        const std::filesystem::path& path);

// The file is opened for each call only, so that others can query it meanwhile.
class DuckDbLogStore final : public ILogStore {
public:
    DuckDbLogStore(std::filesystem::path path, bool is_new)
        : path_(std::move(path)), is_new_(is_new) {}

    [[nodiscard]] static Result<LogState, Error> Load(const std::filesystem::path& path);
    [[nodiscard]] Result<void, Error> Append(const std::vector<LogEvent>& events,
                                             const LogCheckpoint& checkpoint) override;

private:
    std::filesystem::path path_;
    bool is_new_;
};

}  // namespace erpl_adt::log_store

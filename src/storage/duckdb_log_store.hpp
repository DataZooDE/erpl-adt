#pragma once

#include <erpl_adt/storage/log_store.hpp>

namespace erpl_adt::log_store {

[[nodiscard]] Error StoreError(const std::filesystem::path& path, const std::string& message,
                               ErrorCategory category = ErrorCategory::Internal);

// Moves the ids of `before` from the checkpoint into the state.
void TakeBefore(LogState& state);

// The file is opened for each call only, so that others can query it meanwhile.
class DuckDbLogStore final : public ILogStore {
public:
    explicit DuckDbLogStore(std::filesystem::path path) : path_(std::move(path)) {}

    [[nodiscard]] static Result<LogState, Error> Load(const std::filesystem::path& path);
    [[nodiscard]] Result<void, Error> Create();
    [[nodiscard]] Result<void, Error> Append(const std::vector<LogEvent>& events,
                                             const LogCheckpoint& checkpoint) override;

private:
    std::filesystem::path path_;
};

}  // namespace erpl_adt::log_store

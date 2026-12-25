#pragma once

#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>

namespace erpl_adt {

// Cancels a blocking call that outlasts its limit, from a second thread. For
// transports without a per-call timeout (RFC): `cancel` returns false while
// there is nothing to cancel yet, and is then tried again until the call ends.
class CallDeadline final {
public:
    CallDeadline(std::function<bool()> cancel, std::optional<std::chrono::milliseconds> limit) {
        if (!limit) return;
        thread_ = std::thread([this, stop = std::move(cancel), allowed = *limit] {
            std::unique_lock<std::mutex> lock(mutex_);
            std::chrono::milliseconds wait = allowed;
            while (!wake_.wait_for(lock, wait, [this] { return finished_; })) {
                if (stop()) {
                    cancelled_ = true;
                    return;
                }
                wait = std::chrono::milliseconds(100);  // the request is still being sent
            }
        });
    }
    ~CallDeadline() { Finish(); }
    CallDeadline(const CallDeadline&) = delete;
    CallDeadline& operator=(const CallDeadline&) = delete;

    // Ends the watch after the call returned; true when it was cancelled.
    bool Finish() {
        if (thread_.joinable()) {
            {
                std::lock_guard<std::mutex> lock(mutex_);
                finished_ = true;
            }
            wake_.notify_one();
            thread_.join();
        }
        return cancelled_;
    }

private:
    std::mutex mutex_;
    std::condition_variable wake_;
    bool finished_ = false;
    bool cancelled_ = false;
    std::thread thread_;
};

}  // namespace erpl_adt

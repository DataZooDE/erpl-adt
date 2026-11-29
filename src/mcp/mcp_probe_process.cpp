#include <erpl_adt/mcp/mcp_probe_process.hpp>
#include <reproc/reproc.h>
#include <array>
#include <algorithm>
#include <limits>
#include <thread>
#include <system_error>
#ifndef _WIN32
#include <pthread.h>
#include <signal.h>
#endif

namespace erpl_adt {
namespace {
using Json = nlohmann::json;
using Failure = McpProbeFailure;
#ifndef _WIN32
// A short-lived writer thread keeps SIGPIPE blocked until it exits. Thread-
// directed signals from EPIPE then die with the thread; no signal-consuming
// wait or process-wide signal-handler change is needed.
int WriteWithoutPipeSignal(reproc_t* process, const uint8_t* bytes, std::size_t size) {
    int result = REPROC_EPIPE;
    try {
        std::thread writer([&] {
            sigset_t blocked;
            sigemptyset(&blocked);
            sigaddset(&blocked, SIGPIPE);
            if (pthread_sigmask(SIG_BLOCK, &blocked, nullptr) == 0)
                result = reproc_write(process, bytes, size);
        });
        writer.join();
    } catch (const std::system_error&) {
        return REPROC_EPIPE;
    }
    return result;
}
#endif
class ProcessChannel final : public IMcpProbeChannel {
public:
    bool Start(const std::filesystem::path& executable, const std::filesystem::path& profile) {
        if (!process_) return false;
        reproc_options options{};
        options.nonblocking = true;
        options.redirect.err.type = REPROC_REDIRECT_DISCARD;
        options.stop.first = {REPROC_STOP_WAIT, 100};
        options.stop.second = {REPROC_STOP_TERMINATE, 100};
        options.stop.third = {REPROC_STOP_KILL, 1000};
        const std::vector<std::string> arguments{executable.u8string(), "--config", profile.u8string(), "mcp"};
        std::vector<const char*> argv;
        for (const auto& argument : arguments) argv.push_back(argument.c_str());
        argv.push_back(nullptr);
        return reproc_start(process_.get(), argv.data(), options) >= 0;
    }
    ~ProcessChannel() override { if (process_) static_cast<void>(reproc_close(process_.get(), REPROC_STREAM_IN)); }
    Result<void, Failure> Notify(const Json& message, ProbeDeadline deadline) override {
        using Sent = Result<void, Failure>;
        const auto text = message.dump() + "\n";
        const std::vector<uint8_t> bytes(text.begin(), text.end());
        std::size_t offset = 0;
        while (offset < bytes.size()) {
            if (std::chrono::steady_clock::now() >= deadline) return Sent::Err(Failure::Timeout);
#ifndef _WIN32
            const auto written = WriteWithoutPipeSignal(process_.get(), bytes.data() + offset, bytes.size() - offset);
#else
            const auto written = reproc_write(process_.get(), bytes.data() + offset, bytes.size() - offset);
#endif
            if (written > 0) offset += static_cast<std::size_t>(written);
            if (written < 0 && written != REPROC_EWOULDBLOCK) return Sent::Err(Failure::Closed);
            if (offset < bytes.size()) {
                if (const auto error = Wait(REPROC_EVENT_IN, deadline)) return Sent::Err(*error);
            }
        }
        return Sent::Ok();
    }
    Result<Json, Failure> Request(const Json& request, ProbeDeadline deadline) override {
        using Reply = Result<Json, Failure>;
        const auto sent = Notify(request, deadline);
        if (sent.IsErr()) return Reply::Err(sent.Error());
        unsigned notifications = 0;
        for (;;) {
            if (std::chrono::steady_clock::now() >= deadline) return Reply::Err(Failure::Timeout);
            const auto newline = pending_.find('\n');
            if (newline != std::string::npos) {
                auto message = Json::parse(pending_.substr(0, newline), nullptr, false);
                pending_.erase(0, newline + 1);
                if (!message.is_object()) return Reply::Err(Failure::Protocol);
                if (message.contains("id")) return Reply::Ok(std::move(message));
                if (!message.contains("method") || !message["method"].is_string() ||
                    !message.contains("jsonrpc") || message["jsonrpc"] != "2.0" || ++notifications > 128)
                    return Reply::Err(Failure::Protocol);
                continue;
            }
            std::array<uint8_t, 4096> buffer{};
            const auto read = reproc_read(process_.get(), REPROC_STREAM_OUT, buffer.data(), buffer.size());
            if (read > 0) {
                pending_.append(buffer.begin(), buffer.begin() + read);
                if (pending_.size() > 4 * 1024 * 1024) return Reply::Err(Failure::Protocol);
                continue;
            }
            if (read < 0 && read != REPROC_EWOULDBLOCK) return Reply::Err(Failure::Closed);
            if (const auto error = Wait(REPROC_EVENT_OUT, deadline)) return Reply::Err(*error);
        }
    }
private:
    std::optional<Failure> Wait(int event, ProbeDeadline deadline) {
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now()).count();
        if (left <= 0) return Failure::Timeout;
        const auto timeout = static_cast<int>(std::min<int64_t>(left, std::numeric_limits<int>::max()));
        reproc_event_source source{};
        source.process = process_.get();
        source.interests = event;
        const auto ready = reproc_poll(&source, 1, timeout);
        if (ready == REPROC_ETIMEDOUT || ready == 0) return Failure::Timeout;
        if (ready < 0) return Failure::Closed;
        return std::nullopt;
    }
    std::unique_ptr<reproc_t, decltype(&reproc_destroy)> process_{reproc_new(), reproc_destroy};
    std::string pending_;
};
}
Result<std::unique_ptr<IMcpProbeChannel>, Failure> StartMcpProbe(
    const std::filesystem::path& executable, const std::filesystem::path& profile, ProbeDeadline deadline) {
    using Started = Result<std::unique_ptr<IMcpProbeChannel>, Failure>;
    if (std::chrono::steady_clock::now() >= deadline) return Started::Err(Failure::Timeout);
    auto channel = std::make_unique<ProcessChannel>();
    if (!channel->Start(executable, profile)) return Started::Err(Failure::Closed);
    return Started::Ok(std::move(channel));
}
}

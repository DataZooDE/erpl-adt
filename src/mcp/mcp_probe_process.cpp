#include <erpl_adt/mcp/mcp_probe_process.hpp>
#include <reproc/reproc.h>
#include <array>
#include <algorithm>
#include <limits>

#ifndef _WIN32
#include <cerrno>
#include <fcntl.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace erpl_adt {
namespace {
using Json = nlohmann::json;
using Failure = McpProbeFailure;
#ifndef _WIN32
// Socket writes can suppress SIGPIPE on both Linux and macOS without touching
// process-wide handlers or relying on thread-directed signal semantics.
class SocketInput {
public:
    SocketInput() = default;
    SocketInput(const SocketInput&) = delete;
    SocketInput& operator=(const SocketInput&) = delete;
    ~SocketInput() { CloseReader(); CloseWriter(); }
    bool Open() {
        std::array<int, 2> sockets{};
        if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets.data()) != 0) return false;
        reader_ = sockets[0];
        writer_ = sockets[1];
        if (fcntl(*reader_, F_SETFD, FD_CLOEXEC) < 0 || fcntl(*writer_, F_SETFD, FD_CLOEXEC) < 0) return false;
        const auto flags = fcntl(*writer_, F_GETFL, 0);
        if (flags < 0 || fcntl(*writer_, F_SETFL, flags | O_NONBLOCK) < 0) return false;
#ifdef __APPLE__
        const int enabled = 1;
        if (setsockopt(*writer_, SOL_SOCKET, SO_NOSIGPIPE, &enabled, sizeof(enabled)) != 0) return false;
#endif
        return true;
    }
    int Reader() const { return reader_.value(); }
    void CloseReader() { if (reader_) { close(*reader_); reader_.reset(); } }
    void CloseWriter() { if (writer_) { close(*writer_); writer_.reset(); } }
    int Write(const uint8_t* bytes, std::size_t size) const {
        if (!writer_) return REPROC_EPIPE;
#ifdef __APPLE__
        constexpr int flags = 0;
#else
        constexpr int flags = MSG_NOSIGNAL;
#endif
        const auto sent = send(*writer_, bytes, std::min(size, static_cast<std::size_t>(std::numeric_limits<int>::max())), flags);
        if (sent >= 0) return static_cast<int>(sent);
        if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) return REPROC_EWOULDBLOCK;
        return REPROC_EPIPE;
    }
    std::optional<Failure> Wait(ProbeDeadline deadline) const {
        if (!writer_) return Failure::Closed;
        for (;;) {
            const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now()).count();
            if (left <= 0) return Failure::Timeout;
            pollfd descriptor{};
            descriptor.fd = *writer_;
            descriptor.events = POLLOUT;
            const auto ready = poll(&descriptor, 1, static_cast<int>(std::min<int64_t>(left, std::numeric_limits<int>::max())));
            if (ready < 0 && errno == EINTR) continue;
            if (ready == 0) return Failure::Timeout;
            if (ready < 0 || (descriptor.revents & (POLLERR | POLLHUP | POLLNVAL))) return Failure::Closed;
            return std::nullopt;
        }
    }
private:
    std::optional<int> reader_;
    std::optional<int> writer_;
};
#endif
class ProcessChannel final : public IMcpProbeChannel {
public:
    bool Start(const std::filesystem::path& executable, const std::vector<std::string>& launch_arguments,
               const std::optional<std::vector<std::string>>& environment) {
        if (!process_) return false;
        reproc_options options{};
        options.nonblocking = true;
#ifndef _WIN32
        if (!input_.Open()) return false;
        options.redirect.in.type = REPROC_REDIRECT_HANDLE;
        options.redirect.in.handle = input_.Reader();
#endif
        options.redirect.err.type = REPROC_REDIRECT_DISCARD;
        options.stop.first = {REPROC_STOP_WAIT, 100};
        options.stop.second = {REPROC_STOP_TERMINATE, 100};
        options.stop.third = {REPROC_STOP_KILL, 1000};
        std::vector<std::string> arguments{executable.u8string()};
        arguments.insert(arguments.end(), launch_arguments.begin(), launch_arguments.end());
        std::vector<const char*> variables;
        if (environment) {
            for (const auto& entry : *environment) variables.push_back(entry.c_str());
            variables.push_back(nullptr);
            options.env.behavior = REPROC_ENV_EMPTY;
            options.env.extra = variables.data();
        }
        std::vector<const char*> argv;
        for (const auto& argument : arguments) argv.push_back(argument.c_str());
        argv.push_back(nullptr);
        const bool started = reproc_start(process_.get(), argv.data(), options) >= 0;
#ifndef _WIN32
        input_.CloseReader();
#endif
        return started;
    }
    ~ProcessChannel() override {
#ifndef _WIN32
        input_.CloseWriter();
#else
        if (process_) static_cast<void>(reproc_close(process_.get(), REPROC_STREAM_IN));
#endif
    }
    Result<void, Failure> Notify(const Json& message, ProbeDeadline deadline) override {
        using Sent = Result<void, Failure>;
        const auto text = message.dump() + "\n";
        const std::vector<uint8_t> bytes(text.begin(), text.end());
        std::size_t offset = 0;
        while (offset < bytes.size()) {
            if (std::chrono::steady_clock::now() >= deadline) return Sent::Err(Failure::Timeout);
#ifndef _WIN32
            const auto written = input_.Write(bytes.data() + offset, bytes.size() - offset);
#else
            const auto written = reproc_write(process_.get(), bytes.data() + offset, bytes.size() - offset);
#endif
            if (written > 0) offset += static_cast<std::size_t>(written);
            if (written < 0 && written != REPROC_EWOULDBLOCK) return Sent::Err(Failure::Closed);
            if (offset < bytes.size()) {
#ifndef _WIN32
                if (const auto error = input_.Wait(deadline)) return Sent::Err(*error);
#else
                if (const auto error = Wait(REPROC_EVENT_IN, deadline)) return Sent::Err(*error);
#endif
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
#ifndef _WIN32
    SocketInput input_;
#endif
    std::string pending_;
};
}
Result<std::unique_ptr<IMcpProbeChannel>, Failure> StartMcpProbe(
    const std::filesystem::path& executable, const std::vector<std::string>& arguments, ProbeDeadline deadline,
    const std::optional<std::vector<std::string>>& environment) {
    using Started = Result<std::unique_ptr<IMcpProbeChannel>, Failure>;
    if (std::chrono::steady_clock::now() >= deadline) return Started::Err(Failure::Timeout);
    auto channel = std::make_unique<ProcessChannel>();
    if (!channel->Start(executable, arguments, environment)) return Started::Err(Failure::Closed);
    return Started::Ok(std::move(channel));
}
}

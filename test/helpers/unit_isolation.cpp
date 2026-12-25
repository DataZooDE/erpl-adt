// Unit tests never contact a real SAP system and never read the developer's
// credentials. A test that forgets to mock its session used to log on to
// localhost:50000 as DEVELOPER, which locks that user after a few runs.
//
// Two measures, installed for the whole test binary:
//  - the process environment holds no connection settings, and the working and
//    home directories are empty temporary ones (no .adt.creds, no profile);
//  - on Linux, connect() to a SAP port on any address is refused and fails the
//    run.

#include "unit_isolation.hpp"

#include <catch2/catch_test_case_info.hpp>
#include <catch2/reporters/catch_reporter_event_listener.hpp>
#include <catch2/reporters/catch_reporter_registrars.hpp>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <mutex>
#include <random>

#ifdef __linux__
#include <arpa/inet.h>
#include <dlfcn.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <cerrno>
#endif

#ifndef _WIN32
extern char** environ;
#endif

namespace erpl_adt::test {
namespace {

std::mutex blocked_mutex;
std::vector<std::string> blocked;

void SetVariable(const std::string& name, const char* value) {
#ifdef _WIN32
    _putenv_s(name.c_str(), value ? value : "");
#else
    if (value) setenv(name.c_str(), value, 1);
    else unsetenv(name.c_str());
#endif
}

void ClearConnectionEnvironment() {
#ifdef _WIN32
    char** entries = _environ;
#else
    char** entries = environ;
#endif
    std::vector<std::string> names;
    for (char** entry = entries; entry && *entry; ++entry) {
        const std::string pair = *entry;
        const auto name = pair.substr(0, pair.find('='));
        if (name == "ERPL_ADT_DUCKDB_EXTENSION_DIR") continue;
        if (name.rfind("SAP_", 0) == 0 || name.rfind("ERPL_ADT_", 0) == 0) names.push_back(name);
    }
    for (const auto& name : names) SetVariable(name, nullptr);
}

class IsolationListener : public Catch::EventListenerBase {
public:
    using Catch::EventListenerBase::EventListenerBase;

    void testRunStarting(const Catch::TestRunInfo&) override {
        ClearConnectionEnvironment();
        std::random_device random;
        directory_ = std::filesystem::temp_directory_path() /
                     ("erpl-adt-unit-" + std::to_string(random()));
        std::filesystem::create_directories(directory_);
        std::filesystem::current_path(directory_);
        // HOME stays: DuckDB keeps its downloaded extensions there.
        SetVariable("ERPL_ADT_PROFILE_STORE", (directory_ / "profiles.json").string().c_str());
    }

    void testCaseEnded(const Catch::TestCaseStats& stats) override {
        for (const auto& destination : TakeBlockedConnections()) {
            std::fprintf(stderr, "UNIT TEST ISOLATION: \"%s\" tried to connect to %s\n",
                         stats.testInfo->name.c_str(), destination.c_str());
            violated_ = true;
        }
    }

    void testRunEnded(const Catch::TestRunStats&) override {
        std::error_code ignored;
        std::filesystem::current_path(std::filesystem::temp_directory_path(), ignored);
        std::filesystem::remove_all(directory_, ignored);
        // At exit, after the reporter has printed its summary.
        if (violated_) std::atexit([] {
            std::fflush(nullptr);
            std::_Exit(1);
        });
    }

private:
    std::filesystem::path directory_;
    bool violated_ = false;
};

}  // namespace

UnreachableDestination::UnreachableDestination() {
    for (const auto& [name, value] : {std::pair{"ERPL_ADT_HOST", "127.0.0.1"},
                                      std::pair{"ERPL_ADT_PORT", "1"}}) {
        const char* old = std::getenv(name);
        previous_.emplace_back(name, old ? std::optional<std::string>(old) : std::nullopt);
        SetVariable(name, value);
    }
}

UnreachableDestination::~UnreachableDestination() {
    for (const auto& [name, value] : previous_) {
        SetVariable(name, value ? value->c_str() : nullptr);
    }
}

std::vector<std::string> TakeBlockedConnections() {
    const std::lock_guard<std::mutex> lock(blocked_mutex);
    std::vector<std::string> taken;
    taken.swap(blocked);
    return taken;
}

}  // namespace erpl_adt::test

CATCH_REGISTER_LISTENER(erpl_adt::test::IsolationListener)

#ifdef __linux__
namespace {

// HTTP(S) and RFC gateway ports of an ABAP system. The unit tests' own local
// servers listen on ephemeral ports.
bool IsSapPort(int port) {
    return port == 50000 || port == 50001 || port == 8000 || port == 8001 ||
           port == 44300 || port == 44301 || (port >= 3200 && port <= 3399) ||
           (port >= 3600 && port <= 3699);
}

}  // namespace

// Takes precedence over libc's connect() for everything linked into the binary.
extern "C" int connect(int fd, const struct sockaddr* address, socklen_t length) {
    using Connect = int (*)(int, const struct sockaddr*, socklen_t);
    static const auto next = reinterpret_cast<Connect>(dlsym(RTLD_NEXT, "connect"));

    bool refuse = false;
    char host[INET6_ADDRSTRLEN] = {};
    int port = 0;
    if (address && address->sa_family == AF_INET) {
        const auto* ipv4 = reinterpret_cast<const sockaddr_in*>(address);
        port = ntohs(ipv4->sin_port);
        inet_ntop(AF_INET, &ipv4->sin_addr, host, sizeof(host));
        refuse = IsSapPort(port);
    } else if (address && address->sa_family == AF_INET6) {
        const auto* ipv6 = reinterpret_cast<const sockaddr_in6*>(address);
        port = ntohs(ipv6->sin6_port);
        inet_ntop(AF_INET6, &ipv6->sin6_addr, host, sizeof(host));
        refuse = IsSapPort(port);
    }
    if (refuse) {
        {
            const std::lock_guard<std::mutex> lock(erpl_adt::test::blocked_mutex);
            erpl_adt::test::blocked.push_back(std::string(host) + " port " + std::to_string(port));
        }
        errno = ECONNREFUSED;
        return -1;
    }
    return next(fd, address, length);
}
#endif

#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <cstdio>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

// Controlled peer for deadline, framing and stderr-backpressure acceptance.
int main(int argc, char** argv) {
    if (argc < 3) return 2;
    std::ifstream profile(argv[2]);
    std::string mode;
    std::getline(profile, mode);
    if (mode.rfind("# ", 0) == 0) mode.erase(0, 2);
    {
        std::ofstream pid(std::string(argv[2]) + ".pid");
#ifdef _WIN32
        pid << GetCurrentProcessId();
#else
        pid << getpid();
#endif
    }
    if (mode == "closed") return 0;
    if (mode == "closed_stdin") {
        std::fclose(stdin);
        std::cout << R"({"jsonrpc":"2.0","id":1,"result":{"protocolVersion":"2025-06-18","capabilities":{"tools":{}},"serverInfo":{"name":"peer","version":"1"}}})" << '\n' << std::flush;
    }
    // Response fixtures must consume the request before replying. Otherwise a
    // fast child can exit before the verifier writes, testing a closed input
    // pipe instead of malformed output (especially on macOS).
    if (mode == "malformed" || mode == "stderr" || mode == "oversized") {
        std::string request;
        if (!std::getline(std::cin, request)) return 2;
    }
    if (mode == "malformed") {
        std::cout << "PRIVATE_TOKEN invalid JSON\n" << std::flush;
        return 0;
    }
    if (mode == "stderr") {
        for (int i = 0; i < 100000; ++i) std::cerr << "PRIVATE_TOKEN stderr payload\n";
        std::cout << "invalid JSON\n" << std::flush;
        return 0;
    }
    if (mode == "oversized") {
        std::cout << std::string(5 * 1024 * 1024, 'x') << std::flush;
    }
    std::this_thread::sleep_for(std::chrono::seconds(30));
    return 0;
}

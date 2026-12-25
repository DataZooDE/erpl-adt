#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/call_deadline.hpp>

#include <atomic>
#include <chrono>
#include <thread>

using erpl_adt::CallDeadline;
using namespace std::chrono_literals;

namespace {

// Waits for the watch thread, however loaded the machine is.
bool Reaches(const std::atomic<int>& calls, int wanted) {
    const auto give_up = std::chrono::steady_clock::now() + 10s;
    while (calls.load() < wanted && std::chrono::steady_clock::now() < give_up) {
        std::this_thread::sleep_for(5ms);
    }
    return calls.load() >= wanted;
}

}  // namespace

TEST_CASE("CallDeadline: a call that ends in time is not cancelled", "[adt][deadline]") {
    std::atomic<int> calls{0};
    CallDeadline deadline([&calls] { ++calls; return true; }, 60s);
    CHECK_FALSE(deadline.Finish());
    CHECK(calls == 0);
}

TEST_CASE("CallDeadline: a call that outlasts its limit is cancelled once", "[adt][deadline]") {
    std::atomic<int> calls{0};
    CallDeadline deadline([&calls] { ++calls; return true; }, 20ms);
    REQUIRE(Reaches(calls, 1));
    CHECK(deadline.Finish());
    CHECK(calls == 1);
}

TEST_CASE("CallDeadline: a cancel that fails is tried again", "[adt][deadline]") {
    std::atomic<int> calls{0};
    CallDeadline deadline([&calls] { return ++calls >= 3; }, 20ms);
    REQUIRE(Reaches(calls, 3));
    CHECK(deadline.Finish());
    CHECK(calls == 3);
}

TEST_CASE("CallDeadline: without a limit nothing is watched", "[adt][deadline]") {
    std::atomic<int> calls{0};
    CallDeadline deadline([&calls] { ++calls; return true; }, std::nullopt);
    std::this_thread::sleep_for(30ms);
    CHECK_FALSE(deadline.Finish());
    CHECK(calls == 0);
}

#include <catch2/catch_test_macros.hpp>
#include <erpl_adt/config/profile_store.hpp>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <atomic>
#include <thread>
#include <vector>

using namespace erpl_adt;
namespace {
class StoreFixture {
public:
    StoreFixture() : directory(std::filesystem::temp_directory_path() /
        ("erpl-profile-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))),
        path(directory / "profiles.json"), store(path) {}
    ~StoreFixture() { std::error_code ignored; std::filesystem::remove_all(directory, ignored); }
    std::filesystem::path directory;
    std::filesystem::path path;
    ProfileStore store;
};
ConnectionConfig Connection(const char* host) {
    ConnectionConfig result;
    result.host = host;
    result.client = SapClient::Create("001").Value();
    result.user = "DEVELOPER";
    result.password_env = "PROFILE114_PASSWORD";
    return result;
}
ProfileName Name(const char* value) { return ProfileName::Create(value).Value(); }
}
TEST_CASE("Concurrent profile writers never lose a successful import", "[config][profiles][store]") {
    StoreFixture fixture;
    REQUIRE(fixture.store.Import(Name("BASE"), Connection("base.example.test")).IsOk());
    constexpr int writers = 12;
    std::atomic<int> ready{0};
    std::atomic<bool> start{false};
    std::atomic<int> successes{0};
    std::vector<std::thread> threads;
    for (int writer = 0; writer < writers; ++writer) {
        threads.emplace_back([&, writer] {
            ++ready;
            while (!start.load()) std::this_thread::yield();
            const auto name = ProfileName::Create("DEV" + std::to_string(writer));
            if (ProfileStore(fixture.path).Import(name.Value(), Connection("dev.example.test")).IsOk()) ++successes;
        });
    }
    while (ready.load() < writers) std::this_thread::yield();
    start = true;
    for (auto& thread : threads) thread.join();
    const auto loaded = fixture.store.Read();
    REQUIRE(loaded.IsOk());
    REQUIRE(successes.load() > 0);
    CHECK(loaded.Value()["profiles"].size() == static_cast<std::size_t>(successes.load() + 1));
}
TEST_CASE("Profiles survive repository reopening without selecting an imported destination", "[config][profiles][store]") {
    StoreFixture fixture;
    REQUIRE(fixture.store.Import(Name("DEV"), Connection("dev.example.test")).IsOk());
    REQUIRE(fixture.store.Import(Name("QAS"), Connection("qas.example.test")).IsOk());
    const auto document = ProfileStore(fixture.path).Read();
    REQUIRE(document.IsOk());
    CHECK(document.Value()["profiles"].size() == 2);
    CHECK_FALSE(document.Value().contains("selected"));
    CHECK(document.Value()["profiles"]["DEV"]["connection"]["host"] == "dev.example.test");
    CHECK(document.Value()["profiles"]["DEV"]["id"] != document.Value()["profiles"]["QAS"]["id"]);
    CHECK_FALSE(document.Value()["profiles"]["DEV"]["connection"].contains("password"));
}
TEST_CASE("Selection never falls back when a requested profile is missing", "[config][profiles][store]") {
    StoreFixture fixture;
    REQUIRE(fixture.store.Import(Name("DEV"), Connection("dev.example.test")).IsOk());
    REQUIRE(fixture.store.Select(Name("DEV")).IsOk());
    REQUIRE(fixture.store.Select(Name("MISSING")).IsErr());
    const auto document = fixture.store.Read();
    REQUIRE(document.IsOk());
    CHECK(document.Value()["selected"] == "DEV");
    CHECK(fixture.store.Remove(Name("DEV")).IsErr());
}
TEST_CASE("Profile import refuses collisions and plaintext passwords without modifying the store", "[config][profiles][store]") {
    StoreFixture fixture;
    REQUIRE(fixture.store.Import(Name("DEV"), Connection("dev.example.test")).IsOk());
    const auto before = fixture.store.Read();
    REQUIRE(before.IsOk());
    CHECK(fixture.store.Import(Name("DEV"), Connection("other.example.test")).IsErr());
    auto unsafe = Connection("other.example.test");
    unsafe.password = "PRIVATE114_PASSWORD";
    const auto rejected = fixture.store.Import(Name("OTHER"), unsafe);
    REQUIRE(rejected.IsErr());
    CHECK(rejected.Error().find(unsafe.password) == std::string::npos);
    const auto after = fixture.store.Read();
    REQUIRE(after.IsOk());
    CHECK(after.Value() == before.Value());
}
TEST_CASE("Corrupt profile storage is refused and never reset by an import", "[config][profiles][store]") {
    StoreFixture fixture;
    std::filesystem::create_directories(fixture.directory);
    { std::ofstream file(fixture.path); file << "PRIVATE114_INVALID_JSON"; }
    const auto loaded = fixture.store.Read();
    REQUIRE(loaded.IsErr());
    CHECK(loaded.Error().find("PRIVATE114") == std::string::npos);
    CHECK(fixture.store.Import(Name("DEV"), Connection("dev.example.test")).IsErr());
    std::ifstream file(fixture.path);
    std::string contents;
    file >> contents;
    CHECK(contents == "PRIVATE114_INVALID_JSON");
}
TEST_CASE("Profile storage rejects malformed connection fields before changing selection", "[config][profiles][store]") {
    StoreFixture fixture;
    REQUIRE(fixture.store.Import(Name("DEV"), Connection("dev.example.test")).IsOk());
    auto loaded = fixture.store.Read();
    REQUIRE(loaded.IsOk());
    auto document = std::move(loaded).Value();
    auto& connection = document["profiles"]["DEV"]["connection"];
    SECTION("port is outside TCP range") { connection["port"] = 70000; }
    SECTION("HTTPS is not a boolean") { connection["https"] = "false"; }
    SECTION("client loses leading zeros") { connection["client"] = 1; }
    SECTION("authentication is unknown") { connection["auth"] = "automatic"; }
    SECTION("password reference is not a name") { connection["password_env"] = 42; }
    SECTION("unexpected secret field") { connection["access_token"] = "PRIVATE114_TOKEN"; }
    SECTION("future schema") { document["schema_version"] = 2; }
    SECTION("unexpected root secret") { document["password"] = "PRIVATE114_TOKEN"; }
    SECTION("unexpected profile secret") { document["profiles"]["DEV"]["password"] = "PRIVATE114_TOKEN"; }
    { std::ofstream file(fixture.path); file << document.dump(); }
    CHECK(fixture.store.Read().IsErr());
    CHECK(fixture.store.Select(Name("DEV")).IsErr());
    std::ifstream file(fixture.path);
    const auto unchanged = nlohmann::ordered_json::parse(file);
    CHECK(unchanged == document);
}
TEST_CASE("An oversized profile write cannot destroy readable destinations", "[config][profiles][store]") {
    StoreFixture fixture;
    REQUIRE(fixture.store.Import(Name("DEV"), Connection("dev.example.test")).IsOk());
    const auto before = fixture.store.Read();
    REQUIRE(before.IsOk());
    auto oversized = Connection("other.example.test");
    oversized.snc_name = std::string(4 * 1024 * 1024, 'a');
    CHECK(fixture.store.Import(Name("OTHER"), oversized).IsErr());
    const auto after = fixture.store.Read();
    REQUIRE(after.IsOk());
    CHECK(after.Value() == before.Value());
}
TEST_CASE("Invalid profile text is rejected without exceptions or disk changes", "[config][profiles][store]") {
    StoreFixture fixture;
    auto invalid = Connection("dev.example.test");
    SECTION("invalid UTF-8") { invalid.host = std::string(1, static_cast<char>(0xff)); }
    SECTION("terminal control characters") { invalid.snc_name = "name\nINJECTED"; }
    CHECK(fixture.store.Import(Name("DEV"), invalid).IsErr());
    CHECK_FALSE(std::filesystem::exists(fixture.path));
}
TEST_CASE("Duplicate profile JSON keys never silently change the destination", "[config][profiles][store]") {
    StoreFixture fixture;
    REQUIRE(fixture.store.Import(Name("DEV"), Connection("dev.example.test")).IsOk());
    auto loaded = fixture.store.Read();
    REQUIRE(loaded.IsOk());
    auto document = std::move(loaded).Value();
    document["selected"] = "DEV";
    const auto profile = document["profiles"]["DEV"].dump();
    auto contents = document.dump();
    SECTION("root") { contents.insert(1, "\"selected\":\"MISSING\","); }
    SECTION("destination") {
        const auto at = contents.find("\"DEV\":");
        REQUIRE(at != std::string::npos);
        contents.insert(at, "\"DEV\":" + profile + ",");
    }
    SECTION("connection") {
        const auto at = contents.find("\"host\":");
        REQUIRE(at != std::string::npos);
        contents.insert(at, "\"host\":\"other.example.test\",");
    }
    { std::ofstream file(fixture.path); file << contents; }
    CHECK(fixture.store.Read().IsErr());
    CHECK(fixture.store.Select(Name("DEV")).IsErr());
    std::ifstream file(fixture.path);
    const std::string after{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    CHECK(after == contents);
}

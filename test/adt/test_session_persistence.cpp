#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/adt_session.hpp>
#include <nlohmann/json.hpp>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <random>
#include <set>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace erpl_adt;

namespace {

namespace fs = std::filesystem;

class PersistenceDirectory {
public:
    PersistenceDirectory() {
        std::random_device random;
        do {
            path = fs::temp_directory_path() /
                ("erpl_adt_atomic_" + std::to_string(random()) + std::to_string(random()));
        } while (!fs::create_directory(path));
    }
    ~PersistenceDirectory() {
        std::error_code ignored;
        fs::remove_all(path, ignored);
    }
    fs::path path;
};

std::string ReadPersistenceFile(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

std::set<fs::path> PersistenceEntries(const fs::path& directory) {
    std::set<fs::path> entries;
    for (const auto& entry : fs::recursive_directory_iterator(directory)) {
        entries.insert(entry.path());
    }
    return entries;
}

#ifdef _WIN32
class HeldSessionFile {
public:
    explicit HeldSessionFile(const fs::path& path)
        : handle_(CreateFileW(path.c_str(), GENERIC_READ,
                             FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                             OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)) {}
    ~HeldSessionFile() {
        if (handle_ != INVALID_HANDLE_VALUE) CloseHandle(handle_);
    }
    HeldSessionFile(const HeldSessionFile&) = delete;
    HeldSessionFile& operator=(const HeldSessionFile&) = delete;
    bool IsValid() const { return handle_ != INVALID_HANDLE_VALUE; }
private:
    HANDLE handle_;
};
#endif

// Helper: create an AdtSession that won't actually connect anywhere.
AdtSession MakeDummySession() {
    auto client = SapClient::Create("001").Value();
    return AdtSession("127.0.0.1", 1, false, "user", "pass", client);
}

// Helper: write arbitrary content to a temp file.
std::string WriteTempFile(const std::string& content) {
    static int counter = 0;
    auto path = fs::temp_directory_path() / ("erpl_adt_sess_" + std::to_string(++counter));
    std::ofstream ofs(path);
    ofs << content;
    return path.string();
}

// Helper: create a unique temp file path (no content).
std::string MakeTempPath() {
    static int counter = 0;
    auto path = fs::temp_directory_path() / ("erpl_adt_sessp_" + std::to_string(++counter));
    std::ofstream ofs(path);  // touch
    return path.string();
}

} // namespace

TEST_CASE("Overwriting a saved session preserves a complete restorable session",
          "[adt][session][atomic-persistence][portable-persistence]") {
    PersistenceDirectory directory;
    const auto path = directory.path / "session.json";
    auto original = MakeDummySession();
    REQUIRE(original.SaveSession(path.string()).IsOk());
    const auto seed = directory.path / "seed.json";
    {
        std::ofstream output(seed);
        output << R"({"stateful":true,"csrf_token":"renewed-token",
            "bw_csrf_token":"renewed-bw-token","context_id":"renewed-context",
            "cookies":{"SAP_SESSIONID_TEST_001":"renewed-session"}})";
    }
    const auto entries = PersistenceEntries(directory.path);

    auto replacement = MakeDummySession();
    REQUIRE(replacement.LoadSession(seed.string()).IsOk());
    REQUIRE(replacement.SaveSession(path.string()).IsOk());
    CHECK(PersistenceEntries(directory.path) == entries);
    const auto saved = nlohmann::json::parse(ReadPersistenceFile(path));
    CHECK(saved.at("stateful") == true);
    CHECK(saved.at("csrf_token") == "renewed-token");
    CHECK(saved.at("bw_csrf_token") == "renewed-bw-token");
    CHECK(saved.at("context_id") == "renewed-context");
    CHECK(saved.at("cookies").at("SAP_SESSIONID_TEST_001") == "renewed-session");

    auto restored = MakeDummySession();
    REQUIRE(restored.LoadSession(path.string()).IsOk());
    CHECK(restored.IsStateful());
    const auto round_trip = directory.path / "round-trip.json";
    REQUIRE(restored.SaveSession(round_trip.string()).IsOk());
    CHECK(nlohmann::json::parse(ReadPersistenceFile(round_trip)) == saved);
}

TEST_CASE("Rejected directory destination preserves existing files without temporary files",
          "[adt][session][atomic-persistence][portable-persistence]") {
    PersistenceDirectory directory;
    const auto path = directory.path / "session.json";
    const auto rejected = directory.path / "existing-directory";
    REQUIRE(fs::create_directory(rejected));
    const auto sentinel = rejected / "untouched.txt";
    { std::ofstream output(sentinel); output << "existing content"; }
    auto session = MakeDummySession();
    REQUIRE(session.SaveSession(path.string()).IsOk());
    const auto before = ReadPersistenceFile(path);
    const auto entries = PersistenceEntries(directory.path);

    const auto saved = session.SaveSession(rejected.string());
    REQUIRE(saved.IsErr());
    CHECK(saved.Error().operation == "SaveSession");
    CHECK(fs::is_directory(rejected));
    CHECK(ReadPersistenceFile(sentinel) == "existing content");
    CHECK(ReadPersistenceFile(path) == before);
    CHECK(PersistenceEntries(directory.path) == entries);
}

#ifdef _WIN32
TEST_CASE("Windows denied session replacement preserves the old file and removes the temporary file",
          "[adt][session][atomic-persistence][windows-persistence]") {
    PersistenceDirectory directory;
    const auto path = directory.path / "session.json";
    auto session = MakeDummySession();
    REQUIRE(session.SaveSession(path.string()).IsOk());
    const auto before = ReadPersistenceFile(path);
    const auto entries = PersistenceEntries(directory.path);
    {
        // Reads and writes are allowed, but replacement requires FILE_SHARE_DELETE.
        // This exercises the final rename failure after the temporary file is written.
        HeldSessionFile held(path);
        REQUIRE(held.IsValid());
        session.SetStateful(true);
        const auto saved = session.SaveSession(path.string());
        REQUIRE(saved.IsErr());
        CHECK(saved.Error().operation == "SaveSession");
        CHECK(ReadPersistenceFile(path) == before);
        CHECK(PersistenceEntries(directory.path) == entries);
    }
    // Once the sharing restriction ends, the same destination remains usable.
    REQUIRE(session.SaveSession(path.string()).IsOk());
    auto restored = MakeDummySession();
    REQUIRE(restored.LoadSession(path.string()).IsOk());
    CHECK(restored.IsStateful());
}
#endif

// ===========================================================================
// SaveSession / LoadSession round-trip
// ===========================================================================

TEST_CASE("SaveSession writes JSON that LoadSession can restore",
          "[adt][session][persistence]") {
    auto session1 = MakeDummySession();

    // Put session into a known stateful state by loading a crafted file.
    auto seed_path = WriteTempFile(R"({
        "csrf_token": "abc123",
        "stateful": true,
        "context_id": "ctx-42",
        "cookies": {"SAP_SESSIONID": "sid1", "sap-usercontext": "uc1"}
    })");
    auto load_result = session1.LoadSession(seed_path);
    REQUIRE(load_result.IsOk());
    std::remove(seed_path.c_str());

    CHECK(session1.IsStateful());

    // Save to a new file.
    auto save_path = MakeTempPath();
    auto save_result = session1.SaveSession(save_path);
    REQUIRE(save_result.IsOk());

    // Load into a fresh session and verify state matches.
    auto session2 = MakeDummySession();
    CHECK_FALSE(session2.IsStateful());

    auto reload_result = session2.LoadSession(save_path);
    REQUIRE(reload_result.IsOk());
    CHECK(session2.IsStateful());

    std::remove(save_path.c_str());
}

TEST_CASE("LoadSession with missing file returns Err",
          "[adt][session][persistence]") {
    auto session = MakeDummySession();
    auto result = session.LoadSession("/nonexistent/path/session.json");
    REQUIRE(result.IsErr());
    CHECK(result.Error().message.find("Failed to open") != std::string::npos);
}

TEST_CASE("LoadSession with malformed JSON returns Err",
          "[adt][session][persistence]") {
    auto path = WriteTempFile("{ not valid json }}}");
    auto session = MakeDummySession();
    auto result = session.LoadSession(path);
    REQUIRE(result.IsErr());
    CHECK(result.Error().message.find("Malformed JSON") != std::string::npos);
    std::remove(path.c_str());
}

TEST_CASE("SaveSession to unwritable path returns Err",
          "[adt][session][persistence]") {
    auto session = MakeDummySession();
    auto result = session.SaveSession("/nonexistent/dir/session.json");
    REQUIRE(result.IsErr());
    CHECK(result.Error().operation == "SaveSession");
    CHECK(result.Error().endpoint == "/nonexistent/dir/session.json");
    CHECK(result.Error().category == ErrorCategory::Connection);
    CHECK(result.Error().message.find("server session cleanup remains owned by this process") != std::string::npos);
}

TEST_CASE("LoadSession with empty JSON object keeps defaults",
          "[adt][session][persistence]") {
    auto path = WriteTempFile("{}");
    auto session = MakeDummySession();
    auto result = session.LoadSession(path);
    REQUIRE(result.IsOk());
    CHECK_FALSE(session.IsStateful());
    std::remove(path.c_str());
}

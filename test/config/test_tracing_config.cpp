#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/cli/startup_tracing.hpp>
#include <erpl_adt/config/config_loader.hpp>
#include <erpl_adt/config/tracing.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <random>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace erpl_adt;

namespace {
class TracingFile {
public:
    explicit TracingFile(const std::string& contents) {
        std::random_device random;
        path = std::filesystem::temp_directory_path() /
            ("erpl-tracing-" + std::to_string(random()) + ".yaml");
        std::ofstream output(path);
        output << contents;
    }
    ~TracingFile() {
        std::error_code ignored;
        std::filesystem::remove(path, ignored);
    }
    std::filesystem::path path;
};

class TracingEnvironmentGuard {
public:
    explicit TracingEnvironmentGuard(const char* name) : name_(name) {
        const auto* value = std::getenv(name);
        if (value) previous_ = value;
    }
    ~TracingEnvironmentGuard() { Set(previous_); }
    void Set(const std::optional<std::string>& value) const {
#ifdef _WIN32
        _putenv_s(name_, value ? value->c_str() : "");
        SetEnvironmentVariableA(name_, value ? value->c_str() : nullptr);
#else
        if (value) setenv(name_, value->c_str(), 1);
        else unsetenv(name_);
#endif
    }
private:
    const char* name_;
    std::optional<std::string> previous_;
};

Result<TracingConfig, Error> Startup(const std::vector<std::string>& arguments) {
    std::vector<const char*> argv;
    for (const auto& argument : arguments) argv.push_back(argument.c_str());
    return LoadStartupTracing(static_cast<int>(argv.size()), argv.data());
}
}  // namespace

TEST_CASE("YAML tracing keeps explicit booleans distinct from omitted switches", "[config][tracing]") {
    TracingFile file("tracing: {rfc_wire: true, rfc_invoke: false, rfc_abi: true}\n");
    const auto parsed = LoadFromYaml(file.path.string());
    REQUIRE(parsed.IsOk());
    CHECK(parsed.Value().tracing.rfc_wire == true);
    CHECK(parsed.Value().tracing.rfc_invoke == false);
    CHECK(parsed.Value().tracing.rfc_abi == true);
    CHECK_FALSE(parsed.Value().tracing.rfc_stubs.has_value());
    AppConfig override_config;
    override_config.tracing.rfc_wire = false;
    const auto merged = MergeConfigs(parsed.Value(), override_config);
    CHECK(merged.tracing.rfc_wire == false);
    CHECK(merged.tracing.rfc_invoke == false);
}

TEST_CASE("YAML tracing rejects unknown keys and nonboolean values", "[config][tracing]") {
    for (const auto* contents : {
            "tracing: {rfc_wire: 1}", "tracing: {rfc_wire: null}",
            "tracing: {rfc_wire: yes}", "tracing: {rfc_wire: 'true'}",
            "tracing: {rfc_wire: [true]}", "tracing: {rfc_wrie: true}",
            "tracing: {rfc_wire: true, rfc_wire: false}",
            "tracing: true", "tracing: []", "tracing: null"}) {
        INFO(contents);
        TracingFile file(contents);
        const auto parsed = LoadFromYaml(file.path.string());
        REQUIRE(parsed.IsErr());
        CHECK(parsed.Error().message.find("tracing") != std::string::npos);
    }
}

TEST_CASE("Full YAML conversion errors return errors instead of escaping as exceptions", "[config][tracing]") {
    for (const auto* contents : {"connection: {port: invalid}",
                               "connection: {https: []}", "timeout: {}"}) {
        INFO(contents);
        TracingFile file(contents);
        const auto parsed = LoadFromYaml(file.path.string());
        CHECK(parsed.IsErr());
    }
}

TEST_CASE("Startup tracing reads explicit config without treating flag values as options", "[config][tracing]") {
    TracingFile file("tracing: {rfc_wire: true}\n");
    for (const auto& arguments : std::vector<std::vector<std::string>>{
            {"erpl-adt", "--config", file.path.string(), "discover", "services"},
            {"erpl-adt", "mcp", "--config=" + file.path.string()},
            {"erpl-adt", "mcp", "-c", file.path.string()},
            {"erpl-adt", "discover", "services", "--", "--config", file.path.string()},
            {"erpl-adt", "source", "read", "X", "-h", "--config", file.path.string()},
            {"erpl-adt", "--http", "--config", file.path.string(), "mcp"}}) {
        const auto result = Startup(arguments);
        REQUIRE(result.IsOk());
        CHECK(result.Value().rfc_wire == true);
    }
    for (const auto& arguments : std::vector<std::vector<std::string>>{
            {"erpl-adt", "mcp"},
            {"erpl-adt", "search", "--pattern=--config=" + file.path.string()},
            {"erpl-adt", "search", "--pattern", "-c", file.path.string()},
            {"erpl-adt", "discover", "services", "-c", file.path.string()},
            {"erpl-adt", "login", "-c", file.path.string()},
            {"erpl-adt", "login", "--config", file.path.string()},
            {"erpl-adt", "source", "-h", "--config", "/missing.yaml"},
            {"erpl-adt", "mcp", "--help", "--config", "/missing.yaml"},
            {"erpl-adt", "--version", "--config", "/missing.yaml"}}) {
        const auto result = Startup(arguments);
        REQUIRE(result.IsOk());
        CHECK_FALSE(result.Value().rfc_wire.has_value());
    }
    CHECK(Startup({"erpl-adt", "mcp", "--config"}).IsErr());
    CHECK(Startup({"erpl-adt", "mcp", "--config="}).IsErr());
    CHECK(Startup({"erpl-adt", "mcp", "--config", "/missing.yaml"}).IsErr());
    CHECK(Startup({"erpl-adt", "mcp", "--config", file.path.string(), "--config", file.path.string()}).IsErr());
}

TEST_CASE("Startup tracing does not validate unrelated legacy deployment settings", "[config][tracing]") {
    TracingFile file("verbose: 1\nrepos: [{name: x}]\ntimeout: unused\ntracing: {rfc_wire: true}\n");
    const auto full_config = LoadFromYaml(file.path.string());
    CHECK(full_config.IsErr());
    const auto startup = Startup({"erpl-adt", "mcp", "--config", file.path.string()});
    REQUIRE(startup.IsOk());
    CHECK(startup.Value().rfc_wire == true);
}

TEST_CASE("Tracing only applies explicit settings and propagates environment failures", "[config][tracing]") {
    TracingConfig config;
    config.rfc_wire = true;
    config.rfc_invoke = false;
    config.rfc_stubs = false;
    std::map<std::string, bool> applied;
    REQUIRE(ApplyStartupTracing(config, [&](const char* name, bool enabled) {
        applied[name] = enabled;
        return Result<void, Error>::Ok();
    }).IsOk());
    const std::map<std::string, bool> expected = {
        {"SAPRFC_TRACE_WIRE", true}, {"SAPRFC_TRACE_INVOKE", false}, {"SAPRFC_TRACE_STUBS", false}};
    CHECK(applied == expected);
    int calls = 0;
    const auto failed = ApplyStartupTracing(config, [&](const char*, bool) {
        ++calls;
        Error error;
        error.operation = "TraceEnvironment";
        error.message = "environment update failed";
        return Result<void, Error>::Err(std::move(error));
    });
    REQUIRE(failed.IsErr());
    CHECK(calls == 1);
    CHECK(failed.Error().message == "environment update failed");
}

TEST_CASE("Startup tracing sets and removes real process switches while preserving omitted ones", "[config][tracing]") {
    TracingEnvironmentGuard wire("SAPRFC_TRACE_WIRE");
    TracingEnvironmentGuard abi("SAPRFC_TRACE_ABI");
    wire.Set(std::nullopt);
    abi.Set(std::string("inherited"));
    TracingConfig config;
    config.rfc_wire = true;
    REQUIRE(ApplyStartupTracing(config).IsOk());
    const auto* enabled = std::getenv("SAPRFC_TRACE_WIRE");
    REQUIRE(enabled != nullptr);
    CHECK(std::string(enabled) == "1");
#ifdef _WIN32
    // Rust reads the Windows process environment, not this binary's CRT copy.
    char value[16]{};
    REQUIRE(GetEnvironmentVariableA("SAPRFC_TRACE_WIRE", value, sizeof(value)) == 1);
    CHECK(std::string(value) == "1");
#endif
    config.rfc_wire = false;
    REQUIRE(ApplyStartupTracing(config).IsOk());
    REQUIRE(ApplyStartupTracing(config).IsOk());
    CHECK(std::getenv("SAPRFC_TRACE_WIRE") == nullptr);
#ifdef _WIN32
    SetLastError(ERROR_SUCCESS);
    CHECK(GetEnvironmentVariableA("SAPRFC_TRACE_WIRE", value, sizeof(value)) == 0);
    CHECK(GetLastError() == ERROR_ENVVAR_NOT_FOUND);
#endif
    const auto* preserved = std::getenv("SAPRFC_TRACE_ABI");
    REQUIRE(preserved != nullptr);
    CHECK(std::string(preserved) == "inherited");
}

#include <erpl_adt/config/tracing.hpp>

#include <cstdlib>
#include <utility>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace erpl_adt {
Result<void, Error> ApplyStartupTracing(const TracingConfig& config) {
    return ApplyStartupTracing(config, [](const char* name, bool enabled) {
#ifdef _WIN32
        const int status = _putenv_s(name, enabled ? "1" : "");
#else
        const int status = enabled ? setenv(name, "1", 1) : unsetenv(name);
#endif
        if (status != 0) {
            Error error;
            error.operation = "StartupTracing";
            error.message = std::string("Failed to configure environment variable ") + name;
            return Result<void, Error>::Err(std::move(error));
        }
#ifdef _WIN32
        // Rust reads the Windows environment directly, potentially across a
        // different CRT. Keep that view synchronized, removing false switches.
        if (!SetEnvironmentVariableA(name, enabled ? "1" : nullptr) &&
            (enabled || GetLastError() != ERROR_ENVVAR_NOT_FOUND)) {
            Error error;
            error.operation = "StartupTracing";
            error.message = std::string("Failed to configure Windows environment variable ") + name;
            return Result<void, Error>::Err(std::move(error));
        }
#endif
        return Result<void, Error>::Ok();
    });
}
Result<void, Error> ApplyStartupTracing(const TracingConfig& config,
                                      const TraceEnvironmentSetter& set_environment) {
    const std::pair<const char*, std::optional<bool>> switches[] = {
        {"SAPRFC_TRACE_WIRE", config.rfc_wire},
        {"SAPRFC_TRACE_INVOKE", config.rfc_invoke},
        {"SAPRFC_TRACE_ABI", config.rfc_abi},
        {"SAPRFC_TRACE_STUBS", config.rfc_stubs}};
    for (const auto& [name, enabled] : switches) {
        if (!enabled.has_value()) continue;
        const auto result = set_environment(name, *enabled);
        if (result.IsErr()) return result;
    }
    return Result<void, Error>::Ok();
}
}  // namespace erpl_adt

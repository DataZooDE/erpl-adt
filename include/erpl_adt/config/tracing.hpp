#pragma once

#include <erpl_adt/config/app_config.hpp>
#include <erpl_adt/core/result.hpp>

#include <functional>

namespace erpl_adt {

using TraceEnvironmentSetter = std::function<Result<void, Error>(const char*, bool)>;

// Call once at process startup, before RFC library use or worker creation.
// Explicit false removes the switch; omitted values preserve the environment.
Result<void, Error> ApplyStartupTracing(const TracingConfig& config);
Result<void, Error> ApplyStartupTracing(const TracingConfig& config,
                                      const TraceEnvironmentSetter& set_environment);

}  // namespace erpl_adt

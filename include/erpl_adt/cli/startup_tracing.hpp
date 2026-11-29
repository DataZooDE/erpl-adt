#pragma once

#include <erpl_adt/config/app_config.hpp>
#include <erpl_adt/core/result.hpp>

namespace erpl_adt {

// Read tracing only from an explicit YAML config, never saved credentials.
// Help requests do not read files. Flag values are not treated as flags.
Result<TracingConfig, Error> LoadStartupTracing(int argc, const char* const* argv);

}  // namespace erpl_adt

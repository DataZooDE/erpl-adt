#pragma once

#include <erpl_adt/cli/command_router.hpp>

namespace erpl_adt {
// Used for configuration failures before command dispatch initializes tracing.
int PrintDoctorConfigurationFailure(bool json);
int PrintDoctorTracingFailure(bool json);
void RegisterDoctorCommand(CommandRouter& router);
}  // namespace erpl_adt

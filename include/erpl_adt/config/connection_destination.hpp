#pragma once
#include <erpl_adt/config/app_config.hpp>

namespace erpl_adt {
// Stable local deployment namespace; direct destinations retain their old key.
[[nodiscard]] std::string ConnectionDestinationKey(const ConnectionConfig& connection,
                                                  const SapClient& client);
}

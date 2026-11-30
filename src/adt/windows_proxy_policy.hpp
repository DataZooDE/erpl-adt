#pragma once
#include <erpl_adt/core/result.hpp>
#include <string>
#include <string_view>

namespace erpl_adt::detail {
// Select one HTTPS route from current-user Windows manual proxy settings.
[[nodiscard]] Result<std::string, std::string> SelectWindowsHttpsProxy(std::string_view configured);
}

#pragma once
#include <erpl_adt/core/result.hpp>
#include <cstdint>
#include <string>
#include <string_view>

namespace erpl_adt::detail {
// Select one HTTPS route from current-user Windows manual proxy settings.
[[nodiscard]] Result<std::string, std::string> SelectWindowsHttpsProxy(std::string_view configured);

[[nodiscard]] bool WindowsProxyTargetIsLoopback(std::string host);
[[nodiscard]] bool WindowsSystemProxyBypasses(std::string host, std::string_view configured);

enum class WindowsProxySource { Direct, Manual, Pac, AutoDetect };
[[nodiscard]] WindowsProxySource SelectWindowsProxySource(bool pac_configured, bool manual_configured, bool autodetect);
[[nodiscard]] std::string WindowsPacEvaluationUrl(std::string host, uint16_t port);
}

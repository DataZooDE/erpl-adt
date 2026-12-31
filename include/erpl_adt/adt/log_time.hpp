#pragma once

#include <erpl_adt/core/result.hpp>

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace erpl_adt {

// Times of the `log` commands are UTC, "2026-12-31T08:00:00Z".
enum class LogBound { Since, Until };

// A bound as people write it: 2026-12-31, 2026-12-31T08:00[:00][Z],
// 20261231080000, or an age before `now`: 15m, 2h, 1d. A bare date as Until
// covers its whole day.
[[nodiscard]] Result<std::string, Error> ParseLogTime(std::string_view text, LogBound bound,
                                                      std::chrono::system_clock::time_point now);

// "15m", "2h", "1d"; at most ten years.
[[nodiscard]] std::optional<std::chrono::seconds> ParseLogAge(std::string_view text);

// Whether `text` is exactly of the form "2026-12-31T08:00:00Z".
[[nodiscard]] bool IsLogTime(std::string_view text);

// Seconds since 1970 of "2026-12-31T08:00:00[Z]".
[[nodiscard]] std::int64_t UtcSeconds(const std::string& time);

[[nodiscard]] std::string EarlierBy(const std::string& utc, std::chrono::seconds by);

// "2026-12-31T08:00:00Z" -> "20261231080000", as SAP keeps time stamps.
[[nodiscard]] std::string ToSapTimestamp(const std::string& utc);

// "20261231080000 " -> "2026-12-31T08:00:00Z"; "" for no or a zero time stamp.
[[nodiscard]] std::string FromSapTimestamp(std::string_view digits);

}  // namespace erpl_adt

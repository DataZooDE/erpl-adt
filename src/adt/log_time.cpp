#include <erpl_adt/adt/log_time.hpp>

#include <erpl_adt/adt/dumps.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iterator>
#include <optional>

namespace erpl_adt {

namespace {

bool IsDigit(char c) { return c >= '0' && c <= '9'; }

}  // namespace

std::optional<std::chrono::seconds> ParseLogAge(std::string_view text) {
    if (text.size() < 2 || text.size() > 7) return std::nullopt;
    const auto digits = text.substr(0, text.size() - 1);
    if (!std::all_of(digits.begin(), digits.end(), IsDigit)) return std::nullopt;
    const long count = std::stol(std::string(digits));
    std::chrono::seconds age{0};
    switch (text.back()) {
        case 'm': age = std::chrono::minutes(count); break;
        case 'h': age = std::chrono::hours(count); break;
        case 'd': age = std::chrono::hours(count * 24); break;
        default: return std::nullopt;
    }
    if (age > std::chrono::hours(24 * 3660)) return std::nullopt;
    return age;
}

bool IsLogTime(std::string_view text) {
    constexpr std::string_view kForm = "0000-00-00T00:00:00Z";
    if (text.size() != kForm.size()) return false;
    for (std::size_t i = 0; i < kForm.size(); ++i) {
        if (kForm[i] == '0' ? !IsDigit(text[i]) : text[i] != kForm[i]) return false;
    }
    return true;
}

Result<std::string, Error> ParseLogTime(std::string_view text, LogBound bound,
                                        std::chrono::system_clock::time_point now) {
    using R = Result<std::string, Error>;
    if (const auto age = ParseLogAge(text)) return R::Ok(DumpTime(now - *age));
    auto parsed = ParseDumpSince(text);
    if (parsed.IsErr()) {
        return R::Err(Error{"ParseLogTime", "", std::nullopt,
                            "'" + std::string(text) +
                                "' is not a time; use 2026-12-31, 2026-12-31T08:00 (UTC), or an "
                                "age: 15m, 2h, 1d",
                            std::nullopt, ErrorCategory::Validation});
    }
    auto time = std::move(parsed).Value();
    if (bound == LogBound::Until && text.size() == 10) time.replace(11, 8, "23:59:59");
    return R::Ok(std::move(time));
}

// Seconds since 1970 of "2026-12-31T08:00:00[Z]", for differences and shifts.
std::int64_t UtcSeconds(const std::string& time) {
    const auto number = [&](std::size_t at, std::size_t size) {
        return std::atol(time.substr(at, size).c_str());
    };
    // Days of the civil calendar, counted from March (H. Hinnant).
    const std::int64_t month = number(5, 2);
    const std::int64_t year = number(0, 4) - (month <= 2 ? 1 : 0);
    const std::int64_t era = year / 400;
    const std::int64_t of_era = year - era * 400;
    const std::int64_t of_year = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + number(8, 2) - 1;
    const std::int64_t days =
        era * 146097 + of_era * 365 + of_era / 4 - of_era / 100 + of_year - 719468;
    return days * 86400 + number(11, 2) * 3600 + number(14, 2) * 60 + number(17, 2);
}

std::string EarlierBy(const std::string& utc, std::chrono::seconds by) {
    return DumpTime(std::chrono::system_clock::time_point(std::chrono::seconds(UtcSeconds(utc)) - by));
}

std::string ToSapTimestamp(const std::string& utc) {
    std::string digits;
    std::copy_if(utc.begin(), utc.end(), std::back_inserter(digits), IsDigit);
    return digits;
}

std::string FromSapTimestamp(std::string_view digits) {
    if (digits.size() < 14 || !std::all_of(digits.begin(), digits.begin() + 14, IsDigit) ||
        digits.substr(0, 4) == "0000") {
        return "";
    }
    const std::string t(digits.substr(0, 14));
    return t.substr(0, 4) + "-" + t.substr(4, 2) + "-" + t.substr(6, 2) + "T" + t.substr(8, 2) +
           ":" + t.substr(10, 2) + ":" + t.substr(12, 2) + "Z";
}

}  // namespace erpl_adt

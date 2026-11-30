#pragma once
#include <erpl_adt/core/result.hpp>
#include <string>
#include <string_view>
#include <utility>

namespace erpl_adt {
// Stable, case-sensitive selector: 1–64 ASCII letters/digits, '_' or '-';
// starts with a letter or digit. Display labels can be separate from selectors.
class ProfileName {
public:
    [[nodiscard]] static Result<ProfileName, std::string> Create(std::string_view value);
    [[nodiscard]] const std::string& Value() const noexcept { return value_; }
    bool operator==(const ProfileName& other) const { return value_ == other.value_; }
    bool operator!=(const ProfileName& other) const { return !(*this == other); }
private:
    explicit ProfileName(std::string value) : value_(std::move(value)) {}
    std::string value_;
};
}

#pragma once
#include <erpl_adt/core/result.hpp>
#include <string_view>

namespace erpl_adt {
class ProfileId {
public:
    [[nodiscard]] static Result<ProfileId, std::string> Create(std::string_view value);
    [[nodiscard]] const std::string& Value() const { return value_; }
private:
    explicit ProfileId(std::string value) : value_(std::move(value)) {}
    std::string value_;
};
}

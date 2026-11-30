#include <erpl_adt/config/profile_name.hpp>
#include <algorithm>

namespace erpl_adt {
namespace {
bool Alphanumeric(char value) {
    return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') ||
           (value >= '0' && value <= '9');
}
}
Result<ProfileName, std::string> ProfileName::Create(std::string_view value) {
    using Name = Result<ProfileName, std::string>;
    if (value.empty() || value.size() > 64 || !Alphanumeric(value.front()) ||
        !std::all_of(value.begin(), value.end(), [](char character) {
            return Alphanumeric(character) || character == '_' || character == '-';
        })) {
        return Name::Err("Invalid profile name: use 1–64 ASCII letters, digits, '_' or '-', starting with a letter or digit.");
    }
    return Name::Ok(ProfileName(std::string(value)));
}
}

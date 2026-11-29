#include <erpl_adt/config/profile_id.hpp>

namespace erpl_adt {
Result<ProfileId, std::string> ProfileId::Create(std::string_view value) {
    if (value.size() != 32 || value.find_first_not_of("0123456789abcdef") != std::string_view::npos)
        return Result<ProfileId, std::string>::Err("Invalid profile identifier; expected 32 lowercase hexadecimal characters.");
    return Result<ProfileId, std::string>::Ok(ProfileId(std::string(value)));
}
}

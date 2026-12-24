#pragma once

#include <string>
#include <string_view>

namespace erpl_adt {

// Lower-case hex SHA-256 of `data`.
[[nodiscard]] std::string Sha256Hex(std::string_view data);

} // namespace erpl_adt

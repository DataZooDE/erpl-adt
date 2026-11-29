#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace erpl_adt {
// Validate Unicode scalar UTF-8 and reject terminal control characters.
// allow_whitespace permits tab, CR and LF in structured source documents.
std::optional<std::string> ValidateUtf8Text(std::string_view text, bool allow_whitespace);
} // namespace erpl_adt

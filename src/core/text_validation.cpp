#include <erpl_adt/core/text_validation.hpp>

namespace erpl_adt {
std::optional<std::string> ValidateUtf8Text(std::string_view text, bool allow_whitespace) {
    for (std::size_t i = 0; i < text.size();) {
        const auto first = static_cast<unsigned char>(text[i++]);
        unsigned int code = first;
        unsigned int remaining = 0;
        unsigned int minimum = 0;
        if (first >= 0xC2 && first <= 0xDF) { code = first & 0x1F; remaining = 1; minimum = 0x80; }
        else if (first >= 0xE0 && first <= 0xEF) { code = first & 0x0F; remaining = 2; minimum = 0x800; }
        else if (first >= 0xF0 && first <= 0xF4) { code = first & 0x07; remaining = 3; minimum = 0x10000; }
        else if (first >= 0x80) return "Text must use valid UTF-8.";
        for (unsigned int part = 0; part < remaining; ++part) {
            if (i == text.size()) return "Text must use valid UTF-8.";
            const auto next = static_cast<unsigned char>(text[i++]);
            if ((next & 0xC0) != 0x80) return "Text must use valid UTF-8.";
            code = (code << 6) | (next & 0x3F);
        }
        if (code < minimum || code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF)) {
            return "Text must use valid UTF-8.";
        }
        const bool whitespace = code == 9 || code == 10 || code == 13;
        if ((code < 0x20 && (!allow_whitespace || !whitespace)) || (code >= 0x7F && code <= 0x9F)) {
            return "Text contains unsupported control characters.";
        }
    }
    return std::nullopt;
}

} // namespace erpl_adt

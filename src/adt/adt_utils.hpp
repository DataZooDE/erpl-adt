#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <tinyxml2.h>

#include <algorithm>
#include <cctype>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace erpl_adt::adt_utils {

// ASCII lower case, as SAP names and keywords are compared.
inline std::string Lower(std::string value) {
    for (auto& c : value) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return value;
}

// The "#start=line,column" position of an ADT URI fragment, e.g.
// ".../source/main#start=7,16;end=7,31" -> {7, 16}; a start without a
// column gives column 0. nullopt when there is no start position.
inline std::optional<std::pair<int, int>> ParseUriStartPosition(std::string_view uri) {
    const auto hash = uri.find('#');
    if (hash == std::string_view::npos) return std::nullopt;
    const auto fragment = uri.substr(hash + 1);
    const auto start = fragment.find("start=");
    if (start == std::string_view::npos) return std::nullopt;
    // A number of at most 9 digits; nullopt for none or more (no overflow).
    auto number = [](std::string_view text, size_t& pos) -> std::optional<int> {
        int value = 0;
        size_t digits = 0;
        while (pos < text.size() && std::isdigit(static_cast<unsigned char>(text[pos]))) {
            if (++digits > 9) return std::nullopt;
            value = value * 10 + (text[pos] - '0');
            ++pos;
        }
        if (digits == 0) return std::nullopt;
        return value;
    };
    size_t pos = start + 6;
    const auto line = number(fragment, pos);
    if (!line) return std::nullopt;
    int column = 0;
    if (pos < fragment.size() && fragment[pos] == ',') {
        ++pos;
        column = number(fragment, pos).value_or(0);
    }
    return std::make_pair(*line, column);
}

// Appends a code point as UTF-8.
inline void AppendUtf8(std::string& out, unsigned long code) {
    const auto put = [&out](unsigned long byte) { out += static_cast<char>(byte); };
    if (code < 0x80) {
        put(code);
    } else if (code < 0x800) {
        put(0xC0 | (code >> 6));
        put(0x80 | (code & 0x3F));
    } else if (code < 0x10000) {
        put(0xE0 | (code >> 12));
        put(0x80 | ((code >> 6) & 0x3F));
        put(0x80 | (code & 0x3F));
    } else {
        put(0xF0 | (code >> 18));
        put(0x80 | ((code >> 12) & 0x3F));
        put(0x80 | ((code >> 6) & 0x3F));
        put(0x80 | (code & 0x3F));
    }
}

// The code point of the numeric character reference at `pos`, with the position
// behind it; nullopt if none starts there.
inline std::optional<std::pair<unsigned long, size_t>> ReadCharReference(std::string_view text,
                                                                        size_t pos) {
    if (text.compare(pos, 2, "&#") != 0) return std::nullopt;
    pos += 2;
    const bool hex = pos < text.size() && (text[pos] == 'x' || text[pos] == 'X');
    if (hex) ++pos;
    unsigned long code = 0;
    size_t digits = 0;
    for (; pos < text.size() && digits < 7; ++pos, ++digits) {
        const auto c = static_cast<unsigned char>(text[pos]);
        if (hex ? std::isxdigit(c) == 0 : std::isdigit(c) == 0) break;
        const int value = std::isdigit(c) != 0 ? c - '0' : std::tolower(c) - 'a' + 10;
        code = code * (hex ? 16UL : 10UL) + static_cast<unsigned long>(value);
    }
    if (digits == 0 || pos >= text.size() || text[pos] != ';') return std::nullopt;
    if (code == 0 || code > 0x10FFFF) return std::nullopt;
    return std::make_pair(code, pos + 1);
}

// Some SAP documents escape texts twice, so that after XML parsing a label still
// holds "&#xD;&#xA;". Decodes numeric character references; a line break they
// stand for, with the blanks around it, becomes one blank.
inline std::string DecodeEscapedText(std::string_view text) {
    std::string out;
    bool broken = false;  // a line break not yet written
    for (size_t i = 0; i < text.size();) {
        const auto reference = ReadCharReference(text, i);
        if (reference) {
            i = reference->second;
            const auto code = reference->first;
            if (code == '\r' || code == '\n' || code == '\t') {
                broken = true;
                continue;
            }
        } else if (broken && text[i] == ' ') {
            ++i;
            continue;
        }
        if (broken) {
            while (!out.empty() && out.back() == ' ') out.pop_back();
            if (!out.empty()) out += ' ';
            broken = false;
        }
        if (reference) {
            AppendUtf8(out, reference->first);
        } else {
            out += text[i++];
        }
    }
    return out;
}

// Decodes every attribute value and text of `element` and below.
inline void DecodeEscapedReferences(tinyxml2::XMLElement* element) {
    for (auto* a = element->FirstAttribute(); a != nullptr; a = a->Next()) {
        if (std::string_view(a->Value()).find("&#") == std::string_view::npos) continue;
        const auto value = DecodeEscapedText(a->Value());
        element->SetAttribute(a->Name(), value.c_str());
    }
    for (auto* node = element->FirstChild(); node != nullptr; node = node->NextSibling()) {
        if (auto* child = node->ToElement()) {
            DecodeEscapedReferences(child);
        } else if (auto* text = node->ToText()) {
            if (std::string_view(text->Value()).find("&#") == std::string_view::npos) continue;
            const auto value = DecodeEscapedText(text->Value());
            text->SetValue(value.c_str());
        }
    }
}

inline bool IEquals(std::string_view lhs, std::string_view rhs) {
    if (lhs.size() != rhs.size()) {
        return false;
    }
    for (size_t i = 0; i < lhs.size(); ++i) {
        const auto lc = static_cast<unsigned char>(lhs[i]);
        const auto rc = static_cast<unsigned char>(rhs[i]);
        if (std::tolower(lc) != std::tolower(rc)) {
            return false;
        }
    }
    return true;
}

inline std::optional<std::string> FindHeaderValueCi(const HttpHeaders& headers,
                                                    std::string_view key) {
    for (const auto& [k, v] : headers) {
        if (IEquals(k, key)) {
            return v;
        }
    }
    return std::nullopt;
}

inline Result<std::string, Error> RequireHeaderCi(const HttpHeaders& headers,
                                                  std::string_view key,
                                                  std::string_view operation,
                                                  std::string_view endpoint,
                                                  int status_code) {
    auto value = FindHeaderValueCi(headers, key);
    if (!value.has_value()) {
        return Result<std::string, Error>::Err(Error{
            std::string(operation),
            std::string(endpoint),
            status_code,
            "HTTP " + std::to_string(status_code) + " response missing required '" +
                std::string(key) + "' header",
            std::nullopt,
            ErrorCategory::Internal});
    }
    return Result<std::string, Error>::Ok(std::move(*value));
}

// The error of a write SAP refused. The version of a format is not guessed for
// a write; on HTTP 415 the message names the one that was sent.
inline Error WriteError(const std::string& operation, const std::string& url,
                        const HttpResponse& http, const std::string& content_type) {
    auto error = Error::FromHttpStatus(operation, url, http.status_code, http.body);
    if (http.status_code == 415) {
        error.message = "This system does not accept the format erpl-adt sends here: " +
                        content_type;
        error.hint = "Another SAP release may expect another version of it. 'erpl-adt discover "
                     "services' lists what this system accepts.";
    }
    return error;
}

inline bool HasStatus(int status_code, std::initializer_list<int> expected) {
    return std::find(expected.begin(), expected.end(), status_code) !=
           expected.end();
}

inline std::optional<Error> ParseXmlOrError(tinyxml2::XMLDocument& doc,
                                            std::string_view xml,
                                            std::string_view operation,
                                            std::string_view endpoint,
                                            std::string_view context,
                                            ErrorCategory category =
                                                ErrorCategory::Internal) {
    if (doc.Parse(xml.data(), xml.size()) == tinyxml2::XML_SUCCESS) {
        return std::nullopt;
    }

    std::string message(context);
    if (const char* err = doc.ErrorStr(); err != nullptr && *err != '\0') {
        message += ": ";
        message += err;
    }
    const int line = doc.ErrorLineNum();
    if (line > 0) {
        message += " (line ";
        message += std::to_string(line);
        message += ")";
    }

    return Error{
        std::string(operation),
        std::string(endpoint),
        std::nullopt,
        std::move(message),
        std::nullopt,
        category};
}

inline std::string XmlEscape(std::string_view input) {
    std::string out;
    out.reserve(input.size());
    for (char c : input) {
        switch (c) {
            case '&':  out += "&amp;";  break;
            case '<':  out += "&lt;";   break;
            case '>':  out += "&gt;";   break;
            case '"':  out += "&quot;"; break;
            case '\'': out += "&apos;"; break;
            default:   out += c;        break;
        }
    }
    return out;
}

// ---------------------------------------------------------------------------
// ParseXmlWithRoot<T>
//
// Encapsulates the repeated parse → root-check → fn(root) pattern that
// appears in every ADT module. Eliminates the tinyxml2 boilerplate and
// ensures consistent error messages for parse and empty-response failures.
//
// Usage:
//   return adt_utils::ParseXmlWithRoot<MyResult>(
//       http.body, "MyOperation", kMyPath, "context msg",
//       [](const tinyxml2::XMLElement* root) {
//           ...parse root...
//           return Result<MyResult, Error>::Ok(...);
//       });
// ---------------------------------------------------------------------------
template <typename T, typename Fn>
Result<T, Error> ParseXmlWithRoot(std::string_view xml,
                                  std::string_view operation,
                                  std::string_view endpoint,
                                  std::string_view parse_error_context,
                                  Fn&& fn) {
    tinyxml2::XMLDocument doc;
    if (auto err = ParseXmlOrError(doc, xml, operation, endpoint,
                                   parse_error_context)) {
        return Result<T, Error>::Err(std::move(*err));
    }

    const auto* root = doc.RootElement();
    if (!root) {
        return Result<T, Error>::Err(Error{
            std::string(operation), std::string(endpoint), std::nullopt,
            "Empty response", std::nullopt});
    }

    return std::forward<Fn>(fn)(root);
}

} // namespace erpl_adt::adt_utils

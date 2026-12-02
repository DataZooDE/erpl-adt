#include "ddic_ddl_parser.hpp"

#include "adt_utils.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <utility>

namespace erpl_adt::ddic_ddl {

namespace {

using adt_utils::IEquals;

struct Token {
    std::string text;
    bool quoted = false;  // "name" or 'literal': never a keyword

    [[nodiscard]] bool Is(std::string_view word) const {
        return !quoted && IEquals(text, word);
    }
};

struct Annotation {
    std::string name;
    std::string value;  // unquoted, only for single-token values
};

bool IsWordChar(char c) {
    // '/' for namespaces, '.' for abap.char, '%' and '$' for generated names.
    // Bytes above 0x7F belong to UTF-8 text.
    const auto u = static_cast<unsigned char>(c);
    return std::isalnum(u) != 0 || c == '_' || c == '/' || c == '.' || c == '%' ||
           c == '$' || c == '#' || c == '-' || u >= 0x80;
}

class Lexer {
public:
    explicit Lexer(std::string_view source) : source_(source) {}

    // False at the end of the source.
    bool Next(Token& token) {
        SkipBlanksAndComments();
        if (pos_ >= source_.size()) return false;
        token = Token{};
        const char c = source_[pos_];
        if (c == '\'' || c == '"') {
            ReadQuoted(c, token);
        } else if (IsWordChar(c)) {
            while (pos_ < source_.size() && IsWordChar(source_[pos_]) && !AtComment()) {
                token.text += source_[pos_++];
            }
        } else {
            token.text = std::string(1, c);
            ++pos_;
        }
        return true;
    }

private:
    [[nodiscard]] bool AtComment() const {
        return source_.substr(pos_, 2) == "//" || source_.substr(pos_, 2) == "/*";
    }

    void SkipBlanksAndComments() {
        while (pos_ < source_.size()) {
            if (std::isspace(static_cast<unsigned char>(source_[pos_])) != 0) {
                ++pos_;
            } else if (AtComment()) {
                const bool line = source_[pos_ + 1] == '/';
                const auto end = source_.find(line ? "\n" : "*/", pos_ + 2);
                pos_ = end == std::string_view::npos ? source_.size() : end + (line ? 1 : 2);
            } else {
                return;
            }
        }
    }

    // A doubled quote is an escaped one: 'Suchhilfe ''Partner'''.
    void ReadQuoted(char quote, Token& token) {
        token.quoted = true;
        ++pos_;
        while (pos_ < source_.size()) {
            if (source_[pos_] == quote) {
                if (pos_ + 1 < source_.size() && source_[pos_ + 1] == quote) {
                    token.text += quote;
                    pos_ += 2;
                    continue;
                }
                ++pos_;
                return;
            }
            token.text += source_[pos_++];
        }
    }

    std::string_view source_;
    std::size_t pos_ = 0;
};

std::vector<Token> Tokenize(std::string_view source) {
    std::vector<Token> tokens;
    Lexer lexer(source);
    for (Token token; lexer.Next(token);) tokens.push_back(token);
    return tokens;
}

std::string ToUpper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

std::string Join(const std::vector<Token>& tokens) {
    std::string text;
    for (const auto& token : tokens) {
        if (!text.empty()) text += ' ';
        text += token.text;
    }
    return text;
}

// Index behind the bracket group that opens at `open`.
std::size_t SkipBrackets(const std::vector<Token>& tokens, std::size_t open) {
    int depth = 0;
    for (std::size_t i = open; i < tokens.size(); ++i) {
        if (tokens[i].quoted) continue;
        const auto& t = tokens[i].text;
        if (t == "{" || t == "[" || t == "(") ++depth;
        if (t == "}" || t == "]" || t == ")") --depth;
        if (depth == 0) return i + 1;
    }
    return tokens.size();
}

// Index behind the annotation that starts at `at` ('@'): `@Name [: value]`.
std::size_t ReadAnnotation(const std::vector<Token>& tokens, std::size_t at,
                           Annotation& annotation) {
    std::size_t i = at + 1;
    if (i < tokens.size() && tokens[i].Is("<")) ++i;  // `@<Name` behind an element
    if (i >= tokens.size()) return i;
    annotation.name = tokens[i++].text;
    if (i >= tokens.size() || !tokens[i].Is(":")) return i;
    ++i;
    if (i >= tokens.size()) return i;
    if (tokens[i].Is("{") || tokens[i].Is("[")) return SkipBrackets(tokens, i);
    annotation.value = tokens[i].text;
    return i + 1;
}

// The table of the first `with foreign key [cardinality] T` in [from, to).
std::string FindCheckTable(const std::vector<Token>& tokens, std::size_t from, std::size_t to) {
    for (std::size_t i = from; i + 3 < to; ++i) {
        if (!tokens[i].Is("with") || !tokens[i + 1].Is("foreign") || !tokens[i + 2].Is("key")) {
            continue;
        }
        auto table = i + 3;
        if (tokens[table].Is("[")) table = SkipBrackets(tokens, table);
        return table < to ? ToUpper(tokens[table].text) : "";
    }
    return "";
}

bool RemovesForeignKey(const std::vector<Token>& tokens, std::size_t from, std::size_t to) {
    for (std::size_t i = from; i + 2 < to; ++i) {
        if (tokens[i].Is("remove") && tokens[i + 1].Is("foreign") && tokens[i + 2].Is("key")) {
            return true;
        }
    }
    return false;
}

bool IsName(const Token& token) {
    return !token.text.empty() && (token.quoted || IsWordChar(token.text.front()));
}

// tokens[at] is the structure name behind `include`.
Include ParseInclude(const std::vector<Token>& tokens, std::size_t at, bool key) {
    Include include;
    include.structure = ToUpper(tokens[at].text);
    include.key = key;

    auto is_extend = [&tokens](std::size_t i) {
        return i + 2 < tokens.size() && tokens[i].Is("extend") && tokens[i + 2].Is(":");
    };
    std::size_t i = at + 1;
    for (; i < tokens.size() && !is_extend(i); ++i) {
        if (i + 2 < tokens.size() && tokens[i].Is("with") && tokens[i + 1].Is("suffix")) {
            include.suffix = tokens[i + 2].text;
        }
    }
    while (i < tokens.size()) {
        auto end = i + 3;
        while (end < tokens.size() && !is_extend(end)) ++end;
        auto check_table = FindCheckTable(tokens, i + 3, end);
        if (!check_table.empty() || RemovesForeignKey(tokens, i + 3, end)) {
            include.foreign_keys.push_back({tokens[i + 1].text, std::move(check_table)});
        }
        i = end;
    }
    return include;
}

// `abap.curr(15,2)`, `/bi0/oicalday`, `reference to data`: everything up to
// `not null`, `with ...` or the end. `at` moves behind the type.
std::string ParseType(const std::vector<Token>& tokens, std::size_t& at) {
    std::string type;
    bool after_word = false;
    for (; at < tokens.size(); ++at) {
        const auto& token = tokens[at];
        if (!type.empty() && (token.Is("with") || token.Is("not"))) break;
        const bool word = IsName(token);
        if (word && after_word) type += ' ';
        type += token.text;
        after_word = word;
    }
    return type;
}

void ParseComponent(const std::vector<Token>& tokens, DdlDefinition& definition) {
    if (tokens.empty()) return;
    std::size_t i = 0;
    bool key = false;
    // `key` is also a legal field name: `key : char10` and `key key : char10`.
    if (tokens[0].Is("key") && tokens.size() > 1 && !tokens[1].Is(":")) {
        key = true;
        ++i;
    }
    if (i + 1 < tokens.size() && tokens[i].Is("include") && IsName(tokens[i + 1])) {
        definition.components.emplace_back(ParseInclude(tokens, i + 1, key));
        return;
    }
    if (i + 2 >= tokens.size() || !IsName(tokens[i]) || !tokens[i + 1].Is(":") ||
        !IsName(tokens[i + 2])) {
        definition.unparsed.push_back(Join(tokens));
        return;
    }
    const auto& name = tokens[i].text;
    i += 2;
    // The group name in front of an include is not a column.
    if (tokens[i].Is("include") && i + 1 < tokens.size() && IsName(tokens[i + 1])) {
        definition.components.emplace_back(ParseInclude(tokens, i + 1, key));
        return;
    }
    TableField field;
    field.name = name;
    field.key_field = key;
    field.type = ParseType(tokens, i);
    field.check_table = FindCheckTable(tokens, i, tokens.size());
    definition.components.emplace_back(std::move(field));
}

}  // namespace

DdlDefinition ParseDdl(std::string_view source) {
    DdlDefinition definition;
    const auto tokens = Tokenize(source);

    // Header: annotations of the object, then `define <kind> <name> {`.
    std::size_t i = 0;
    bool defined = false;
    while (i < tokens.size() && !tokens[i].Is("{")) {
        if (tokens[i].Is("@")) {
            Annotation annotation;
            i = ReadAnnotation(tokens, i, annotation);
            if (IEquals(annotation.name, "EndUserText.label")) {
                definition.label = annotation.value;
            } else if (IEquals(annotation.name, "AbapCatalog.deliveryClass") &&
                       annotation.value.size() > 1) {
                definition.delivery_class = ToUpper(annotation.value.substr(1));  // #A
            } else if (IEquals(annotation.name, "AbapCatalog.enhancement.category") ||
                       IEquals(annotation.name, "AbapCatalog.enhancementCategory")) {
                definition.not_extensible = IEquals(annotation.value, "#NOT_EXTENSIBLE");
            }
            continue;
        }
        defined = defined || tokens[i].Is("define") || tokens[i].Is("extend");
        ++i;
    }
    if (!defined || i >= tokens.size()) return definition;
    definition.is_definition = true;

    std::vector<Token> statement;
    for (++i; i < tokens.size();) {
        if (tokens[i].Is("@")) {
            Annotation annotation;
            i = ReadAnnotation(tokens, i, annotation);
            continue;
        }
        if (tokens[i].Is("}")) {
            ParseComponent(statement, definition);
            return definition;
        }
        if (tokens[i].Is(";")) {
            ParseComponent(statement, definition);
            statement.clear();
        } else {
            statement.push_back(tokens[i]);
        }
        ++i;
    }
    // No closing brace: the source was cut off.
    definition.unparsed.push_back(statement.empty() ? "(source ends without '}')"
                                                    : Join(statement));
    return definition;
}

}  // namespace erpl_adt::ddic_ddl

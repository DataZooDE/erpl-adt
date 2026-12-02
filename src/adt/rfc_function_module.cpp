#include <erpl_adt/adt/rfc_function_module.hpp>

#include "node_structure.hpp"
#include <erpl_adt/adt/source.hpp>

#include <algorithm>
#include <cctype>
#include <initializer_list>
#include <set>
#include <utility>

namespace erpl_adt {

namespace {

std::string ToUpperCopy(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

struct Token {
    std::string text;  // upper case unless it is a literal
    bool literal = false;

    [[nodiscard]] bool Is(std::initializer_list<const char*> words) const {
        return !literal && std::any_of(words.begin(), words.end(),
                                       [this](const char* word) { return text == word; });
    }
    [[nodiscard]] bool IsName() const {
        if (literal || text.empty()) return false;
        const auto c = static_cast<unsigned char>(text.front());
        return std::isalpha(c) != 0 || c == '_' || c == '/' || c >= 0x80;
    }
};

// Tokens of the FUNCTION statement. Reading stops at its period: the body
// behind it is not of interest.
struct Statement {
    std::vector<Token> tokens;
    bool terminated = false;
    bool commented_interface = false;  // a `*"  IMPORTING` line follows it
};

bool IsWordChar(char c) {
    const auto u = static_cast<unsigned char>(c);
    return std::isalnum(u) != 0 || u >= 0x80 ||
           std::string_view("_/-=>~%$&#?").find(c) != std::string_view::npos;
}

// True for a line of the interface comment that SE37 generates.
bool HasCommentedInterface(std::string_view source) {
    for (const auto* section : {"IMPORTING", "EXPORTING", "CHANGING", "TABLES"}) {
        auto at = source.find(section);
        for (; at != std::string_view::npos; at = source.find(section, at + 1)) {
            const auto line_end = source.find('\n', at);
            auto rest = source.substr(at + std::string_view(section).size(),
                                      line_end == std::string_view::npos
                                          ? std::string_view::npos
                                          : line_end - at - std::string_view(section).size());
            const auto line_start = source.rfind('\n', at) + 1;  // npos + 1 == 0
            auto before = source.substr(line_start, at - line_start);
            if (before.substr(0, 2) == "*\"" &&
                before.find_first_not_of(" \t", 2) == std::string_view::npos &&
                rest.find_first_not_of(" \t\r") == std::string_view::npos) {
                return true;
            }
        }
    }
    return false;
}

Statement ReadFunctionStatement(std::string_view source) {
    Statement statement;
    std::size_t pos = 0;
    const auto skip_line = [&] {
        const auto end = source.find('\n', pos);
        pos = end == std::string_view::npos ? source.size() : end + 1;
    };
    while (pos < source.size()) {
        const char c = source[pos];
        const bool line_start = pos == 0 || source[pos - 1] == '\n';
        if (c == '"' || (c == '*' && line_start)) {
            skip_line();
        } else if (std::isspace(static_cast<unsigned char>(c)) != 0 || c == '!') {
            ++pos;  // `!` only marks a name as no keyword
        } else if (c == '\'' || c == '`') {
            Token token;
            token.literal = true;
            for (++pos; pos < source.size(); ++pos) {
                if (source[pos] != c) {
                    token.text += source[pos];
                } else if (source.substr(pos + 1, 1) == std::string_view(&c, 1)) {
                    token.text += source[pos++];  // a doubled quote is one quote
                } else {
                    ++pos;
                    break;
                }
            }
            statement.tokens.push_back(std::move(token));
        } else if (c == '.') {
            if (statement.tokens.empty() || statement.tokens.front().text != "FUNCTION") {
                // Another statement; the one we want may still follow.
                statement.tokens.clear();
                ++pos;
                continue;
            }
            statement.terminated = true;
            statement.commented_interface = HasCommentedInterface(source.substr(pos));
            return statement;
        } else if (IsWordChar(c)) {
            Token token;
            while (pos < source.size() && IsWordChar(source[pos])) token.text += source[pos++];
            token.text = ToUpperCopy(std::move(token.text));
            if (token.text.rfind("##", 0) != 0) statement.tokens.push_back(std::move(token));
        } else {
            statement.tokens.push_back({std::string(1, c), false});
            ++pos;
        }
    }
    return statement;
}

// ABAP types that are no dictionary object.
bool IsBuiltInType(const std::string& name) {
    static const std::set<std::string> kTypes = {
        "ANY", "B", "C", "CLIKE", "CSEQUENCE", "D", "DATA", "DECFLOAT", "DECFLOAT16",
        "DECFLOAT34", "F", "I", "INT8", "N", "NUMERIC", "OBJECT", "P", "S", "SIMPLE",
        "STRING", "T", "UTCLONG", "X", "XSEQUENCE", "XSTRING"};
    return kTypes.count(name) != 0;
}

class InterfaceParser {
public:
    explicit InterfaceParser(const std::vector<Token>& tokens) : tokens_(tokens) {}

    void Parse(RfcSignature& signature) {
        at_ = 2;  // behind FUNCTION <name>
        std::string kind;
        while (at_ < tokens_.size()) {
            if (IsSection()) {
                kind = Current().text;
                std::transform(kind.begin(), kind.end(), kind.begin(), [](unsigned char c) {
                    return static_cast<char>(std::tolower(c));
                });
                ++at_;
            } else if (kind == "raising" || kind == "exceptions") {
                ++at_;  // no dictionary references here
            } else if (!kind.empty() && AtDeclaration()) {
                signature.parameters.push_back(ParseDeclaration(kind));
            } else {
                signature.unparsed.push_back(SkipUnknown());
            }
        }
    }

private:
    [[nodiscard]] const Token& Current() const { return Peek(0); }
    [[nodiscard]] const Token& Peek(std::size_t ahead) const {
        static const Token kEnd;
        return at_ + ahead < tokens_.size() ? tokens_[at_ + ahead] : kEnd;
    }
    [[nodiscard]] static bool IsTyping(const Token& token) {
        return token.Is({"TYPE", "LIKE", "STRUCTURE"});
    }
    // ABAP reserves no words: a parameter can be called TABLES or TYPE. Then
    // its type follows.
    [[nodiscard]] bool IsKeyword(std::initializer_list<const char*> words) const {
        return Current().Is(words) && !(IsTyping(Peek(1)) && !IsTyping(Peek(2)));
    }
    [[nodiscard]] bool IsSection() const {
        return IsKeyword(
            {"IMPORTING", "EXPORTING", "CHANGING", "TABLES", "RAISING", "EXCEPTIONS"});
    }
    [[nodiscard]] bool IsPassing() const {
        return Current().Is({"VALUE", "REFERENCE"}) && Peek(1).Is({"("}) && Peek(2).IsName() &&
               Peek(3).Is({")"});
    }
    [[nodiscard]] bool AtDeclaration() const { return IsPassing() || Current().IsName(); }

    std::string SkipUnknown() {
        std::string text;
        do {
            if (!text.empty()) text += ' ';
            text += Current().text;
            ++at_;
        } while (at_ < tokens_.size() && !IsSection() && !IsPassing() &&
                 !(Current().IsName() && IsTyping(Peek(1))));
        return text;
    }

    RfcParameter ParseDeclaration(const std::string& kind) {
        RfcParameter p;
        p.kind = kind;
        if (IsPassing()) {
            p.name = Peek(2).text;
            at_ += 4;
        } else {
            p.name = Current().text;
            ++at_;
        }
        if (IsTyping(Current()) && Peek(1).IsName()) {
            const bool is_type = Current().Is({"TYPE"});
            ++at_;
            ParseType(p, is_type);
        }
        while (at_ < tokens_.size()) {
            if (IsKeyword({"OPTIONAL"})) {
                p.is_optional = true;
                ++at_;
            } else if (IsKeyword({"DEFAULT"})) {
                // Only a literal is a value; a constant is a name.
                if (Peek(1).literal) p.default_value = Peek(1).text;
                at_ += 2;
            } else {
                break;
            }
        }
        return p;
    }

    void ParseType(RfcParameter& p, bool is_type) {
        const auto take = [&] {
            if (!p.type.empty()) p.type += ' ';
            p.type += Current().text;
            ++at_;
        };
        bool generic = false;  // a table type without a row type
        if (Current().Is({"REF"}) && Peek(1).Is({"TO"})) {
            take();
            take();
        } else if (Current().Is({"LINE"}) && Peek(1).Is({"OF"})) {
            take();
            take();
        } else if (Current().Is({"TABLE"}) ||
                   (Current().Is({"STANDARD", "SORTED", "HASHED", "ANY", "INDEX"}) &&
                    Peek(1).Is({"TABLE"}))) {
            if (!Current().Is({"TABLE"})) take();
            take();
            generic = !Current().Is({"OF"});
            if (!generic) {
                take();
                if (Current().Is({"REF"}) && Peek(1).Is({"TO"})) {
                    take();
                    take();
                }
            }
        }
        if (generic || !Current().IsName()) return;
        const auto name = Current().text;
        take();
        if (is_type && IsBuiltInType(name)) return;
        p.type_name = name.substr(0, name.find_first_of("-="));
    }

    const std::vector<Token>& tokens_;
    std::size_t at_ = 0;
};

} // namespace

RfcSignature ParseRfcSignature(std::string_view source) {
    RfcSignature signature;
    const auto statement = ReadFunctionStatement(source);
    const auto& tokens = statement.tokens;
    if (tokens.size() < 2 || tokens.front().text != "FUNCTION") return signature;
    signature.is_function = true;
    InterfaceParser(tokens).Parse(signature);
    if (!statement.terminated) {
        signature.unparsed.push_back("(source ends inside the FUNCTION statement)");
    }
    if (tokens.size() == 2 && statement.commented_interface) {
        signature.unparsed.push_back("(the interface is only given as a comment)");
    }
    return signature;
}

Result<std::vector<PackageEntry>, Error> ListFunctionModules(
    IAdtSession& session, const std::string& function_group,
    std::vector<std::string>* unrendered) {
    using R = Result<std::vector<PackageEntry>, Error>;
    auto structure =
        ReadNodeStructure(session, "ListFunctionModules", "FUGR/F", function_group);
    if (structure.IsErr()) return R::Err(std::move(structure).Error());
    auto answer = std::move(structure).Value();
    if (unrendered != nullptr) *unrendered = std::move(answer.unrendered);
    // The answer also holds the includes, global data, types, screens ... of
    // the group.
    std::vector<PackageEntry> modules;
    for (auto& entry : answer.entries) {
        if (entry.object_type == "FUGR/FF") modules.push_back(std::move(entry));
    }
    return R::Ok(std::move(modules));
}

Result<RfcSignature, Error> GetFunctionModuleSignature(
    IAdtSession& session, const std::string& function_module_object_uri) {
    auto source = ReadSource(session, function_module_object_uri + "/source/main");
    if (source.IsErr()) {
        return Result<RfcSignature, Error>::Err(std::move(source).Error());
    }
    auto signature = ParseRfcSignature(source.Value());
    if (!signature.is_function) {
        return Result<RfcSignature, Error>::Err(Error{
            "GetFunctionModuleSignature", function_module_object_uri, std::nullopt,
            "The source holds no FUNCTION statement: the parameters are unknown", std::nullopt});
    }
    return Result<RfcSignature, Error>::Ok(std::move(signature));
}

} // namespace erpl_adt

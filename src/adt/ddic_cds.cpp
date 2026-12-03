#include <erpl_adt/adt/ddic_cds.hpp>

#include "adt_utils.hpp"
#include <erpl_adt/core/url.hpp>

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <initializer_list>
#include <string_view>
#include <utility>

namespace erpl_adt {

namespace {

using adt_utils::IEquals;

// ---------------------------------------------------------------------------
// Tokens of CDS source. Each one knows where it stands in the source without
// comments, so that an expression can be returned as it was written.
// ---------------------------------------------------------------------------
struct Token {
    std::size_t begin = 0;
    std::size_t end = 0;
    std::string_view text;
    bool literal = false;

    [[nodiscard]] bool Is(std::initializer_list<const char*> words) const {
        return !literal && std::any_of(words.begin(), words.end(),
                                       [this](const char* word) { return IEquals(text, word); });
    }
    [[nodiscard]] bool IsWord() const {
        if (literal || text.empty()) return false;
        const auto c = static_cast<unsigned char>(text.front());
        return std::isalnum(c) != 0 || c == '_' || c == '/' || c == '$' || c >= 0x80;
    }
    [[nodiscard]] int Depth() const {  // +1 opens a bracket, -1 closes one
        if (Is({"(", "[", "{"})) return 1;
        return Is({")", "]", "}"}) ? -1 : 0;
    }
};

// Replaces comments (`//`, `--` and `/* */`) by a blank. A literal can hold
// any of them: 'https://...'.
std::string StripComments(std::string_view source) {
    std::string out;
    out.reserve(source.size());
    for (std::size_t i = 0; i < source.size();) {
        const auto next_two = source.substr(i, 2);
        if (next_two == "//" || next_two == "--") {
            i = std::min(source.find('\n', i), source.size());
        } else if (next_two == "/*") {
            const auto end = source.find("*/", i + 2);
            i = end == std::string_view::npos ? source.size() : end + 2;
            out += ' ';
        } else if (source[i] == '\'') {
            do {
                if (source[i] == '\\' && i + 1 < source.size()) out += source[i++];
                out += source[i++];
            } while (i < source.size() && source[i] != '\'');
            if (i < source.size()) out += source[i++];
        } else {
            out += source[i++];
        }
    }
    return out;
}

bool IsWordChar(char c) {
    // '/' for namespaces, '.' for paths and abap.char, '$' for $projection,
    // '#' for enum values. Bytes above 0x7F belong to UTF-8 text.
    const auto u = static_cast<unsigned char>(c);
    return std::isalnum(u) != 0 || u >= 0x80 || std::string_view("_/.$#%").find(c) !=
                                                    std::string_view::npos;
}

std::vector<Token> Tokenize(std::string_view source) {  // without comments
    std::vector<Token> tokens;
    for (std::size_t i = 0; i < source.size();) {
        if (std::isspace(static_cast<unsigned char>(source[i])) != 0) {
            ++i;
            continue;
        }
        Token token;
        token.begin = i;
        if (source[i] == '\'') {
            token.literal = true;
            for (++i; i < source.size() && source[i] != '\''; ++i) {
                if (source[i] == '\\') ++i;
            }
            i = std::min(i + 1, source.size());
        } else if (IsWordChar(source[i])) {
            while (i < source.size() && IsWordChar(source[i])) ++i;
        } else {
            ++i;
        }
        token.end = i;
        token.text = source.substr(token.begin, token.end - token.begin);
        tokens.push_back(token);
    }
    return tokens;
}

// Collapses all whitespace runs (including newlines) into single spaces.
std::string CollapseWhitespace(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (const char c : s) {
        const bool space = std::isspace(static_cast<unsigned char>(c)) != 0;
        if (!space) {
            out += c;
        } else if (!out.empty() && out.back() != ' ') {
            out += ' ';
        }
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

using Tokens = std::vector<Token>;

class CdsParser {
public:
    CdsParser(std::string_view source, CdsViewInfo& info)
        : source_(source), all_(Tokenize(source)), info_(info) {}

    void Parse() {
        std::size_t at = ParseDefinitionName();
        if (!info_.is_definition) return;

        // `as select a, b from t` is the old form without braces.
        Tokens select_list;
        Tokens header;
        Collect(at, select_list, header);
        std::vector<Tokens> elements;
        if (!select_list.empty()) {
            elements = Split(select_list, 0, select_list.size());
        } else if (at < all_.size()) {
            const auto close = BehindBrackets(all_, at);
            if (!all_[close - 1].Is({"}"})) {
                info_.unparsed.push_back("(source ends inside the element list)");
                elements = Split(all_, at + 1, close);
            } else {
                elements = Split(all_, at + 1, close - 1);
            }
        } else {
            info_.unparsed.push_back("(no element list found)");
        }
        ParseHeader(header);
        for (const auto& element : elements) ParseElement(element);
    }

private:
    [[nodiscard]] std::string Text(const Tokens& tokens, std::size_t from, std::size_t to) const {
        if (from >= to) return "";
        return CollapseWhitespace(
            source_.substr(tokens[from].begin, tokens[to - 1].end - tokens[from].begin));
    }

    // Index behind the bracket group that opens at `open`.
    static std::size_t BehindBrackets(const Tokens& tokens, std::size_t open) {
        int depth = 0;
        for (std::size_t i = open; i < tokens.size(); ++i) {
            depth += tokens[i].Depth();
            if (depth <= 0) return i + 1;
        }
        return tokens.size();
    }

    // Index behind the annotation that starts at `at` ('@'): `@Name [: value]`,
    // or `@<Name ...` behind the element it belongs to.
    static std::size_t BehindAnnotation(const Tokens& tokens, std::size_t at) {
        std::size_t i = at + 1;
        if (i < tokens.size() && tokens[i].Is({"<"})) ++i;
        ++i;  // the name
        if (i >= tokens.size() || !tokens[i].Is({":"})) return std::min(i, tokens.size());
        ++i;
        if (i < tokens.size() && tokens[i].Is({"-", "+"})) ++i;
        if (i >= tokens.size()) return tokens.size();
        if (tokens[i].Depth() > 0) return BehindBrackets(tokens, i);
        // #( 'TEXT' ) is a translatable literal.
        if (tokens[i].text == "#" && i + 1 < tokens.size() && tokens[i + 1].Depth() > 0) {
            return BehindBrackets(tokens, i + 1);
        }
        return i + 1;
    }

    // `[define|extend] [root|abstract|...] view|entity|... <name>`. Returns the
    // index behind the name.
    std::size_t ParseDefinitionName() {
        static const std::initializer_list<const char*> kKinds = {
            "define", "extend", "root", "transient", "abstract", "projection", "custom",
            "external", "writable", "table", "view", "entity", "function", "hierarchy", "aspect"};
        for (std::size_t i = 0; i < all_.size();) {
            if (all_[i].Is({"@"})) {
                i = BehindAnnotation(all_, i);
            } else if (all_[i].Is({"define", "extend", "view"})) {
                while (i < all_.size() && all_[i].Is(kKinds)) ++i;
                if (i >= all_.size() || !all_[i].IsWord()) return all_.size();
                info_.is_definition = true;
                info_.entity_name = std::string(all_[i].text);
                return i + 1;
            } else {
                ++i;
            }
        }
        return all_.size();
    }

    // Collects the tokens up to the element list without annotations. `at`
    // moves to its '{', or to the end of the source.
    void Collect(std::size_t& at, Tokens& select_list, Tokens& header) const {
        bool in_select_list = false;
        int depth = 0;
        while (at < all_.size()) {
            const auto& token = all_[at];
            if (depth == 0 && !in_select_list && token.Is({"{"})) return;
            if (token.Is({"@"}) && !in_select_list) {
                at = BehindAnnotation(all_, at);
                continue;
            }
            if (depth == 0 && in_select_list && token.Is({"from"})) in_select_list = false;
            (in_select_list ? select_list : header).push_back(token);
            depth += token.Depth();
            if (depth == 0 && token.Is({"select"}) && select_list.empty()) {
                auto next = at + 1;
                if (next < all_.size() && all_[next].Is({"distinct"})) ++next;
                in_select_list = next < all_.size() && !all_[next].Is({"from"});
                at = next;
                continue;
            }
            ++at;
        }
    }

    // Splits at `,` (views) and `;` (entities that declare their elements).
    static std::vector<Tokens> Split(const Tokens& tokens, std::size_t from, std::size_t to) {
        std::vector<Tokens> parts(1);
        int depth = 0;
        for (std::size_t i = from; i < to; ++i) {
            depth += tokens[i].Depth();
            if (depth == 0 && tokens[i].Is({",", ";"})) {
                parts.emplace_back();
            } else {
                parts.back().push_back(tokens[i]);
            }
        }
        parts.erase(std::remove_if(parts.begin(), parts.end(),
                                   [](const Tokens& part) { return part.empty(); }),
                    parts.end());
        return parts;
    }

    void ParseHeader(const Tokens& header) {
        // The (first) data source: `select from X`, `projection on X`, or
        // `source X` of a hierarchy.
        for (std::size_t i = 0; i + 2 < header.size() && info_.source_table.empty(); ++i) {
            const bool names_source =
                (header[i].Is({"select"}) && header[i + 1].Is({"from"})) ||
                (header[i].Is({"projection"}) && header[i + 1].Is({"on"})) ||
                (header[i].Is({"("}) && header[i + 1].Is({"source"}));
            if (!names_source) continue;
            auto name = i + 2;
            while (name < header.size() && header[name].Is({"("})) ++name;  // a join in brackets
            if (name < header.size() && header[name].IsWord()) {
                // Without the path of `from X._Assoc`.
                const auto text = header[name].text;
                info_.source_table = std::string(text.substr(0, text.find('.')));
            }
        }
        // Each association clause goes up to the next one, or to the rest of
        // the statement in the form without braces. `redefine association _A
        // redirected to composition child T` is one clause.
        const auto starts_clause = [&](std::size_t i) {
            return header[i].Is({"association", "composition"}) &&
                   !(i > 0 && header[i - 1].Is({"redefine", "to"}));
        };
        int depth = 0;
        for (std::size_t i = 0; i < header.size(); ++i) {
            depth += header[i].Depth();
            const bool redefined = header[i].Is({"redefine"}) && i + 1 < header.size() &&
                                   header[i + 1].Is({"association"});
            if (depth != 0 || !(starts_clause(i) || redefined)) continue;
            auto end = i + (redefined ? 2 : 1);
            for (int inner = 0; end < header.size(); ++end) {
                inner += header[end].Depth();
                if (inner == 0 && (starts_clause(end) ||
                                   header[end].Is({"redefine", "where", "group", "having",
                                                   "union", "except", "intersect"}))) {
                    break;
                }
            }
            const Tokens clause(header.begin() + static_cast<std::ptrdiff_t>(i),
                                header.begin() + static_cast<std::ptrdiff_t>(end));
            const bool parsed =
                redefined ? ParseRedefinition(clause) : ParseAssociation("", clause, 0);
            if (!parsed) info_.unparsed.push_back(Text(clause, 0, clause.size()));
            i = end - 1;
        }
    }

    // `association [0..1] to [parent] T [as A] [on ...]`,
    // `association of many to one T ...`, `composition [0..*] of T [as A]`,
    // `composition of exact one to many T ...`
    bool ParseAssociation(const std::string& name, const Tokens& clause, std::size_t at) {
        CdsAssociation assoc;
        assoc.is_composition = clause[at].Is({"composition"});
        auto i = at + 1;
        if (i < clause.size() && clause[i].Is({"["})) {
            const auto end = BehindBrackets(clause, i);
            assoc.cardinality = Text(clause, i, end);
            i = end;
        }
        const auto words = i;
        bool in_words = false;
        for (; i < clause.size() && clause[i].Is({"of", "to", "exact", "one", "many", "parent"});
             ++i) {
            in_words = in_words || clause[i].Is({"one", "many"});
            assoc.to_parent = assoc.to_parent || clause[i].Is({"parent"});
        }
        if (in_words) assoc.cardinality = Text(clause, words, i);
        if (i == words || i >= clause.size() || !clause[i].IsWord()) return false;
        assoc.target = std::string(clause[i++].text);
        if (i < clause.size() && clause[i].Is({"("})) i = BehindBrackets(clause, i);
        assoc.alias = name.empty() ? assoc.target : name;
        if (i + 1 < clause.size() && clause[i].Is({"as"}) && clause[i + 1].IsWord()) {
            assoc.alias = std::string(clause[i + 1].text);
            i += 2;
        }
        if (i < clause.size() && clause[i].Is({"on"})) {
            assoc.on_condition = Text(clause, i + 1, clause.size());
        } else if (i < clause.size() && !clause[i].Is({"with"})) {
            return false;
        }
        info_.associations.push_back(std::move(assoc));
        return true;
    }

    // `redefine association [View.]_A [filter] [as _B] redirected to ...`
    bool ParseRedefinition(const Tokens& clause) {
        std::string name;
        for (std::size_t i = 2; i < clause.size(); ++i) {
            if (clause[i].Is({"redirected"})) return ParseRedirection(name, clause, i);
            if (i == 2 || clause[i - 1].Is({"as"})) {
                name = std::string(clause[i].text.substr(clause[i].text.rfind('.') + 1));
            }
        }
        return false;
    }

    // `redirected to [parent|composition child] T`
    bool ParseRedirection(const std::string& name, const Tokens& tokens, std::size_t at) {
        if (at + 2 >= tokens.size() || !tokens[at].Is({"redirected"}) ||
            !tokens[at + 1].Is({"to"})) {
            return false;
        }
        CdsAssociation assoc;
        assoc.alias = name;
        at += 2;
        assoc.to_parent = tokens[at].Is({"parent"});
        assoc.is_composition = tokens[at].Is({"composition"});
        at += assoc.to_parent ? 1 : (assoc.is_composition ? 2 : 0);
        if (at >= tokens.size() || !tokens[at].IsWord()) return false;
        assoc.target = std::string(tokens[at].text);
        info_.associations.push_back(std::move(assoc));
        return true;
    }

    void ParseElement(const Tokens& with_annotations) {
        CdsField field;
        Tokens tokens;
        for (std::size_t i = 0; i < with_annotations.size();) {
            if (with_annotations[i].Is({"@"})) {
                const auto end = BehindAnnotation(with_annotations, i);
                auto annotation = Text(with_annotations, i, end);
                if (IsLabel(with_annotations, i, end)) {
                    const auto text = with_annotations[end - 1].text;
                    std::string label;
                    for (std::size_t c = 1; c + 1 < text.size(); ++c) {
                        if (text[c] == '\\' && c + 2 < text.size()) ++c;  // an escaped quote
                        label += text[c];
                    }
                    field.description = std::move(label);
                }
                field.annotations.push_back(std::move(annotation));
                i = end;
            } else {
                tokens.push_back(with_annotations[i++]);
            }
        }
        if (tokens.empty()) return;

        std::size_t from = 0;
        // `key` and `virtual` are also legal names: `key : abap.char(1)`.
        const auto is_prefix = [&](const char* word) {
            return from + 1 < tokens.size() && tokens[from].Is({word}) &&
                   !tokens[from + 1].Is({":", "as"});
        };
        if (is_prefix("key")) {
            field.is_key = true;
            ++from;
        }
        if (is_prefix("virtual")) ++from;

        // The last `as` outside all brackets, and the `:` behind the name. Any
        // other `:` is a parameter: `case when a = :p_a then ...`.
        std::size_t as = tokens.size();
        std::size_t colon = tokens.size();
        std::size_t redirected = tokens.size();
        int depth = 0;
        for (auto i = from; i < tokens.size(); ++i) {
            depth += tokens[i].Depth();
            if (depth != 0) continue;
            if (colon == tokens.size() && tokens[i].Is({"as"})) as = i;
            if (colon == tokens.size() && tokens[i].Is({":"}) && (i == from + 1 || i == as + 2)) {
                colon = i;
            }
            if (i > from && tokens[i].Is({"redirected"})) redirected = i;
        }
        const auto expression_end = std::min({as, colon, redirected});
        if (expression_end == from) {
            info_.unparsed.push_back(Text(tokens, 0, tokens.size()));
            return;
        }
        if (as < tokens.size()) {
            field.source_expression = Text(tokens, from, as);
            field.name = Text(tokens, as + 1, std::min(colon, redirected));
        } else {
            field.source_expression = Text(tokens, from, expression_end);
            field.name = ImplicitName(tokens, from, expression_end);
        }

        if (tokens[expression_end - 1].Is({"*"}) && as == tokens.size()) {
            // $extension.*: the elements are in another definition.
            info_.unparsed.push_back("elements of " + field.source_expression);
            return;
        }
        // Exposing an association: `_A`, `t._A as _B`, `_A[1: x = 'y'] as _C`.
        const auto filter = from + 1;
        const bool filtered = filter < expression_end && tokens[filter].Is({"["}) &&
                              BehindBrackets(tokens, filter) == expression_end;
        const auto step = ImplicitName(tokens, from, filtered ? filter : expression_end);
        const bool is_path = step.find_first_of(" ('[:") == std::string::npos;
        field.is_association = is_path && IsAssociation(step, field.name);

        if (redirected < tokens.size()) {
            field.is_association = true;
            if (!ParseRedirection(field.name, tokens, redirected)) {
                info_.unparsed.push_back(Text(tokens, 0, tokens.size()));
            }
        } else if (colon + 1 < tokens.size()) {
            const auto type = colon + 1;
            if (tokens[type].Is({"association", "composition"})) {
                field.is_association = true;
                if (!ParseAssociation(field.name, tokens, type)) {
                    info_.unparsed.push_back(Text(tokens, 0, tokens.size()));
                }
            } else if (!tokens[type].Is({"localized"})) {
                auto end = type + 1;
                while (end < tokens.size() && !tokens[end].Is({"not", "external", "default"})) ++end;
                field.type = Text(tokens, type, end);
                field.is_association = false;
                if (field.name == field.source_expression) field.source_expression.clear();
            }
        }
        if (field.is_association) field.source_expression.clear();
        info_.fields.push_back(std::move(field));
    }

    // `@EndUserText.label: 'text'`, in front of or behind the element.
    static bool IsLabel(const Tokens& tokens, std::size_t from, std::size_t to) {
        const auto name = from + (from + 1 < to && tokens[from + 1].Is({"<"}) ? 2 : 1);
        return to - name == 3 && tokens[name].Is({"EndUserText.label"}) &&
               tokens[to - 1].literal;
    }

    // The name of an element without `as`: the last step of the path
    // `_Text[1: Language = 'E'].Name`. Any other expression stands for itself.
    [[nodiscard]] std::string ImplicitName(const Tokens& tokens, std::size_t from,
                                           std::size_t to) const {
        bool is_path = from < to;
        for (auto i = from; i < to;) {
            if (tokens[i].Is({"[", "("}) && i > from) {
                i = BehindBrackets(tokens, i);
                is_path = is_path && i < to;
            } else {
                is_path = is_path && (tokens[i].IsWord() ||
                                      (i > from && tokens[i].text.front() == '.'));
                // Two words in a row are no path.
                is_path = is_path && (i + 1 >= to || tokens[i + 1].Is({"[", "("}));
                ++i;
            }
        }
        if (!is_path) return Text(tokens, from, to);
        const auto step = tokens[to - 1].text;
        const auto dot = step.rfind('.');
        return std::string(dot == std::string_view::npos ? step : step.substr(dot + 1));
    }

    // True for a path that ends at an association: one that this definition
    // declares, or a name with `_` that keeps the `_`. A column can start with
    // it too (`__wf_priority as Priority`), and an association of another
    // definition without it cannot be told from a field: both stay fields.
    [[nodiscard]] bool IsAssociation(const std::string& step, const std::string& name) const {
        return !step.empty() && !name.empty() &&
               ((step.front() == '_' && name.front() == '_') ||
                std::any_of(info_.associations.begin(), info_.associations.end(),
                            [&](const auto& a) { return IEquals(a.alias, step); }));
    }

    std::string_view source_;
    Tokens all_;
    CdsViewInfo& info_;
};

} // anonymous namespace

CdsViewInfo ParseCdsSource(const std::string& ddl_source) {
    CdsViewInfo info;
    const auto source = StripComments(ddl_source);
    CdsParser(source, info).Parse();
    return info;
}

Result<CdsViewInfo, Error> GetCdsStructure(IAdtSession& session, const std::string& cds_name) {
    auto url = "/sap/bc/adt/ddic/ddl/sources/" + UrlEncode(cds_name) + "/source/main";

    HttpHeaders headers;
    headers["Accept"] = "text/plain";

    auto response = session.Get(url, headers);
    if (response.IsErr()) {
        return Result<CdsViewInfo, Error>::Err(std::move(response).Error());
    }

    const auto& http = response.Value();
    if (http.status_code == 404) {
        return Result<CdsViewInfo, Error>::Err(
            Error::NotFound("GetCdsStructure", cds_name, "CDS view not found", http.body));
    }
    if (http.status_code != 200) {
        return Result<CdsViewInfo, Error>::Err(
            Error::FromHttpStatus("GetCdsStructure", cds_name, http.status_code, http.body));
    }

    auto info = ParseCdsSource(http.body);
    if (!info.is_definition) {
        return Result<CdsViewInfo, Error>::Err(Error{
            "GetCdsStructure", cds_name, http.status_code,
            "The source holds no CDS definition: the elements are unknown", std::nullopt});
    }
    return Result<CdsViewInfo, Error>::Ok(std::move(info));
}

} // namespace erpl_adt

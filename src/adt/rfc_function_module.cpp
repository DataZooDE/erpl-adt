#include <erpl_adt/adt/rfc_function_module.hpp>

#include "node_structure.hpp"
#include <erpl_adt/adt/source.hpp>

#include <algorithm>
#include <cctype>
#include <regex>
#include <sstream>

namespace erpl_adt {

namespace {

std::string Trim(std::string_view s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string_view::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return std::string(s.substr(start, end - start + 1));
}

std::string ToLowerCopy(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string ToUpperCopy(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

// Matches: [VALUE(]NAME[)] (LIKE|TYPE) TYPE_REF — the ABAP parameter
// declaration shape ADT's function-module source reader returns (pass-by-
// value params wrap the name in VALUE(...); pass-by-reference params don't).
const std::regex& ParamRegex() {
    static const std::regex re(
        R"(^(?:VALUE\()?([A-Za-z_][A-Za-z0-9_]*)\)?\s+(?:LIKE|TYPE)\s+([A-Za-z_][A-Za-z0-9_\-]*))",
        std::regex::icase);
    return re;
}

// Matches a `default '...'` or `default value` clause anywhere in the
// (already trimmed, terminator-stripped) declaration line — e.g.
// `value(cache_results) type flag_x default 'X'`
// (test/testdata/abap/rfc_bapi_user_get_detail_source.abap:4). Only the
// quoted-literal form is captured; `default space`/other keyword defaults
// are left unset rather than guessed at.
const std::regex& DefaultValueRegex() {
    static const std::regex re(R"(\bdefault\s+'([^']*)')", std::regex::icase);
    return re;
}

} // namespace

RfcSignature ParseRfcSignature(std::string_view source) {
    RfcSignature sig;
    std::istringstream stream{std::string(source)};
    std::string line;
    bool in_function = false;
    std::string current_kind;

    while (std::getline(stream, line)) {
        std::string trimmed = Trim(line);
        if (trimmed.empty()) continue;
        std::string lower = ToLowerCopy(trimmed);

        if (!in_function) {
            if (lower.rfind("function ", 0) == 0 || lower == "function") {
                in_function = true;
            }
            continue;
        }

        if (lower == "importing" || lower == "exporting" || lower == "tables" ||
            lower == "changing") {
            current_kind = lower;
            continue;
        }
        // RAISING/EXCEPTIONS aren't DDIC references — stop attributing
        // declarations to a parameter kind, but keep scanning for the
        // terminating "." (which may be on one of these lines).
        if (lower.rfind("raising", 0) == 0 || lower.rfind("exceptions", 0) == 0) {
            current_kind.clear();
        }

        bool terminates = trimmed.back() == '.';
        std::string decl = terminates ? trimmed.substr(0, trimmed.size() - 1) : trimmed;

        if (!current_kind.empty() && !decl.empty()) {
            std::smatch m;
            if (std::regex_search(decl, m, ParamRegex())) {
                RfcParameter p;
                p.name = ToUpperCopy(m[1].str());
                p.kind = current_kind;
                std::string type_ref = m[2].str();
                auto dash = type_ref.find('-');
                std::string type_name = dash == std::string::npos ? type_ref : type_ref.substr(0, dash);
                p.type_name = ToUpperCopy(type_name);
                p.is_optional = ToLowerCopy(decl).find("optional") != std::string::npos;
                std::smatch dm;
                if (std::regex_search(decl, dm, DefaultValueRegex())) {
                    p.default_value = dm[1].str();
                }
                sig.parameters.push_back(std::move(p));
            }
        }

        if (terminates) break;
    }

    return sig;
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
    return Result<RfcSignature, Error>::Ok(ParseRfcSignature(source.Value()));
}

} // namespace erpl_adt

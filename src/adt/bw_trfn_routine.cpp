#include <erpl_adt/adt/bw_flow_tables.hpp>
#include <erpl_adt/adt/bw_lineage.hpp>
#include <erpl_adt/adt/source.hpp>
#include <erpl_adt/core/url.hpp>

#include "adt_utils.hpp"

#include <algorithm>
#include <cctype>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

// The ABAP code behind the routines of a transformation, so that the logic can
// be re-implemented outside BW.
namespace erpl_adt {

namespace {

// The first two words of a line, lower case, without the closing period.
std::pair<std::string, std::string> Words(const std::string& line) {
    std::istringstream in(adt_utils::Lower(line));
    std::string first, second;
    in >> first >> second;
    for (auto* word : {&first, &second}) {
        const auto period = word->find('.');
        if (period != std::string::npos) word->erase(period);
    }
    return {first, second};
}

// METHOD x. ... ENDMETHOD. or FORM x ... ENDFORM.
std::optional<std::string> Body(const std::string& source, const std::string& method) {
    const auto wanted = adt_utils::Lower(method);
    std::istringstream in(source);
    std::string line, body, closing;
    while (std::getline(in, line)) {
        const auto words = Words(line);
        if (closing.empty()) {
            if (words.second != wanted) continue;
            if (words.first == "method") closing = "endmethod";
            if (words.first == "form") closing = "endform";
            if (closing.empty()) continue;
        }
        body += line + "\n";
        if (words.first == closing) return body;
    }
    return std::nullopt;
}

// Reads each source once, and remembers what could not be read.
class Sources {
public:
    explicit Sources(IAdtSession& session) : session_(session) {}

    const Result<std::string, Error>& Read(const std::string& uri) {
        auto it = read_.find(uri);
        if (it == read_.end()) {
            it = read_.emplace(uri, ReadSource(session_, uri)).first;
        }
        return it->second;
    }

private:
    IAdtSession& session_;
    std::map<std::string, Result<std::string, Error>> read_;
};

void ReadRoutine(Sources& sources, const std::string& program, BwTrfnRoutine& routine,
                 std::vector<std::string>& warnings) {
    const auto who = routine.kind + " routine" +
                     (routine.field.empty() ? std::string() : " of " + routine.field);
    std::string uri;
    if (!routine.class_name.empty()) {
        uri = "/sap/bc/adt/oo/classes/" + UrlEncode(adt_utils::Lower(routine.class_name)) + "/source/main";
    } else if (!program.empty()) {
        uri = "/sap/bc/adt/programs/programs/" + UrlEncode(adt_utils::Lower(program)) + "/source/main";
    } else {
        warnings.push_back(who + ": the transformation names no class or program; no source");
        return;
    }

    const auto& main = sources.Read(uri);
    if (main.IsErr()) {
        warnings.push_back(who + ": source of " +
                           (routine.class_name.empty() ? program : routine.class_name) +
                           " not read: " + main.Error().message);
        return;
    }
    routine.source_uri = uri;
    if (auto body = Body(main.Value(), routine.method)) {
        routine.source = std::move(*body);
        routine.extracted = true;
        return;
    }

    // Code of local classes is in an include of the class.
    std::string kept = main.Value();
    if (!routine.class_name.empty()) {
        const auto include = uri.substr(0, uri.rfind("/source/main")) + "/includes/implementations";
        const auto& local = sources.Read(include);
        if (local.IsOk()) {
            if (auto body = Body(local.Value(), routine.method)) {
                routine.source = std::move(*body);
                routine.source_uri = include;
                routine.extracted = true;
                return;
            }
            kept += "\n" + local.Value();
        }
    }
    routine.source = std::move(kept);
    warnings.push_back(who + ": " + routine.method +
                       " not found by name; the whole source is kept");
}

}  // namespace

std::string BwRoutineLanguage(const std::string& source) {
    if (source.empty()) return "";
    // The addition belongs to the METHOD statement, which may span lines; a
    // comment ('*' in the first column, '"' anywhere) may say anything.
    std::istringstream in(adt_utils::Lower(source));
    std::string line, words;
    while (std::getline(in, line)) {
        if (!line.empty() && line.front() == '*') continue;
        std::istringstream text(line.substr(0, line.find('"')));
        for (std::string word; text >> word;) words += word + " ";
    }
    return words.find("by database procedure") != std::string::npos ? "sqlscript" : "abap";
}

void BwReadTrfnRoutineSources(IAdtSession& session, BwTransformationDetail& detail) {
    Sources sources(session);
    for (auto& routine : detail.routines) {
        if (!routine.source.empty()) continue;  // held by the document itself
        if (routine.extracted) continue;        // read, and there is none
        // The tables hold the code of a routine or nothing does: the generated
        // program is the whole transformation, not this routine.
        if (detail.media_type == kBwTrfnTablesMediaType) continue;
        ReadRoutine(sources, detail.abap_program, routine, detail.warnings);
        if (routine.extracted) routine.language = BwRoutineLanguage(routine.source);
    }
}

}  // namespace erpl_adt

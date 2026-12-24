#include <catch2/catch_test_macros.hpp>

#include <tinyxml2.h>

#include <erpl_adt/adt/bw_hcpr.hpp>
#include <erpl_adt/adt/bw_iobj.hpp>
#include <erpl_adt/adt/bw_json.hpp>
#include <erpl_adt/adt/bw_lineage.hpp>
#include <erpl_adt/adt/bw_query.hpp>
#include <erpl_adt/adt/bw_rsds.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <fstream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

// The coverage ratchet of docs/bw-rich-metadata-concept.md §8: every element and
// attribute of the BW documents is listed in a *_coverage.tsv with what the
// reader makes of it. A `member` row must be in the JSON the reader gives, a
// `raw` row must still be kept somewhere; `lost` is what is not read yet. A row
// may never go back: kMinMember only ever grows.

using namespace erpl_adt;
using namespace erpl_adt::testing;
using nlohmann::json;

namespace {

// The number of `member` rows each file had when a slice last raised it.
const std::map<std::string, std::size_t> kMinMember = {
    {"adso", 92},
    {"adso_st", 99},
    {"dtpa", 766},
    {"hcpr", 651},
    {"iobj_characteristic", 933},
    {"iobj_keyfigure", 62},
    {"iobj_st_cha", 265},
    {"iobj_st_kyf", 274},
    {"iobj_st_tim", 265},
    {"iobj_st_uni", 265},
    {"iobj_timecharacteristic", 932},
    {"iobj_unit", 82},
    {"iobj_xxlinfoobject", 31},
    {"query_ckf", 658},
    {"query_filter", 698},
    {"query_query", 1660},
    {"query_rkf", 764},
    {"query_structure", 720},
    {"query_variable", 737},
    {"rsds", 255},
    {"trfn", 585},
};

// The number of `lost` rows each file had: a slice lowers it, nothing raises it.
// Without it a `raw` row could turn `lost` unnoticed.
const std::map<std::string, std::size_t> kMaxLost = {
    {"adso", 50},
    {"adso_st", 75},
    {"dtpa", 0},
    {"hcpr", 1},
    {"iobj_characteristic", 4},
    {"iobj_keyfigure", 35},
    {"iobj_st_cha", 46},
    {"iobj_st_kyf", 37},
    {"iobj_st_tim", 46},
    {"iobj_st_uni", 46},
    {"iobj_timecharacteristic", 4},
    {"iobj_unit", 0},
    {"iobj_xxlinfoobject", 0},
    {"query_ckf", 0},
    {"query_filter", 0},
    {"query_query", 0},
    {"query_rkf", 0},
    {"query_structure", 0},
    {"query_variable", 0},
    {"rsds", 1},
    {"trfn", 1},
};

std::string SchemaDir() {
    const std::string this_file = __FILE__;
    return this_file.substr(0, this_file.find_last_of("/\\")) + "/../testdata/bw/schema/";
}

std::string Load(const std::string& file) {
    std::ifstream in(SchemaDir() + file, std::ios::binary);
    REQUIRE(in.good());
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

struct Row {
    std::string path;    // in the XML
    std::string status;  // member, raw, lost
    std::string json_path;
};

std::vector<Row> LoadRows(const std::string& stem) {
    std::istringstream in(Load(stem + "_coverage.tsv"));
    std::vector<Row> rows;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> columns;
        std::size_t start = 0;
        for (auto tab = line.find('\t'); tab != std::string::npos; tab = line.find('\t', start)) {
            columns.push_back(line.substr(start, tab - start));
            start = tab + 1;
        }
        columns.push_back(line.substr(start));
        REQUIRE(columns.size() == 4);
        rows.push_back({columns[0], columns[2], columns[3]});
    }
    return rows;
}

// The value at `path` (".a.b[2].c"), or nullptr. Keys of the raw maps may hold
// dots themselves, so every key that fits the start of the path is tried.
const json* Find(const json& node, const std::string& path, std::size_t at = 0) {
    if (at == path.size()) return node.is_null() ? nullptr : &node;
    if (path[at] == '[') {
        const auto close = path.find(']', at);
        const auto index = static_cast<std::size_t>(std::stoul(path.substr(at + 1, close - at - 1)));
        if (!node.is_array() || index >= node.size()) return nullptr;
        return Find(node[index], path, close + 1);
    }
    if (path[at] != '.' || !node.is_object()) return nullptr;
    for (const auto& item : node.items()) {
        const auto& key = item.key();
        if (path.compare(at + 1, key.size(), key) != 0) continue;
        const auto end = at + 1 + key.size();
        if (end != path.size() && path[end] != '.' && path[end] != '[') continue;
        if (const auto* found = Find(item.value(), path, end)) return found;
    }
    return nullptr;
}

bool Has(const json& node, const std::string& path) { return Find(node, path) != nullptr; }

template <typename Read>
auto FromMock(const std::string& xml, Read read) {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto result = read(mock);
    REQUIRE(result.IsOk());
    return std::move(result).Value();
}

json Read(const std::string& stem, const std::string& xml) {
    if (stem.rfind("iobj", 0) == 0) {
        auto d = ParseBwInfoObject(xml, "Z");
        REQUIRE(d.IsOk());
        return BwInfoObjectToJson(d.Value());
    }
    if (stem.rfind("adso", 0) == 0) {
        return BwAdsoDetailToJson(FromMock(
            xml, [](MockAdtSession& s) { return BwReadAdsoDetail(s, "Z"); }));
    }
    if (stem == "hcpr") {
        auto d = ParseBwCompositeProvider(xml, "Z");
        REQUIRE(d.IsOk());
        return BwHcprToJson(d.Value());
    }
    if (stem == "rsds") {
        auto d = ParseBwRsds(xml, "Z", "S");
        REQUIRE(d.IsOk());
        return BwRsdsToJson(d.Value());
    }
    if (stem == "trfn") {
        auto d = ParseBwTransformation(xml, "Z");
        REQUIRE(d.IsOk());
        return BwTransformationToJson(d.Value());
    }
    if (stem == "dtpa") {
        auto d = ParseBwDtp(xml, "Z");
        REQUIRE(d.IsOk());
        return BwDtpToJson(d.Value());
    }
    REQUIRE(stem.rfind("query_", 0) == 0);
    std::string type = stem.substr(6);
    for (auto& c : type) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return BwQueryComponentToJson(FromMock(
        xml, [&type](MockAdtSession& s) { return BwReadQueryComponent(s, type, "Z"); }));
}

// The generated documents say "true" wherever the schema names no number, so a
// number read from there is 0 and left out, and a name read from there can only
// be one value. The same document with another value shows those rows.
std::string Replaced(std::string text, const std::string& from, const std::string& to) {
    for (auto at = text.find(from); at != std::string::npos; at = text.find(from, at + to.size())) {
        text.replace(at, from.size(), to);
    }
    return text;
}

// Every value of one kind changed, in attributes and in text.
std::string Changed(const std::string& xml, const std::string& from, const std::string& to) {
    return Replaced(Replaced(xml, "\"" + from + "\"", "\"" + to + "\""), ">" + from + "<",
                    ">" + to + "<");
}

// The transformation document numbers its placeholders ("V0028"), in places
// that hold a number too.
std::string Numbered(const std::string& xml) {
    return std::regex_replace(xml, std::regex("\"V[0-9]+\""), "\"7\"");
}

std::vector<json> ReadVariants(const std::string& stem) {
    const auto xml = Load(stem + "_full.xml");
    return {Read(stem, xml), Read(stem, Changed(xml, "true", "7")),
            Read(stem, Changed(xml, "true", "false")), Read(stem, Changed(xml, "false", "true")),
            Read(stem, Numbered(xml))};
}

void CheckCoverage(const std::string& stem) {
    INFO("schema/" << stem << "_coverage.tsv");
    const auto documents = ReadVariants(stem);
    // The schema holds nothing the readers do not know.
    CHECK(documents.front().value("unknown_parts", json::array()) == json::array());
    std::size_t members = 0;
    std::size_t lost = 0;
    std::vector<std::string> missing;
    for (const auto& row : LoadRows(stem)) {
        if (row.status == "lost") {
            ++lost;
            continue;
        }
        REQUIRE((row.status == "member" || row.status == "raw"));
        if (row.status == "member") ++members;
        const auto kept = [&row](const json& document) { return Has(document, row.json_path); };
        if (std::none_of(documents.begin(), documents.end(), kept)) {
            missing.push_back(row.status + " " + row.path + " -> " + row.json_path);
        }
    }
    std::string report;
    for (const auto& line : missing) report += line + "\n";
    INFO(report);
    CHECK(missing.empty());
    REQUIRE(kMinMember.count(stem) == 1);
    CHECK(members >= kMinMember.at(stem));
    REQUIRE(kMaxLost.count(stem) == 1);
    CHECK(lost <= kMaxLost.at(stem));
}

// --- the XML side of a row ---------------------------------------------------

std::string_view Local(const char* name) {
    const std::string_view view(name);
    const auto colon = view.find(':');
    return colon == std::string_view::npos ? view : view.substr(colon + 1);
}

struct Segment {
    std::string name;
    std::string type;  // "name[Type]": only elements of that xsi:type, or of none
};

struct XmlPath {
    std::vector<Segment> elements;
    std::string attribute;  // empty: the path names an element
};

// "/root/element/localProperties[Type]/inlineType@name"
XmlPath ParsePath(std::string path) {
    XmlPath parsed;
    const auto at = path.rfind('@');
    if (at != std::string::npos && path.find(']', at) == std::string::npos) {
        parsed.attribute = path.substr(at + 1);
        path.erase(at);
    }
    std::istringstream in(path);
    std::string part;
    while (std::getline(in, part, '/')) {
        if (part.empty()) continue;
        const auto open = part.find('[');
        if (open == std::string::npos) {
            parsed.elements.push_back({part, ""});
        } else {
            parsed.elements.push_back(
                {part.substr(0, open), part.substr(open + 1, part.size() - open - 2)});
        }
    }
    return parsed;
}

bool Matches(const tinyxml2::XMLElement* element, const Segment& segment) {
    if (Local(element->Name()) != segment.name) return false;
    if (segment.type.empty()) return true;
    for (auto* a = element->FirstAttribute(); a != nullptr; a = a->Next()) {
        if (std::string_view(a->Name()) == "xsi:type") return Local(a->Value()) == segment.type;
    }
    return true;
}

void Collect(tinyxml2::XMLElement* element, const XmlPath& path, std::size_t depth,
             std::vector<tinyxml2::XMLElement*>& found) {
    if (!Matches(element, path.elements[depth])) return;
    if (depth + 1 == path.elements.size()) {
        found.push_back(element);
        return;
    }
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        Collect(child, path, depth + 1, found);
    }
}

// A generated document holds every variant side by side where a real one holds
// one, and a later one then hides an earlier. Leaves only what `path` names: of
// several <localProperties> the one of its type, and for a fallback not the
// primary that would win over it.
void Isolate(tinyxml2::XMLElement* element, const XmlPath& path, std::size_t depth) {
    if (depth + 1 >= path.elements.size()) return;
    const auto& next = path.elements[depth + 1];
    const bool fallback = next.name == "display" &&
                          path.elements[depth].name == "navigationAttribute";
    for (auto* child = element->FirstChildElement(); child != nullptr;) {
        auto* sibling = child->NextSiblingElement();
        const bool other_variant = next.name == "localProperties" && !next.type.empty() &&
                                   Local(child->Name()) == next.name && !Matches(child, next);
        if (other_variant || (fallback && Local(child->Name()) == "localProperties")) {
            element->DeleteChild(child);
        } else if (Matches(child, next)) {
            Isolate(child, path, depth + 1);
        }
        child = sibling;
    }
}

std::string Print(const tinyxml2::XMLDocument& document) {
    tinyxml2::XMLPrinter printer(nullptr, true);
    document.Print(&printer);
    return printer.CStr();
}

std::string Isolated(const std::string& xml, const XmlPath& path) {
    tinyxml2::XMLDocument document;
    REQUIRE(document.Parse(xml.c_str(), xml.size()) == tinyxml2::XML_SUCCESS);
    Isolate(document.RootElement(), path, 0);
    return Print(document);
}

// The document with only the node of `path` changed: another value, or gone.
// An empty string if the document holds no such node.
std::string Mutated(const std::string& xml, const XmlPath& path, const char* value) {
    tinyxml2::XMLDocument document;
    REQUIRE(document.Parse(xml.c_str(), xml.size()) == tinyxml2::XML_SUCCESS);
    std::vector<tinyxml2::XMLElement*> found;
    Collect(document.RootElement(), path, 0, found);
    bool changed = false;
    for (auto* element : found) {
        if (path.attribute.empty()) {
            if (value != nullptr) {
                element->SetText(value);
            } else {
                if (element == document.RootElement()) continue;
                element->Parent()->DeleteChild(element);
            }
            changed = true;
            continue;
        }
        for (auto* a = element->FirstAttribute(); a != nullptr; a = a->Next()) {
            // xsi:type names the class; a row "@type" is the attribute of that name.
            if (std::string_view(a->Name()).rfind("xsi:", 0) == 0) continue;
            if (Local(a->Name()) != path.attribute) continue;
            // xsi:type is XML, not the data's own `type`.
            if (std::string_view(a->Name()).rfind("xsi:", 0) == 0) continue;
            const std::string name = a->Name();
            if (value != nullptr) {
                element->SetAttribute(name.c_str(), value);
            } else {
                element->DeleteAttribute(name.c_str());
            }
            changed = true;
            break;
        }
    }
    return changed ? Print(document) : "";
}

// A member row holds only if the value at its JSON path follows the XML node.
void CheckSensitivity(const std::string& stem) {
    INFO("schema/" << stem << "_coverage.tsv");
    const auto xml = Load(stem + "_full.xml");
    std::string report;
    for (const auto& row : LoadRows(stem)) {
        if (row.status != "member") continue;
        const auto path = ParsePath(row.path);
        const auto isolated = Isolated(xml, path);
        const auto original = Read(stem, isolated);
        const auto* before = Find(original, row.json_path);
        bool follows = false;
        bool found = false;
        for (const char* value : {static_cast<const char*>(nullptr), "Zq9", "7", "true", "false"}) {
            const auto changed = Mutated(isolated, path, value);
            if (changed.empty()) continue;
            found = true;
            const auto document = Read(stem, changed);
            const auto* after = Find(document, row.json_path);
            if ((before == nullptr) != (after == nullptr) ||
                (before != nullptr && *before != *after)) {
                follows = true;
                break;
            }
        }
        if (!follows) {
            report += (found ? "unchanged " : "no such node ") + row.path + " -> " +
                      row.json_path + "\n";
        }
    }
    INFO(report);
    CHECK(report.empty());
}

// Every attribute and every element with a value of a document, as a row names
// it but without the [Type] of a variant.
void Walk(const tinyxml2::XMLElement* element, const std::string& parent, bool root,
          std::set<std::string>& nodes, std::set<std::string>& values) {
    const auto path = parent + "/" + std::string(Local(element->Name()));
    nodes.insert(path);
    for (auto* a = element->FirstAttribute(); a != nullptr; a = a->Next()) {
        const std::string_view name(a->Name());
        if (name.rfind("xmlns", 0) == 0 || name.rfind("xsi:", 0) == 0) continue;
        const auto attribute = path + "@" + std::string(Local(a->Name()));
        nodes.insert(attribute);
        values.insert(attribute);
    }
    if (!root && element->FirstChildElement() == nullptr && element->GetText() != nullptr) {
        values.insert(path);
    }
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        Walk(child, path, false, nodes, values);
    }
}

// The table lists the document: no value without a row, no row without a node.
void CheckPaths(const std::string& stem) {
    INFO("schema/" << stem << "_coverage.tsv");
    const auto xml = Load(stem + "_full.xml");
    tinyxml2::XMLDocument document;
    REQUIRE(document.Parse(xml.c_str(), xml.size()) == tinyxml2::XML_SUCCESS);
    std::set<std::string> nodes;
    std::set<std::string> values;
    Walk(document.RootElement(), "", true, nodes, values);
    std::set<std::string> rows;
    for (const auto& row : LoadRows(stem)) {
        rows.insert(std::regex_replace(row.path, std::regex(R"(\[[^\]]*\])"), ""));
    }
    std::string report;
    for (const auto& value : values) {
        if (rows.count(value) == 0) report += "no row for " + value + "\n";
    }
    for (const auto& row : rows) {
        if (nodes.count(row) == 0) report += "no node for " + row + "\n";
    }
    INFO(report);
    CHECK(report.empty());
}

}  // namespace

TEST_CASE("BW schema coverage: every path of the documents has a row", "[adt][bw][coverage]") {
    for (const auto& [stem, unused] : kMinMember) CheckPaths(stem);
}

TEST_CASE("BW schema coverage: InfoObject rows hold", "[adt][bw][coverage]") {
    for (const char* stem :
         {"iobj_characteristic", "iobj_keyfigure", "iobj_timecharacteristic", "iobj_unit",
          "iobj_xxlinfoobject", "iobj_st_cha", "iobj_st_kyf", "iobj_st_uni", "iobj_st_tim"}) {
        CheckCoverage(stem);
    }
}

TEST_CASE("BW schema coverage: ADSO and CompositeProvider rows hold", "[adt][bw][coverage]") {
    for (const char* stem : {"adso", "adso_st", "hcpr"}) CheckCoverage(stem);
}

TEST_CASE("BW schema coverage: query element rows hold", "[adt][bw][coverage]") {
    for (const char* stem : {"query_query", "query_ckf", "query_rkf", "query_variable",
                             "query_filter", "query_structure"}) {
        CheckCoverage(stem);
    }
}

TEST_CASE("BW schema coverage: DataSource, transformation and DTP rows hold",
          "[adt][bw][coverage]") {
    for (const char* stem : {"rsds", "trfn", "dtpa"}) CheckCoverage(stem);
}

TEST_CASE("BW schema coverage: a member row follows its XML node",
          "[adt][bw][coverage][sensitivity]") {
    for (const auto& [stem, unused] : kMinMember) CheckSensitivity(stem);
}

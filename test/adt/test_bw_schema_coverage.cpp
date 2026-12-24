#include <catch2/catch_test_macros.hpp>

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
    {"dtpa", 9},
    {"hcpr", 481},
    {"iobj_characteristic", 34},
    {"iobj_keyfigure", 31},
    {"iobj_st_cha", 32},
    {"iobj_st_kyf", 30},
    {"iobj_st_tim", 32},
    {"iobj_st_uni", 32},
    {"iobj_timecharacteristic", 34},
    {"iobj_unit", 23},
    {"iobj_xxlinfoobject", 11},
    {"query_ckf", 9},
    {"query_filter", 8},
    {"query_query", 25},
    {"query_rkf", 5},
    {"query_structure", 14},
    {"query_variable", 8},
    {"rsds", 113},
    {"trfn", 434},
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

// Is there a value at `path` (".a.b[2].c")? Keys of the raw maps may hold dots
// themselves, so every key that fits the start of the path is tried.
bool Has(const json& node, const std::string& path, std::size_t at = 0) {
    if (at == path.size()) return !node.is_null();
    if (path[at] == '[') {
        const auto close = path.find(']', at);
        const auto index = static_cast<std::size_t>(std::stoul(path.substr(at + 1, close - at - 1)));
        return node.is_array() && index < node.size() && Has(node[index], path, close + 1);
    }
    if (path[at] != '.' || !node.is_object()) return false;
    for (const auto& item : node.items()) {
        const auto& key = item.key();
        if (path.compare(at + 1, key.size(), key) != 0) continue;
        const auto end = at + 1 + key.size();
        if (end != path.size() && path[end] != '.' && path[end] != '[') continue;
        if (Has(item.value(), path, end)) return true;
    }
    return false;
}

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
    std::vector<std::string> missing;
    for (const auto& row : LoadRows(stem)) {
        if (row.status == "lost") continue;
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
}

}  // namespace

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

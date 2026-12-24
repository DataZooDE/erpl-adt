#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_hcpr.hpp>
#include <erpl_adt/adt/bw_iobj.hpp>
#include <erpl_adt/adt/bw_json.hpp>
#include <erpl_adt/adt/bw_lineage.hpp>
#include <erpl_adt/adt/bw_query.hpp>
#include <erpl_adt/adt/bw_rsds.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

// What a newer release adds is kept and named: docs/bw-rich-metadata-concept.md §8.3.

using namespace erpl_adt;
using namespace erpl_adt::testing;
using nlohmann::json;

namespace {

// The parts no BW schema has, inside the root element of a document.
const char* const kInvented = R"( inventedFlag="7")";
const char* const kInventedChild = R"(<inventedPart mode="x">value</inventedPart>)";

std::string Document(const std::string& root, const std::string& attributes,
                     const std::string& body) {
    return "<" + root + attributes + ">" + body + "</" + root + ">";
}

template <typename Read>
auto FromMock(const std::string& xml, Read read) {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    auto result = read(mock);
    REQUIRE(result.IsOk());
    return std::move(result).Value();
}

void CheckFlagged(const BwUnknownParts& unknown, const std::map<std::string, std::string>& extra,
                  const json& j) {
    CHECK(unknown.count == 2);
    CHECK(unknown.paths == std::vector<std::string>{"inventedFlag", "inventedPart"});
    REQUIRE(extra.count("inventedFlag") == 1);
    CHECK(extra.at("inventedFlag") == "7");
    CHECK(extra.at("inventedPart") == "value");
    CHECK(extra.at("inventedPart@mode") == "x");
    REQUIRE(j.contains("schema_complete"));
    CHECK(j.at("schema_complete") == false);
    CHECK(j.at("unknown_parts") == json(unknown.paths));
    CHECK(j.at("extra").at("inventedFlag") == "7");
}

std::vector<std::string> Fixtures() {
    const std::string this_file = __FILE__;
    const auto dir = this_file.substr(0, this_file.find_last_of("/\\")) + "/../testdata/bw";
    std::vector<std::string> files;
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
        if (entry.path().extension() == ".xml") files.push_back(entry.path().string());
    }
    std::sort(files.begin(), files.end());
    return files;
}

std::string Slurp(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    REQUIRE(in.good());
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::string RootName(const std::string& xml) {
    auto at = xml.find('<');
    while (at != std::string::npos && (xml[at + 1] == '?' || xml[at + 1] == '!')) {
        at = xml.find('<', at + 1);
    }
    if (at == std::string::npos) return "";
    const auto end = xml.find_first_of(" \t\r\n/>", at + 1);
    auto name = xml.substr(at + 1, end - at - 1);
    const auto colon = name.find(':');
    return colon == std::string::npos ? name : name.substr(colon + 1);
}

}  // namespace

TEST_CASE("BW unknown parts: InfoObject", "[adt][bw][unknown]") {
    auto d = ParseBwInfoObject(
        Document("infoObject", kInvented,
                 "<infoObjectType>CHA</infoObjectType><dataType>CHAR</dataType>" +
                     std::string(kInventedChild)),
        "Z");
    REQUIRE(d.IsOk());
    CheckFlagged(d.Value().unknown_parts, d.Value().extra, BwInfoObjectToJson(d.Value()));
    CHECK(d.Value().warnings.empty());
}

TEST_CASE("BW unknown parts: ADSO", "[adt][bw][unknown]") {
    const auto d = FromMock(
        Document("dataStore", std::string(R"( name="Z")") + kInvented,
                 R"(<element name="F"/>)" + std::string(kInventedChild)),
        [](MockAdtSession& s) { return BwReadAdsoDetail(s, "Z"); });
    CheckFlagged(d.unknown_parts, d.extra, BwAdsoDetailToJson(d));
}

TEST_CASE("BW unknown parts: CompositeProvider", "[adt][bw][unknown]") {
    auto d = ParseBwCompositeProvider(
        Document("compositeView", kInvented,
                 R"(<viewNode name="U"><element name="F"/></viewNode>)" +
                     std::string(kInventedChild)),
        "Z");
    REQUIRE(d.IsOk());
    CheckFlagged(d.Value().unknown_parts, d.Value().extra, BwHcprToJson(d.Value()));
}

TEST_CASE("BW unknown parts: query element", "[adt][bw][unknown]") {
    const auto d = FromMock(
        Document("queryResource", kInvented,
                 R"(<mainComponent technicalName="Z"/>)" + std::string(kInventedChild)),
        [](MockAdtSession& s) { return BwReadQueryComponent(s, "QUERY", "Z"); });
    CheckFlagged(d.unknown_parts, d.extra, BwQueryComponentToJson(d));
}

TEST_CASE("BW unknown parts: DataSource", "[adt][bw][unknown]") {
    auto d = ParseBwRsds(
        Document("dataSource", kInvented,
                 R"(<segment ID="0001"><field name="F"/></segment>)" +
                     std::string(kInventedChild)),
        "Z", "S");
    REQUIRE(d.IsOk());
    CheckFlagged(d.Value().unknown_parts, d.Value().extra, BwRsdsToJson(d.Value()));
}

TEST_CASE("BW unknown parts: transformation", "[adt][bw][unknown]") {
    auto d = ParseBwTransformation(
        Document("transformation", kInvented, kInventedChild), "Z");
    REQUIRE(d.IsOk());
    CheckFlagged(d.Value().unknown_parts, d.Value().extra, BwTransformationToJson(d.Value()));
}

TEST_CASE("BW unknown parts: DTP", "[adt][bw][unknown]") {
    auto d = ParseBwDtp(Document("dataTransferProcess", kInvented, kInventedChild), "Z");
    REQUIRE(d.IsOk());
    CheckFlagged(d.Value().unknown_parts, d.Value().extra, BwDtpToJson(d.Value()));
}

TEST_CASE("BW unknown parts: deep ones are named with their path", "[adt][bw][unknown]") {
    auto d = ParseBwCompositeProvider(
        Document("compositeView", "",
                 R"(<viewNode name="U"><element name="F" newThing="1">)"
                 R"(<inlineType name="CHAR"><newChild/></inlineType></element></viewNode>)"),
        "Z");
    REQUIRE(d.IsOk());
    CHECK(d.Value().unknown_parts.paths ==
          std::vector<std::string>{"viewNode.element@newThing",
                                   "viewNode.element.inlineType.newChild"});
}

TEST_CASE("BW unknown parts: the first 20 paths and the number of all", "[adt][bw][unknown]") {
    std::string attributes;
    for (int i = 0; i < 25; ++i) attributes += " invented" + std::to_string(i) + "=\"x\"";
    auto d = ParseBwInfoObject(Document("infoObject", attributes, ""), "Z");
    REQUIRE(d.IsOk());
    CHECK(d.Value().unknown_parts.paths.size() == 20);
    CHECK(d.Value().unknown_parts.count == 25);
    CHECK(BwInfoObjectToJson(d.Value()).at("unknown_parts_total") == 25);
}

TEST_CASE("BW unknown parts: a complete document is not flagged", "[adt][bw][unknown]") {
    auto d = ParseBwInfoObject(Document("infoObject", "", ""), "Z");
    REQUIRE(d.IsOk());
    const auto j = BwInfoObjectToJson(d.Value());
    CHECK_FALSE(j.contains("schema_complete"));
    CHECK_FALSE(j.contains("unknown_parts"));
}

// Every document captured from SAP or written from the specification is known.
TEST_CASE("BW unknown parts: none in the committed documents", "[adt][bw][unknown]") {
    int checked = 0;
    for (const auto& path : Fixtures()) {
        const auto xml = Slurp(path);
        const auto root = RootName(xml);
        INFO(path);
        json j;
        if (root == "infoObject") {
            j = BwInfoObjectToJson(ParseBwInfoObject(xml, "Z").Value());
        } else if (root == "dataStore") {
            j = BwAdsoDetailToJson(
                FromMock(xml, [](MockAdtSession& s) { return BwReadAdsoDetail(s, "Z"); }));
        } else if (root == "compositeView") {
            j = BwHcprToJson(ParseBwCompositeProvider(xml, "Z").Value());
        } else if (root == "queryResource") {
            j = BwQueryComponentToJson(FromMock(xml, [](MockAdtSession& s) {
                return BwReadQueryComponent(s, "QUERY", "Z");
            }));
        } else if (root == "dataSource") {
            j = BwRsdsToJson(ParseBwRsds(xml, "Z", "S").Value());
        } else if (root == "transformation") {
            j = BwTransformationToJson(ParseBwTransformation(xml, "Z").Value());
        } else if (root == "dataTransferProcess") {
            j = BwDtpToJson(ParseBwDtp(xml, "Z").Value());
        } else {
            continue;
        }
        ++checked;
        auto expected = json::array();
        // Made up, to stand for what a newer release adds.
        if (path.find("bw_object_trfn_complex.xml") != std::string::npos) {
            expected = {"newerFlag", "source.segment.element@newAttr"};
        }
        CHECK(j.value("unknown_parts", json::array()) == expected);
    }
    CHECK(checked > 20);
}

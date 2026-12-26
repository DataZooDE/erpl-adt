#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_hcpr.hpp>
#include <erpl_adt/adt/bw_iobj.hpp>
#include <erpl_adt/adt/bw_json.hpp>
#include <erpl_adt/adt/bw_lineage.hpp>
#include <erpl_adt/adt/bw_query.hpp>
#include <erpl_adt/adt/bw_rsds.hpp>
#include "../../src/adt/bw_element.hpp"
#include "../../test/mocks/mock_adt_session.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <set>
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

TEST_CASE("BW unknown parts: every repeat of an unknown part keeps its value",
          "[adt][bw][unknown]") {
    auto d = ParseBwInfoObject(
        Document("infoObject", "",
                 "<inventedPart>A</inventedPart><inventedPart>B</inventedPart>"),
        "Z");
    REQUIRE(d.IsOk());
    CHECK(d.Value().unknown_parts.paths == std::vector<std::string>{"inventedPart"});
    CHECK(d.Value().unknown_parts.count == 1);
    CHECK(d.Value().extra.at("inventedPart") == "A");
    CHECK(d.Value().extra.at("inventedPart[2]") == "B");
}

TEST_CASE("BW unknown parts: unknown attributes of repeated known parts keep their values",
          "[adt][bw][unknown]") {
    auto d = ParseBwCompositeProvider(
        Document("compositeView", "",
                 R"(<viewNode name="U"><element name="F" newThing="1"/>)"
                 R"(<element name="G" newThing="2"><inlineType name="CHAR">)"
                 R"(<newChild>a</newChild><newChild>b</newChild></inlineType></element>)"
                 R"(</viewNode>)"),
        "Z");
    REQUIRE(d.IsOk());
    CHECK(d.Value().unknown_parts.paths ==
          std::vector<std::string>{"viewNode.element@newThing",
                                   "viewNode.element.inlineType.newChild"});
    CHECK(d.Value().extra.at("viewNode.element@newThing") == "1");
    CHECK(d.Value().extra.at("viewNode.element[2]@newThing") == "2");
    CHECK(d.Value().extra.at("viewNode.element[2].inlineType.newChild") == "a");
    CHECK(d.Value().extra.at("viewNode.element[2].inlineType.newChild[2]") == "b");
}

TEST_CASE("BW unknown parts: a new xsi:type is reported, whatever the prefix",
          "[adt][bw][unknown]") {
    for (const std::string prefix : {"xsi", "s"}) {
        const auto step = [&prefix](const std::string& type) {
            const auto xml = Document(
                "transformation",
                " xmlns:" + prefix + R"(="http://www.w3.org/2001/XMLSchema-instance")",
                "<group><rule><step " + prefix + ":type=\"trfn:" + type +
                    "\"/></rule></group>");
            auto d = ParseBwTransformation(xml, "Z");
            REQUIRE(d.IsOk());
            return std::move(d).Value();
        };
        INFO("prefix " << prefix);
        CHECK(step("StepDirect").unknown_parts.paths == std::vector<std::string>{});
        const auto newer = step("StepInvented");
        CHECK(newer.unknown_parts.paths == std::vector<std::string>{"group.rule.step@type"});
        REQUIRE(newer.extra.count("group.rule.step@type") == 1);
        CHECK(newer.extra.at("group.rule.step@type") == "trfn:StepInvented");
    }
}

TEST_CASE("BW unknown parts: the older shapes the readers accept are known",
          "[adt][bw][unknown]") {
    auto d = ParseBwInfoObject(
        Document("InfoObject", R"( name="Z")",
                 "<compoundInfoObjects><infoObject name=\"A\"/></compoundInfoObjects>"
                 "<compounding><infoObject name=\"B\"/></compounding>"),
        "Z");
    REQUIRE(d.IsOk());
    CHECK(d.Value().compounding == std::vector<std::string>{"A", "B"});
    CHECK(d.Value().unknown_parts.paths == std::vector<std::string>{});
}

TEST_CASE("BW unknown parts: the name tables are sorted", "[adt][bw][unknown]") {
    using bw_element::BwDocument;
    for (const auto document :
         {BwDocument::InfoObject, BwDocument::Adso, BwDocument::CompositeProvider,
          BwDocument::Query, BwDocument::DataSource, BwDocument::Transformation,
          BwDocument::Dtp}) {
        const auto names = bw_element::KnownNamesOf(document);
        REQUIRE(names.begin != names.end);
        CHECK(std::is_sorted(names.begin, names.end));
    }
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
        } else if (root == "queryResource" || root == "query") {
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
            // Service answers, and documents only the generic object reader
            // takes. Anything else is a definition this sweep must know.
            // tableData: the data preview of a BW table, exception: a 404 of a route.
            const std::set<std::string> other = {
                "LOCK_HANDLE", "adso",     "dataFlow", "exception", "feed",      "infoprovider",
                "messages",    "objects",  "progress", "service",   "status",    "steps",
                "tableData",   "transport"};
            CHECK(other.count(root) == 1);
            continue;
        }
        ++checked;
        auto expected = json::array();
        // Made up, to stand for what a newer release adds.
        if (path.find("bw_object_trfn_complex.xml") != std::string::npos) {
            expected = {"newerFlag", "source.segment.element@newAttr"};
        }
        if (path.find("bw_object_dtp_complex.xml") != std::string::npos) {
            expected = {"newerFlag"};
        }
        CHECK(j.value("unknown_parts", json::array()) == expected);
    }
    CHECK(checked > 20);
}

#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_json.hpp>
#include <erpl_adt/adt/bw_lineage.hpp>

#include <string>

// The typed blocks of a DTP document (docs/bw-protocol-spec.md §21.5).

using namespace erpl_adt;
using nlohmann::json;

namespace {

BwDtpDetail Parse(const std::string& body) {
    auto result = ParseBwDtp(
        "<dtpa:dataTransferProcess xmlns:dtpa=\"http://www.sap.com/bw/modeling/"
        "DataTransferProcess.ecore\" xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" "
        "name=\"ZDTP\" type=\"STANDARD\">" + body + "</dtpa:dataTransferProcess>",
        "ZDTP");
    REQUIRE(result.IsOk());
    return std::move(result).Value();
}

std::string Lines(const BwDtpDetail& d) {
    std::string text;
    for (const auto& [label, value] : BwDtpLines(d)) text += label + ": " + value + "\n";
    return text;
}

}  // namespace

TEST_CASE("BwDtp: settings blocks are typed beside what was there", "[adt][bw][dtp]") {
    const auto d = Parse(
        "<requestSelection onlyGetDeltaOnce=\"true\"/>"
        "<execution processingMode=\"3\"><sapHANAExecution allowed=\"true\" selected=\"false\"/>"
        "</execution>"
        "<runtimeProperties levelOfDetail=\"2\"><batchManager parallelProcesses=\"6\"/>"
        "</runtimeProperties>");
    const auto j = BwDtpToJson(d);
    CHECK(j.at("request_selection").at("only_get_delta_once") == true);
    // The keys that were there before keep their text.
    CHECK(j.at("request_selection").at("onlyGetDeltaOnce") == "true");
    CHECK(j.at("execution").at("sap_hanaexecution") ==
          json({{"allowed", true}, {"selected", false}}));
    CHECK(j.at("runtime_properties").at("batch_manager").at("parallel_processes") == 6);
    CHECK(j.at("document_name") == "ZDTP");
    CHECK_FALSE(j.contains("unknown_parts"));
}

TEST_CASE("BwDtp: source and target variants are typed", "[adt][bw][dtp]") {
    const auto d = Parse(
        "<source name=\"ZSRC\" tlogo=\"RSDS\"/><target name=\"ZTGT\" tlogo=\"ADSO\"/>"
        "<overview><object xsi:type=\"dtpa:Source\" name=\"ZSRC\"><dataSource reqCloseHours=\"2\">"
        "<adapter xsi:type=\"rsds:ExtractorODP\" name=\"ODP\" realtime=\"true\"/>"
        "</dataSource></object></overview>");
    // The client model names source and target on the element itself.
    CHECK(d.source_name == "ZSRC");
    CHECK(d.source_type == "RSDS");
    CHECK(d.target_name == "ZTGT");
    CHECK(d.warnings.empty());
    const auto j = BwDtpToJson(d);
    CHECK(j.at("source").at("tlogo") == "RSDS");
    const auto& source = j.at("overview").at("object").at("data_source");
    CHECK(source.at("req_close_hours") == 2);
    CHECK(source.at("adapter").at("kind") == "ExtractorODP");
    CHECK(Lines(d).find("Source Adapter: ODP\n") != std::string::npos);
}

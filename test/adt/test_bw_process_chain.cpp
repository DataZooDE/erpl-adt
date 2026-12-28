#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_process_chain.hpp>
#include "../../test/mocks/table_session.hpp"

#include <algorithm>
#include <string>
#include <vector>

// The table layout of A4H, names made up.

using namespace erpl_adt;
using namespace erpl_adt::testing;

namespace {

using Row = TableSession::Row;

Row Process(const std::string& chain, const std::string& type, const std::string& variant,
            const std::string& starts_on, const std::string& green, const std::string& red = "",
            const std::string& number = "1") {
    Row row = {{"CHAIN_ID", chain}, {"OBJVERS", "A"}, {"TYPE", type}, {"VARIANTE", variant},
               {"LNR", number}};
    const auto event = [&](const char* which, const std::string& parameter) {
        if (parameter.empty()) return;
        row[std::string("EVENT_") + which] = "RSPROCESS";
        row[std::string("EVENTP_") + which] = parameter;
    };
    event("START", starts_on);
    event("GREEN", green);
    event("RED", red);
    return row;
}

Row Parameter(const std::string& type, const std::string& variant, const std::string& number,
              const std::string& name, const std::string& low) {
    return {{"TYPE", type}, {"VARIANTE", variant}, {"OBJVERS", "A"}, {"LNR", number},
            {"FNAM", name}, {"SIGN", "I"}, {"OPT", "EQ"}, {"LOW", low}};
}

// ZDAILY runs ZMD (loads nothing), ZSD and ZOTHER (loads something else).
void FillChains(TableSession& sap) {
    sap.tables["RSPCCHAIN"] = {
        Process("ZDAILY", "TRIGGER", "ZDAILY_START", "", "D1"),
        Process("ZDAILY", "CHAIN", "ZMD", "D1", "D2"),
        Process("ZDAILY", "CHAIN", "ZSD", "D2", "D3"),
        Process("ZDAILY", "CHAIN", "ZOTHER", "D3", ""),
        Process("ZMD", "TRIGGER", "ZMD_START", "", "M1"),
        Process("ZMD", "ABAP", "ZMD_ABAP", "M1", "M2"),
        Process("ZMD", "ATTRIBCHAN", "ZMD_ACT", "M2", ""),
        Process("ZSD", "TRIGGER", "ZSD_START", "", "S1"),
        Process("ZSD", "DTP_LOAD", "DTP_1", "S1", "S2", "S9"),
        Process("ZSD", "ADSOACT", "ZACT", "S2", ""),
        Process("ZSD", "ABAP", "ZMAIL", "S9", ""),
        Process("ZOTHER", "TRIGGER", "ZOTHER_START", "", "O1"),
        Process("ZOTHER", "DTP_LOAD", "DTP_9", "O1", ""),
    };
    sap.tables["RSPCCHAINT"] = {
        {{"LANGU", "D"}, {"CHAIN_ID", "ZSD"}, {"OBJVERS", "A"}, {"TXTLG", "Vertrieb"}},
        {{"LANGU", "E"}, {"CHAIN_ID", "ZSD"}, {"OBJVERS", "A"}, {"TXTLG", "Sales"}}};
    sap.tables["RSPCCHAINATTR"] = {
        {{"CHAIN_ID", "ZSD"}, {"OBJVERS", "A"}, {"OBJSTAT", "ACT"}, {"TSTPNM", "SOMEONE"},
         {"TIMESTMP", "20261225094619"}, {"CREATED", "20261225094618"}}};
    sap.tables["RSPCTRIGGER"] = {
        {{"VARIANTE", "ZDAILY_START"}, {"OBJVERS", "A"}, {"STARTDTTYP", "D"},
         {"SDLSTRTDT", "20261228"}, {"SDLSTRTTM", "063000"}, {"PERIODIC", "X"},
         {"PRDDAYS", "001"}, {"PRDHOURS", "00"}},
        {{"VARIANTE", "ZSD_START"}, {"OBJVERS", "A"}, {"META", "X"}, {"PRDDAYS", "000"}},
        {{"VARIANTE", "ZMD_START"}, {"OBJVERS", "A"}, {"EVENTID", "ZFILE_IN"}}};
    sap.tables["RSPCVARIANT"] = {
        Parameter("ATTRIBCHAN", "ZMD_ACT", "2", "INFOOBJECT", "ZMATERIAL"),
        Parameter("ATTRIBCHAN", "ZMD_ACT", "1", "INFOOBJECT", "ZPLANT"),
        Parameter("ABAP", "ZMD_ABAP", "1", "PROGRAM", "ZLOAD_MD"),
        Parameter("ADSOACT", "ZACT", "1", "DTA_ADSO", "ZSDP01")};
    sap.tables["RSBKDTP"] = {{{"DTP", "DTP_1"}, {"OBJVERS", "A"}, {"SRC", "ZSALES     ZFILE"},
                              {"SRCTLOGO", "RSDS"}, {"TGT", "ZSDP01"}, {"TGTTLOGO", "ADSO"}}};
}

std::string Names(const std::vector<BwProcessChain>& chains) {
    std::string names;
    for (const auto& c : chains) names += (names.empty() ? "" : " ") + c.name;
    return names;
}

BwProcessChain Chain(const std::vector<BwProcessChain>& chains, const std::string& name) {
    const auto it = std::find_if(chains.begin(), chains.end(),
                                 [&](const auto& c) { return c.name == name; });
    REQUIRE(it != chains.end());
    return *it;
}

}  // namespace

TEST_CASE("Process chains: those that run the DTPs, what starts them, and helpers",
          "[adt][bw][chain]") {
    TableSession sap;
    FillChains(sap);
    const auto result = BwReadProcessChains(sap, {"DTP_1", "DTP_NONE"});
    REQUIRE(result.IsOk());
    const auto& chains = result.Value();
    // ZOTHER loads another provider: ZDAILY names it, but it is not read.
    CHECK(Names(chains) == "ZDAILY ZMD ZSD");

    const auto sd = Chain(chains, "ZSD");
    CHECK(sd.description == "Sales");
    CHECK(sd.header.changed_by == "SOMEONE");
    CHECK(sd.header.changed_at == "2026-12-25T09:46:19Z");
    CHECK(sd.start_type == "by_chain_or_program");
    CHECK(sd.repeats_every.empty());
    CHECK(sd.settings.at("OBJSTAT") == "ACT");
    CHECK(sd.settings.count("PRDDAYS") == 0);  // a zero says nothing
    REQUIRE(sd.steps.size() == 4);
    CHECK(sd.steps[0].type == "TRIGGER");
    CHECK(sd.steps[0].position == 1);
    const auto& load = sd.steps[1];
    CHECK(load.position == 2);
    CHECK(load.load_source == "ZSALES");
    CHECK(load.load_source_type == "RSDS");
    CHECK(load.load_target == "ZSDP01");
    CHECK(load.objects.at(0).type == "DTPA");
    REQUIRE(load.after_success.size() == 1);
    CHECK(load.after_success[0].variant == "ZSD_START");
    CHECK(sd.steps[2].variant == "ZMAIL");
    CHECK(sd.steps[2].after_success.empty());
    CHECK(sd.steps[2].after_failure.at(0).variant == "DTP_1");
    CHECK(sd.steps[3].objects.at(0).type == "ADSO");
    CHECK(sd.steps[3].objects.at(0).name == "ZSDP01");

    const auto daily = Chain(chains, "ZDAILY");
    CHECK(daily.start_type == "scheduled");
    CHECK(daily.start_date == "2026-12-28");
    CHECK(daily.start_time == "06:30:00");
    CHECK(daily.repeats_every == "1 days");
    REQUIRE(daily.steps.size() == 4);
    CHECK(daily.steps[3].objects.at(0).name == "ZOTHER");

    const auto md = Chain(chains, "ZMD");
    CHECK(md.start_type == "event");
    CHECK(md.start_event == "ZFILE_IN");
    CHECK(md.steps[1].objects.at(0).name == "ZLOAD_MD");
    REQUIRE(md.steps[2].objects.size() == 2);
    CHECK(md.steps[2].objects[0].name == "ZPLANT");  // in the order of the variant
}

TEST_CASE("Process chains: a chain above another load is not a helper", "[adt][bw][chain]") {
    TableSession sap;
    FillChains(sap);
    // ZMD loads nothing itself, but runs a chain that does.
    sap.tables["RSPCCHAIN"].push_back(Process("ZMD", "CHAIN", "ZOTHER", "M2", ""));
    const auto result = BwReadProcessChains(sap, {"DTP_1"});
    REQUIRE(result.IsOk());
    CHECK(Names(result.Value()) == "ZDAILY ZSD");
}

TEST_CASE("Process chains: circles end", "[adt][bw][chain]") {
    TableSession sap;
    FillChains(sap);
    sap.tables["RSPCCHAIN"].push_back(Process("ZSD", "CHAIN", "ZDAILY", "S2", ""));  // chains
    sap.tables["RSPCCHAIN"].push_back(Process("ZSD", "AND", "ZA", "X1", "X2"));      // steps
    sap.tables["RSPCCHAIN"].push_back(Process("ZSD", "AND", "ZB", "X2", "X1"));
    const auto result = BwReadProcessChains(sap, {"DTP_1"});
    REQUIRE(result.IsOk());
    CHECK(Names(result.Value()) == "ZDAILY ZMD ZSD");
    CHECK(Chain(result.Value(), "ZSD").steps.size() == 7);
}

TEST_CASE("Process chains: a process after success or failure waits for both",
          "[adt][bw][chain]") {
    TableSession sap;
    FillChains(sap);
    auto row = Process("ZSD", "ABAP", "ZALWAYS", "S2", "S7");
    row["GREEN_EQ_RED"] = "X";
    sap.tables["RSPCCHAIN"].push_back(row);
    sap.tables["RSPCCHAIN"].push_back(Process("ZSD", "ABAP", "ZLAST", "S7", ""));
    const auto result = BwReadProcessChains(sap, {"DTP_1"});
    REQUIRE(result.IsOk());
    const auto last = Chain(result.Value(), "ZSD").steps.back();
    CHECK(last.variant == "ZLAST");
    CHECK(last.position == 4);
    CHECK(last.after_success.size() == 1);
    CHECK(last.after_failure.size() == 1);
}

TEST_CASE("Process chains: nothing asked, nothing found, nothing readable", "[adt][bw][chain]") {
    TableSession sap;
    FillChains(sap);
    CHECK(BwReadProcessChains(sap, {}).Value().empty());
    CHECK(sap.statements.empty());
    CHECK(BwReadProcessChains(sap, {"DTP_NONE"}).Value().empty());
    sap.refused = {{"RSPCVARIANT", 403}};
    const auto result = BwReadProcessChains(sap, {"DTP_1"});
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status == 403);
}

TEST_CASE("Process chains: many DTPs are asked for together", "[adt][bw][chain]") {
    TableSession sap;
    FillChains(sap);
    std::set<std::string> dtps = {"DTP_1"};
    for (int i = 100; i < 250; ++i) dtps.insert("DTP_" + std::to_string(i));
    const auto result = BwReadProcessChains(sap, dtps);
    REQUIRE(result.IsOk());
    CHECK(Names(result.Value()) == "ZDAILY ZMD ZSD");
    CHECK(sap.statements.size() < 20);
}

TEST_CASE("Process chains: a known chain is read whatever it runs", "[adt][bw][chain]") {
    TableSession sap;
    FillChains(sap);
    CHECK(Names(BwReadProcessChains(sap, {}, {"ZOTHER", "ZGONE"}).Value()) == "ZOTHER");
    CHECK(Names(BwReadProcessChains(sap, {"DTP_1"}, {"ZOTHER"}).Value()) ==
          "ZDAILY ZMD ZOTHER ZSD");
}

TEST_CASE("Process chains: the order of the rows in the database does not matter",
          "[adt][bw][chain]") {
    TableSession sap;
    FillChains(sap);
    // ZALL waits for two; two languages, none of them English.
    sap.tables["RSPCCHAIN"].push_back(Process("ZSD", "ABAP", "ZB", "S2", "S5"));
    sap.tables["RSPCCHAIN"].push_back(Process("ZSD", "ABAP", "ZA", "S2", "S5"));
    sap.tables["RSPCCHAIN"].push_back(Process("ZSD", "AND", "ZALL", "S5", ""));
    sap.tables["RSPCCHAINT"] = {
        {{"LANGU", "F"}, {"CHAIN_ID", "ZSD"}, {"OBJVERS", "A"}, {"TXTLG", "Ventes"}},
        {{"LANGU", "D"}, {"CHAIN_ID", "ZSD"}, {"OBJVERS", "A"}, {"TXTLG", "Vertrieb"}}};
    for (const bool reversed : {false, true}) {
        sap.reversed = reversed;
        const auto result = BwReadProcessChains(sap, {"DTP_1"});
        REQUIRE(result.IsOk());
        const auto sd = Chain(result.Value(), "ZSD");
        CHECK(sd.description == "Vertrieb");
        REQUIRE(sd.steps.back().after_success.size() == 2);
        CHECK(sd.steps.back().after_success[0].variant == "ZA");
        CHECK(sd.steps.back().after_success[1].variant == "ZB");
    }
}

TEST_CASE("Process chains: a variant with very many values is read to its end",
          "[adt][bw][chain]") {
    TableSession sap;
    FillChains(sap);
    for (int i = 2; i <= 2500; ++i) {
        sap.tables["RSPCVARIANT"].push_back(
            Parameter("ADSOACT", "ZACT", std::to_string(i), "DTA_ADSO", "Z" + std::to_string(i)));
    }
    const auto result = BwReadProcessChains(sap, {"DTP_1"});
    REQUIRE(result.IsOk());
    CHECK(Chain(result.Value(), "ZSD").steps[3].objects.size() == 2500);
}

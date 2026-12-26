#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_flow_tables.hpp>
#include <erpl_adt/adt/bw_lineage.hpp>
#include <erpl_adt/adt/data_preview.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <fstream>
#include <sstream>
#include <string>

using namespace erpl_adt;
using namespace erpl_adt::testing;

namespace {

std::string Fixture(const std::string& filename) {
    std::string this_file = __FILE__;
    const auto test_dir = this_file.substr(0, this_file.find_last_of("/\\"));
    const auto root = test_dir.substr(0, test_dir.find_last_of("/\\"));
    std::ifstream in(root + "/testdata/bw/" + filename, std::ios::binary);
    REQUIRE(in.good());
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// The rows of a data preview captured from A4H (the ZERPL demo flow).
BwTableRows Rows(const std::string& table) {
    auto preview = ParseDataPreview(Fixture("live_dp_" + table + "_ZERPL.xml"));
    REQUIRE(preview.IsOk());
    BwTableRows rows;
    const auto& p = preview.Value();
    for (const auto& values : p.rows) {
        std::map<std::string, std::string> row;
        for (std::size_t i = 0; i < p.columns.size(); ++i) {
            auto v = values[i];
            while (!v.empty() && v.back() == ' ') v.pop_back();
            row[p.columns[i].name] = v;
        }
        rows.push_back(std::move(row));
    }
    return rows;
}

BwTrfnTables ZerplTables() {
    BwTrfnTables t;
    t.rstran = Rows("RSTRAN");
    t.texts = Rows("RSTRANT");
    t.rules = Rows("RSTRANRULE");
    t.rule_texts = Rows("RSTRANRULET");
    t.fields = Rows("RSTRANFIELD");
    t.steps = Rows("RSTRANRULESTEP");
    t.constants = Rows("RSTRANSTEPCNST");
    t.routines = Rows("RSTRANSTEPROUT");
    return t;
}

Result<HttpResponse, Error> Http(int status, const std::string& body) {
    return Result<HttpResponse, Error>::Ok({status, {}, body});
}

}  // namespace

TEST_CASE("BW tables: the ZERPL transformation as A4H stores it", "[adt][bw][trfn][tables]") {
    auto result = BuildBwTransformationFromTables(ZerplTables(), "0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG");
    REQUIRE(result.IsOk());
    const auto& d = result.Value();
    CHECK(d.name == "0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG");
    CHECK(d.media_type == kBwTrfnTablesMediaType);
    CHECK(d.source_type == "RSDS");
    CHECK(d.source_name == "ZERPL_DS_SALES");
    CHECK(d.extra.at("source_system") == "ZERPL_FILE");
    CHECK(d.target_type == "ADSO");
    CHECK(d.target_name == "ZERPL_SAL");
    CHECK(d.abap_program == "GP04TFNXDAAVGWBNWRLQV8SDA3T");
    CHECK(d.header.changed_by == "DEVELOPER");
    CHECK(d.header.changed_at == "2026-12-24T14:55:44Z");
    CHECK(d.warnings.empty());

    // Fields by their position in the structures.
    REQUIRE(d.source_fields.size() == 6);
    CHECK(d.source_fields[0].name == "D_NW_SOLD");
    CHECK(d.source_fields[0].key);
    CHECK(d.source_fields[3].name == "RECORDMODE");
    CHECK(d.source_fields[5].name == "D_NW_NETV");
    REQUIRE(d.target_fields.size() == 6);
    CHECK(d.target_fields[0].name == "0D_NW_SOLD");
    CHECK(d.target_fields[0].element.info_object == "0D_NW_SOLD");
    CHECK(d.target_fields[5].name == "0D_NW_NETV");

    REQUIRE(d.rules.size() == 6);
    const auto& sold = d.rules[0];
    CHECK(sold.id == "1");
    CHECK(sold.group_id == "1");
    CHECK(sold.group_type == "standard");
    CHECK(sold.source_fields == std::vector<std::string>{"D_NW_SOLD"});
    CHECK(sold.target_fields == std::vector<std::string>{"0D_NW_SOLD"});
    CHECK(sold.rule_type == "StepDirect");
    CHECK(sold.step.kind == "direct");
    REQUIRE(sold.further_steps.size() == 1);  // the conversion exit of the customer number
    CHECK(sold.further_steps[0].kind == "conversion");
    CHECK(sold.further_steps[0].conversion_type == "conversion_exit");

    const auto& day = d.rules[2];
    CHECK(day.source_field == "CALDAY");
    CHECK(day.target_field == "0CALDAY");
    CHECK(day.rule_type == "StepTime");

    const auto& value = d.rules[4];
    CHECK(value.source_field == "D_NW_NETV");
    CHECK(value.target_field == "0D_NW_NETV");
    CHECK(value.extra.at("AGGR") == "MOV");

    const auto& mode = d.rules[5];
    CHECK(mode.group_type == "technical");
    CHECK(mode.target_field == "0RECORDMODE");
    REQUIRE(d.groups.size() == 2);
}

TEST_CASE("BW tables: the modified version is read when asked for", "[adt][bw][trfn][tables]") {
    auto result = BuildBwTransformationFromTables(ZerplTables(), "0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG", "m");
    REQUIRE(result.IsOk());
    CHECK(result.Value().rules.size() == 6);
    CHECK(result.Value().header.changed_at == "2026-12-24T14:55:41Z");
}

TEST_CASE("BW tables: no header row is NotFound", "[adt][bw][trfn][tables]") {
    BwTrfnTables empty;
    auto result = BuildBwTransformationFromTables(empty, "ZNONE");
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::NotFound);
}

TEST_CASE("BW tables: constants, formulas, routines and master data reads",
          "[adt][bw][trfn][tables]") {
    // The table layout of A4H, values made up.
    BwTrfnTables t;
    t.rstran = {{{"TRANID", "ZT"}, {"OBJVERS", "A"}, {"SOURCETYPE", "ADSO"}, {"SOURCENAME", "ZSRC"},
                 {"TARGETTYPE", "ADSO"}, {"TARGETNAME", "ZTGT"}, {"STARTROUTINE", "C_START"},
                 {"TRANPROG", "PROG"}}};
    const auto field = [](const char* rule, const char* type, const char* name, const char* pos) {
        return std::map<std::string, std::string>{{"OBJVERS", "A"}, {"SEGID", "0001"},
                                                  {"RULEID", rule}, {"STEPID", "0"},
                                                  {"PARAMTYPE", type}, {"FIELDNM", name},
                                                  {"RULEPOSIT", pos}};
    };
    t.fields = {field("1", "1", "ZPLANT", "0001"), field("2", "0", "MENGE", "0002"),
                field("2", "0", "LOEKZ", "0001"), field("2", "1", "ZQTY", "0002"),
                field("3", "0", "MATNR", "0003"), field("3", "1", "ZWEIGHT", "0003"),
                field("4", "0", "MATNR", "0003"), field("4", "1", "ZGROUP", "0004")};
    const auto rule = [](const char* id, const char* type) {
        return std::map<std::string, std::string>{{"OBJVERS", "A"}, {"RULEID", id},
                                                  {"GROUPID", "01"}, {"GROUPTYPE", "S"},
                                                  {"RULETYPE", type}};
    };
    t.rules = {rule("1", "CONSTANT"), rule("2", "FORMULA"), rule("3", "ROUTINE"), rule("4", "MASTER")};
    const auto step = [](const char* id, const char* type) {
        return std::map<std::string, std::string>{{"OBJVERS", "A"}, {"RULEID", id},
                                                  {"STEPID", "1"}, {"STEPTYPE", type}};
    };
    t.steps = {step("1", "CONSTANT"), step("2", "FORMULA"), step("3", "ROUTINE"), step("4", "MASTER")};
    t.constants = {{{"OBJVERS", "A"}, {"RULEID", "1"}, {"STEPID", "1"}, {"VALUE", "PN1CLNT100"}}};
    t.routines = {{{"OBJVERS", "A"}, {"RULEID", "2"}, {"STEPID", "1"}, {"CODEID", "C_FORM"}, {"KIND", "FORMULA"}},
                  {{"OBJVERS", "A"}, {"RULEID", "3"}, {"STEPID", "1"}, {"CODEID", "C_ROUT"}, {"KIND", "NORMAL"}}};
    t.master_reads = {{{"OBJVERS", "A"}, {"RULEID", "4"}, {"STEPID", "1"}, {"IOBJNM", "ZMATERIAL"}}};
    t.formulas = {{"C_FORM", "IF (LOEKZ <> '', 0, MENGE)"}};
    t.code = {{"C_ROUT", {"CLEAR &RS&.", "&RS& = 1."}}, {"C_START", {"DELETE SOURCE_PACKAGE WHERE x = 1."}}};

    auto result = BuildBwTransformationFromTables(t, "ZT");
    REQUIRE(result.IsOk());
    const auto& d = result.Value();
    REQUIRE(d.rules.size() == 4);
    CHECK(d.rules[0].rule_type == "StepConstant");
    CHECK(d.rules[0].constant == "PN1CLNT100");
    CHECK(d.rules[0].source_fields.empty());
    CHECK(d.rules[1].rule_type == "StepFormula");
    CHECK(d.rules[1].formula == "IF (LOEKZ <> '', 0, MENGE)");
    CHECK(d.rules[1].source_fields == std::vector<std::string>{"LOEKZ", "MENGE"});
    CHECK(d.rules[2].step.kind == "routine");
    CHECK(d.rules[3].step.kind == "read");
    CHECK(d.rules[3].step.lookup_object == "ZMATERIAL");
    CHECK(d.rules[3].step.lookup_type == "IOBJ");

    REQUIRE(d.routines.size() == 2);
    CHECK(d.routines[0].kind == "start");
    CHECK(d.routines[0].source == "DELETE SOURCE_PACKAGE WHERE x = 1.\n");
    CHECK(d.routines[0].extracted);
    CHECK(d.routines[1].kind == "field");
    CHECK(d.routines[1].field == "ZWEIGHT");
    CHECK(d.routines[1].rule_id == "3");
    CHECK(d.routines[1].source == "CLEAR &RS&.\n&RS& = 1.\n");
}

TEST_CASE("BW tables: the ZERPL DTP as A4H stores it", "[adt][bw][dtp][tables]") {
    BwDtpTables t;
    t.dtp = Rows("RSBKDTP");
    t.texts = Rows("RSBKDTPT");
    auto result = BuildBwDtpFromTables(t, "DTP_04TFNXDAAVGWBNWRLUQWMB4A1");
    REQUIRE(result.IsOk());
    const auto& d = result.Value();
    CHECK(d.media_type == kBwDtpTablesMediaType);
    CHECK(d.source_type == "RSDS");
    CHECK(d.source_name == "ZERPL_DS_SALES");
    CHECK(d.source_system == "ZERPL_FILE");
    CHECK(d.target_type == "ADSO");
    CHECK(d.target_name == "ZERPL_SAL");
    CHECK(d.type == "standard");
    CHECK(d.request_selection_mode == "delta");
    CHECK(d.extraction_settings.at("extraction_mode") == "delta");
    CHECK(d.error_handling.at("max_errors") == "100");
    CHECK(d.settings.at("UPDMODE") == "D");
    CHECK(d.header.changed_at == "2026-12-24T14:55:46Z");
    CHECK(d.extra.count("filter") == 1);  // the filter cannot be read from tables
}

TEST_CASE("BwReadTransformation: a missing BW route falls back to the tables",
          "[adt][bw][trfn][tables]") {
    MockAdtSession mock;
    mock.EnqueueGet(Http(404, Fixture("live_trfn_ZERPL_404.xml")));
    for (const char* table : {"RSTRAN", "RSTRANT", "RSTRANRULE", "RSTRANRULET", "RSTRANFIELD",
                              "RSTRANRULESTEP", "RSTRANSTEPCNST", "RSTRANSTEPROUT"}) {
        mock.EnqueuePost(Http(200, Fixture(std::string("live_dp_") + table + "_ZERPL.xml")));
    }
    mock.EnqueuePost(Http(200, Fixture("live_dp_RSTRANSTEPMASTER_ZERPL.xml")));
    mock.EnqueuePost(Http(200, Fixture("live_dp_RSTRANGROUPT_ZERPL.xml")));

    auto result = BwReadTransformation(mock, "0kc49aevdjsqdzreql9b8vexegog4zsg");
    REQUIRE(result.IsOk());
    CHECK(result.Value().rules.size() == 6);
    CHECK(result.Value().source_name == "ZERPL_DS_SALES");
    REQUIRE(mock.PostCallCount() == 10);
    CHECK(mock.PostCalls()[0].path.find("/sap/bc/adt/datapreview/freestyle") == 0);
    CHECK(mock.PostCalls()[0].body.find("FROM RSTRAN") != std::string::npos);
    CHECK(mock.PostCalls()[0].body.find("TRANID =\n'0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG'") !=
          std::string::npos);
}

TEST_CASE("BwReadTransformation: without the tables the 404 stays", "[adt][bw][trfn][tables]") {
    MockAdtSession mock;
    mock.EnqueueGet(Http(404, Fixture("live_trfn_ZERPL_404.xml")));
    mock.EnqueuePost(Http(403, "no authorization"));
    auto result = BwReadTransformation(mock, "ZT");
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status == 404);
    CHECK(result.Error().not_found == NotFoundKind::RouteMissing);
}

TEST_CASE("BwReadDtpDetail: a missing BW route falls back to the tables",
          "[adt][bw][dtp][tables]") {
    MockAdtSession mock;
    mock.EnqueueGet(Http(404, Fixture("live_dtpa_ZERPL_404.xml")));
    mock.EnqueuePost(Http(200, Fixture("live_dp_RSBKDTP_ZERPL.xml")));
    mock.EnqueuePost(Http(200, Fixture("live_dp_RSBKDTPT_ZERPL.xml")));
    auto result = BwReadDtpDetail(mock, "dtp_04tfnxdaavgwbnwrluqwmb4a1");
    REQUIRE(result.IsOk());
    CHECK(result.Value().target_name == "ZERPL_SAL");
    CHECK(result.Value().source_system == "ZERPL_FILE");
    CHECK(mock.PostCalls()[0].body.find("DTP =\n'DTP_04TFNXDAAVGWBNWRLUQWMB4A1'") !=
          std::string::npos);
}

TEST_CASE("BW tables: a formula is put together from its tokens", "[adt][bw][trfn][tables]") {
    // The tokens of a formula as RSFOBUEV001 holds them on A4H, out of order.
    const auto token = [](const char* line, const char* symbol) {
        return std::map<std::string, std::string>{{"LINE", line}, {"FSYM", symbol}};
    };
    BwTableRows tokens = {token("00002", "("),     token("00001", "IF"),   token("00003", "LOEKZ"),
                          token("00004", "<>"),    token("00005", "''"),   token("00006", ","),
                          token("00007", "0"),     token("00008", ","),    token("00009", "MENGE"),
                          token("00010", ")")};
    CHECK(BwFormulaFromTokens(tokens) == "IF (LOEKZ <> '', 0, MENGE)");
    CHECK(BwFormulaFromTokens({}).empty());
}

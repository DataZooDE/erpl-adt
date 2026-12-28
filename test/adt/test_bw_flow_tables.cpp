#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_flow_tables.hpp>
#include <erpl_adt/adt/bw_lineage.hpp>
#include <erpl_adt/adt/data_preview.hpp>
#include "../../test/mocks/mock_adt_session.hpp"
#include "../../test/mocks/table_session.hpp"

#include <algorithm>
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
    for (int i = 0; i < 2; ++i) mock.EnqueuePost(Http(404, ""));  // no data preview
    auto result = BwReadTransformation(mock, "ZT");
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status == 404);
    CHECK(result.Error().not_found == NotFoundKind::RouteMissing);
}

TEST_CASE("BwReadTransformation: tables that must not be read are the reason",
          "[adt][bw][trfn][tables]") {
    MockAdtSession mock;
    mock.EnqueueGet(Http(404, Fixture("live_trfn_ZERPL_404.xml")));
    mock.EnqueuePost(Http(403, "no authorization"));
    auto result = BwReadTransformation(mock, "ZT");
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status == 403);
}

TEST_CASE("BwReadTransformation: one SAP says does not exist is not a refused one",
          "[adt][bw][trfn][tables]") {
    MockAdtSession mock;
    mock.EnqueueGet(Http(404, R"(<exc:exception xmlns:exc="http://www.sap.com/abapxml/types/communicationframework"><properties><entry key="T100KEY-ID">RSO</entry></properties></exc:exception>)"));
    mock.EnqueuePost(Http(403, "no authorization"));
    const auto result = BwReadTransformation(mock, "ZT");
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status == 404);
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

// ---------------------------------------------------------------------------
// Read over the data preview, from tables with the layout of A4H and values made up.
// ---------------------------------------------------------------------------
namespace {

TableSession::Row Rule(const std::string& id, const std::string& type) {
    return {{"TRANID", "ZT"}, {"OBJVERS", "A"}, {"RULEID", id}, {"GROUPID", "01"},
            {"GROUPTYPE", "S"}, {"RULETYPE", type}};
}

TableSession::Row Step(const std::string& rule, const std::string& type) {
    return {{"TRANID", "ZT"}, {"OBJVERS", "A"}, {"RULEID", rule}, {"STEPID", "1"},
            {"STEPTYPE", type}};
}

TableSession::Row Field(const std::string& rule, const std::string& side, const std::string& name) {
    return {{"TRANID", "ZT"}, {"OBJVERS", "A"}, {"RULEID", rule}, {"STEPID", "0"},
            {"PARAMTYPE", side}, {"FIELDNM", name}, {"RULEPOSIT", rule}};
}

TableSession::Row With(TableSession::Row row, const TableSession::Row& more) {
    for (const auto& [k, v] : more) row[k] = v;
    return row;
}

// One rule of the type `steptype`.
void Fill(TableSession& sap, const std::string& steptype, const TableSession::Row& header = {}) {
    for (const char* table : {"RSTRANT", "RSTRANRULET", "RSTRANSTEPCNST", "RSTRANSTEPROUT",
                              "RSTRANSTEPMASTER", "RSTRANGROUPT", "RSAABAP", "RSFOBUEV001",
                              "RSTRANSTEPSCRIPT"}) {
        sap.tables[table] = {};
    }
    sap.tables["RSTRAN"] = {With({{"TRANID", "ZT"}, {"OBJVERS", "A"}, {"SOURCETYPE", "ADSO"},
                                  {"SOURCENAME", "ZSRC"}, {"TARGETTYPE", "ADSO"},
                                  {"TARGETNAME", "ZTGT"}}, header)};
    sap.tables["RSTRANRULE"] = {Rule("1", steptype)};
    sap.tables["RSTRANRULESTEP"] = {Step("1", steptype)};
    sap.tables["RSTRANFIELD"] = {Field("1", "0", "S1"), Field("1", "1", "T1")};
}

BwTransformationDetail Read(TableSession& sap) {
    auto result = BwReadTransformationFromTables(sap, "ZT");
    REQUIRE(result.IsOk());
    return std::move(result).Value();
}

}  // namespace

TEST_CASE("BW tables: routines written in SQLScript are read", "[adt][bw][trfn][tables]") {
    TableSession sap;
    Fill(sap, "ROUTINE", {{"STARTROUTINE", "C_START"}, {"ENDROUTINE", "C_END"}});
    sap.tables["RSAABAP"] = {{{"CODEID", "C_START"}, {"OBJVERS", "A"}, {"LINE_NO", "1"},
                              {"LINE", "  DELETE SOURCE_PACKAGE."}}};
    const auto script = [](const char* rule, const char* code, const char* text) {
        return TableSession::Row{{"TRANID", "ZT"}, {"OBJVERS", "A"}, {"RULEID", rule},
                                 {"STEPID", "1"}, {"CODEID", code}, {"SCRIPT", text}};
    };
    // The field routine has no row in RSTRANSTEPROUT.
    sap.tables["RSTRANSTEPSCRIPT"] = {
        script("1", "C_FIELD", "METHOD PROCEDURE BY DATABASE PROCEDURE.\r\nENDMETHOD."),
        script("9", "C_END", "METHOD PROCEDURE BY DATABASE PROCEDURE.\r\n  x = 'a' <> 'b';\r\nENDMETHOD.")};
    const auto d = Read(sap);
    CHECK(d.warnings.empty());
    REQUIRE(d.routines.size() == 3);
    CHECK(d.routines[0].kind == "start");
    CHECK(d.routines[0].language == "abap");
    CHECK(d.routines[0].source == "  DELETE SOURCE_PACKAGE.\n");
    CHECK(d.routines[1].kind == "end");
    CHECK(d.routines[1].language == "sqlscript");
    CHECK(d.routines[1].extracted);
    CHECK(d.routines[1].source ==
          "METHOD PROCEDURE BY DATABASE PROCEDURE.\n  x = 'a' <> 'b';\nENDMETHOD.\n");
    CHECK(d.routines[1].source_uri == "table:RSTRANSTEPSCRIPT?CODEID=C_END");
    CHECK(d.routines[2].kind == "field");
    CHECK(d.routines[2].field == "T1");
    CHECK(d.routines[2].language == "sqlscript");
}

TEST_CASE("BW tables: code that is nowhere is said to be missing", "[adt][bw][trfn][tables]") {
    TableSession sap;
    Fill(sap, "DIRECT", {{"ENDROUTINE", "C_END"}});
    auto d = Read(sap);
    REQUIRE(d.routines.size() == 1);
    CHECK_FALSE(d.routines[0].extracted);
    CHECK(d.routines[0].language.empty());
    REQUIRE(d.warnings.size() == 1);
    CHECK(d.warnings[0].find("C_END") != std::string::npos);

    sap.refused = {{"RSAABAP", 403}};
    d = Read(sap);
    REQUIRE(d.warnings.size() == 2);
    CHECK(d.warnings[0].find("RSAABAP not read for C_END") != std::string::npos);
}

TEST_CASE("BW tables: the code routines share is read", "[adt][bw][trfn][tables]") {
    TableSession sap;
    Fill(sap, "DIRECT", {{"GLBCODE", "C_G1"}, {"GLBCODE2", "C_G2"}});
    sap.tables["RSAABAP"] = {
        {{"CODEID", "C_G1"}, {"OBJVERS", "A"}, {"LINE_NO", "1"}, {"LINE", "DATA g TYPE i."}},
        {{"CODEID", "C_G2"}, {"OBJVERS", "A"}, {"LINE_NO", "1"}, {"LINE", "METHOD x."}}};
    const auto d = Read(sap);
    REQUIRE(d.routines.size() == 2);
    CHECK(d.routines[0].kind == "global");
    CHECK(d.routines[0].source == "DATA g TYPE i.\n");
    CHECK(d.routines[1].kind == "global");
    CHECK(d.routines[1].method != d.routines[0].method);
    CHECK(sap.Reads("RSTRANSTEPSCRIPT") == 0);  // all code found: not asked for
}

TEST_CASE("BW tables: a lookup in a DataStore names it", "[adt][bw][trfn][tables]") {
    TableSession sap;
    Fill(sap, "ADSO");
    sap.tables["RSTRANSTEPADSO"] = {{{"TRANID", "ZT"}, {"OBJVERS", "A"}, {"RULEID", "1"},
                                     {"STEPID", "1"}, {"ADSONM", "ZLOOK"}, {"BEHAVIOR", "C"},
                                     {"CONSTANT", "NONE"}}};
    auto d = Read(sap);
    CHECK(d.warnings.empty());
    CHECK(d.rules[0].step.kind == "read");
    CHECK(d.rules[0].step.lookup_type == "ADSO");
    CHECK(d.rules[0].step.lookup_object == "ZLOOK");
    CHECK(d.rules[0].step.error_handling == "C");
    CHECK(d.rules[0].step.attributes.at("CONSTANT") == "NONE");
    CHECK(sap.Reads("RSTRANSTEPODSO") == 0);

    Fill(sap, "ODSO");
    sap.tables["RSTRANSTEPODSO"] = {{{"TRANID", "ZT"}, {"OBJVERS", "A"}, {"RULEID", "1"},
                                     {"STEPID", "1"}, {"ODSOBJECT", "ZOLD"}}};
    d = Read(sap);
    CHECK(d.rules[0].step.lookup_type == "ODSO");
    CHECK(d.rules[0].step.lookup_object == "ZOLD");

    sap.refused = {{"RSTRANSTEPODSO", 403}};
    d = Read(sap);
    CHECK(d.warnings.size() == 2);  // the table, and the rule without its object
}

TEST_CASE("BW tables: currency and unit translations name their type", "[adt][bw][trfn][tables]") {
    TableSession sap;
    Fill(sap, "DIRECT");
    // The translation is the second step of the rule.
    sap.tables["RSTRANRULESTEP"].push_back(With(Step("1", "CURRENCY"), {{"STEPID", "2"}}));
    sap.tables["RSTRANSTEPUNIT"] = {{{"TRANID", "ZT"}, {"OBJVERS", "A"}, {"RULEID", "1"},
                                     {"STEPID", "2"}, {"CONV_TLOGO", "CTRT"},
                                     {"CONVERSION", "ZEUR"}}};
    const auto d = Read(sap);
    CHECK(d.warnings.empty());
    REQUIRE(d.rules[0].further_steps.size() == 1);
    CHECK(d.rules[0].further_steps[0].kind == "conversion");
    CHECK(d.rules[0].further_steps[0].conversion_tlogo == "CTRT");
    CHECK(d.rules[0].further_steps[0].conversion_type == "ZEUR");
}

TEST_CASE("BW tables: more rows than one preview gives are read in pages",
          "[adt][bw][trfn][tables]") {
    TableSession sap;
    Fill(sap, "DIRECT");
    auto& rules = sap.tables["RSTRANRULE"];
    auto& steps = sap.tables["RSTRANRULESTEP"];
    auto& fields = sap.tables["RSTRANFIELD"];
    rules.clear();
    steps.clear();
    fields.clear();
    for (int i = 1; i <= 900; ++i) {
        const auto id = std::to_string(i);
        rules.push_back(Rule(id, "DIRECT"));
        steps.push_back(Step(id, "DIRECT"));
        fields.push_back(Field(id, "0", "SA" + id));
        fields.push_back(Field(id, "0", "SB" + id));
        fields.push_back(Field(id, "1", "T" + id));
    }
    const auto d = Read(sap);
    CHECK(d.rules.size() == 900);
    CHECK(d.target_fields.size() == 900);
    for (const auto& rule : d.rules) {
        REQUIRE(rule.source_fields == std::vector<std::string>{"SA" + rule.id, "SB" + rule.id});
    }
    CHECK(sap.Reads("RSTRANFIELD") == 3);
}

TEST_CASE("BW tables: long code is read to its end", "[adt][bw][trfn][tables]") {
    TableSession sap;
    Fill(sap, "DIRECT", {{"STARTROUTINE", "C_START"}});
    for (int i = 1; i <= 1000; ++i) {
        sap.tables["RSAABAP"].push_back({{"CODEID", "C_START"}, {"OBJVERS", "A"},
                                         {"LINE_NO", std::to_string(i)},
                                         {"LINE", "line " + std::to_string(i)}});
    }
    const auto d = Read(sap);
    const auto& source = d.routines.at(0).source;
    CHECK(std::count(source.begin(), source.end(), '\n') == 1000);
    CHECK(source.find("line 1000\n") != std::string::npos);
}

TEST_CASE("BW tables: what would be cut is an error, not a part", "[adt][bw][trfn][tables]") {
    TableSession sap;
    Fill(sap, "DIRECT");
    // More rows for one field of one rule than a page has.
    for (int i = 0; i < 1200; ++i) sap.tables["RSTRANFIELD"].push_back(Field("1", "0", "S1"));
    const auto result = BwReadTransformationFromTables(sap, "ZT");
    REQUIRE(result.IsErr());
    CHECK(result.Error().message.find("RSTRANFIELD") != std::string::npos);
}

TEST_CASE("BW tables: a rule with very many fields is read to its end",
          "[adt][bw][trfn][tables]") {
    TableSession sap;
    Fill(sap, "ROUTINE");
    for (int i = 100; i < 1400; ++i) {
        sap.tables["RSTRANFIELD"].push_back(Field("1", "0", "S" + std::to_string(i)));
    }
    // A version that was not asked for takes no room.
    sap.tables["RSTRANFIELD"].push_back(With(Field("1", "0", "SOLD"), {{"OBJVERS", "M"}}));
    const auto d = Read(sap);
    CHECK(d.source_fields.size() == 1301);
}

TEST_CASE("BW tables: a failure is an error, a refusal of a detail a gap",
          "[adt][bw][trfn][tables]") {
    TableSession sap;
    Fill(sap, "ADSO", {{"STARTROUTINE", "C_START"}});
    for (const char* table : {"RSTRANSTEPADSO", "RSTRANT", "RSAABAP", "RSTRANSTEPSCRIPT"}) {
        INFO(table);
        sap.tables[table];
        sap.refused = {{table, 500}};
        CHECK(BwReadTransformationFromTables(sap, "ZT").IsErr());
        sap.refused = {{table, 403}};
        const auto d = Read(sap);
        CHECK(d.unread.size() == 1);
    }
    sap.refused.clear();
    CHECK(Read(sap).unread.empty());
}

TEST_CASE("BW tables: a field routine whose code is nowhere is still a routine",
          "[adt][bw][trfn][tables]") {
    TableSession sap;
    Fill(sap, "ROUTINE");
    sap.refused = {{"RSTRANSTEPSCRIPT", 403}};
    const auto d = Read(sap);
    REQUIRE(d.routines.size() == 1);
    CHECK(d.routines[0].kind == "field");
    CHECK(d.routines[0].field == "T1");
    CHECK(d.routines[0].rule_id == "1");
    CHECK(d.routines[0].source.empty());
    CHECK_FALSE(d.routines[0].extracted);
}

TEST_CASE("BW tables: missing code is not taken from the generated program",
          "[adt][bw][trfn][tables]") {
    TableSession sap;
    Fill(sap, "DIRECT", {{"STARTROUTINE", "C_START"}, {"TRANPROG", "0123"}});
    auto d = Read(sap);
    REQUIRE(d.abap_program == "GP0123");
    BwReadTrfnRoutineSources(sap, d);
    CHECK(sap.GetCallCount() == 0);
    CHECK(d.routines.at(0).source.empty());
}

TEST_CASE("BW tables: the text of a group is the English one", "[adt][bw][trfn][tables]") {
    TableSession sap;
    Fill(sap, "DIRECT");
    for (const char* text : {"E", "S"}) {
        sap.tables["RSTRANGROUPT"].push_back({{"TRANID", "ZT"}, {"OBJVERS", "A"}, {"GROUPID", "01"},
                                              {"LANGU", text}, {"TXT", std::string("in ") + text}});
    }
    for (const bool reversed : {false, true}) {
        sap.reversed = reversed;
        CHECK(Read(sap).rules.at(0).group_description == "in E");
    }
}

TEST_CASE("BW tables: exactly one page, and a key too large among others",
          "[adt][bw][trfn][tables]") {
    TableSession sap;
    for (const std::size_t total : {std::size_t{1000}, std::size_t{1001}}) {
        Fill(sap, "DIRECT");
        auto& fields = sap.tables["RSTRANFIELD"];
        const auto base = fields.size();
        const auto field = [&](int rule, std::size_t n) {
            return TableSession::Row{{"TRANID", "ZT"}, {"OBJVERS", "A"},
                                     {"RULEID", std::to_string(rule)}, {"STEPID", "0"},
                                     {"PARAMTYPE", "0"}, {"FIELDNM", "F" + std::to_string(10000 + n)}};
        };
        for (std::size_t n = base; n < total; ++n) fields.push_back(field(1, n));
        CHECK(Read(sap).rules.at(0).source_fields.size() == total - 1);  // one is a target
        for (std::size_t n = 0; n < 1500; ++n) fields.push_back(field(2, 5000 + n));
        for (std::size_t n = 0; n < 7; ++n) fields.push_back(field(3, 8000 + n));
        CHECK(Read(sap).source_fields.size() == total - 1 + 1500 + 7);
    }
}

TEST_CASE("BW tables: a formula keeps the order of its tokens over the data preview",
          "[adt][bw][trfn][tables]") {
    TableSession sap;
    Fill(sap, "FORMULA");
    sap.tables["RSTRANSTEPROUT"] = {{{"TRANID", "ZT"}, {"OBJVERS", "A"}, {"RULEID", "1"},
                                     {"STEPID", "1"}, {"KIND", "FORMULA"}, {"CODEID", "F1"}}};
    int line = 0;
    for (const char* symbol : {"A", "+", "B"}) {
        sap.tables["RSFOBUEV001"].push_back({{"FORMID", "F1"}, {"OBJVERS", "A"},
                                             {"LINE", "  " + std::to_string(++line)},
                                             {"FSYM", symbol}});
    }
    sap.reversed = true;
    CHECK(Read(sap).rules[0].formula == "A + B");
}

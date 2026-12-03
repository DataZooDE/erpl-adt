#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/abapgit_xml.hpp>
#include <erpl_adt/adt/activation.hpp>
#include <erpl_adt/adt/function_group.hpp>
#include <erpl_adt/workflow/abapgit_fugr.hpp>

#include "../../src/workflow/abapgit_types.hpp"
#include "../../test/mocks/mock_adt_session.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>

using namespace erpl_adt;
using namespace erpl_adt::testing;

namespace {

namespace fs = std::filesystem;

fs::path TestRoot() {
    std::string this_file = __FILE__;
    auto test_dir = this_file.substr(0, this_file.find_last_of("/\\"));
    return fs::path(test_dir.substr(0, test_dir.find_last_of("/\\")));
}

std::string ReadBytes(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    REQUIRE(in.good());
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

FugrDefinition ParseFile(const fs::path& path) {
    auto xml = ParseAbapGitXml(ReadBytes(path));
    REQUIRE(xml.IsOk());
    auto def = ParseFugrValues(xml.Value().values_xml);
    REQUIRE(def.IsOk());
    return def.Value();
}

const fs::path kAbapGitTests = TestRoot() / "testdata" / "abapgit" / "FUGR_with_parameters" / "src";
const fs::path kErplDemo =
    TestRoot() / "integration_py" / "fixtures" / "abapgit" / "erpl_fixture" / "src";

class FakeEngine final : public IEngineRunner {
public:
    std::vector<std::vector<EngineOp>> runs;
    Result<std::vector<EngineOpResult>, Error> Run(const std::vector<EngineOp>& ops) override {
        runs.push_back(ops);
        std::vector<EngineOpResult> ok(ops.size());
        for (auto& r : ok) {
            r.rc = 0;
        }
        return Result<std::vector<EngineOpResult>, Error>::Ok(ok);
    }
};

}  // namespace

TEST_CASE("FUGR: abapGit-tests function group XML is parsed", "[workflow][abapgit_fugr]") {
    auto def = ParseFile(kAbapGitTests / "zagtest_function_group.fugr.xml");
    CHECK(def.areat == "test");
    CHECK(def.includes ==
          std::vector<std::string>{"LZAGTEST_FUNCTION_GROUPTOP", "SAPLZAGTEST_FUNCTION_GROUP"});
    REQUIRE(def.functions.size() == 1);
    const auto& fm = def.functions[0];
    CHECK(fm.name == "ZAGTEST_FUNCTION_MODULE");
    CHECK(fm.short_text == "test");
    REQUIRE(fm.importing.size() == 1);
    CHECK(fm.importing[0].reference);
    CHECK(fm.importing[0].typ == "C");
    REQUIRE(fm.tables.size() == 1);
    CHECK(fm.tables[0].typ == "STRING_TABLE");
    CHECK(fm.item_xml.rfind("<item><FUNCNAME>ZAGTEST_FUNCTION_MODULE</FUNCNAME>", 0) == 0);
}

TEST_CASE("FUGR: abapGit-tests function module becomes ADT signature source",
          "[workflow][abapgit_fugr]") {
    auto def = ParseFile(kAbapGitTests / "zagtest_function_group.fugr.xml");
    auto source = ReadBytes(kAbapGitTests / "zagtest_function_group.fugr.zagtest_function_module.abap");

    auto sig = BuildFmSignatureSource(def.functions[0], source);
    REQUIRE(sig.IsOk());
    // 12 header lines (FUNCTION + 11 `*"` lines) replaced by 9 signature
    // lines + 3 padding lines; the body keeps its own empty first line.
    CHECK(sig.Value() ==
          "FUNCTION zagtest_function_module\n"
          "  IMPORTING\n"
          "    import_parameter TYPE c\n"
          "  EXPORTING\n"
          "    export_parameter TYPE c\n"
          "  CHANGING\n"
          "    changing_parameter TYPE c\n"
          "  TABLES\n"
          "    tables_parameter TYPE string_table.\n"
          "\n"
          "\n"
          "\n"
          "\n"
          "  WRITE: import_parameter, export_parameter, changing_parameter.\n"
          "\n"
          "ENDFUNCTION.\n");
}

TEST_CASE("FUGR: erpl demo read-order module (VALUE, STRUCTURE, EXCEPTIONS)",
          "[workflow][abapgit_fugr]") {
    auto def = ParseFile(kErplDemo / "zerpl_fx_fg.fugr.xml");
    CHECK(def.areat == "erpl demo: order access");
    REQUIRE(def.functions.size() == 2);
    const auto& fm = def.functions[0];
    REQUIRE(fm.name == "Z_ERPL_FX_READ_ORDER");

    CHECK(BuildFmSignatureLines(fm) == std::vector<std::string>{
                                           "FUNCTION z_erpl_fx_read_order",
                                           "  IMPORTING",
                                           "    VALUE(iv_so_id) TYPE snwd_so_id",
                                           "  EXPORTING",
                                           "    VALUE(es_order) TYPE snwd_so",
                                           "  TABLES",
                                           "    et_items LIKE snwd_so_i",
                                           "  EXCEPTIONS",
                                           "    not_found.",
                                       });

    auto source = ReadBytes(kErplDemo / "zerpl_fx_fg.fugr.z_erpl_fx_read_order.abap");
    auto sig = BuildFmSignatureSource(fm, source);
    REQUIRE(sig.IsOk());
    // 12 header lines vs. 9 signature lines: 3 padding lines, then the
    // body's own empty first line.
    CHECK(sig.Value().find("    not_found.\n\n\n\n\n  SELECT SINGLE * FROM snwd_so") !=
          std::string::npos);
    CHECK(sig.Value().size() > 0);
    CHECK(sig.Value().substr(sig.Value().size() - 13) == "ENDFUNCTION.\n");
}

TEST_CASE("FUGR: erpl demo read-partner module (REFERENCE, DEFAULT, OPTIONAL, LIKE, RAISING)",
          "[workflow][abapgit_fugr]") {
    auto def = ParseFile(kErplDemo / "zerpl_fx_fg.fugr.xml");
    const auto& fm = def.functions[1];
    REQUIRE(fm.name == "Z_ERPL_FX_READ_PARTNER");
    CHECK(fm.class_based_exceptions);
    CHECK(BuildFmSignatureLines(fm) ==
          std::vector<std::string>{
              "FUNCTION z_erpl_fx_read_partner",
              "  IMPORTING",
              "    VALUE(iv_bp_id) TYPE snwd_partner_id",
              "    iv_with_contacts TYPE abap_bool DEFAULT ABAP_FALSE",
              "    iv_langu LIKE sy-langu OPTIONAL",
              "  EXPORTING",
              "    VALUE(es_partner) TYPE snwd_bpa",
              "  CHANGING",
              "    ct_log TYPE string_table OPTIONAL",
              "  RAISING",
              "    cx_sy_itab_line_not_found.",
          });
    auto source = ReadBytes(kErplDemo / "zerpl_fx_fg.fugr.z_erpl_fx_read_partner.abap");
    auto sig = BuildFmSignatureSource(fm, source);
    REQUIRE(sig.IsOk());
    // 14 header lines vs. 11 signature lines; the body starts right after.
    CHECK(sig.Value().find("    cx_sy_itab_line_not_found.\n\n\n\n  \" Reads one business") !=
          std::string::npos);
}

TEST_CASE("FUGR: rare parameter forms follow SAP's signature builder", "[workflow][abapgit_fugr]") {
    FmInterface fm;
    fm.name = "Z_RARE";
    FmParameter untyped;
    untyped.name = "IV_ANY";
    untyped.reference = true;
    fm.importing.push_back(untyped);
    FmParameter ref;
    ref.name = "IO_OBJ";
    ref.typ = "CL_ABAP_TYPEDESCR";
    ref.ref_class = true;
    fm.importing.push_back(ref);
    FmParameter old_ref;
    old_ref.name = "IO_OLD";
    old_ref.typ = "REF TO OBJECT";
    fm.importing.push_back(old_ref);
    FmParameter long_like;
    long_like.name = "IV_LONG";
    long_like.typ = "ZSOME_VERY_LONG_STRUCTURE-COMPONENT";
    long_like.types = "O";
    fm.exporting.push_back(long_like);
    FmParameter tab;
    tab.name = "T_ANY";
    tab.optional = true;
    fm.tables.push_back(tab);
    FmException ex;
    ex.name = "CX_RESUME";
    ex.resumable = true;
    fm.exceptions.push_back(ex);
    fm.class_based_exceptions = true;

    CHECK(BuildFmSignatureLines(fm) ==
          std::vector<std::string>{
              "FUNCTION z_rare",
              "  IMPORTING",
              "    iv_any TYPE ANY ##ADT_PARAMETER_UNTYPED",
              "    VALUE(io_obj) TYPE REF TO cl_abap_typedescr",
              "    VALUE(io_old) TYPE REF TO object",
              "  EXPORTING",
              "    VALUE(iv_long) LIKE zsome_very_long_structure-component",
              "  TABLES",
              "    t_any TYPE STANDARD TABLE OPTIONAL ##ADT_PARAMETER_UNTYPED",
              "  RAISING",
              "    RESUMABLE(cx_resume).",
          });
}

TEST_CASE("FUGR: function module without interface", "[workflow][abapgit_fugr]") {
    FmInterface fm;
    fm.name = "Z_EMPTY";
    auto sig = BuildFmSignatureSource(fm,
                                      "FUNCTION z_empty.\n"
                                      "*\"--------\n"
                                      "*\"*\"Local Interface:\n"
                                      "*\"--------\n"
                                      "  WRITE 'x'.\n"
                                      "ENDFUNCTION.\n");
    REQUIRE(sig.IsOk());
    CHECK(sig.Value() == "FUNCTION z_empty.\n\n\n\n  WRITE 'x'.\nENDFUNCTION.\n");
}

TEST_CASE("FUGR: source without FUNCTION statement is rejected", "[workflow][abapgit_fugr]") {
    FmInterface fm;
    fm.name = "Z_BROKEN";
    CHECK(BuildFmSignatureSource(fm, "WRITE 'x'.\n").IsErr());
}

TEST_CASE("FUGR: sub-object file name parts", "[workflow][abapgit_fugr]") {
    CHECK(FugrPartName("LZERPL_FX_FGTOP") == "lzerpl_fx_fgtop");
    CHECK(FugrPartName("/ACME/SAPLFG") == "#acme#saplfg");
}

TEST_CASE("FUGR handler: engine data becomes abapGit files", "[workflow][abapgit_fugr]") {
    auto handlers = DefaultTypeHandlers();
    REQUIRE(handlers.count("FUGR") == 1);
    const auto& handler = *handlers.at("FUGR");
    AbapGitObjectKey key{"FUGR", "ZERPL_FX_FG"};

    auto ops = handler.ReadOps(key, "E");
    REQUIRE(ops.size() == 1);
    CHECK(ops[0].call == "fugr_get( name = 'ZERPL_FX_FG' language = 'E' ).");

    EngineOpResult r;
    r.rc = 0;
    r.exists = true;
    r.changed_by = "DEVELOPER";
    r.data["XML"] =
        "<?xml version=\"1.0\" encoding=\"utf-16\"?><asx:abap xmlns:asx=\"http://www.sap.com/abapxml\" "
        "version=\"1.0\"><asx:values><AREAT>demo</AREAT></asx:values></asx:abap>";
    r.data["FM:Z_ERPL_FX_READ_ORDER"] = "FUNCTION z_erpl_fx_read_order.\nENDFUNCTION.\n";
    r.data["SRC:LZERPL_FX_FGTOP"] = "FUNCTION-POOL ZERPL_FX_FG.\n";
    r.data["DIR:LZERPL_FX_FGTOP"] =
        "<asx:abap xmlns:asx=\"http://www.sap.com/abapxml\" version=\"1.0\"><asx:values>"
        "<PROGDIR><NAME>LZERPL_FX_FGTOP</NAME></PROGDIR></asx:values></asx:abap>";

    MockAdtSession session;
    FakeEngine engine;
    TypeContext ctx{session, engine, "$TMP", "", "E"};
    auto state = handler.BuildState(key, {r}, ctx);
    REQUIRE(state.IsOk());
    const auto& files = state.Value().files;
    REQUIRE(files.size() == 4);
    CHECK(files.at("zerpl_fx_fg.fugr.z_erpl_fx_read_order.abap") ==
          "FUNCTION z_erpl_fx_read_order.\nENDFUNCTION.\n");
    CHECK(files.at("zerpl_fx_fg.fugr.lzerpl_fx_fgtop.abap") == "FUNCTION-POOL ZERPL_FX_FG.\n");
    CHECK(files.at("zerpl_fx_fg.fugr.xml").find("serializer=\"LCL_OBJECT_FUGR\"") != std::string::npos);
    const auto& incl = files.at("zerpl_fx_fg.fugr.lzerpl_fx_fgtop.xml");
    CHECK(incl.find("<abapGit version=\"v1.0.0\">") != std::string::npos);
    CHECK(incl.find("<NAME>LZERPL_FX_FGTOP</NAME>") != std::string::npos);
}

TEST_CASE("FUGR handler: last changer per include, not the main program's",
          "[workflow][abapgit_fugr][drift]") {
    auto handlers = DefaultTypeHandlers();
    const auto& handler = *handlers.at("FUGR");
    AbapGitObjectKey key{"FUGR", "ZERPL_FX_FG"};
    EngineOpResult r;
    r.rc = 0;
    r.exists = true;
    r.changed_by = "DEVELOPER";  // SAPLZERPL_FX_FG: untouched by an SE37 edit
    r.data["XML"] =
        "<?xml version=\"1.0\" encoding=\"utf-16\"?><asx:abap xmlns:asx=\"http://www.sap.com/abapxml\" "
        "version=\"1.0\"><asx:values><AREAT>demo</AREAT></asx:values></asx:abap>";
    r.data["FM:Z_ERPL_FX_READ_ORDER"] = "FUNCTION z_erpl_fx_read_order.\nENDFUNCTION.\n";
    r.data["FM:Z_ERPL_FX_READ_PARTNER"] = "FUNCTION z_erpl_fx_read_partner.\nENDFUNCTION.\n";
    r.data["SRC:LZERPL_FX_FGTOP"] = "FUNCTION-POOL ZERPL_FX_FG.\n";
    r.values["CHANGED"] = {"MAIN DEVELOPER", "FM:Z_ERPL_FX_READ_ORDER COLLEAGUE",
                           "FM:Z_ERPL_FX_READ_PARTNER DEVELOPER", "SRC:LZERPL_FX_FGTOP ?"};
    MockAdtSession session;
    FakeEngine engine;
    TypeContext ctx{session, engine, "$TMP", "", "E"};
    auto state = handler.BuildState(key, {r}, ctx);
    REQUIRE(state.IsOk());
    const auto& by = state.Value().part_changed_by;
    CHECK(by.at("zerpl_fx_fg.fugr.z_erpl_fx_read_order.abap") == "COLLEAGUE");
    CHECK(by.at("zerpl_fx_fg.fugr.z_erpl_fx_read_partner.abap") == "DEVELOPER");
    CHECK(by.at("zerpl_fx_fg.fugr.lzerpl_fx_fgtop.abap").empty());
    CHECK(by.at("zerpl_fx_fg.fugr.lzerpl_fx_fgtop.xml").empty());
    // Interfaces live in the main XML: changed by different users -> unknown.
    CHECK(by.at("zerpl_fx_fg.fugr.xml#FUNCTIONS").empty());
    CHECK(by.at("zerpl_fx_fg.fugr.xml#INCLUDES") == "DEVELOPER");
    CHECK(by.at("zerpl_fx_fg.fugr.xml").empty());  // AREAT: no changer recorded
}

TEST_CASE("FUGR handler: an unsupported update kind is refused before anything is written",
          "[workflow][abapgit_fugr]") {
    auto handlers = DefaultTypeHandlers();
    const auto& handler = *handlers.at("FUGR");
    AbapGitObjectKey key{"FUGR", "ZERPL_FX_FG"};
    AbapGitXml xml;
    xml.serializer = "LCL_OBJECT_FUGR";
    xml.serializer_version = "v1.0.0";
    xml.values_xml =
        "<AREAT>demo</AREAT><FUNCTIONS><item><FUNCNAME>Z_UPD</FUNCNAME>"
        "<UPDATE_TASK>2</UPDATE_TASK></item></FUNCTIONS>";
    ObjectFileSet desired{{"zerpl_fx_fg.fugr.xml", RenderAbapGitXml(xml)},
                          {"zerpl_fx_fg.fugr.z_upd.abap", "FUNCTION z_upd.\nENDFUNCTION.\n"}};
    MockAdtSession session;
    FakeEngine engine;
    TypeContext ctx{session, engine, "$TMP", "", "E"};
    auto plan = handler.Plan(key, desired, ObjectState{}, ctx);
    REQUIRE(plan.IsErr());
    CHECK(plan.Error().message.find("update") != std::string::npos);
    CHECK(session.PostCallCount() == 0);
    CHECK(session.PutCallCount() == 0);
}

TEST_CASE("FUGR handler: update modules (start immediately) are planned, not refused",
          "[workflow][abapgit_fugr]") {
    auto handlers = DefaultTypeHandlers();
    const auto& handler = *handlers.at("FUGR");
    AbapGitObjectKey key{"FUGR", "ZERPL_FX_FG"};
    AbapGitXml xml;
    xml.serializer = "LCL_OBJECT_FUGR";
    xml.serializer_version = "v1.0.0";
    xml.values_xml =
        "<AREAT>demo</AREAT><FUNCTIONS><item><FUNCNAME>Z_UPD</FUNCNAME>"
        "<UPDATE_TASK>1</UPDATE_TASK></item></FUNCTIONS>";
    ObjectFileSet desired{{"zerpl_fx_fg.fugr.xml", RenderAbapGitXml(xml)},
                          {"zerpl_fx_fg.fugr.z_upd.abap", "FUNCTION z_upd.\nENDFUNCTION.\n"}};
    MockAdtSession session;
    FakeEngine engine;
    TypeContext ctx{session, engine, "$TMP", "", "E"};
    auto plan = handler.Plan(key, desired, ObjectState{}, ctx);
    REQUIRE(plan.IsOk());
    CHECK(session.PostCallCount() == 0);
    CHECK(session.PutCallCount() == 0);
}

TEST_CASE("FUGR handler: RFC modules are planned, not refused", "[workflow][abapgit_fugr]") {
    auto handlers = DefaultTypeHandlers();
    const auto& handler = *handlers.at("FUGR");
    AbapGitObjectKey key{"FUGR", "ZERPL_FX_FG"};
    AbapGitXml xml;
    xml.serializer = "LCL_OBJECT_FUGR";
    xml.serializer_version = "v1.0.0";
    xml.values_xml =
        "<AREAT>demo</AREAT><FUNCTIONS><item><FUNCNAME>Z_RFC</FUNCNAME>"
        "<REMOTE_CALL>R</REMOTE_CALL></item></FUNCTIONS>";
    ObjectFileSet desired{{"zerpl_fx_fg.fugr.xml", RenderAbapGitXml(xml)},
                          {"zerpl_fx_fg.fugr.z_rfc.abap", "FUNCTION z_rfc.\nENDFUNCTION.\n"}};
    MockAdtSession session;
    FakeEngine engine;
    TypeContext ctx{session, engine, "$TMP", "", "E"};
    auto plan = handler.Plan(key, desired, ObjectState{}, ctx);
    REQUIRE(plan.IsOk());
    CHECK(session.PostCallCount() == 0);  // planning writes nothing
    CHECK(session.PutCallCount() == 0);
}

TEST_CASE("SetFunctionModuleProcessingType: lock-held PUT of the metadata with the new type",
          "[workflow][abapgit_fugr]") {
    // ADT ignores fmodule:processingType on create; Eclipse's properties view
    // sets it by PUTting the module's metadata under the lock (A4H, 2026-11-21).
    MockAdtSession session;
    const std::string meta =
        "<?xml version=\"1.0\" encoding=\"utf-8\"?><fmodule:abapFunctionModule "
        "fmodule:releaseState=\"notReleased\" fmodule:processingType=\"normal\" "
        "adtcore:name=\"Z_RFC\" adtcore:type=\"FUGR/FF\" "
        "xmlns:fmodule=\"http://www.sap.com/adt/functions/fmodules\" "
        "xmlns:adtcore=\"http://www.sap.com/adt/core\"/>";
    session.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, meta}));
    session.EnqueuePut(Result<HttpResponse, Error>::Ok({200, {}, ""}));
    auto r = SetFunctionModuleProcessingType(session, "ZERPL_FG", "Z_RFC", "rfc",
                                             LockHandle::Create("LH1").Value(), std::nullopt);
    REQUIRE(r.IsOk());
    REQUIRE(session.GetCallCount() == 1);
    CHECK(session.GetCalls()[0].path == "/sap/bc/adt/functions/groups/zerpl_fg/fmodules/z_rfc");
    REQUIRE(session.PutCallCount() == 1);
    const auto& put = session.PutCalls()[0];
    CHECK(put.path == "/sap/bc/adt/functions/groups/zerpl_fg/fmodules/z_rfc?lockHandle=LH1");
    CHECK(put.content_type == "application/vnd.sap.adt.functions.fmodules.v3+xml");
    CHECK(put.body.find("fmodule:processingType=\"rfc\"") != std::string::npos);
    CHECK(put.body.find("processingType=\"normal\"") == std::string::npos);
}

TEST_CASE("SetFunctionModuleProcessingType: the metadata goes back in the version it came in",
          "[workflow][abapgit_fugr]") {
    // #133: a release that serves v2 answers the fallback of the Accept header
    // with v2; written back as v3 it would not be what was read.
    MockAdtSession session;
    HttpHeaders headers;
    headers["content-type"] = "application/vnd.sap.adt.functions.fmodules.v2+xml; charset=utf-8";
    session.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, headers, "<fmodule:abapFunctionModule fmodule:processingType=\"normal\"/>"}));
    session.EnqueuePut(Result<HttpResponse, Error>::Ok({415, {}, ""}));
    auto r = SetFunctionModuleProcessingType(session, "ZERPL_FG", "Z_RFC", "rfc",
                                             LockHandle::Create("LH1").Value(), std::nullopt);
    CHECK(session.GetCalls()[0].headers.at("Accept").find("application/*;q=0.5") !=
          std::string::npos);
    REQUIRE(session.PutCallCount() == 1);
    CHECK(session.PutCalls()[0].content_type ==
          "application/vnd.sap.adt.functions.fmodules.v2+xml");
    REQUIRE(r.IsErr());
    CHECK(r.Error().message.find("application/vnd.sap.adt.functions.fmodules.v2+xml") !=
          std::string::npos);
}

TEST_CASE("SetFunctionModuleProcessingType: an update module gets its update task kind",
          "[workflow][abapgit_fugr]") {
    // SAP's STATUS_UPDATE (V1) on A4H: processingType="update" updateTaskKind="startImmediate"
    MockAdtSession session;
    const std::string meta =
        "<?xml version=\"1.0\" encoding=\"utf-8\"?><fmodule:abapFunctionModule "
        "fmodule:releaseState=\"notReleased\" fmodule:processingType=\"normal\" "
        "adtcore:name=\"Z_UPD\" adtcore:type=\"FUGR/FF\" "
        "xmlns:fmodule=\"http://www.sap.com/adt/functions/fmodules\" "
        "xmlns:adtcore=\"http://www.sap.com/adt/core\"/>";
    session.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, meta}));
    session.EnqueuePut(Result<HttpResponse, Error>::Ok({200, {}, ""}));
    auto r = SetFunctionModuleProcessingType(session, "ZERPL_FG", "Z_UPD", "update",
                                             LockHandle::Create("LH1").Value(), std::nullopt,
                                             "startImmediate");
    REQUIRE(r.IsOk());
    REQUIRE(session.PutCallCount() == 1);
    const auto& body = session.PutCalls()[0].body;
    CHECK(body.find("fmodule:processingType=\"update\" fmodule:updateTaskKind=\"startImmediate\"") !=
          std::string::npos);
}

TEST_CASE("SetFunctionModuleProcessingType: leaving update drops the update task kind",
          "[workflow][abapgit_fugr]") {
    MockAdtSession session;
    const std::string meta =
        "<fmodule:abapFunctionModule fmodule:processingType=\"update\" "
        "fmodule:updateTaskKind=\"startImmediate\" adtcore:name=\"Z_UPD\"/>";
    session.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, meta}));
    session.EnqueuePut(Result<HttpResponse, Error>::Ok({200, {}, ""}));
    auto r = SetFunctionModuleProcessingType(session, "ZERPL_FG", "Z_UPD", "normal",
                                             LockHandle::Create("LH1").Value(), std::nullopt);
    REQUIRE(r.IsOk());
    REQUIRE(session.PutCallCount() == 1);
    const auto& body = session.PutCalls()[0].body;
    CHECK(body.find("updateTaskKind") == std::string::npos);
    CHECK(body.find("fmodule:processingType=\"normal\" adtcore:name") != std::string::npos);
}

TEST_CASE("SetFunctionModuleProcessingType: unknown metadata shape is an error, not a guess",
          "[workflow][abapgit_fugr]") {
    MockAdtSession session;
    session.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<fmodule:abapFunctionModule/>"}));
    auto r = SetFunctionModuleProcessingType(session, "ZERPL_FG", "Z_RFC", "rfc",
                                             LockHandle::Create("LH1").Value(), std::nullopt);
    REQUIRE(r.IsErr());
    CHECK(session.PutCallCount() == 0);
}

// #133: a row the reader did not know was skipped. A skipped module was then
// "no longer in the files" and deleted in SAP; a skipped parameter vanished
// from the signature.
TEST_CASE("FUGR: unknown rows in the function group XML are refused, not skipped",
          "[workflow][abapgit_fugr]") {
    const std::string fm = "<FUNCNAME>Z_A</FUNCNAME>";
    const std::vector<std::pair<std::string, std::string>> broken = {
        {"<FUNCTIONS><ITEM>" + fm + "</ITEM></FUNCTIONS>", "ITEM"},
        {"<FUNCTIONS><item>" + fm + "</item><row>" + fm + "</row></FUNCTIONS>", "row"},
        {"<FUNCTIONS><item>" + fm + "<IMPORT><item><PARAMETER>P</PARAMETER></item></IMPORT></item></FUNCTIONS>", "IMPORT"},
        {"<FUNCTIONS><item>" + fm + "<EXPORT><RSIMP/></EXPORT></item></FUNCTIONS>", "EXPORT"},
        {"<FUNCTIONS><item>" + fm + "<CHANGING><item/></CHANGING></item></FUNCTIONS>", "CHANGING"},
        {"<FUNCTIONS><item>" + fm + "<TABLES><item/></TABLES></item></FUNCTIONS>", "TABLES"},
        {"<FUNCTIONS><item>" + fm + "<EXCEPTION><item/></EXCEPTION></item></FUNCTIONS>", "EXCEPTION"},
    };
    for (const auto& [values, names] : broken) {
        INFO(values);
        auto def = ParseFugrValues(values);
        REQUIRE(def.IsErr());
        CHECK(def.Error().message.find(names) != std::string::npos);
    }
    CHECK(ParseFugrValues("<FUNCTIONS/>").IsOk());
    CHECK(ParseFugrValues("<FUNCTIONS><item>" + fm + "<IMPORT/><EXCEPTION/></item></FUNCTIONS>").IsOk());
}

TEST_CASE("FUGR handler: a file with an unknown module row plans no deletion",
          "[workflow][abapgit_fugr]") {
    auto handlers = DefaultTypeHandlers();
    const auto& handler = *handlers.at("FUGR");
    const AbapGitObjectKey key{"FUGR", "ZERPL_FX_FG"};
    auto files = [](const std::string& row) {
        AbapGitXml xml;
        xml.serializer = "LCL_OBJECT_FUGR";
        xml.serializer_version = "v1.0.0";
        xml.values_xml = "<AREAT>demo</AREAT><FUNCTIONS><" + row +
                         "><FUNCNAME>Z_ERPL_A</FUNCNAME></" + row + "></FUNCTIONS>";
        return ObjectFileSet{{"zerpl_fx_fg.fugr.xml", RenderAbapGitXml(xml)},
                             {"zerpl_fx_fg.fugr.z_erpl_a.abap", "FUNCTION z_erpl_a.\nENDFUNCTION.\n"}};
    };
    ObjectState current;
    current.exists = true;
    current.files = files("item");
    MockAdtSession session;
    FakeEngine engine;
    TypeContext ctx{session, engine, "$TMP", "", "E"};
    auto plan = handler.Plan(key, files("ROW"), current, ctx);
    REQUIRE(plan.IsErr());
    CHECK(plan.Error().message.find("ROW") != std::string::npos);
    CHECK(session.DeleteCallCount() == 0);
    CHECK(session.PutCallCount() == 0);
}

// #133: the short text was used only on create; a changed one was reported as
// updated and never written. ADT takes it in the module's metadata (A4H).
namespace {
ObjectFileSet ModuleWithText(const std::string& short_text) {
    AbapGitXml xml;
    xml.serializer = "LCL_OBJECT_FUGR";
    xml.serializer_version = "v1.0.0";
    xml.values_xml = "<AREAT>demo</AREAT><FUNCTIONS><item><FUNCNAME>Z_ERPL_A</FUNCNAME>" +
                     (short_text.empty() ? "" : "<SHORT_TEXT>" + short_text + "</SHORT_TEXT>") +
                     "</item></FUNCTIONS>";
    return ObjectFileSet{{"zerpl_fx_fg.fugr.xml", RenderAbapGitXml(xml)},
                         {"zerpl_fx_fg.fugr.z_erpl_a.abap", "FUNCTION z_erpl_a.\nENDFUNCTION.\n"}};
}
const char* kLock =
    "<asx:abap xmlns:asx=\"http://www.sap.com/abapxml\"><asx:values><DATA>"
    "<LOCK_HANDLE>LH1</LOCK_HANDLE></DATA></asx:values></asx:abap>";
}  // namespace

TEST_CASE("FUGR handler: a changed short text of an existing module is written",
          "[workflow][abapgit_fugr]") {
    auto handlers = DefaultTypeHandlers();
    const auto& handler = *handlers.at("FUGR");
    const AbapGitObjectKey key{"FUGR", "ZERPL_FX_FG"};
    ObjectState current;
    current.exists = true;
    current.files = ModuleWithText("Old text");
    MockAdtSession session;
    FakeEngine engine;
    TypeContext ctx{session, engine, "$TMP", "", "E"};
    auto plan = handler.Plan(key, ModuleWithText("New &amp; better"), current, ctx);
    REQUIRE(plan.IsOk());
    REQUIRE(plan.Value().adt);

    for (int i = 0; i < 2; ++i) {  // lock / unlock: metadata, source
        session.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, kLock}));
        session.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, ""}));
        session.EnqueuePut(Result<HttpResponse, Error>::Ok({200, {}, ""}));
    }
    session.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, "<fmodule:abapFunctionModule fmodule:processingType=\"normal\" "
                  "adtcore:name=\"Z_ERPL_A\" adtcore:description=\"Old text\" "
                  "adtcore:descriptionTextLimit=\"74\"/>"}));
    session.EnqueueCsrfToken(Result<std::string, Error>::Ok(std::string("t")));
    session.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {}, "<chkl:messages xmlns:chkl=\"http://www.sap.com/abapxml/checklist\">"
                  "<chkl:properties checkExecuted=\"true\" activationExecuted=\"true\"/></chkl:messages>"}));
    auto written = plan.Value().adt(ctx);
    INFO((written.IsErr() ? written.Error().message : std::string()));
    CHECK(written.IsOk());
    REQUIRE(session.PutCallCount() == 2);
    const auto& put = session.PutCalls()[0];
    CHECK(put.path == "/sap/bc/adt/functions/groups/zerpl_fx_fg/fmodules/z_erpl_a?lockHandle=LH1");
    CHECK(put.body.find("adtcore:description=\"New &amp; better\"") != std::string::npos);
    CHECK(put.body.find("Old text") == std::string::npos);
    CHECK(put.body.find("fmodule:processingType=\"normal\"") != std::string::npos);
}

TEST_CASE("FUGR handler: removing a module's short text is refused before anything is written",
          "[workflow][abapgit_fugr]") {
    // ADT answers HTTP 400 "Description of ... is empty." (A4H).
    auto handlers = DefaultTypeHandlers();
    const auto& handler = *handlers.at("FUGR");
    ObjectState current;
    current.exists = true;
    current.files = ModuleWithText("Old text");
    MockAdtSession session;
    FakeEngine engine;
    TypeContext ctx{session, engine, "$TMP", "", "E"};
    auto plan = handler.Plan({"FUGR", "ZERPL_FX_FG"}, ModuleWithText(""), current, ctx);
    REQUIRE(plan.IsErr());
    CHECK(plan.Error().message.find("Z_ERPL_A") != std::string::npos);
    CHECK(plan.Error().message.find("short text") != std::string::npos);
    CHECK(session.PutCallCount() == 0);
}

TEST_CASE("SetFunctionModuleShortText: unknown metadata shape is an error, not a guess",
          "[workflow][abapgit_fugr]") {
    for (const char* meta : {"<fmodule:abapFunctionModule/>", "not xml",
                             "<fmodule:abapFunctionModule adtcore:name=\"Z\"><adtcore:containerRef "
                             "adtcore:description=\"the group\"/></fmodule:abapFunctionModule>"}) {
        CAPTURE(meta);
        MockAdtSession session;
        session.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, meta}));
        auto r = SetFunctionModuleShortText(session, "ZERPL_FG", "Z", "text",
                                            LockHandle::Create("LH1").Value(), std::nullopt);
        REQUIRE(r.IsErr());
        CHECK(session.PutCallCount() == 0);
    }
}

TEST_CASE("DTEL handler: reads and writes through the DDIF function modules",
          "[workflow][abapgit_fugr]") {
    auto handlers = DefaultTypeHandlers();
    const auto& handler = *handlers.at("DTEL");
    AbapGitObjectKey key{"DTEL", "ZERPL_FX_E_STATUS"};
    auto ops = handler.ReadOps(key, "E");
    REQUIRE(ops.size() == 4);  // + translations, documentation, supplement
    CHECK(ops[0].call == "dtel_get( name = 'ZERPL_FX_E_STATUS' language = 'E' ).");

    MockAdtSession session;
    FakeEngine engine;
    TypeContext ctx{session, engine, "$TMP", "", "E"};
    ObjectFileSet desired{{"zerpl_fx_e_status.dtel.xml",
                           ReadBytes(kErplDemo / "zerpl_fx_e_status.dtel.xml")}};
    auto plan = handler.Plan(key, desired, ObjectState{}, ctx);
    REQUIRE(plan.IsOk());
    // The fixture carries German labels and documentation (E and D).
    CHECK(plan.Value().parts ==
          std::vector<std::string>{"DD04V", "DD04_TEXTS", "LONGTEXTS"});
    // DDIC phase: written and activated before the programs that use it.
    CHECK(plan.Value().writes.empty());
    REQUIRE(plan.Value().ddic.size() == 3);
    const auto& put = plan.Value().ddic[0].op;
    CHECK(put.call ==
          "dtel_put( name = 'ZERPL_FX_E_STATUS' language = 'E' devclass = '$TMP' trkorr = '' ).");
    CHECK(put.payload.find("<ROLLNAME>ZERPL_FX_E_STATUS</ROLLNAME>") != std::string::npos);
    CHECK(engine.runs.empty());
}

TEST_CASE("ActivateObjects: one request holds every object reference", "[workflow][abapgit_fugr]") {
    MockAdtSession session;
    session.EnqueueCsrfToken(Result<std::string, Error>::Ok("token"));
    session.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {}, "<chkl:messages xmlns:chkl=\"http://www.sap.com/abapxml/checklist\">"
                  "<chkl:properties activationExecuted=\"true\"/></chkl:messages>"}));
    ActivateObjectParams include;
    include.uri = "/sap/bc/adt/functions/groups/zerpl_fx_fg/includes/lzerpl_fx_fgtop";
    include.type = "FUGR/I";
    ActivateObjectParams fm;
    fm.uri = "/sap/bc/adt/functions/groups/zerpl_fx_fg/fmodules/z_erpl_fx_read_order";
    fm.type = "FUGR/FF";
    fm.parent_uri = "/sap/bc/adt/functions/groups/zerpl_fx_fg";

    auto result = ActivateObjects(session, {include, fm});

    REQUIRE(result.IsOk());
    CHECK(result.Value().activation_executed);
    REQUIRE(session.PostCallCount() == 1);
    const auto& body = session.PostCalls()[0].body;
    CHECK(body.find("lzerpl_fx_fgtop\" adtcore:type=\"FUGR/I\"") != std::string::npos);
    CHECK(body.find("adtcore:parentUri=\"/sap/bc/adt/functions/groups/zerpl_fx_fg\"") !=
          std::string::npos);
}

TEST_CASE("Function group URIs escape namespaces", "[workflow][abapgit_fugr]") {
    CHECK(FunctionModuleUri("ZERPL_FX_FG", "Z_ERPL_FX_READ_ORDER") ==
          "/sap/bc/adt/functions/groups/zerpl_fx_fg/fmodules/z_erpl_fx_read_order");
    CHECK(FunctionGroupIncludeUri("/ACME/FG", "/ACME/LFGTOP") ==
          "/sap/bc/adt/functions/groups/%2facme%2ffg/includes/%2facme%2flfgtop");
}

// The main program SAPL<fg> is its own object for activation: ADT lists it as
// FUGR/I named SAPL<fg> at .../source/main under the group. Activating only
// the group (FUGR/F) - with the includes and modules - answers
// activationExecuted="true" and leaves REPS SAPL<fg> inactive, which then
// blocks the release of the request it is recorded on (#72; traffic and
// DWINACTIV measured on A4H). Both references go in one request: the main
// program alone is answered with a pre-audit list naming the group.
TEST_CASE("Function group main program is activated as itself, with its group",
          "[workflow][abapgit_fugr]") {
    const auto refs = FunctionGroupMainProgramActivation("ZERPL_FX_FG", "SAPLZERPL_FX_FG");
    REQUIRE(refs.size() == 2);
    CHECK(refs[0].type == "FUGR/F");
    CHECK(refs[0].name == "ZERPL_FX_FG");
    CHECK(refs[0].uri == "/sap/bc/adt/functions/groups/zerpl_fx_fg");
    CHECK(refs[1].type == "FUGR/I");
    CHECK(refs[1].name == "SAPLZERPL_FX_FG");
    CHECK(refs[1].uri == "/sap/bc/adt/functions/groups/zerpl_fx_fg/source/main");
    CHECK(refs[1].parent_uri == "/sap/bc/adt/functions/groups/zerpl_fx_fg");

    const auto ns = FunctionGroupMainProgramActivation("/ACME/FG", "/ACME/SAPLFG");
    REQUIRE(ns.size() == 2);
    CHECK(ns[1].uri == "/sap/bc/adt/functions/groups/%2facme%2ffg/source/main");
    CHECK(ns[1].name == "/ACME/SAPLFG");
}

// ---------------------------------------------------------------------------
// Engine failures are classified by T100 id/number or the engine's KIND
// line, never by (translated) message text.
// ---------------------------------------------------------------------------

namespace {
EngineOpResult FailedWith(const std::string& id, const std::string& number,
                          const std::string& text) {
    EngineOpResult r;
    r.rc = 4;
    EngineMessage m;
    m.type = "E";
    m.id = id;
    m.number = number;
    m.text = text;
    r.messages.push_back(m);
    return r;
}
}  // namespace

TEST_CASE("EngineFailure: enqueue lock by T100 id, in any logon language",
          "[workflow][abapgit_errors]") {
    auto err = EngineFailure("Writing", FailedWith("MC", "601", "Objekt ist von BOB gesperrt"));
    CHECK(err.category == ErrorCategory::LockConflict);
    CHECK(EngineFailure("Writing", FailedWith("EU", "510", "x")).category ==
          ErrorCategory::LockConflict);
}

TEST_CASE("EngineFailure: CTS messages are transport errors", "[workflow][abapgit_errors]") {
    CHECK(EngineFailure("Writing", FailedWith("TK", "247", "Object locked for request A4HK9"))
              .category == ErrorCategory::TransportError);
    CHECK(EngineFailure("Writing", FailedWith("TR", "011", "x")).category ==
          ErrorCategory::TransportError);
}

TEST_CASE("EngineFailure: the word 'request' in an unrelated message is not CTS",
          "[workflow][abapgit_errors]") {
    auto err = EngineFailure(
        "Activating", FailedWith("37", "200", "The requested field GV_X is not defined"));
    CHECK(err.category == ErrorCategory::ActivationError);
}

TEST_CASE("EngineFailure: an explicit KIND line from the engine wins",
          "[workflow][abapgit_errors]") {
    auto r = FailedWith("XY", "001", "whatever");
    r.values["KIND"] = {"AUTH"};
    CHECK(EngineFailure("Writing", r).category == ErrorCategory::Authorization);
    r.values["KIND"] = {"CTS"};
    CHECK(EngineFailure("Writing", r).category == ErrorCategory::TransportError);
    r.values["KIND"] = {"LOCK"};
    CHECK(EngineFailure("Writing", r).category == ErrorCategory::LockConflict);
}

TEST_CASE("FUGR: the plan names the parts before anything is written",
          "[workflow][abapgit_fugr]") {
    auto handlers = DefaultTypeHandlers();
    const auto& handler = *handlers.at("FUGR");
    AbapGitObjectKey key{"FUGR", "ZERPL_FX_FG"};
    AbapGitXml xml;
    xml.serializer = "LCL_OBJECT_FUGR";
    xml.serializer_version = "v1.0.0";
    xml.values_xml =
        "<AREAT>demo</AREAT><INCLUDES><SOBJ_NAME>LZERPL_FX_FGTOP</SOBJ_NAME></INCLUDES>"
        "<FUNCTIONS><item><FUNCNAME>Z_ERPL_A</FUNCNAME><SHORT_TEXT>A</SHORT_TEXT></item>"
        "</FUNCTIONS>";
    ObjectFileSet desired{{"zerpl_fx_fg.fugr.xml", RenderAbapGitXml(xml)},
                          {"zerpl_fx_fg.fugr.lzerpl_fx_fgtop.abap", "FUNCTION-POOL zerpl_fx_fg.\n"},
                          {"zerpl_fx_fg.fugr.z_erpl_a.abap", "FUNCTION z_erpl_a.\nENDFUNCTION.\n"}};
    MockAdtSession session;
    FakeEngine engine;
    TypeContext ctx{session, engine, "$TMP", "", "E"};
    auto plan = handler.Plan(key, desired, ObjectState{}, ctx);
    REQUIRE(plan.IsOk());
    CHECK(plan.Value().parts == std::vector<std::string>{"function group", "include LZERPL_FX_FGTOP",
                                                         "function module Z_ERPL_A"});
    CHECK(session.PostCallCount() == 0);

    // Unchanged files: nothing to write.
    ObjectState current;
    current.exists = true;
    current.files = desired;
    auto same = handler.Plan(key, desired, current, ctx);
    REQUIRE(same.IsOk());
    CHECK(same.Value().parts.empty());
}

// ---------------------------------------------------------------------------
// #92: a short text longer than its SAP field is refused before anything is
// written - SAP would cut it, and every later deploy would see a change.
// Field lengths measured on A4H (DD03L).
// ---------------------------------------------------------------------------
namespace {
ObjectFileSet OneXml(const std::string& file, const std::string& serializer,
                     const std::string& values) {
    AbapGitXml xml;
    xml.serializer = serializer;
    xml.serializer_version = "v1.0.0";
    xml.values_xml = values;
    return ObjectFileSet{{file, RenderAbapGitXml(xml)}};
}
}  // namespace

TEST_CASE("FUGR handler: a group text over 40 characters is refused before anything is written",
          "[workflow][abapgit_fugr][text_limits]") {
    auto handlers = DefaultTypeHandlers();
    const auto& handler = *handlers.at("FUGR");
    AbapGitObjectKey key{"FUGR", "ZERPL_FX_FG"};
    auto desired = OneXml("zerpl_fx_fg.fugr.xml", "LCL_OBJECT_FUGR",
                          "<AREAT>Order priority rules for the planning board</AREAT>");
    MockAdtSession session;
    FakeEngine engine;
    TypeContext ctx{session, engine, "$TMP", "", "E"};
    auto plan = handler.Plan(key, desired, ObjectState{}, ctx);
    REQUIRE(plan.IsErr());
    CHECK(plan.Error().category == ErrorCategory::CheckError);
    CHECK(plan.Error().message.find("AREAT") != std::string::npos);
    CHECK(plan.Error().message.find("43 characters") != std::string::npos);
    CHECK(plan.Error().message.find("holds 40") != std::string::npos);
    CHECK(plan.Error().message.find("This object was not written") != std::string::npos);
    CHECK(session.PostCallCount() == 0);
    CHECK(session.PutCallCount() == 0);

    // Exactly 40 is fine (Validate passes the text check).
    auto fits = OneXml("zerpl_fx_fg.fugr.xml", "LCL_OBJECT_FUGR",
                       "<AREAT>Order priority rules for the planning</AREAT>");
    CHECK(handler.Validate(key, fits, ObjectState{}, "E").IsOk());
}

TEST_CASE("FUGR handler: a function module text over 74 characters is refused",
          "[workflow][abapgit_fugr][text_limits]") {
    auto handlers = DefaultTypeHandlers();
    AbapGitObjectKey key{"FUGR", "ZERPL_FX_FG"};
    auto desired = OneXml("zerpl_fx_fg.fugr.xml", "LCL_OBJECT_FUGR",
                          "<AREAT>demo</AREAT><FUNCTIONS><item><FUNCNAME>Z_X</FUNCNAME><SHORT_TEXT>" +
                              std::string(75, 'x') + "</SHORT_TEXT></item></FUNCTIONS>");
    desired["zerpl_fx_fg.fugr.z_x.abap"] = "FUNCTION z_x.\nENDFUNCTION.\n";
    auto valid = handlers.at("FUGR")->Validate(key, desired, ObjectState{}, "E");
    REQUIRE(valid.IsErr());
    CHECK(valid.Error().message.find("SHORT_TEXT") != std::string::npos);
    CHECK(valid.Error().message.find("Z_X") != std::string::npos);
    CHECK(valid.Error().message.find("holds 74") != std::string::npos);
}

TEST_CASE("DTEL handler: field labels over their length are refused, translations too",
          "[workflow][abapgit_dtel][text_limits]") {
    auto handlers = DefaultTypeHandlers();
    const auto& handler = *handlers.at("DTEL");
    AbapGitObjectKey key{"DTEL", "ZERPL_FX_E_PRIO"};
    const std::string dd04v_head =
        "<DD04V><ROLLNAME>ZERPL_FX_E_PRIO</ROLLNAME><DDLANGUAGE>E</DDLANGUAGE><DOMNAME>CHAR10</DOMNAME>"
        "<DDTEXT>Order priority</DDTEXT><REPTEXT>Priority</REPTEXT>";
    SECTION("master language") {
        auto desired = OneXml("zerpl_fx_e_prio.dtel.xml", "LCL_OBJECT_DTEL",
                              dd04v_head + "<SCRTEXT_S>Order prio.</SCRTEXT_S></DD04V>");
        auto valid = handler.Validate(key, desired, ObjectState{}, "E");
        REQUIRE(valid.IsErr());
        CHECK(valid.Error().category == ErrorCategory::CheckError);
        CHECK(valid.Error().message.find("SCRTEXT_S") != std::string::npos);
        CHECK(valid.Error().message.find("11 characters") != std::string::npos);
        CHECK(valid.Error().message.find("holds 10") != std::string::npos);
    }
    SECTION("a translation names its language") {
        auto desired = OneXml(
            "zerpl_fx_e_prio.dtel.xml", "LCL_OBJECT_DTEL",
            dd04v_head + "<SCRTEXT_S>Prio</SCRTEXT_S></DD04V><I18N_LANGS><LANGU>D</LANGU></I18N_LANGS>"
                         "<DD04_TEXTS><item><DDLANGUAGE>D</DDLANGUAGE><SCRTEXT_M>Auftragspriorit\xc3\xa4t (Plan)"
                         "</SCRTEXT_M></item></DD04_TEXTS>");
        auto valid = handler.Validate(key, desired, ObjectState{}, "E");
        REQUIRE(valid.IsErr());
        CHECK(valid.Error().message.find("SCRTEXT_M") != std::string::npos);
        CHECK(valid.Error().message.find("language D") != std::string::npos);
        CHECK(valid.Error().message.find("24 characters") != std::string::npos);  // the umlaut is one
    }
    SECTION("an umlaut counts as one character") {
        auto desired = OneXml("zerpl_fx_e_prio.dtel.xml", "LCL_OBJECT_DTEL",
                              dd04v_head + "<SCRTEXT_S>Priorit\xc3\xa4ts</SCRTEXT_S></DD04V>");
        CHECK(handler.Validate(key, desired, ObjectState{}, "E").IsOk());  // 10 characters, 11 bytes
    }
}

TEST_CASE("DOMA handler: a fixed value text over 60 characters is refused",
          "[workflow][abapgit_doma][text_limits]") {
    auto handlers = DefaultTypeHandlers();
    AbapGitObjectKey key{"DOMA", "ZERPL_FX_D_PRIO"};
    auto desired = OneXml("zerpl_fx_d_prio.doma.xml", "LCL_OBJECT_DOMA",
                          "<DD01V><DOMNAME>ZERPL_FX_D_PRIO</DOMNAME><DDLANGUAGE>E</DDLANGUAGE>"
                          "<DDTEXT>Priority</DDTEXT></DD01V><DD07V_TAB><DD07V><DOMVALUE_L>H</DOMVALUE_L>"
                          "<DDTEXT>" + std::string(61, 'h') + "</DDTEXT></DD07V></DD07V_TAB>");
    auto valid = handlers.at("DOMA")->Validate(key, desired, ObjectState{}, "E");
    REQUIRE(valid.IsErr());
    CHECK(valid.Error().message.find("DDTEXT") != std::string::npos);
    CHECK(valid.Error().message.find("holds 60") != std::string::npos);
}

// Crew F7: the other limits, one past each.
TEST_CASE("DTEL and DOMA handlers: each text limit, at and past it", "[workflow][abapgit_dtel][text_limits]") {
    auto handlers = DefaultTypeHandlers();
    for (const auto& rule : {std::pair<const char*, size_t>{"DDTEXT", 60},
                             std::pair<const char*, size_t>{"REPTEXT", 55},
                             std::pair<const char*, size_t>{"SCRTEXT_M", 20},
                             std::pair<const char*, size_t>{"SCRTEXT_L", 40}}) {
        // Not a structured binding: a lambda below captures them (C++17).
        const char* field = rule.first;
        const size_t limit = rule.second;
        INFO(field);
        auto with = [&](size_t n) {
            return OneXml("zerpl_fx_e.dtel.xml", "LCL_OBJECT_DTEL",
                          "<DD04V><ROLLNAME>ZERPL_FX_E</ROLLNAME><" + std::string(field) + ">" +
                              std::string(n, 'x') + "</" + field + "></DD04V>");
        };
        AbapGitObjectKey key{"DTEL", "ZERPL_FX_E"};
        CHECK(handlers.at("DTEL")->Validate(key, with(limit), ObjectState{}, "E").IsOk());
        CHECK(handlers.at("DTEL")->Validate(key, with(limit + 1), ObjectState{}, "E").IsErr());
    }
    AbapGitObjectKey doma{"DOMA", "ZERPL_FX_D"};
    auto short_text = [&](size_t n) {
        return OneXml("zerpl_fx_d.doma.xml", "LCL_OBJECT_DOMA",
                      "<DD01V><DOMNAME>ZERPL_FX_D</DOMNAME><DDTEXT>" + std::string(n, 'd') +
                          "</DDTEXT></DD01V>");
    };
    CHECK(handlers.at("DOMA")->Validate(doma, short_text(60), ObjectState{}, "E").IsOk());
    CHECK(handlers.at("DOMA")->Validate(doma, short_text(61), ObjectState{}, "E").IsErr());
}

TEST_CASE("Text limits: the message refuses only this object", "[workflow][abapgit_fugr][text_limits]") {
    auto handlers = DefaultTypeHandlers();
    AbapGitObjectKey key{"FUGR", "ZERPL_FX_FG"};
    auto desired = OneXml("zerpl_fx_fg.fugr.xml", "LCL_OBJECT_FUGR",
                          "<AREAT>" + std::string(41, 'a') + "</AREAT>");
    auto valid = handlers.at("FUGR")->Validate(key, desired, ObjectState{}, "E");
    REQUIRE(valid.IsErr());
    CHECK(valid.Error().message.find("This object was not written") != std::string::npos);
    CHECK(valid.Error().message.find("Nothing was changed") == std::string::npos);
}

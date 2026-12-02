#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/rfc_function_module.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <fstream>
#include <sstream>
#include <string>

using namespace erpl_adt;
using namespace erpl_adt::testing;

namespace {

std::string TestDataPath(const std::string& filename) {
    std::string this_file = __FILE__;
    auto last_slash = this_file.find_last_of("/\\");
    auto test_dir = this_file.substr(0, last_slash);
    auto test_root = test_dir.substr(0, test_dir.find_last_of("/\\"));
    return test_root + "/testdata/" + filename;
}

std::string LoadFixture(const std::string& filename) {
    std::ifstream in(TestDataPath(filename));
    REQUIRE(in.good());
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

const RfcParameter* FindParam(const RfcSignature& sig, const std::string& name) {
    for (const auto& p : sig.parameters) {
        if (p.name == name) return &p;
    }
    return nullptr;
}

} // namespace

TEST_CASE("ParseRfcSignature: parses a real captured BAPI_USER_GET_DETAIL signature",
          "[adt][rfc]") {
    auto source = LoadFixture("abap/rfc_bapi_user_get_detail_source.abap");
    auto sig = ParseRfcSignature(source);

    // 3 importing + 15 exporting + 26 tables = 44 total parameters in the
    // real captured interface.
    REQUIRE(sig.parameters.size() == 44);

    auto* username = FindParam(sig, "USERNAME");
    REQUIRE(username != nullptr);
    CHECK(username->kind == "importing");
    CHECK(username->type_name == "BAPIBNAME");  // "-BAPIBNAME" field suffix stripped
    CHECK(username->is_optional == false);

    auto* extuid = FindParam(sig, "EXTUID_GET");
    REQUIRE(extuid != nullptr);
    CHECK(extuid->kind == "importing");
    CHECK(extuid->type_name == "BAPIEXTUIDGET");
    CHECK(extuid->is_optional == true);

    auto* cache_results = FindParam(sig, "CACHE_RESULTS");
    REQUIRE(cache_results != nullptr);
    REQUIRE(cache_results->default_value.has_value());
    CHECK(*cache_results->default_value == "X");
    CHECK(username->default_value.has_value() == false);  // no default on USERNAME

    auto* logondata = FindParam(sig, "LOGONDATA");
    REQUIRE(logondata != nullptr);
    CHECK(logondata->kind == "exporting");
    CHECK(logondata->type_name == "BAPILOGOND");

    auto* ret = FindParam(sig, "RETURN");
    REQUIRE(ret != nullptr);
    CHECK(ret->kind == "tables");
    CHECK(ret->type_name == "BAPIRET2");
    CHECK(ret->is_optional == false);  // not marked "optional" in the source

    auto* addtel = FindParam(sig, "ADDTEL");
    REQUIRE(addtel != nullptr);
    CHECK(addtel->kind == "tables");
    CHECK(addtel->is_optional == true);
}

TEST_CASE("ParseRfcSignature: stops at the interface terminator, ignoring the body",
          "[adt][rfc]") {
    auto source = LoadFixture("abap/rfc_bapi_user_get_detail_source.abap");
    auto sig = ParseRfcSignature(source);

    // The captured fixture's body (past the interface) declares locals via
    // "data:" statements like "lt_bname type suid_tt_bname" — if the parser
    // didn't stop at the terminating "." it would misread these as more
    // TABLES/CHANGING parameters.
    CHECK(FindParam(sig, "LT_BNAME") == nullptr);
    CHECK(FindParam(sig, "LS_LOGONDATA") == nullptr);
}

namespace {

// "kind NAME type_name|type" per parameter; "-" for no dictionary type.
std::vector<std::string> Describe(const RfcSignature& sig) {
    std::vector<std::string> out;
    for (const auto& p : sig.parameters) {
        out.push_back(p.kind + " " + p.name + " " + p.type_name.value_or("-") + "|" + p.type +
                      (p.is_optional ? " optional" : "") +
                      (p.default_value ? " default=" + *p.default_value : ""));
    }
    return out;
}

} // namespace

TEST_CASE("ParseRfcSignature: a comment behind the final period does not hide it",
          "[adt][rfc]") {
    // /AIF/IDOC_READ_INF_RFC as a live S/4HANA system returns it.
    auto sig = ParseRfcSignature(R"(FUNCTION /aif/idoc_read_inf_rfc
  IMPORTING
    VALUE(is_idoc_str) TYPE /aif/idoc_generate_struc
    VALUE(iv_batch) TYPE char1
  CHANGING
    VALUE(ct_aif_finf) TYPE /aif/tt_finf
    VALUE(ct_bapiret) TYPE bapiret2_t. "#EC ENHOK

  DATA: ls_inf_det  LIKE LINE OF ct_aif_finf,
        ls_bapiret2 LIKE bapiret2.
)");
    CHECK(Describe(sig) == std::vector<std::string>{
        "importing IS_IDOC_STR /AIF/IDOC_GENERATE_STRUC|/AIF/IDOC_GENERATE_STRUC",
        "importing IV_BATCH CHAR1|CHAR1",
        "changing CT_AIF_FINF /AIF/TT_FINF|/AIF/TT_FINF",
        "changing CT_BAPIRET BAPIRET2_T|BAPIRET2_T"});
    CHECK(sig.unparsed.empty());
}

TEST_CASE("ParseRfcSignature: every form of a declaration", "[adt][rfc]") {
    auto sig = ParseRfcSignature(R"(* function z_comment importing x type y.
"! <p>FUNCTION z.</p>
FUNCTION z_forms
  IMPORTING iv_a TYPE /ns/t_a VALUE(iv_b) LIKE sy-subrc DEFAULT 0  " two on one line.
    REFERENCE(iv_c) TYPE REF TO /ns/cl_c DEFAULT cl_x=>null
    !iv_d TYPE cl_types=>ty_d OPTIONAL
    type TYPE any DEFAULT 'it''s. "x"' ##ADT_PARAMETER_UNTYPED
    iv_e TYPE i
    iv_f
  EXPORTING
    er_data TYPE REF TO data
  CHANGING
    ct_a TYPE STANDARD TABLE
    ct_b TYPE SORTED TABLE OF /ns/s_b
    ct_c LIKE LINE OF tab
    cs_d STRUCTURE /ns/s_d DEFAULT space
  TABLES
    tables TYPE table
    /ns/tab STRUCTURE bapiret2 OPTIONAL
  RAISING
    resumable(cx_a) cx_b
  EXCEPTIONS
    not_found = 1
    OTHERS.
  DATA lv_x TYPE string.
)");
    CHECK(Describe(sig) == std::vector<std::string>{
        "importing IV_A /NS/T_A|/NS/T_A",
        "importing IV_B SY|SY-SUBRC",
        "importing IV_C /NS/CL_C|REF TO /NS/CL_C",
        "importing IV_D CL_TYPES|CL_TYPES=>TY_D optional",
        "importing TYPE -|ANY default=it's. \"x\"",
        "importing IV_E -|I",
        "importing IV_F -|",
        "exporting ER_DATA -|REF TO DATA",
        "changing CT_A -|STANDARD TABLE",
        "changing CT_B /NS/S_B|SORTED TABLE OF /NS/S_B",
        "changing CT_C TAB|LINE OF TAB",
        "changing CS_D /NS/S_D|/NS/S_D",
        "tables TABLES -|TABLE",
        "tables /NS/TAB BAPIRET2|BAPIRET2 optional"});
    CHECK(sig.unparsed.empty());
}

TEST_CASE("ParseRfcSignature: what it does not understand is reported", "[adt][rfc]") {
    auto sig = ParseRfcSignature("FUNCTION z IMPORTING iv_a TYPE char1 ( nonsense ) iv_b TYPE char2.");
    CHECK(sig.unparsed.size() == 1);
    CHECK(Describe(sig) == std::vector<std::string>{"importing IV_A CHAR1|CHAR1",
                                                    "importing IV_B CHAR2|CHAR2"});

    // Cut off inside the interface.
    CHECK(ParseRfcSignature("FUNCTION z IMPORTING iv_a TYPE char1").unparsed.size() == 1);

    // The interface only as a generated comment: there are parameters.
    sig = ParseRfcSignature("FUNCTION Z_OLD.\n*\"*\"Local Interface:\n*\"  IMPORTING\n"
                            "*\"     VALUE(X) LIKE  SY-SUBRC\n  x = 1.\nENDFUNCTION.\n");
    CHECK(sig.parameters.empty());
    CHECK(sig.unparsed.size() == 1);
}

TEST_CASE("GetFunctionModuleSignature: a source without a FUNCTION statement is an error",
          "[adt][rfc]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(HttpResponse{200, {}, "<html>Logon</html>"}));
    CHECK(GetFunctionModuleSignature(mock, "/sap/bc/adt/functions/groups/z/fmodules/z").IsErr());
}

TEST_CASE("ListFunctionModules: only the function modules of the group, name encoded",
          "[adt][rfc]") {
    // A function group answers with all its parts (live: /AIF/IDOC_UTIL).
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(HttpResponse{200, {},
        R"(<asx:abap xmlns:asx="http://www.sap.com/abapxml"><asx:values><DATA><TREE_CONTENT>
        <SEU_ADT_REPOSITORY_OBJ_NODE><OBJECT_TYPE>FUGR/FF</OBJECT_TYPE>
          <OBJECT_NAME>/AIF/IDOC_ACTION</OBJECT_NAME><OBJECT_URI>/f</OBJECT_URI>
        </SEU_ADT_REPOSITORY_OBJ_NODE>
        <SEU_ADT_REPOSITORY_OBJ_NODE><OBJECT_TYPE>FUGR/PD</OBJECT_TYPE>
          <OBJECT_NAME>GR_ALV_TABLE</OBJECT_NAME><OBJECT_URI>/d</OBJECT_URI>
        </SEU_ADT_REPOSITORY_OBJ_NODE>
        </TREE_CONTENT></DATA></asx:values></asx:abap>)"}));
    auto result = ListFunctionModules(mock, "/AIF/IDOC_UTIL");
    REQUIRE(result.IsOk());
    REQUIRE(result.Value().size() == 1);
    CHECK(result.Value()[0].object_name == "/AIF/IDOC_ACTION");
    CHECK(mock.PostCalls()[0].path.find("parent_name=%2FAIF%2FIDOC_UTIL") != std::string::npos);
}

TEST_CASE("ParseRfcSignature: empty source yields no parameters", "[adt][rfc]") {
    auto sig = ParseRfcSignature("");
    CHECK(sig.parameters.empty());
}

TEST_CASE("ParseRfcSignature: a FM with no parameters at all", "[adt][rfc]") {
    auto sig = ParseRfcSignature("function z_no_params\n.\n\n  \"body\n");
    CHECK(sig.parameters.empty());
}

TEST_CASE("ListFunctionModules: parses a real captured node-structure listing",
          "[adt][rfc]") {
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        HttpResponse{200, {}, LoadFixture("abap/fmodules_su_user.xml")}));

    auto result = ListFunctionModules(mock, "SU_USER");
    REQUIRE(result.IsOk());
    REQUIRE(result.Value().size() == 2);
    CHECK(result.Value()[0].object_name == "BAPI_USER_GET_DETAIL");
    CHECK(result.Value()[0].object_type == "FUGR/FF");
    CHECK(result.Value()[0].object_uri ==
          "/sap/bc/adt/functions/groups/su_user/fmodules/bapi_user_get_detail");
    CHECK(result.Value()[1].object_name == "BAPI_USER_CHANGE");

    REQUIRE(mock.PostCallCount() == 1);
    CHECK(mock.PostCalls()[0].path.find("parent_type=FUGR%2FF") != std::string::npos);
    CHECK(mock.PostCalls()[0].path.find("parent_name=SU_USER") != std::string::npos);
}

TEST_CASE("ListFunctionModules: empty body means no function modules (not an error)",
          "[adt][rfc]") {
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(HttpResponse{200, {}, ""}));

    auto result = ListFunctionModules(mock, "Z_EMPTY_GROUP");
    REQUIRE(result.IsOk());
    CHECK(result.Value().empty());
}

TEST_CASE("GetFunctionModuleSignature: reads source via {uri}/source/main and parses it",
          "[adt][rfc]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        HttpResponse{200, {}, LoadFixture("abap/rfc_bapi_user_get_detail_source.abap")}));

    auto result = GetFunctionModuleSignature(
        mock, "/sap/bc/adt/functions/groups/su_user/fmodules/bapi_user_get_detail");
    REQUIRE(result.IsOk());
    CHECK(result.Value().parameters.size() == 44);

    REQUIRE(mock.GetCallCount() == 1);
    CHECK(mock.GetCalls()[0].path.rfind(
              "/sap/bc/adt/functions/groups/su_user/fmodules/bapi_user_get_detail/source/main",
              0) == 0);
}

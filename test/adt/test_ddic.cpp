#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <erpl_adt/adt/ddic.hpp>
#include <nlohmann/json.hpp>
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

} // anonymous namespace

// ===========================================================================
// ListPackageContents
// ===========================================================================

TEST_CASE("ListPackageContents: parses node structure", "[adt][ddic]") {
    MockAdtSession mock;
    auto xml = LoadFixture("ddic/package_contents.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = ListPackageContents(mock, "ZTEST_PKG");
    REQUIRE(result.IsOk());

    auto& entries = result.Value();
    REQUIRE(entries.size() == 3);

    CHECK(entries[0].object_type == "CLAS/OC");
    CHECK(entries[0].object_name == "ZCL_EXAMPLE");
    CHECK(entries[0].object_uri == "/sap/bc/adt/oo/classes/zcl_example");
    CHECK(entries[0].description == "Example class");
    CHECK(entries[0].expandable);

    CHECK(entries[1].object_type == "PROG/P");
    CHECK(entries[1].object_name == "ZTEST_REPORT");
    CHECK_FALSE(entries[1].expandable);

    CHECK(entries[2].object_type == "DEVC/K");
    CHECK(entries[2].object_name == "ZTEST_SUB");
}

TEST_CASE("ListPackageContents: sends POST with correct params", "[adt][ddic]") {
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {}, "<asx:abap xmlns:asx=\"http://www.sap.com/abapxml\">"
                  "<asx:values><DATA><TREE_CONTENT/></DATA></asx:values></asx:abap>"}));

    auto result = ListPackageContents(mock, "ZMYPKG");
    REQUIRE(result.IsOk());

    REQUIRE(mock.PostCallCount() == 1);
    auto& call = mock.PostCalls()[0];
    CHECK(call.path.find("parent_type=DEVC%2FK") != std::string::npos);
    CHECK(call.path.find("parent_name=ZMYPKG") != std::string::npos);
    CHECK(call.path.find("withShortDescriptions=true") != std::string::npos);
}

TEST_CASE("ListPackageContents: empty-body + proven absence = NotFound",
          "[adt][ddic]") {
    // SAP's nodestructure returns HTTP 200 with an empty body for BOTH
    // "package empty" and "package missing". When empty, existence is checked
    // separately: 404 from the package resource AND no search hit = missing.
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, ""}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, ""}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {},
         R"(<adtcore:objectReferences xmlns:adtcore="http://www.sap.com/adt/core"/>)"}));

    auto result = ListPackageContents(mock, "ZGHOST_PKG");
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::NotFound);
    CHECK(result.Error().message.find("does not exist") != std::string::npos);
    CHECK(result.Error().message.find("ZGHOST_PKG") != std::string::npos);
}

TEST_CASE("ListPackageContents: empty package on 7.40 is empty, not missing",
          "[adt][ddic]") {
    // GitHub issue #35: SAP_BASIS 7.40 has no /sap/bc/adt/packages/{name}
    // resource, so its 404 must not turn a childless package into
    // "does not exist". The search hit proves the package is there.
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, ""}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, ""}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {},
         R"(<adtcore:objectReferences xmlns:adtcore="http://www.sap.com/adt/core">)"
         R"(<adtcore:objectReference adtcore:type="DEVC/K" adtcore:name="ZEMPTY_PKG"/>)"
         R"(</adtcore:objectReferences>)"}));

    auto result = ListPackageContents(mock, "ZEMPTY_PKG");
    REQUIRE(result.IsOk());
    CHECK(result.Value().empty());
}

TEST_CASE("ListPackageContents: existence check skipped when not requested",
          "[adt][ddic]") {
    // Packages discovered from a parent listing provably exist; re-verifying
    // each empty leaf would cost a round trip per package.
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, ""}));

    auto result = ListPackageContents(mock, "ZKNOWN_PKG", /*verify_existence=*/false);
    REQUIRE(result.IsOk());
    CHECK(result.Value().empty());
    CHECK(mock.GetCallCount() == 0);
}

TEST_CASE("ListPackageContents: empty-body + 200 on package probe = empty list",
          "[adt][ddic]") {
    // Genuinely empty but existing package — must still return [].
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, ""}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<package/>"}));

    auto result = ListPackageContents(mock, "ZEMPTY_PKG");
    REQUIRE(result.IsOk());
    CHECK(result.Value().empty());
}

TEST_CASE("ListPackageContents: empty body and a failed existence check is an error",
          "[adt][ddic]") {
    // Neither "empty" nor "missing" is proven, so neither may be claimed.
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, ""}));
    SECTION("the package resource fails") {
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({500, {}, ""}));
    }
    SECTION("no package resource (7.40), and the search fails") {
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, ""}));
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({403, {}, ""}));
    }

    auto result = ListPackageContents(mock, "ZSOME_PKG");
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::Internal);
    CHECK(result.Error().message.find("empty or does not exist") != std::string::npos);
    CHECK(result.Error().message.find("ZSOME_PKG") != std::string::npos);
}

TEST_CASE("ListPackageContents: HTTP error propagated", "[adt][ddic]") {
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Err(
        Error{"Post", "", std::nullopt, "timeout", std::nullopt}));

    auto result = ListPackageContents(mock, "ZTEST");
    REQUIRE(result.IsErr());
}

TEST_CASE("ListPackageContents: empty body returns empty list", "[adt][ddic]") {
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, ""}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<package/>"}));

    auto result = ListPackageContents(mock, "ZNONEXISTENT");
    REQUIRE(result.IsOk());
    CHECK(result.Value().empty());
}

// ===========================================================================
// ListPackageTree
// ===========================================================================

namespace {

// Minimal node structure XML with given entries.
std::string MakeNodeStructureXml(const std::vector<std::tuple<std::string, std::string, std::string>>& entries) {
    std::string xml = "<asx:abap xmlns:asx=\"http://www.sap.com/abapxml\">"
                      "<asx:values><DATA><TREE_CONTENT>";
    for (const auto& [type, name, uri] : entries) {
        xml += "<SEU_ADT_REPOSITORY_OBJ_NODE>"
               "<OBJECT_TYPE>" + type + "</OBJECT_TYPE>"
               "<OBJECT_NAME>" + name + "</OBJECT_NAME>"
               "<OBJECT_URI>" + uri + "</OBJECT_URI>"
               "<DESCRIPTION>desc</DESCRIPTION>"
               "<EXPANDABLE/>"
               "</SEU_ADT_REPOSITORY_OBJ_NODE>";
    }
    xml += "</TREE_CONTENT></DATA></asx:values></asx:abap>";
    return xml;
}

} // anonymous namespace

TEST_CASE("ListPackageTree: flat package returns entries", "[adt][ddic][tree]") {
    MockAdtSession mock;
    auto xml = MakeNodeStructureXml({
        {"CLAS/OC", "ZCL_A", "/sap/bc/adt/oo/classes/zcl_a"},
        {"PROG/P", "ZREPORT", "/sap/bc/adt/programs/programs/zreport"},
    });
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    PackageTreeOptions opts;
    opts.root_package = "ZTEST";
    auto result = ListPackageTree(mock, opts);
    REQUIRE(result.IsOk());
    REQUIRE(result.Value().size() == 2);
    CHECK(result.Value()[0].object_name == "ZCL_A");
    CHECK(result.Value()[0].package_name == "ZTEST");
    CHECK(result.Value()[1].object_name == "ZREPORT");
    CHECK(result.Value()[1].package_name == "ZTEST");
}

TEST_CASE("ListPackageTree: recursive into sub-packages", "[adt][ddic][tree]") {
    MockAdtSession mock;

    // Root package has a class and a sub-package.
    auto root_xml = MakeNodeStructureXml({
        {"CLAS/OC", "ZCL_ROOT", "/sap/bc/adt/oo/classes/zcl_root"},
        {"DEVC/K", "ZSUB", "/sap/bc/adt/packages/zsub"},
    });
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, root_xml}));

    // Sub-package has a program.
    auto sub_xml = MakeNodeStructureXml({
        {"PROG/P", "ZSUB_REPORT", "/sap/bc/adt/programs/programs/zsub_report"},
    });
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, sub_xml}));

    PackageTreeOptions opts;
    opts.root_package = "ZROOT";
    auto result = ListPackageTree(mock, opts);
    REQUIRE(result.IsOk());
    REQUIRE(result.Value().size() == 2);

    CHECK(result.Value()[0].object_name == "ZCL_ROOT");
    CHECK(result.Value()[0].package_name == "ZROOT");
    CHECK(result.Value()[1].object_name == "ZSUB_REPORT");
    CHECK(result.Value()[1].package_name == "ZSUB");
}

TEST_CASE("ListPackageTree: type filter", "[adt][ddic][tree]") {
    MockAdtSession mock;
    auto xml = MakeNodeStructureXml({
        {"CLAS/OC", "ZCL_A", "/sap/bc/adt/oo/classes/zcl_a"},
        {"TABL/DT", "ZTABLE", "/sap/bc/adt/ddic/tables/ztable"},
        {"PROG/P", "ZREPORT", "/sap/bc/adt/programs/programs/zreport"},
    });
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    PackageTreeOptions opts;
    opts.root_package = "ZTEST";
    opts.type_filter = "CLAS";
    auto result = ListPackageTree(mock, opts);
    REQUIRE(result.IsOk());
    REQUIRE(result.Value().size() == 1);
    CHECK(result.Value()[0].object_name == "ZCL_A");
}

TEST_CASE("ListPackageTree: max depth prevents deep recursion", "[adt][ddic][tree]") {
    MockAdtSession mock;

    // Package at depth 0 has a sub-package.
    auto root_xml = MakeNodeStructureXml({
        {"DEVC/K", "ZSUB", "/sap/bc/adt/packages/zsub"},
    });
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, root_xml}));

    // max_depth=1 means we don't traverse ZSUB.
    PackageTreeOptions opts;
    opts.root_package = "ZROOT";
    opts.max_depth = 1;
    auto result = ListPackageTree(mock, opts);
    REQUIRE(result.IsOk());
    CHECK(result.Value().empty());
    // Only 1 POST call (root), not 2 (would have been 2 if ZSUB was traversed).
    CHECK(mock.PostCallCount() == 1);
}

TEST_CASE("ListPackageTree: empty package returns empty", "[adt][ddic][tree]") {
    MockAdtSession mock;
    auto xml = MakeNodeStructureXml({});
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    PackageTreeOptions opts;
    opts.root_package = "ZEMPTY";
    auto result = ListPackageTree(mock, opts);
    REQUIRE(result.IsOk());
    CHECK(result.Value().empty());
}

TEST_CASE("ListPackageTree: error propagated", "[adt][ddic][tree]") {
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Err(
        Error{"Post", "", std::nullopt, "timeout", std::nullopt}));

    PackageTreeOptions opts;
    opts.root_package = "ZTEST";
    auto result = ListPackageTree(mock, opts);
    REQUIRE(result.IsErr());
}

// ===========================================================================
// GetTableDefinition
// ===========================================================================

TEST_CASE("GetTableDefinition: parses SFLIGHT table", "[adt][ddic]") {
    MockAdtSession mock;
    auto xml = LoadFixture("ddic/table_sflight.xml");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = GetTableDefinition(mock, "SFLIGHT");
    REQUIRE(result.IsOk());

    auto& table = result.Value();
    CHECK(table.name == "SFLIGHT");
    CHECK(table.description == "Flight schedule");
    CHECK(table.delivery_class == "A");

    REQUIRE(table.fields.size() == 8);
    CHECK(table.fields[0].name == "MANDT");
    CHECK(table.fields[0].type == "CLNT");
    CHECK(table.fields[0].key_field);

    CHECK(table.fields[4].name == "PRICE");
    CHECK(table.fields[4].type == "S_PRICE");
    CHECK_FALSE(table.fields[4].key_field);
}

TEST_CASE("GetTableDefinition: parses length and decimals", "[adt][ddic]") {
    MockAdtSession mock;
    auto xml = LoadFixture("ddic/table_sflight.xml");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = GetTableDefinition(mock, "SFLIGHT");
    REQUIRE(result.IsOk());

    auto& table = result.Value();
    REQUIRE(table.fields.size() == 8);

    // MANDT: length=3, no decimals
    REQUIRE(table.fields[0].length.has_value());
    CHECK(*table.fields[0].length == 3);
    CHECK_FALSE(table.fields[0].decimals.has_value());

    // PRICE: length=15, decimals=2
    REQUIRE(table.fields[4].length.has_value());
    CHECK(*table.fields[4].length == 15);
    REQUIRE(table.fields[4].decimals.has_value());
    CHECK(*table.fields[4].decimals == 2);
}

TEST_CASE("GetTableDefinition: fields without length have empty optional", "[adt][ddic]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, "<tabl:table xmlns:tabl=\"http://www.sap.com/adt/ddic/tables\" "
                  "xmlns:adtcore=\"http://www.sap.com/adt/core\" "
                  "adtcore:name=\"MARA\">"
                  "<tabl:field adtcore:name=\"MATNR\" tabl:type=\"MATNR\"/>"
                  "</tabl:table>"}));

    auto result = GetTableDefinition(mock, "MARA");
    REQUIRE(result.IsOk());
    REQUIRE(result.Value().fields.size() == 1);
    CHECK_FALSE(result.Value().fields[0].length.has_value());
    CHECK_FALSE(result.Value().fields[0].decimals.has_value());
}

TEST_CASE("GetTableDefinition: 404 on both routes returns NotFound", "[adt][ddic]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, ""}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, ""}));

    auto result = GetTableDefinition(mock, "ZNONEXISTENT");
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status.value() == 404);
    CHECK(result.Error().category == ErrorCategory::NotFound);
    CHECK(result.Error().message == "Table or structure not found");
}

namespace {

// Captured from S/4 2025: 404 for a route it does not serve / for an object.
std::string MissingRoute(const std::string& path) {
    return "<exc:exception><type id=\"ExceptionResourceNotFound\"/><message lang=\"EN\">Resource  " +
           path + " does not exist.</message><properties>"
           "<entry key=\"T100KEY-ID\">SADT_RESOURCE</entry><entry key=\"T100KEY-NO\">002</entry>"
           "<entry key=\"T100KEY-V2\">" + path + "</entry></properties></exc:exception>";
}

const char* const kMissingObject =
    "<exc:exception><type id=\"ExceptionResourceNotFound\"/><message lang=\"EN\">Error while "
    "importing object X from the database</message><properties>"
    "<entry key=\"T100KEY-ID\">SWB_TOOL</entry><entry key=\"T100KEY-NO\">025</entry>"
    "<entry key=\"T100KEY-V1\">X</entry></properties></exc:exception>";

void Enqueue(MockAdtSession& mock, int status, const std::string& body) {
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({status, {}, body}));
}

std::string Elements(const std::string& append = "") {
    return "<abapsource:elementInfo xmlns:abapsource=\"http://www.sap.com/adt/abapsource\" "
           "xmlns:adtcore=\"http://www.sap.com/adt/core\"><abapsource:properties/>" +
           (append.empty() ? "" : "<abapsource:elementInfo adtcore:type=\"TABL/DS\" adtcore:name=\"" +
                                      append + "\"/>") +
           "</abapsource:elementInfo>";
}

const char* const kNotExtensible = "@AbapCatalog.enhancement.category : #NOT_EXTENSIBLE\n";

}  // namespace

TEST_CASE("GetTableDefinition: a release without a tables route (#133)", "[adt][ddic]") {
    const auto body = GENERATE(MissingRoute("/sap/bc/adt/ddic/tables/T001"), std::string("Not Found"),
                               std::string());
    MockAdtSession mock;
    Enqueue(mock, 404, body);
    Enqueue(mock, 200, "@EndUserText.label : 'Company Codes'\ndefine type t001 {\n"
                       "  key mandt : mandt not null;\n  xbbsc : /srmerp/xbbsc;\n  include si_t001;\n}");

    auto result = GetTableDefinition(mock, "t001", /*resolve_types=*/false);
    REQUIRE(result.IsOk());
    const auto& table = result.Value();
    CHECK(table.name == "T001");
    CHECK(table.description == "Company Codes");
    CHECK(table.resolved_via == TableResolution::StructureResource);
    REQUIRE(table.fields.size() == 2);
    CHECK(table.unresolved_includes == std::vector<std::string>{"SI_T001"});
    CHECK(table.unchecked_appends == std::vector<std::string>{"T001"});
    REQUIRE(mock.GetCallCount() == 2);
    CHECK(mock.GetCalls()[1].path == "/sap/bc/adt/ddic/structures/t001/source/main");
}

TEST_CASE("GetTableDefinition: no DDIC route at all is not a missing table", "[adt][ddic]") {
    MockAdtSession mock;
    Enqueue(mock, 404, MissingRoute("/sap/bc/adt/ddic/tables/T001"));
    Enqueue(mock, 404, MissingRoute("/sap/bc/adt/ddic/structures/T001/source/main"));
    auto result = GetTableDefinition(mock, "T001");
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::NotFound);
    CHECK(result.Error().message.find("does not offer") != std::string::npos);
}

// The structures route serves both kinds; the tables route cannot speak for structures.
TEST_CASE("GetTableDefinition: only the structures route proves absence", "[adt][ddic]") {
    const bool structures_served = GENERATE(true, false);
    MockAdtSession mock;
    Enqueue(mock, 404, kMissingObject);
    Enqueue(mock, 404, structures_served ? kMissingObject
                                         : MissingRoute("/sap/bc/adt/ddic/structures/X/source/main"));
    auto result = GetTableDefinition(mock, "X");
    REQUIRE(result.IsErr());
    CHECK((result.Error().message == "Table or structure not found") == structures_served);
    CHECK(result.Error().not_found == (structures_served ? NotFoundKind::ObjectMissing
                                                         : NotFoundKind::RouteMissing));
}

TEST_CASE("GetTableDefinition: a failing fallback keeps its own error", "[adt][ddic]") {
    MockAdtSession mock;
    Enqueue(mock, 404, "");
    Enqueue(mock, 500, "");
    auto result = GetTableDefinition(mock, "T001");
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status == 500);
    CHECK(result.Error().category != ErrorCategory::NotFound);
}

TEST_CASE("GetTableDefinition: includes and appends are expanded in place", "[adt][ddic]") {
    MockAdtSession mock;
    Enqueue(mock, 404, "");
    Enqueue(mock, 200, "define table t {\n  key include inc_key;\n  a : abap.char(1);\n"
                       "  g : include inc with suffix _x extend b : remove foreign key;\n"
                       "  include inc;\n}");
    Enqueue(mock, 200, std::string(kNotExtensible) + "define structure inc_key { k : abap.char(2); }");
    Enqueue(mock, 200, std::string(kNotExtensible) +
                           "define structure inc { b : abap.char(3) with foreign key chk; include deep; }");
    Enqueue(mock, 200, std::string(kNotExtensible) + "define structure deep { c : abap.char(4); }");
    Enqueue(mock, 200, Elements("app"));  // of t, after its own components
    Enqueue(mock, 200, std::string(kNotExtensible) + "extend type t with app { z : abap.char(5); }");

    auto result = GetTableDefinition(mock, "T");
    REQUIRE(result.IsOk());
    const auto& table = result.Value();
    std::string names;
    for (const auto& f : table.fields) names += f.name + (f.key_field ? "* " : " ");
    CHECK(names == "k* a b_x c_x b c z ");
    CHECK(table.fields[2].check_table.empty());
    CHECK(table.fields[4].check_table == "CHK");
    CHECK(DescribeTableGaps(table).empty());
    // `inc` is included twice but read once.
    CHECK(mock.GetCallCount() == 7);
}

TEST_CASE("GetTableDefinition: an unreadable include is named", "[adt][ddic]") {
    MockAdtSession mock;
    Enqueue(mock, 404, "");
    Enqueue(mock, 200, std::string(kNotExtensible) +
                           "define table t { a : abap.char(1); include secret; include ci_t; include ci_old; }");
    Enqueue(mock, 403, "<html><title>no authorization</title></html>");
    Enqueue(mock, 404, kMissingObject);  // a customer include nobody created: nothing is missing
    Enqueue(mock, 404, MissingRoute("/sap/bc/adt/ddic/structures/CI_OLD/source/main"));

    auto result = GetTableDefinition(mock, "T");
    REQUIRE(result.IsOk());
    CHECK(result.Value().fields.size() == 1);
    CHECK(result.Value().unresolved_includes == std::vector<std::string>{"SECRET", "CI_OLD"});
    CHECK(DescribeTableGaps(result.Value()).size() == 1);
    const auto json = TableInfoToJson(result.Value());
    CHECK(json.at("unresolved_includes").size() == 2);
    CHECK_FALSE(json.contains("unparsed_statements"));
}

TEST_CASE("GetTableDefinition: appends that cannot be looked up are named, once asked",
          "[adt][ddic]") {
    MockAdtSession mock;
    Enqueue(mock, 404, "");
    Enqueue(mock, 200, "define type t { a : abap.char(1); include i; }");
    Enqueue(mock, 200, "define type i { b : abap.char(1); }");
    Enqueue(mock, 404, "Not Found");  // enhancement/elements of i
    auto result = GetTableDefinition(mock, "T");
    REQUIRE(result.IsOk());
    CHECK(result.Value().unchecked_appends == std::vector<std::string>{"I", "T"});
    CHECK(mock.GetCallCount() == 4);
}

TEST_CASE("GetTableDefinition: an append answer that is none is not 'no appends'", "[adt][ddic]") {
    const auto body = GENERATE(
        std::string("<?xml version=\"1.0\"?>"), std::string("<!-- nothing -->"),
        std::string("<html xmlns=\"http://www.w3.org/1999/xhtml\"><body/></html>"),
        std::string("<a:elementInfo xmlns:a=\"x\"><a:elementInfo a:other=\"APP\"/></a:elementInfo>"));
    MockAdtSession mock;
    Enqueue(mock, 404, "");
    Enqueue(mock, 200, "define table t { a : abap.char(1); }");
    Enqueue(mock, 200, body);
    auto result = GetTableDefinition(mock, "T");
    REQUIRE(result.IsOk());
    CHECK(result.Value().unchecked_appends == std::vector<std::string>{"T"});
}

TEST_CASE("GetTableDefinition: appends are read whatever the XML prefix", "[adt][ddic]") {
    MockAdtSession mock;
    Enqueue(mock, 404, "");
    Enqueue(mock, 200, "define table t { a : abap.char(1); }");
    Enqueue(mock, 200, "<x:elementInfo xmlns:x=\"s\" xmlns:y=\"c\"><x:elementInfo y:name=\"app\"/>"
                       "</x:elementInfo>");
    Enqueue(mock, 200, std::string(kNotExtensible) + "extend type t with app { z : abap.char(1); }");
    auto result = GetTableDefinition(mock, "T");
    REQUIRE(result.IsOk());
    CHECK(result.Value().fields.size() == 2);
}

TEST_CASE("GetTableDefinition: appends of a structure are asked for once", "[adt][ddic]") {
    MockAdtSession mock;
    Enqueue(mock, 404, "");
    Enqueue(mock, 200, std::string(kNotExtensible) +
                           "define table t { g : include i with suffix _1; h : include i with suffix _2; }");
    Enqueue(mock, 200, "define structure i { a : abap.char(1); }");
    Enqueue(mock, 200, Elements());
    auto result = GetTableDefinition(mock, "T");
    REQUIRE(result.IsOk());
    CHECK(result.Value().fields.size() == 2);
    CHECK(mock.GetCallCount() == 4);
}

// A 404 that proves nothing does not prove that the customer never created the include.
TEST_CASE("GetTableDefinition: a customer include with an unclear 404 is named", "[adt][ddic]") {
    const auto body = GENERATE(std::string(), std::string("Not Found"), std::string("<html/>"));
    MockAdtSession mock;
    Enqueue(mock, 404, "");
    Enqueue(mock, 200, std::string(kNotExtensible) + "define table t { a : abap.char(1); include ci_t; }");
    Enqueue(mock, 404, body);
    auto result = GetTableDefinition(mock, "T");
    REQUIRE(result.IsOk());
    CHECK(result.Value().unresolved_includes.empty());  // not a failed read
    CHECK(result.Value().unconfirmed_includes == std::vector<std::string>{"CI_T"});
    CHECK(DescribeTableGaps(result.Value()).size() == 1);
    CHECK(TableInfoToJson(result.Value()).at("unconfirmed_includes").size() == 1);
}

TEST_CASE("GetTableDefinition: a cyclic include ends", "[adt][ddic]") {
    MockAdtSession mock;
    Enqueue(mock, 404, "");
    Enqueue(mock, 200, std::string(kNotExtensible) + "define table t { a : abap.char(1); include t; }");
    auto result = GetTableDefinition(mock, "t");
    REQUIRE(result.IsOk());
    CHECK(result.Value().fields.size() == 1);
    CHECK(result.Value().unresolved_includes == std::vector<std::string>{"T"});
}

TEST_CASE("GetTableDefinition: a dead session ends the read", "[adt][ddic]") {
    MockAdtSession mock;
    Enqueue(mock, 404, "");
    Enqueue(mock, 200, std::string(kNotExtensible) + "define table t { include i; a : zelem; }");
    SECTION("on an include") { Enqueue(mock, 401, ""); }
    SECTION("on a data element") {
        Enqueue(mock, 200, std::string(kNotExtensible) + "define structure i { b : abap.char(1); }");
        Enqueue(mock, 401, "");
    }
    auto result = GetTableDefinition(mock, "T");
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::Authentication);
}

TEST_CASE("GetTableDefinition: data elements without details are named", "[adt][ddic]") {
    MockAdtSession mock;
    Enqueue(mock, 404, "");
    Enqueue(mock, 200, std::string(kNotExtensible) + "define table t { a : zmissing; b : zold; r : reference to data; }");
    Enqueue(mock, 404, kMissingObject);
    Enqueue(mock, 200, "<other:layout xmlns:other=\"urn:x\"/>");
    auto result = GetTableDefinition(mock, "T");
    REQUIRE(result.IsOk());
    CHECK(result.Value().unresolved_types == std::vector<std::string>{"ZMISSING", "ZOLD"});
}

TEST_CASE("GetTableRaw: encodes the name and falls back", "[adt][ddic]") {
    MockAdtSession mock;
    Enqueue(mock, 404, "");
    Enqueue(mock, 200, "<blue/>");
    auto result = GetTableRaw(mock, "/BI0/ATCT");
    REQUIRE(result.IsOk());
    CHECK(result.Value() == "<blue/>");
    CHECK(mock.GetCalls()[0].path == "/sap/bc/adt/ddic/tables/%2FBI0%2FATCT");
    CHECK(mock.GetCalls()[1].path == "/sap/bc/adt/ddic/structures/%2FBI0%2FATCT");
}

TEST_CASE("GetTableDefinition: sends correct URI", "[adt][ddic]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, "<tabl:table xmlns:tabl=\"http://www.sap.com/adt/ddic/tables\" "
                  "xmlns:adtcore=\"http://www.sap.com/adt/core\" "
                  "adtcore:name=\"MARA\">"
                  "<tabl:field adtcore:name=\"MATNR\" tabl:type=\"MATNR\"/></tabl:table>"}));

    auto result = GetTableDefinition(mock, "MARA");
    REQUIRE(result.IsOk());

    REQUIRE(mock.GetCallCount() == 1);
    CHECK(mock.GetCalls()[0].path == "/sap/bc/adt/ddic/tables/MARA");
}

// ===========================================================================
// GetCdsSource
// ===========================================================================

TEST_CASE("GetCdsSource: returns CDS source text", "[adt][ddic]") {
    MockAdtSession mock;
    std::string cds_source = "@AbapCatalog.sqlViewName: 'ZSQL_VIEW'\n"
                             "define view ZCDS_TEST as select from sflight {\n"
                             "  key carrid,\n"
                             "  key connid\n"
                             "}\n";
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, cds_source}));

    auto result = GetCdsSource(mock, "ZCDS_TEST");
    REQUIRE(result.IsOk());
    CHECK(result.Value() == cds_source);
}

TEST_CASE("GetCdsSource: sends correct URI", "[adt][ddic]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "source"}));

    auto result = GetCdsSource(mock, "ZCDS_VIEW");
    REQUIRE(result.IsOk());

    REQUIRE(mock.GetCallCount() == 1);
    CHECK(mock.GetCalls()[0].path == "/sap/bc/adt/ddic/ddl/sources/ZCDS_VIEW/source/main");
    CHECK(mock.GetCalls()[0].headers.at("Accept") == "text/plain");
}

TEST_CASE("GetCdsSource: 404 returns NotFound", "[adt][ddic]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, ""}));

    auto result = GetCdsSource(mock, "ZNONEXISTENT");
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::NotFound);
}

TEST_CASE("GetCdsSource: HTTP error propagated", "[adt][ddic]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Err(
        Error{"Get", "", std::nullopt, "timeout", std::nullopt}));

    auto result = GetCdsSource(mock, "ZCDS_VIEW");
    REQUIRE(result.IsErr());
}

// ===========================================================================
// GetTableDefinition: blue:blueSource fallback (TABL/DT DDL source format)
// ===========================================================================

TEST_CASE("GetTableDefinition: blueSource falls back to DDL source", "[adt][ddic]") {
    MockAdtSession mock;
    auto xml = LoadFixture("ddic/table_sflight_bluesource.xml");
    auto ddl = LoadFixture("ddic/table_sflight_source.abap");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, ddl}));

    auto result = GetTableDefinition(mock, "SFLIGHT", /*resolve_types=*/false);
    REQUIRE(result.IsOk());

    auto& table = result.Value();
    CHECK(table.name == "SFLIGHT");
    CHECK(table.description == "Flug");

    // 14 fields: mandt carrid connid fldate price currency planetype
    //            seatsmax seatsocc paymentsum seatsmax_b seatsocc_b seatsmax_f seatsocc_f
    REQUIRE(table.fields.size() == 14);

    CHECK(table.fields[0].name == "mandt");
    CHECK(table.fields[0].type == "s_mandt");
    CHECK(table.fields[0].key_field);

    CHECK(table.fields[1].name == "carrid");
    CHECK(table.fields[1].key_field);

    CHECK(table.fields[3].name == "fldate");
    CHECK(table.fields[3].key_field);

    CHECK(table.fields[4].name == "price");
    CHECK(table.fields[4].type == "s_price");
    CHECK_FALSE(table.fields[4].key_field);

    // Second GET goes to /source/main
    REQUIRE(mock.GetCallCount() == 2);
    CHECK(mock.GetCalls()[1].path == "/sap/bc/adt/ddic/tables/SFLIGHT/source/main");
    CHECK(mock.GetCalls()[1].headers.at("Accept") == "text/plain");
}

TEST_CASE("GetTableDefinition: a DDL source that cannot be read is an error", "[adt][ddic]") {
    MockAdtSession mock;
    auto xml = LoadFixture("ddic/table_sflight_bluesource.xml");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({500, {}, ""}));

    auto result = GetTableDefinition(mock, "SFLIGHT", /*resolve_types=*/false);
    REQUIRE(result.IsErr());  // not a table without columns
    CHECK(result.Error().http_status == 500);
}

TEST_CASE("GetTableDefinition: an answer without DDL is an error", "[adt][ddic]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("ddic/table_sflight_bluesource.xml")}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<html>Logon</html>"}));
    CHECK(GetTableDefinition(mock, "SFLIGHT", /*resolve_types=*/false).IsErr());
}

// ===========================================================================
// GetTableDefinition: data element type resolution (resolve_types=true)
// ===========================================================================

namespace {

std::string MakeDataElementXml(const std::string& name,
                                const std::string& description,
                                int length,
                                int decimals = 0,
                                const std::string& abap_type = "") {
    std::string dtel_body =
        "<dtel:dataTypeLength>" + std::to_string(length) + "</dtel:dataTypeLength>"
        "<dtel:dataTypeDecimals>" + std::to_string(decimals) + "</dtel:dataTypeDecimals>";
    if (!abap_type.empty())
        dtel_body += "<dtel:dataType>" + abap_type + "</dtel:dataType>";
    return "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
           "<blue:wbobj adtcore:name=\"" + name + "\""
           " adtcore:description=\"" + description + "\""
           " xmlns:blue=\"http://www.sap.com/wbobj/dictionary/dtel\""
           " xmlns:adtcore=\"http://www.sap.com/adt/core\">"
           "<dtel:dataElement xmlns:dtel=\"http://www.sap.com/adt/dictionary/dataelements\">"
           + dtel_body +
           "</dtel:dataElement>"
           "</blue:wbobj>";
}

} // anonymous namespace

TEST_CASE("GetTableDefinition: resolve_types fetches data elements for DDL fields",
          "[adt][ddic][resolve]") {
    MockAdtSession mock;
    auto xml = LoadFixture("ddic/table_sflight_bluesource.xml");
    std::string ddl =
        "@AbapCatalog.enhancement.category : #NOT_EXTENSIBLE\n"
        "define table ztest {\n"
        "  key mandt  : s_mandt not null;\n"
        "      carrid : s_carr_id not null;\n"
        "}\n";
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));       // table XML
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, ddl}));       // DDL source
    // Data elements are fetched in alphabetical order (std::set iteration).
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(                         // s_carr_id (alpha-first)
        {200, {}, MakeDataElementXml("S_CARR_ID", "Airline code", 3)}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(                         // s_mandt (alpha-second)
        {200, {}, MakeDataElementXml("S_MANDT", "Client", 3)}));

    auto result = GetTableDefinition(mock, "ZTEST", /*resolve_types=*/true);
    REQUIRE(result.IsOk());

    const auto& fields = result.Value().fields;
    REQUIRE(fields.size() == 2);

    // mandt: length and description from data element
    REQUIRE(fields[0].length.has_value());
    CHECK(*fields[0].length == 3);
    CHECK(fields[0].description == "Client");

    // carrid: same
    REQUIRE(fields[1].length.has_value());
    CHECK(*fields[1].length == 3);
    CHECK(fields[1].description == "Airline code");

    // 4 GET calls total: table + DDL source + 2 data elements
    CHECK(mock.GetCallCount() == 4);
}

TEST_CASE("GetTableDefinition: resolve_types resolves description from a real captured "
          "data-element response",
          "[adt][ddic][resolve]") {
    // Regression test: the synthetic MakeDataElementXml fixture above passed
    // even when EnrichFieldsFromDataElements' live requests were silently
    // failing end-to-end (missing/wrong Accept header — see ddic.cpp) — a
    // real captured response is what actually caught it.
    MockAdtSession mock;
    auto table_xml = LoadFixture("ddic/table_sflight_bluesource.xml");
    std::string ddl =
        "@AbapCatalog.enhancement.category : #NOT_EXTENSIBLE\n"
        "define table ztest {\n"
        "  key mandt : as4local not null;\n"
        "}\n";
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, table_xml}));  // table XML
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, ddl}));        // DDL source
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, LoadFixture("ddic/dataelement_as4local.xml")}));           // real captured

    auto result = GetTableDefinition(mock, "ZTEST", /*resolve_types=*/true);
    REQUIRE(result.IsOk());
    REQUIRE(result.Value().fields.size() == 1);
    CHECK(result.Value().fields[0].description == "Aktivierungsstand eines Repository-Objektes");
    REQUIRE(result.Value().fields[0].length.has_value());
    CHECK(*result.Value().fields[0].length == 1);
}

TEST_CASE("GetTableDefinition: resolve_types=false skips data element fetches",
          "[adt][ddic][resolve]") {
    MockAdtSession mock;
    auto xml = LoadFixture("ddic/table_sflight_bluesource.xml");
    std::string ddl =
        "@AbapCatalog.enhancement.category : #NOT_EXTENSIBLE\n"
        "define table ztest {\n"
        "  key mandt  : s_mandt not null;\n"
        "      carrid : s_carr_id not null;\n"
        "}\n";
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, ddl}));

    auto result = GetTableDefinition(mock, "ZTEST", /*resolve_types=*/false);
    REQUIRE(result.IsOk());

    const auto& fields = result.Value().fields;
    REQUIRE(fields.size() == 2);
    CHECK_FALSE(fields[0].length.has_value());
    CHECK(fields[0].description.empty());
    CHECK_FALSE(fields[1].length.has_value());

    // Only 2 GET calls: table + DDL source, no data element lookups
    CHECK(mock.GetCallCount() == 2);
}

TEST_CASE("GetTableDefinition: resolve_types extracts length from abap.* built-in types",
          "[adt][ddic][resolve]") {
    MockAdtSession mock;
    auto xml = LoadFixture("ddic/table_sflight_bluesource.xml");
    std::string ddl =
        "@AbapCatalog.enhancement.category : #NOT_EXTENSIBLE\n"
        "define table ztest {\n"
        "  key mandt  : s_mandt not null;\n"
        "      amount : abap.curr(15,2);\n"
        "      descr  : abap.sstring(255);\n"
        "      cnt    : abap.int4;\n"
        "}\n";
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, ddl}));
    // Only s_mandt needs a data element lookup; abap.* types don't
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, MakeDataElementXml("S_MANDT", "Client", 3)}));

    auto result = GetTableDefinition(mock, "ZTEST", /*resolve_types=*/true);
    REQUIRE(result.IsOk());

    const auto& fields = result.Value().fields;
    REQUIRE(fields.size() == 4);

    // abap.curr(15,2) → length=15, decimals=2
    REQUIRE(fields[1].length.has_value());
    CHECK(*fields[1].length == 15);
    REQUIRE(fields[1].decimals.has_value());
    CHECK(*fields[1].decimals == 2);

    // abap.sstring(255) → length=255
    REQUIRE(fields[2].length.has_value());
    CHECK(*fields[2].length == 255);

    // abap.int4 (no params) → length stays empty
    CHECK_FALSE(fields[3].length.has_value());

    // 3 GET calls: table + DDL + s_mandt only (no calls for abap.* types)
    CHECK(mock.GetCallCount() == 3);
}

TEST_CASE("GetTableDefinition: resolve_types deduplicates repeated data element types",
          "[adt][ddic][resolve]") {
    MockAdtSession mock;
    auto xml = LoadFixture("ddic/table_sflight_bluesource.xml");
    std::string ddl =
        "@AbapCatalog.enhancement.category : #NOT_EXTENSIBLE\n"
        "define table ztest {\n"
        "  key mandt  : s_mandt not null;\n"
        "      f1     : s_mandt not null;\n"  // same type as mandt
        "      f2     : s_mandt not null;\n"
        "}\n";
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, ddl}));
    // Only one data element call for s_mandt (deduplicated)
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, MakeDataElementXml("S_MANDT", "Client", 3)}));

    auto result = GetTableDefinition(mock, "ZTEST", /*resolve_types=*/true);
    REQUIRE(result.IsOk());

    const auto& fields = result.Value().fields;
    REQUIRE(fields.size() == 3);
    // All three fields share the same data element → all get enriched
    for (const auto& f : fields) {
        REQUIRE(f.length.has_value());
        CHECK(*f.length == 3);
        CHECK(f.description == "Client");
    }

    // 3 GET calls: table + DDL + s_mandt once (not 3 times)
    CHECK(mock.GetCallCount() == 3);
}

TEST_CASE("GetTableDefinition: resolve_types is default (no third arg = resolve)",
          "[adt][ddic][resolve]") {
    MockAdtSession mock;
    auto xml = LoadFixture("ddic/table_sflight_bluesource.xml");
    std::string ddl = "@AbapCatalog.enhancement.category : #NOT_EXTENSIBLE\n"
                      "define table ztest {\n  key mandt : s_mandt not null;\n}\n";
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, ddl}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, MakeDataElementXml("S_MANDT", "Client", 3)}));

    // No third argument → should default to resolve_types=true
    auto result = GetTableDefinition(mock, "ZTEST");
    REQUIRE(result.IsOk());
    REQUIRE(result.Value().fields.size() == 1);
    REQUIRE(result.Value().fields[0].length.has_value());
    CHECK(*result.Value().fields[0].length == 3);
}

TEST_CASE("GetTableDefinition: blueSource DDL with abap built-in dotted types", "[adt][ddic]") {
    MockAdtSession mock;
    auto xml = LoadFixture("ddic/table_sflight_bluesource.xml");
    // DDL with abap.* built-in types — previously truncated to "abap"; now
    // resolve_types=false so no data element calls, just type parsing.
    std::string ddl =
        "@AbapCatalog.tableCategory : #TRANSPARENT\n"
        "define table ztypes_test {\n"
        "  key mandt   : s_mandt not null;\n"
        "      descr   : abap.sstring(255);\n"
        "      raw_val : abap.rawstring(0);\n"
        "      amount  : abap.curr(15,2);\n"
        "      counter : abap.int4;\n"
        "}\n";
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, ddl}));

    auto result = GetTableDefinition(mock, "ZTYPES_TEST", /*resolve_types=*/false);
    REQUIRE(result.IsOk());

    auto& fields = result.Value().fields;
    REQUIRE(fields.size() == 5);

    CHECK(fields[0].name == "mandt");
    CHECK(fields[0].type == "s_mandt");
    CHECK(fields[0].key_field);

    CHECK(fields[1].name == "descr");
    CHECK(fields[1].type == "abap.sstring(255)");
    CHECK_FALSE(fields[1].key_field);

    CHECK(fields[2].name == "raw_val");
    CHECK(fields[2].type == "abap.rawstring(0)");

    CHECK(fields[3].name == "amount");
    CHECK(fields[3].type == "abap.curr(15,2)");

    CHECK(fields[4].name == "counter");
    CHECK(fields[4].type == "abap.int4");
}

TEST_CASE("GetTableDefinition: blueSource delivery_class parsed from DDL annotation",
          "[adt][ddic]") {
    MockAdtSession mock;
    auto xml = LoadFixture("ddic/table_sflight_bluesource.xml");
    auto ddl = LoadFixture("ddic/table_sflight_source.abap");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, ddl}));

    auto result = GetTableDefinition(mock, "SFLIGHT", /*resolve_types=*/false);
    REQUIRE(result.IsOk());
    CHECK(result.Value().delivery_class == "A");
}

TEST_CASE("GetTableDefinition: blueSource DDL without deliveryClass leaves it empty",
          "[adt][ddic]") {
    MockAdtSession mock;
    auto xml = LoadFixture("ddic/table_sflight_bluesource.xml");
    std::string ddl =
        "@AbapCatalog.enhancement.category : #NOT_EXTENSIBLE\n"
        "define table ztest {\n"
        "  key mandt : s_mandt not null;\n"
        "}\n";
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, ddl}));

    auto result = GetTableDefinition(mock, "ZTEST", /*resolve_types=*/false);
    REQUIRE(result.IsOk());
    CHECK(result.Value().delivery_class.empty());
}

TEST_CASE("GetTableDefinition: blueSource DDL source parses check_table from FK clause",
          "[adt][ddic]") {
    MockAdtSession mock;
    auto xml = LoadFixture("ddic/table_sflight_bluesource.xml");
    auto ddl = LoadFixture("ddic/table_sflight_source.abap");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, ddl}));

    auto result = GetTableDefinition(mock, "SFLIGHT", /*resolve_types=*/false);
    REQUIRE(result.IsOk());
    const auto& fields = result.Value().fields;
    REQUIRE(fields.size() == 14);

    CHECK(fields[0].name == "mandt");
    CHECK(fields[0].check_table == "T000");   // with foreign key [0..*,1] t000

    CHECK(fields[1].name == "carrid");
    CHECK(fields[1].check_table == "SCARR");  // with foreign key scarr (no brackets)

    CHECK(fields[2].name == "connid");
    CHECK(fields[2].check_table == "SPFLI");

    CHECK(fields[3].name == "fldate");
    CHECK(fields[3].check_table.empty());     // no FK

    CHECK(fields[5].name == "currency");
    CHECK(fields[5].check_table == "SCURX");

    CHECK(fields[6].name == "planetype");
    CHECK(fields[6].check_table == "SAPLANE");
}

TEST_CASE("GetTableDefinition: resolve_types extracts abap_type from data element",
          "[adt][ddic][resolve]") {
    MockAdtSession mock;
    auto xml = LoadFixture("ddic/table_sflight_bluesource.xml");
    std::string ddl =
        "@AbapCatalog.enhancement.category : #NOT_EXTENSIBLE\n"
        "define table ztest {\n"
        "  key carrid : s_carr_id not null;\n"
        "}\n";
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, ddl}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, MakeDataElementXml("S_CARR_ID", "Airline code", 3, 0, "CHAR")}));

    auto result = GetTableDefinition(mock, "ZTEST", /*resolve_types=*/true);
    REQUIRE(result.IsOk());
    const auto& fields = result.Value().fields;
    REQUIRE(fields.size() == 1);
    CHECK(fields[0].abap_type == "CHAR");
    CHECK(fields[0].description == "Airline code");
}


// ===========================================================================
// SAP reports a node it cannot render as a pseudo-entry with an empty
// OBJECT_TYPE and the message in OBJECT_NAME, rather than as an error. Passing
// it through made "Error loading node:" appear as an object in the listing.
// ===========================================================================

TEST_CASE("ListPackageContents: drops nodes SAP could not render",
          "[adt][ddic]") {
    MockAdtSession mock;
    const std::string xml = R"(<?xml version="1.0" encoding="utf-8"?>
        <asx:abap xmlns:asx="http://www.sap.com/abapxml"><asx:values><DATA><TREE_CONTENT>
          <SEU_ADT_REPOSITORY_OBJ_NODE>
            <OBJECT_TYPE>CLAS/OC</OBJECT_TYPE>
            <OBJECT_NAME>ZCL_REAL</OBJECT_NAME>
            <OBJECT_URI>/sap/bc/adt/oo/classes/zcl_real</OBJECT_URI>
            <DESCRIPTION>A real class</DESCRIPTION>
          </SEU_ADT_REPOSITORY_OBJ_NODE>
          <SEU_ADT_REPOSITORY_OBJ_NODE>
            <OBJECT_TYPE/>
            <OBJECT_NAME>Error loading node:</OBJECT_NAME>
            <OBJECT_URI/>
            <DESCRIPTION/>
          </SEU_ADT_REPOSITORY_OBJ_NODE>
        </TREE_CONTENT></DATA></asx:values></asx:abap>)";
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    std::vector<PackageTreeGap> gaps;
    auto result = ListPackageContents(mock, "ZTEST_PKG", true, &gaps);
    REQUIRE(result.IsOk());
    REQUIRE(result.Value().size() == 1);
    CHECK(result.Value()[0].object_name == "ZCL_REAL");
    // ... but the caller learns that something is missing.
    REQUIRE(DescribePackageGaps(gaps).size() == 1);
    CHECK(DescribePackageGaps(gaps)[0].find("ZTEST_PKG") != std::string::npos);
    for (const auto& entry : result.Value()) {
        CHECK(!entry.object_type.empty());
    }
}

TEST_CASE("TableInfoToJson: a field carries the fixed values of its domain", "[adt][ddic]") {
    TableInfo table;
    TableField field;
    field.name = "STATUS";
    DomainFixValue open;
    open.low = "O";
    open.text = "Open";
    DomainFixValue range;
    range.low = "1";
    range.high = "5";
    field.fixed_values = {open, range};
    table.fields.push_back(field);
    table.fields.push_back(TableField{});

    const auto json = TableInfoToJson(table);
    CHECK(json["fields"][0]["fixed_values"] ==
          nlohmann::json::parse(R"([{"low":"O","text":"Open"},{"low":"1","high":"5"}])"));
    CHECK_FALSE(json["fields"][1].contains("fixed_values"));
}

TEST_CASE("GetTableDefinition: an answer that is no data element leaves the type unresolved",
          "[adt][ddic]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, ""}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, "@AbapCatalog.enhancement.category : #NOT_EXTENSIBLE\n"
                  "define structure zs { status : zstatus; }"}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<html><body>Logon</body></html>"}));
    auto result = GetTableDefinition(mock, "ZS");
    REQUIRE(result.IsOk());
    CHECK(result.Value().unresolved_types == std::vector<std::string>{"ZSTATUS"});
}

TEST_CASE("GetTableDefinition: fixed values that could not be read are not absent",
          "[adt][ddic]") {
    const std::string source = "@AbapCatalog.enhancement.category : #NOT_EXTENSIBLE\n"
                               "define structure zs { status : zstatus; }";
    const std::string data_element =
        R"(<blue:wbobj xmlns:blue="http://www.sap.com/wbobj/dictionary/dtel"
             xmlns:dtel="http://www.sap.com/adt/dictionary/dataelements"><dtel:dataElement>
           <dtel:typeKind>domain</dtel:typeKind><dtel:typeName>ZSTATUS_D</dtel:typeName>
           <dtel:dataType>CHAR</dtel:dataType><dtel:dataTypeLength>1</dtel:dataTypeLength>
           </dtel:dataElement></blue:wbobj>)";
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, ""}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, source}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, data_element}));
    SECTION("the release has no domains route, or the read fails") {
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({GENERATE(404, 500), {}, ""}));
        auto result = GetTableDefinition(mock, "ZS");
        REQUIRE(result.IsOk());
        CHECK(result.Value().unresolved_types.empty());
        CHECK(TableInfoToJson(result.Value())["unresolved_domains"] ==
              nlohmann::json::parse(R"(["ZSTATUS_D"])"));
        REQUIRE(DescribeTableGaps(result.Value()).size() == 1);
        CHECK(DescribeTableGaps(result.Value())[0].find("ZSTATUS_D") != std::string::npos);
    }
    SECTION("the session is gone") {
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({401, {}, ""}));
        CHECK(GetTableDefinition(mock, "ZS").IsErr());
    }
}

TEST_CASE("GetTableDefinition: a lookup that failed is told from one that SAP does not serve",
          "[adt][ddic]") {
    const std::string source = "@AbapCatalog.enhancement.category : #NOT_EXTENSIBLE\n"
                               "define structure zs { status : zstatus; include zinc; }";
    const auto status = GENERATE(404, 500, 200);  // 200: with a body that is no answer
    CAPTURE(status);
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, ""}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, source}));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({status, {}, "<html/>"}));  // ZINC
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({status, {}, "<html/>"}));  // zstatus
    auto result = GetTableDefinition(mock, "ZS");
    REQUIRE(result.IsOk());
    CHECK(result.Value().unresolved_includes == std::vector<std::string>{"ZINC"});
    CHECK(result.Value().unresolved_types == std::vector<std::string>{"ZSTATUS"});
    CHECK(result.Value().failed_lookups ==
          (status == 404 ? std::vector<std::string>{}
                         : std::vector<std::string>{"ZINC", "ZSTATUS"}));
}

TEST_CASE("ListPackageTree: tells the kinds of gaps, and what was listed completely",
          "[adt][ddic][tree]") {
    const auto answer = [](const std::string& xml) {
        return Result<HttpResponse, Error>::Ok({200, {}, xml});
    };
    MockAdtSession mock;
    mock.EnqueuePost(answer(MakeNodeStructureXml(
        {{"DEVC/K", "ZA", "/a"}, {"DEVC/K", "ZB", "/b"}, {"DEVC/K", "ZC", "/c"}})));
    mock.EnqueuePost(answer(MakeNodeStructureXml({{"DEVC/K", "ZDEEP", "/d"}})));
    mock.EnqueuePost(answer(MakeNodeStructureXml({{"", "Error loading node:", ""}})));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({500, {}, ""}));

    PackageTreeOptions options;
    options.root_package = "ZROOT";
    options.max_depth = 2;
    std::vector<PackageTreeGap> gaps;
    std::vector<std::string> listed;
    REQUIRE(ListPackageTree(mock, options, &gaps, &listed).IsOk());
    CHECK(listed == std::vector<std::string>{"ZROOT", "ZA"});
    REQUIRE(gaps.size() == 3);
    CHECK(gaps[0].package == "ZDEEP");
    CHECK(gaps[0].kind == PackageTreeGap::Kind::BelowMaxDepth);
    CHECK(gaps[1].package == "ZB");
    CHECK(gaps[1].kind == PackageTreeGap::Kind::Unrendered);
    CHECK(gaps[2].package == "ZC");
    CHECK(gaps[2].kind == PackageTreeGap::Kind::Unreadable);
}

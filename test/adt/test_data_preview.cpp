#include <erpl_adt/adt/data_preview.hpp>
#include <erpl_adt/adt/preview_target.hpp>
#include <erpl_adt/mcp/data_preview_tool.hpp>

#include "../../test/mocks/mock_adt_session.hpp"

#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <sstream>

using namespace erpl_adt;
using erpl_adt::testing::MockAdtSession;

namespace {

std::string TableXml(const std::string& first = "000") {
    return R"(<?xml version="1.0" encoding="utf-8"?>
<dataPreview:tableData xmlns:dataPreview="http://www.sap.com/adt/dataPreview">
 <dataPreview:totalRows>2</dataPreview:totalRows>
 <dataPreview:columns>
  <dataPreview:metadata dataPreview:name="MANDT" dataPreview:type="C" dataPreview:description="Client" dataPreview:keyAttribute="true"/>
  <dataPreview:dataSet><dataPreview:data>)" + first + R"(</dataPreview:data><dataPreview:data>001</dataPreview:data></dataPreview:dataSet>
 </dataPreview:columns>
 <dataPreview:columns>
  <dataPreview:metadata dataPreview:name="MTEXT" dataPreview:type="C"/>
  <dataPreview:dataSet><dataPreview:data>SAP SE</dataPreview:data><dataPreview:data/></dataPreview:dataSet>
 </dataPreview:columns>
</dataPreview:tableData>)";
}

Result<HttpResponse, Error> Http(int status, const std::string& body = "") {
    return Result<HttpResponse, Error>::Ok({status, {}, body});
}

// Captured from an ABAP platform 2023 trial (A4H).
std::string Captured(const std::string& name) {
    std::string file = __FILE__;
    const auto test_dir = file.substr(0, file.find_last_of("/\\"));  // .../test/adt (either separator)
    file = test_dir.substr(0, test_dir.find_last_of("/\\")) + "/testdata/datapreview/" + name;
    std::ifstream in(file, std::ios::binary);
    REQUIRE(in.good());
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

Result<HttpResponse, Error> Unknown() { return Http(400, Captured("unknown_table.xml")); }

}  // namespace

TEST_CASE("data preview: the statement is built from checked names and quoted values",
          "[adt][preview]") {
    PreviewQuery query;
    query.table = "/bic/azsales2";
    query.columns = {"matnr", "/BIC/ZQTY", "0CALDAY"};
    query.where = {{"matnr", "A'B"}, {"langu", "E"}};
    auto sql = BuildPreviewStatement(query);
    REQUIRE(sql.IsOk());
    CHECK(sql.Value() ==
          "SELECT MATNR,\n  /BIC/ZQTY,\n  0CALDAY\n  FROM /BIC/AZSALES2\n"
          "  WHERE MATNR =\n'A''B'\n  AND LANGU =\n'E'");

    for (const std::string bad : {"T000 WHERE 1", "T000;", "A*", "", "T000 UNION SELECT"}) {
        PreviewQuery q;
        q.table = bad;
        CHECK(BuildPreviewStatement(q).IsErr());
        q.table = "T000";
        q.columns = {bad};
        CHECK(BuildPreviewStatement(q).IsErr());
        q.columns.clear();
        q.where = {{bad, "1"}};
        CHECK(BuildPreviewStatement(q).IsErr());
    }
    PreviewQuery q;
    q.table = "T000";
    q.where = {{"MANDT", "1\n OR 1 = 1"}};
    CHECK(BuildPreviewStatement(q).IsErr());
    q.where.clear();
    for (int rows : {0, -1, kMaxPreviewRows + 1}) {
        q.rows = rows;
        CHECK(BuildPreviewStatement(q).IsErr());
    }
}

TEST_CASE("data preview: many keys at once, in pages by key", "[adt][preview]") {
    PreviewQuery query;
    query.table = "RSTRANFIELD";
    query.where = {{"OBJVERS", "A"}};
    query.one_of = PreviewChoice{"tranid", {"T1", "T'2"}};
    query.after = PreviewFilter{"tranid", "T0"};
    query.order_by = "tranid";
    const auto sql = BuildPreviewStatement(query);
    REQUIRE(sql.IsOk());
    INFO(sql.Value());
    std::string flat = sql.Value();
    std::replace(flat.begin(), flat.end(), '\n', ' ');
    flat.erase(std::unique(flat.begin(), flat.end(),
                           [](char a, char b) { return a == ' ' && b == ' '; }),
               flat.end());
    CHECK(flat.find("TRANID > 'T0'") != std::string::npos);
    CHECK(flat.find("'T1'") < flat.find("'T''2'"));
    CHECK(flat.find("'T''2'") != std::string::npos);
    CHECK(flat.find(" ORDER BY TRANID") != std::string::npos);

    for (const std::string bad : {"A B", "A;", "A*"}) {
        auto q = query;
        q.order_by = bad;
        CHECK(BuildPreviewStatement(q).IsErr());
        q = query;
        q.after->field = bad;
        CHECK(BuildPreviewStatement(q).IsErr());
        q = query;
        q.one_of->field = bad;
        CHECK(BuildPreviewStatement(q).IsErr());
    }
    query.one_of->values = {"T1\n OR 1 = 1"};
    CHECK(BuildPreviewStatement(query).IsErr());
}

TEST_CASE("data preview: columns of the answer become rows", "[adt][preview]") {
    MockAdtSession mock;
    mock.EnqueuePost(Http(200, TableXml()));
    PreviewQuery query;
    query.table = "t000";
    auto read = ReadDataPreview(mock, query);
    REQUIRE(read.IsOk());
    const auto& data = read.Value();
    REQUIRE(data.columns.size() == 2);
    CHECK(data.columns[0].name == "MANDT");
    CHECK(data.columns[0].key);
    REQUIRE(data.rows.size() == 2);
    CHECK(data.rows[0] == std::vector<std::string>{"000", "SAP SE"});
    CHECK(data.rows[1] == std::vector<std::string>{"001", ""});
    CHECK(data.total_rows == 2);
    REQUIRE(mock.PostCallCount() == 1);
    CHECK(mock.PostCalls()[0].path == "/sap/bc/adt/datapreview/freestyle?rowNumber=100");
    CHECK(mock.PostCalls()[0].content_type == "text/plain");
}

TEST_CASE("data preview: a release without freestyle is asked on the ddic route",
          "[adt][preview]") {
    MockAdtSession mock;
    mock.EnqueuePost(Http(404));
    mock.EnqueuePost(Http(200, TableXml()));
    PreviewQuery query;
    query.table = "/BI0/PCUSTOMER";
    query.rows = 5;
    REQUIRE(ReadDataPreview(mock, query).IsOk());
    CHECK(mock.PostCalls()[1].path ==
          "/sap/bc/adt/datapreview/ddic?rowNumber=5&ddicEntityName=%2FBI0%2FPCUSTOMER");
}

TEST_CASE("data preview: refusals and unreadable answers are errors", "[adt][preview]") {
    MockAdtSession mock;
    PreviewQuery query;
    query.table = "T000";
    mock.EnqueuePost(Http(403, "<exc:exception xmlns:exc=\"x\"><message>No authorization"
                               "</message></exc:exception>"));
    auto denied = ReadDataPreview(mock, query);
    REQUIRE(denied.IsErr());
    CHECK(denied.Error().category == ErrorCategory::Authorization);

    mock.EnqueuePost(Http(200, "<html/>"));
    CHECK(ReadDataPreview(mock, query).IsErr());
}

TEST_CASE("preview tables: BW objects are mapped to their generated tables", "[adt][preview]") {
    const auto first = [](PreviewKind kind, const std::string& name, const std::string& part = "") {
        auto tables = PreviewTables(kind, name, part);
        REQUIRE(tables.IsOk());
        return tables.Value().front().table;
    };
    CHECK(first(PreviewKind::Adso, "zsales") == "/BIC/AZSALES2");
    CHECK(first(PreviewKind::Adso, "ZSALES", "inbound") == "/BIC/AZSALES1");
    CHECK(first(PreviewKind::Adso, "ZSALES", "changelog") == "/BIC/AZSALES3");
    CHECK(first(PreviewKind::Adso, "0D_NW_SO") == "/BI0/AD_NW_SO2");
    CHECK(first(PreviewKind::Adso, "/ACME/SALES") == "/ACME/ASALES2");
    CHECK(first(PreviewKind::InfoObject, "0CUSTOMER") == "/BI0/PCUSTOMER");
    CHECK(first(PreviewKind::InfoObject, "0CUSTOMER", "texts") == "/BI0/TCUSTOMER");
    CHECK(first(PreviewKind::InfoObject, "ZMAT", "time-dependent") == "/BIC/QZMAT");
    CHECK(first(PreviewKind::InfoObject, "/ACME/MAT") == "/ACME/PMAT");
    CHECK(PreviewTables(PreviewKind::Adso, "ZSALES", "texts").IsErr());
    CHECK(PreviewTables(PreviewKind::Table, "T000", "texts").IsErr());
}

TEST_CASE("preview object: InfoObject attributes are the active version", "[adt][preview]") {
    MockAdtSession mock;
    mock.EnqueuePost(Http(200, TableXml()));
    PreviewRequest request;
    request.object = "ZMAT";
    request.type = "IOBJ";
    REQUIRE(PreviewObject(mock, request).IsOk());
    CHECK(mock.PostCalls()[0].body == "SELECT *\n  FROM /BIC/PZMAT\n  WHERE OBJVERS =\n'A'");
}

TEST_CASE("preview object: an ADSO without an active table shows inbound, and says so",
          "[adt][preview]") {
    MockAdtSession mock;
    mock.EnqueuePost(Unknown());
    mock.EnqueuePost(Http(200, TableXml()));
    PreviewRequest request;
    request.object = "ZSALES";
    request.type = "ADSO";
    auto preview = PreviewObject(mock, request);
    REQUIRE(preview.IsOk());
    CHECK(preview.Value().data.table == "/BIC/AZSALES1");
    CHECK_FALSE(preview.Value().notes.empty());
}

TEST_CASE("preview object: a refusal is not retried on other tables", "[adt][preview]") {
    MockAdtSession mock;
    mock.EnqueuePost(Http(403, "<exc:exception xmlns:exc=\"x\"><message>No authorization"
                               "</message></exc:exception>"));
    PreviewRequest request;
    request.object = "ZSALES";
    CHECK(PreviewObject(mock, request).IsErr());
    CHECK(mock.PostCallCount() == 1);
}

TEST_CASE("preview object: a name alone falls back to the ADSO of that name", "[adt][preview]") {
    MockAdtSession mock;
    mock.EnqueuePost(Unknown());
    mock.EnqueuePost(Http(200, TableXml()));
    PreviewRequest request;
    request.object = "ZSALES";
    auto preview = PreviewObject(mock, request);
    REQUIRE(preview.IsOk());
    CHECK(preview.Value().data.table == "/BIC/AZSALES2");
}

TEST_CASE("preview object: a DataSource is read from the PSA table RSTSODS names",
          "[adt][preview]") {
    const auto column = [](const std::string& name, const std::vector<std::string>& values) {
        std::string xml = "<d:columns><d:metadata d:name=\"" + name + "\"/><d:dataSet>";
        for (const auto& value : values) xml += "<d:data>" + value + "</d:data>";
        return xml + "</d:dataSet></d:columns>";
    };
    const auto object = [](const std::string& name, const std::string& system) {
        return name + std::string(30 - name.size(), ' ') + system;
    };
    MockAdtSession mock;
    mock.EnqueuePost(Http(
        200, "<d:tableData xmlns:d=\"x\">" +
                 column("USEROBJ", {object("Z_DS", "ZFILE"), object("Z_DS", "ZFILE"),
                                    object("Z_DS", "OTHER")}) +
                 column("ODSNAME_TECH", {"/BIC/B0000240000", "/BIC/B0000240001",
                                         "/BIC/B0000999000"}) +
                 column("VERSION", {"000", "001", "009"}) + "</d:tableData>"));
    mock.EnqueuePost(Http(200, TableXml()));
    PreviewRequest request;
    request.object = "Z_DS";
    request.type = "RSDS";
    request.part = "ZFILE";
    auto preview = PreviewObject(mock, request);
    REQUIRE(preview.IsOk());
    CHECK(preview.Value().data.table == "/BIC/B0000240001");
    // SAP collapses runs of blanks, even inside a literal (measured), so the
    // padded name cannot be compared there.
    CHECK(mock.PostCalls()[0].body ==
          "SELECT USEROBJ,\n  ODSNAME_TECH,\n  VERSION\n  FROM RSTSODS\n"
          "  WHERE USERAPP =\n'NEW_DS'\n  AND OBJSTAT =\n'ACT'\n  AND USEROBJ LIKE\n'Z_DS %'");
}

TEST_CASE("data preview: a value SAP would change is refused", "[adt][preview]") {
    PreviewQuery query;
    query.table = "T000";
    query.where = {{"MTEXT", "SAP  SE"}};
    auto sql = BuildPreviewStatement(query);
    REQUIRE(sql.IsErr());
    CHECK(sql.Error().message.find("blanks") != std::string::npos);
    query.where = {{"MTEXT", "SAP SE"}};
    CHECK(BuildPreviewStatement(query).IsOk());
}

TEST_CASE("preview object: a DataSource without a PSA says why", "[adt][preview]") {
    PreviewRequest request;
    request.object = "ZDS";
    request.type = "RSDS";
    request.part = "ERPCLNT100";
    MockAdtSession mock;
    mock.EnqueuePost(Unknown());
    auto preview = PreviewObject(mock, request);
    REQUIRE(preview.IsErr());
    CHECK(preview.Error().message.find("PSA") != std::string::npos);

    // A read that failed for another reason says nothing about the PSA.
    mock.EnqueuePost(Http(500, "dump"));
    auto failed = PreviewObject(mock, request);
    REQUIRE(failed.IsErr());
    CHECK(failed.Error().message.find("PSA") == std::string::npos);
}

TEST_CASE("data preview: captured answers", "[adt][preview]") {
    auto parsed = ParseDataPreview(Captured("t000_columns.xml"));
    REQUIRE(parsed.IsOk());
    CHECK(parsed.Value().rows == std::vector<std::vector<std::string>>{{"001", "SAP SE"}});
    CHECK(parsed.Value().total_rows == 1);

    MockAdtSession mock;
    mock.EnqueuePost(Unknown());
    PreviewQuery query;
    query.table = "ZNOPE_PV_X";
    auto read = ReadDataPreview(mock, query);
    REQUIRE(read.IsErr());
    CHECK(read.Error().category == ErrorCategory::NotFound);
}

TEST_CASE("data preview: a total below the rows shown is no total", "[adt][preview]") {
    // The ddic route answers totalRows 0.
    auto xml = TableXml();
    xml.replace(xml.find("totalRows>2<"), 12, "totalRows>0<");
    auto parsed = ParseDataPreview(xml);
    REQUIRE(parsed.IsOk());
    CHECK_FALSE(parsed.Value().total_rows.has_value());
}

TEST_CASE("data preview: no line of the statement is longer than 255 characters",
          "[adt][preview]") {
    // SAP cuts a longer line and then answers "Only one SELECT statement is allowed".
    PreviewQuery query;
    query.table = "T000";
    query.where = {{"MTEXT", std::string(253, 'x')}};
    auto sql = BuildPreviewStatement(query);
    REQUIRE(sql.IsOk());
    std::istringstream lines(sql.Value());
    for (std::string line; std::getline(lines, line);) CHECK(line.size() <= 255);
    query.where = {{"MTEXT", std::string(254, 'x')}};
    CHECK(BuildPreviewStatement(query).IsErr());
    query.where = {{"MTEXT", std::string(200, '\'')}};
    CHECK(BuildPreviewStatement(query).IsErr());
}

TEST_CASE("preview object: a wrong column is not answered with other data", "[adt][preview]") {
    MockAdtSession mock;
    mock.EnqueuePost(Http(400, R"(<e><message>Unknown column name "REQTSN".</message></e>)"));
    mock.EnqueuePost(Http(200, TableXml()));
    PreviewRequest request;
    request.object = "ZSALES";
    request.type = "ADSO";
    request.columns = {"REQTSN"};
    CHECK(PreviewObject(mock, request).IsErr());
    CHECK(mock.PostCallCount() == 1);
}

TEST_CASE("adt_data_preview: compact text, or data, and no SQL", "[mcp][preview]") {
    MockAdtSession mock;
    ToolRegistry registry;
    RegisterDataPreviewTool(registry, mock, "sap:44300, client 001");

    mock.EnqueuePost(Http(200, TableXml(std::string(200, 'x'))));
    auto text = registry.Execute("adt_data_preview", {{"object", "T000"}, {"rows", 2}});
    REQUIRE_FALSE(text.is_error);
    const auto shown = text.content[0]["text"].get<std::string>();
    CHECK(shown.find("MANDT | MTEXT") != std::string::npos);
    CHECK(shown.find("the limit") != std::string::npos);
    CHECK(shown.find(std::string(61, 'x')) == std::string::npos);
    CHECK(text.structured.is_null());

    mock.EnqueuePost(Http(200, TableXml()));
    auto data = registry.Execute("adt_data_preview", {{"object", "T000"}, {"format", "json"}});
    REQUIRE_FALSE(data.is_error);
    CHECK(data.structured["row_count"] == 2);
    CHECK(data.structured["system"] == "sap:44300, client 001");

    const auto posts = mock.PostCallCount();
    for (const nlohmann::json& bad :
         {nlohmann::json{{"object", "T000"}, {"rows", 5000}},
          nlohmann::json{{"object", "T000"}, {"where", "1=1"}},
          nlohmann::json{{"object", "T000 WHERE x"}}, nlohmann::json::object()}) {
        CHECK(registry.Execute("adt_data_preview", bad).is_error);
    }
    CHECK(mock.PostCallCount() == posts);
}

TEST_CASE("BuildPreviewStatement: ranges and a descending order", "[adt][preview]") {
    PreviewQuery query;
    query.table = "balhdr";
    query.columns = {"lognumber"};
    query.where = {{"object", "ALERT"}};
    query.ranges = {{"tim_stmp", PreviewCompare::AtLeast, "20261231080000"},
                    {"tim_stmp", PreviewCompare::AtMost, "20261231090000"},
                    {"msg_cnt_e", PreviewCompare::Not, "000000"}};
    query.newest_first = {"tim_stmp", "lognumber"};
    const auto sql = BuildPreviewStatement(query);
    REQUIRE(sql.IsOk());
    CHECK(sql.Value() ==
          "SELECT LOGNUMBER\n  FROM BALHDR\n  WHERE OBJECT =\n'ALERT'\n"
          "  AND TIM_STMP >=\n'20261231080000'\n  AND TIM_STMP <=\n'20261231090000'\n"
          "  AND MSG_CNT_E <>\n'000000'\n"
          "  ORDER BY TIM_STMP DESCENDING,\n  LOGNUMBER DESCENDING");
}

TEST_CASE("BuildPreviewStatement: ranges and order take no SQL", "[adt][preview]") {
    PreviewQuery query;
    query.table = "BALHDR";
    query.ranges = {{"TIM_STMP", PreviewCompare::AtLeast, "1' OR '1' = '1"}};
    const auto quoted = BuildPreviewStatement(query);
    REQUIRE(quoted.IsOk());
    CHECK(quoted.Value().find("'1'' OR ''1'' = ''1'") != std::string::npos);

    query.ranges = {{"TIM_STMP OR 1", PreviewCompare::AtLeast, "1"}};
    CHECK(BuildPreviewStatement(query).IsErr());

    query.ranges.clear();
    query.newest_first = {"TIM_STMP; DELETE"};
    CHECK(BuildPreviewStatement(query).IsErr());

    query.newest_first = {"TIM_STMP"};
    query.order_by = "LOGNUMBER";
    CHECK(BuildPreviewStatement(query).IsErr());  // one order, not two
}

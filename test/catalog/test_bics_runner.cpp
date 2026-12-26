#include <erpl_adt/catalog/bics_runner.hpp>
#include <erpl_adt/mcp/tool_metadata.hpp>

#include <catch2/catch_test_macros.hpp>

#include <cstdlib>
#include <filesystem>

using namespace erpl_adt;

namespace {

class FakeRunner final : public IBicsQueryRunner {
public:
    Result<RunQueryResult, Error> Run(const RunQueryRequest& request) override {
        requests.push_back(request);
        if (error) return Result<RunQueryResult, Error>::Err(*error);
        return Result<RunQueryResult, Error>::Ok(result);
    }
    void Prepare() override { ++prepared; }
    int prepared = 0;
    std::vector<RunQueryRequest> requests;
    RunQueryResult result{"ZQ", {{"REGION", "VARCHAR"}, {"REVENUE", "DOUBLE"}}, {}, false};
    std::optional<Error> error;
};

ConnectionConfig Connection() {
    ConnectionConfig c;
    c.host = "sap.example";
    c.client = SapClient::Create("001").Value();
    c.user = "DEV";
    c.password = "s3cr'et";
    return c;
}

ToolResult Call(const std::shared_ptr<FakeRunner>& runner, const nlohmann::json& args) {
    ToolRegistry registry;
    RegisterBwRunQueryTool(registry, runner);
    return registry.Execute("bw_run_query", args);
}

} // namespace

TEST_CASE("BICS variables are read from NAME=VALUE and NAME=LOW..HIGH", "[bics]") {
    const auto parsed =
        ParseBicsVariables({"zyear=2026", "ZDATE=20260101..20260131", "ZCOUNTRY=DE", "ZTEXT=a=b"});
    REQUIRE(parsed.IsOk());
    const auto& v = parsed.Value();
    REQUIRE(v.size() == 4);
    CHECK(v[0].name == "ZYEAR");
    CHECK(v[0].op == "EQ");
    CHECK(v[0].low == "2026");
    CHECK(v[1].op == "BT");
    CHECK(v[1].low == "20260101");
    CHECK(v[1].high == "20260131");
    CHECK(v[3].low == "a=b");
    CHECK(ParseBicsVariables({"NOVALUE"}).IsErr());
    CHECK(ParseBicsVariables({"=1"}).IsErr());
}

TEST_CASE("the RFC secret takes the profile's host, sysnr and credentials", "[bics]") {
    auto parameters = BwRfcParameters(Connection());
    REQUIRE(parameters.IsOk());
    CHECK(parameters.Value().at("ashost") == "sap.example");
    CHECK(parameters.Value().at("sysnr") == "00");
    CHECK(parameters.Value().at("client") == "001");
    CHECK(parameters.Value().at("user") == "DEV");
    CHECK(parameters.Value().at("lang") == "EN");
    const auto sql = BicsSecretSql(parameters.Value());
    CHECK(sql.find("TYPE sap_rfc") != std::string::npos);
    CHECK(sql.find("PASSWD 's3cr''et'") != std::string::npos);

    auto connection = Connection();
    connection.sysnr = "42";
    CHECK(BwRfcParameters(connection, "app.example").Value().at("ashost") == "app.example");
    CHECK(BwRfcParameters(connection).Value().at("sysnr") == "42");
    CHECK(BwRfcParameters(connection, "", "07").Value().at("sysnr") == "07");

    connection.password.clear();
    CHECK(BwRfcParameters(connection).IsErr());
    connection = Connection();
    connection.auth = AuthenticationMode::Negotiate;
    CHECK(BwRfcParameters(connection).IsErr());
}

TEST_CASE("one statement runs a query with its variables and one row to spare", "[bics]") {
    RunQueryRequest request;
    request.query = "zq_sales";
    request.max_rows = 10;
    request.variables = ParseBicsVariables({"ZV=O'Brien"}).Value();
    const auto sql = BicsBeginSql(request, "s1");
    CHECK(sql ==
          "SELECT * FROM sap_bics_begin('ZQ_SALES', id => 's1', \"return\" => 'RESULT', "
          "secret => 'erpl_adt_bw', variables => [{'NAME': 'ZV', 'SIGN': 'I', 'OP': 'EQ', "
          "'LOW': 'O''Brien', 'HIGH': ''}]) LIMIT 11");
}

TEST_CASE("errors carry neither the echoed SQL nor the password", "[bics]") {
    const std::string message =
        "IO Error: RFC_LOGON_FAILURE\nLINE        3458\nname or password s3cr'et is wrong\n\n"
        "LINE 1: CREATE SECRET x (PASSWD 's3cr''et')\n               ^";
    CHECK(CleanBicsError(message, "s3cr'et") ==
          "IO Error: RFC_LOGON_FAILURE\nLINE        3458\nname or password *** is wrong");
}

TEST_CASE("an RFC failure is told in one line", "[bics]") {
    CHECK(CleanBicsError("IO Error: RFC logon: RFC_COMMUNICATION_FAILURE: \nLOCATION    CPIC\n"
                         "ERROR       partner 'h:3300' not reached\nRELEASE     753",
                         "") ==
          "IO Error: RFC logon: RFC_COMMUNICATION_FAILURE: partner 'h:3300' not reached");
}

TEST_CASE("a wrongly asked query is the caller's error", "[bics]") {
    CHECK(BicsQueryError("ZQ", "Invalid Input Error: BEx variable 'ZNOPE' is not an input-ready "
                               "variable of this query.")
              .category == ErrorCategory::Validation);
    CHECK(BicsQueryError("ZQ", "IO Error: RFC_LOGON_FAILURE").category ==
          ErrorCategory::Authentication);
    CHECK(BicsQueryError("ZQ", "IO Error: something else").category == ErrorCategory::Internal);
}

// As erpl reports it on a4h for 0D_FC_AE_VAR_Q02 run without variables.
const char* const kRejectedUnfilled =
    "Invalid Input Error: BW rejected the query state 'erpl_adt_1' (message type 'A'): [A "
    "RSBOLAP 000] Program error in class SAPMSSY1 method : UNCAUGHT_EXCEPTION; [E BRAIN 629] "
    "Specify a value for variable 0D_FC_P02; [A BRAIN 633] Variables contain invalid values. "
    "Unfilled mandatory BEx variables: 0D_FC_P02 (0D_FC_P02), 0D_FC_P21 (Product Group). "
    "Supply them with sap_bics_begin(..., variables => [{'NAME':'...','SIGN':'I','OP':'EQ',"
    "'LOW':'...','HIGH':''}]). The state keeps its previous version: undo the change, fill the "
    "variables, or open the query again with sap_bics_begin.";

TEST_CASE("an unfilled mandatory variable is the caller's error and is named", "[bics]") {
    const auto error = BicsQueryError("ZQ", kRejectedUnfilled);
    CHECK(error.category == ErrorCategory::Validation);
    CHECK(error.ExitCode() == 2);
    // 0D_FC_P21 has a default and BW asks only for the other one.
    CHECK(error.message == "no value for the mandatory variable(s) 0D_FC_P02");
    CHECK(error.hint.value_or("").find("--var NAME=VALUE") != std::string::npos);

    // BW can also refuse to open the query, which DuckDB reports as another error.
    const auto refused = BicsQueryError(
        "ZQ", "Invalid Error: Failed to open data provider on the BW server for info provider "
              "'ZCUBE' (query 'ZQ'), giving up! Unfilled mandatory BEx variables: ZYEAR (Fiscal "
              "year). Supply them with sap_bics_begin(..., variables => []).");
    CHECK(refused.category == ErrorCategory::Validation);
    CHECK(refused.message == "no value for the mandatory variable(s) ZYEAR (Fiscal year)");

    // Without BW's own request (BRAIN 629) every one erpl names is listed; BW
    // may also ask by the description.
    const std::string listed =
        "Unfilled mandatory BEx variables: ZA (ZA), ZB (Year, fiscal). Supply them with x.";
    CHECK(BicsQueryError("ZQ", "Invalid Input Error: " + listed).message ==
          "no value for the mandatory variable(s) ZA, ZB (Year, fiscal)");
    CHECK(BicsQueryError("ZQ", "Invalid Input Error: [E BRAIN 629] Geben Sie einen Wert für Year, "
                               "fiscal an; " + listed)
              .message == "no value for the mandatory variable(s) ZB (Year, fiscal)");
}

TEST_CASE("bw_run_query names the unfilled mandatory variables", "[bics][mcp]") {
    auto runner = std::make_shared<FakeRunner>();
    runner->error = BicsQueryError("ZQ", kRejectedUnfilled);
    const auto answer = Call(runner, {{"query", "ZQ"}});
    CHECK(answer.is_error);
    const auto text = answer.content.at(0).at("text").get<std::string>();
    CHECK(text.find("\"category\":\"validation\"") != std::string::npos);
    CHECK(text.find("mandatory variable(s) 0D_FC_P02") != std::string::npos);
    CHECK(text.find("sap_bics_begin") == std::string::npos);
}

TEST_CASE("a structure without a technical name is headed by its description", "[bics]") {
    const std::string keys = "77XQU2PNZ6PN6OYPMQAKRILDV";
    const std::string other = "AY4OIZQHNXH7MO7QI1LGAC2W7";
    CHECK(MayBeStructureId(keys));
    CHECK(MayBeStructureId(keys + "_HIER_LEVEL"));
    CHECK_FALSE(MayBeStructureId("0D_NW_SOLD"));
    CHECK_FALSE(MayBeStructureId("FY 2004"));

    std::vector<RunQueryColumn> columns{
        {keys, "VARCHAR"}, {keys + "_HIER_LEVEL", "INTEGER"}, {other, "VARCHAR"}, {"FY 2004", "DOUBLE"}};
    NameStructureColumns(columns, {{keys, "Key Figures"}});
    CHECK(columns[0].name == "Key Figures");
    CHECK(columns[0].id == keys);
    CHECK(columns[1].name == "Key Figures_HIER_LEVEL");
    CHECK(columns[1].id == keys + "_HIER_LEVEL");
    CHECK(columns[2].name == other);  // nothing is known about it
    CHECK(columns[2].id.empty());

    const auto json = RunQueryResultJson({"ZQ", columns, {}, false});
    CHECK(json.at("columns").at(0).at("id") == keys);
    CHECK_FALSE(json.at("columns").at(3).contains("id"));

    // A description another column already has would hide which is which.
    std::vector<RunQueryColumn> taken{{"Key Figures", "VARCHAR"}, {keys, "VARCHAR"}};
    NameStructureColumns(taken, {{keys, "Key Figures"}});
    CHECK(taken[1].name == keys);
}

TEST_CASE("the result JSON is cut to the size asked for", "[bics]") {
    RunQueryResult result{"ZQ", {{"C", "VARCHAR"}}, {}, false};
    for (int i = 0; i < 100; ++i) result.rows.push_back({std::string(100, 'x')});
    const auto all = RunQueryResultJson(result);
    CHECK(all.at("row_count") == 100);
    CHECK(all.at("truncated") == false);
    const auto cut = RunQueryResultJson(result, 2000);
    CHECK(cut.dump().size() <= 2000);
    CHECK(cut.at("row_count").get<int>() > 0);
    CHECK(cut.at("row_count").get<int>() < 100);
    CHECK(cut.at("truncated") == true);
}

TEST_CASE("bw_run_query passes its arguments to the runner", "[bics][mcp]") {
    auto runner = std::make_shared<FakeRunner>();
    runner->result.rows.push_back({"EMEA", 12.5});
    const auto answer = Call(runner, {{"query", "ZQ"}, {"variables", {"ZV=1"}}, {"max_rows", 7}});
    REQUIRE_FALSE(answer.is_error);
    REQUIRE(runner->requests.size() == 1);
    CHECK(runner->requests[0].max_rows == 7);
    CHECK(runner->requests[0].variables.at(0).name == "ZV");
    CHECK(answer.structured.at("rows").at(0).at(1) == 12.5);
    CHECK(answer.structured.at("columns").at(0).at("name") == "REGION");

    CHECK_FALSE(Call(runner, {{"query", "ZQ"}}).is_error);
    CHECK(runner->requests.back().max_rows == kDefaultMcpRunQueryRows);
}

TEST_CASE("bw_run_query refuses bad arguments without calling SAP", "[bics][mcp]") {
    auto runner = std::make_shared<FakeRunner>();
    CHECK(Call(runner, nlohmann::json::object()).is_error);
    CHECK(Call(runner, {{"query", "ZQ"}, {"variables", "ZV=1"}}).is_error);
    CHECK(Call(runner, {{"query", "ZQ"}, {"variables", {"ZV"}}}).is_error);
    CHECK(Call(runner, {{"query", "ZQ"}, {"max_rows", 100000}}).is_error);
    CHECK(runner->requests.empty());
}

TEST_CASE("bw_run_query reports the runner's error and is read-only", "[bics][mcp]") {
    auto runner = std::make_shared<FakeRunner>();
    runner->error = Error{"bw run-query", "ZQ", std::nullopt, "no authorization", std::nullopt,
                          ErrorCategory::Authorization};
    const auto answer = Call(runner, {{"query", "ZQ"}});
    CHECK(answer.is_error);
    CHECK(answer.content.at(0).at("text").get<std::string>().find("no authorization") !=
          std::string::npos);

    ToolRegistry registry;
    RegisterBwRunQueryTool(registry, runner);
    ApplyToolMetadata(registry);
    CHECK(registry.Tools().at(0).annotations.read_only);
}

TEST_CASE("erpl is installed over HTTPS from its own repository only", "[bics]") {
    CHECK(std::string(kErplRepository) == "https://get.erpl.io");
}

TEST_CASE("erpl is loaded for a bw_run_query call, not for starting or listing",
          "[bics][mcp]") {
    auto runner = std::make_shared<FakeRunner>();
    ToolRegistry registry;
    RegisterBwRunQueryTool(registry, runner);
    ApplyToolMetadata(registry);
    CHECK(registry.Tools().size() == 1);
    registry.Prepare("another_tool");
    CHECK(runner->prepared == 0);
    CHECK(runner->requests.empty());
    registry.Prepare("bw_run_query");
    CHECK(runner->prepared == 1);
}

TEST_CASE("making a query runner asks for no connection and downloads nothing", "[bics]") {
    int asked = 0;
    BicsRunnerOptions options;
    const auto directory = std::filesystem::temp_directory_path() / "erpl-adt-unused-erpl";
    std::filesystem::remove_all(directory);
    options.extension_directory = directory.string();
    ToolRegistry registry;
    RegisterBwRunQueryTool(registry, MakeBicsQueryRunner(
                                         [&asked] {
                                             ++asked;
                                             return BwRfcParameters(Connection());
                                         },
                                         options));
    CHECK(asked == 0);
    CHECK_FALSE(std::filesystem::exists(directory));
}

TEST_CASE("without the erpl extension a query says what is missing", "[bics]") {
    const auto directory = std::filesystem::temp_directory_path() / "erpl-adt-no-erpl";
    std::filesystem::create_directories(directory);
    BicsRunnerOptions options;
    options.allow_install = false;
    options.extension_directory = directory.string();
    auto runner = MakeBicsQueryRunner(
        [] { return BwRfcParameters(Connection()); }, options);
    RunQueryRequest request;
    request.query = "ZQ";
    const auto result = runner->Run(request);
    REQUIRE(result.IsErr());
    CHECK(result.Error().message.find("needs the erpl extension and the SAP NW RFC SDK") !=
          std::string::npos);
    CHECK(result.Error().message.find("s3cr") == std::string::npos);

    request.query = "ZQ'; DROP";
    CHECK(runner->Run(request).Error().category == ErrorCategory::Validation);
}

// Against a real system, only when asked for: ERPL_ADT_LIVE_BICS=<query> with
// SAP_HOST, SAP_USER, SAP_PASSWORD, SAP_CLIENT (and SAP_RFC_SYSNR).
TEST_CASE("live: a BW query returns a table", "[bics][.live]") {
    const char* query = std::getenv("ERPL_ADT_LIVE_BICS");
    if (query == nullptr) SKIP("ERPL_ADT_LIVE_BICS is not set");
    auto runner = MakeBicsQueryRunner(RfcParametersFromFlags({}));
    RunQueryRequest request;
    request.query = query;
    request.max_rows = 100;
    const auto result = runner->Run(request);
    INFO((result.IsErr() ? result.Error().ToString() : std::string()));
    REQUIRE(result.IsOk());
    CHECK_FALSE(result.Value().columns.empty());
}

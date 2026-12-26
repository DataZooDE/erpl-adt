#pragma once

#include <erpl_adt/config/app_config.hpp>
#include <erpl_adt/core/result.hpp>
#include <erpl_adt/mcp/tool_registry.hpp>

#include <nlohmann/json.hpp>

#include <chrono>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// Running a BW query over RFC (BICS), with the optional erpl DuckDB extension.
//
// erpl is BSL-1.1: it is installed and loaded at runtime into an in-memory
// DuckDB of its own, never linked or shipped with erpl-adt. It bundles the
// SAP NetWeaver RFC SDK it needs. IBicsQueryRunner is the seam the CLI, the
// MCP tool and the web UI share; tests use a fake one.
// ---------------------------------------------------------------------------

// The only place erpl is installed from. HTTPS is what vouches for it: DuckDB
// does not sign it. No flag, variable or tool argument changes it.
inline constexpr const char* kErplRepository = "https://get.erpl.io";
inline constexpr int kDefaultRunQueryRows = 1000;
inline constexpr int kMaxRunQueryRows = 1000;
inline constexpr int kDefaultMcpRunQueryRows = 100;
inline constexpr std::chrono::seconds kDefaultRunQueryTimeout{120};
// Keeps the MCP answer below about 25k tokens.
inline constexpr std::size_t kMaxRunQueryMcpChars = 60000;

// One row of a BEx variable selection, in BW's internal format.
struct BicsVariable {
    std::string name;
    std::string op = "EQ";  // EQ, or BT with `high`
    std::string low;
    std::string high;
};

// "NAME=VALUE" or "NAME=LOW..HIGH"; a name given twice selects both values.
[[nodiscard]] Result<std::vector<BicsVariable>, Error> ParseBicsVariables(
    const std::vector<std::string>& specs);

struct RunQueryRequest {
    std::string query;  // technical name of the BEx query
    std::vector<BicsVariable> variables;
    int max_rows = kDefaultRunQueryRows;
    std::chrono::seconds timeout = kDefaultRunQueryTimeout;
};

struct RunQueryColumn {
    std::string name;
    std::string type;  // DuckDB type name
    std::string id = {};  // BW's internal ID, when `name` is its description instead
};

struct RunQueryResult {
    std::string query;
    std::vector<RunQueryColumn> columns;
    std::vector<nlohmann::json> rows;  // one array per row
    bool truncated = false;            // there were more rows than returned
};

class IBicsQueryRunner {
public:
    virtual ~IBicsQueryRunner() = default;
    // Fetches the extension ahead of a call (it can take as long as a
    // download). Run does it too.
    virtual void Prepare() {}
    [[nodiscard]] virtual Result<RunQueryResult, Error> Run(const RunQueryRequest& request) = 0;
};

// The parameters of a `sap_rfc` DuckDB secret for a connection: the ADT
// profile's host (or `rfc_host`), `rfc_sysnr` (else its `sysnr`, else 00),
// client, user and password, or its message-server route or SNC settings.
[[nodiscard]] Result<std::map<std::string, std::string>, Error> BwRfcParameters(
    const ConnectionConfig& connection, const std::string& rfc_host = "",
    const std::string& rfc_sysnr = "");

struct BicsRunnerOptions {
    // false: only LOAD an erpl that is already on disk.
    bool allow_install = true;
    std::optional<std::string> extension_directory;
    // How long a failure to get the extension is remembered.
    std::chrono::seconds retry_after{600};

    // ERPL_ADT_NO_EXTENSION_INSTALL=1 and ERPL_ADT_DUCKDB_EXTENSION_DIR.
    [[nodiscard]] static BicsRunnerOptions FromEnvironment();
};

// Asked at the first query (credentials may not be readable before that).
using RfcParameterProvider =
    std::function<Result<std::map<std::string, std::string>, Error>()>;

// BwRfcParameters of the connection the flags, the environment, the profile or
// .adt.creds name (ResolveSessionConfiguration); `--rfc-host` / SAP_RFC_HOST and
// `--rfc-sysnr` / SAP_RFC_SYSNR override the RFC address (`sysnr` itself is an
// SNC setting of the ADT connection). What was resolved once is kept.
[[nodiscard]] RfcParameterProvider RfcParametersFromFlags(
    std::map<std::string, std::string> flags);

// The runner on erpl. One query at a time. After a failed logon it refuses
// further queries, so that a wrong password cannot lock the SAP user.
[[nodiscard]] std::shared_ptr<IBicsQueryRunner> MakeBicsQueryRunner(
    RfcParameterProvider parameters,
    BicsRunnerOptions options = BicsRunnerOptions::FromEnvironment());

// The error a failed query is reported as; `message` is already cleaned.
[[nodiscard]] Error BicsQueryError(const std::string& query, const std::string& message);

// The statements the runner sends, exposed for tests.
[[nodiscard]] std::string BicsSecretSql(const std::map<std::string, std::string>& parameters);
[[nodiscard]] std::string BicsBeginSql(const RunQueryRequest& request,
                                       const std::string& state_id);
// A DuckDB/RFC error without the echoed SQL and without the password.
[[nodiscard]] std::string CleanBicsError(const std::string& message,
                                         const std::string& password);

// Whether a column may be named by BW's internal ID: a structure without a
// technical name, alone or with its "_HIER_LEVEL" column.
[[nodiscard]] bool MayBeStructureId(const std::string& column);
// Renames such columns to the structure's description (`texts` is by ID),
// keeping the ID in `id`. A description another column has is not used.
void NameStructureColumns(std::vector<RunQueryColumn>& columns,
                          const std::map<std::string, std::string>& texts);

// {query, columns:[{name,type}], rows:[[..]], row_count, truncated}. With
// max_chars > 0, rows are dropped from the end until the text fits.
[[nodiscard]] nlohmann::json RunQueryResultJson(const RunQueryResult& result,
                                                std::size_t max_chars = 0);

// The MCP tool `bw_run_query` on a runner.
void RegisterBwRunQueryTool(ToolRegistry& registry,
                            std::shared_ptr<IBicsQueryRunner> runner);

} // namespace erpl_adt

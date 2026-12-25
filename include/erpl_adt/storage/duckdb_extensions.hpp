#pragma once

#include <chrono>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>

namespace duckdb {
class Connection;
class DuckDB;
}  // namespace duckdb

namespace erpl_adt {

// ---------------------------------------------------------------------------
// The DuckDB extensions that are not part of the binary (fts, vss and, from
// the community repository, anofox_visualization) and how they are fetched.
//
// An installed copy is loaded without any request. A download is tried at most
// once per process and `retry_after`, with short timeouts and no retries, so a
// firewall that drops the repository costs seconds once, not minutes per
// command. DuckDB's own automatic installation is switched off.
// ---------------------------------------------------------------------------
struct ExtensionOptions {
    bool allow_install = true;
    // Instead of DuckDB's extension directory (~/.duckdb/extensions).
    std::optional<std::string> directory;
    // A mirror to install from instead of the DuckDB repositories.
    std::optional<std::string> repository;
    std::chrono::seconds connect_timeout{3};
    // Between two reads, not for a whole download.
    std::chrono::seconds read_timeout{5};
    // For a whole download, and the most it may hold.
    std::chrono::seconds total_timeout{300};
    std::size_t max_bytes = 512 * 1024 * 1024;
    std::chrono::steady_clock::duration retry_after = std::chrono::minutes(10);

    // ERPL_ADT_NO_EXTENSION_INSTALL, ERPL_ADT_DUCKDB_EXTENSION_DIR and
    // ERPL_ADT_DUCKDB_EXTENSION_REPOSITORY. DuckDB reads HTTP_PROXY itself.
    [[nodiscard]] static ExtensionOptions FromEnvironment();
};

// Once per database, before the first LoadExtension.
void ConfigureExtensions(duckdb::DuckDB& db, duckdb::Connection& con,
                         const ExtensionOptions& options);

struct ExtensionRequest {
    std::string name;
    bool community = false;
    // False for what only reads: it never waits for a download.
    bool may_install = true;
    // Called with "LOAD" or "INSTALL" before that statement is run.
    std::function<void(const std::string&)> on_statement = {};
};

// Empty once the extension is loaded, else why it is not.
[[nodiscard]] std::optional<std::string> LoadExtension(duckdb::Connection& con,
                                                       const ExtensionRequest& request,
                                                       const ExtensionOptions& options);

}  // namespace erpl_adt

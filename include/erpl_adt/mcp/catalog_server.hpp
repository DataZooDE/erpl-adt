#pragma once

#include <erpl_adt/core/result.hpp>
#include <erpl_adt/mcp/tool_registry.hpp>
#include <erpl_adt/storage/duckdb_catalog_store.hpp>

#include <nlohmann/json.hpp>

#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace erpl_adt {

class McpHttpServer;

// ---------------------------------------------------------------------------
// One process per catalog. DuckDB lets one process write a file, so the process
// that serves a catalog over HTTP (`catalog webui`, `mcp --http`) says where it
// is in a file next to it, `<db>.server.json` (mode 0600, it holds the bearer
// token). Another erpl-adt that finds the catalog locked and such a file of a
// live process goes through that server's /mcp instead of opening the file.
// ---------------------------------------------------------------------------
struct CatalogServerInfo {
    long pid = 0;
    std::string host;  // the address to connect to
    uint16_t port = 0;
    std::string token;  // empty: the server asks for none
    std::string started_at;

    [[nodiscard]] std::string Url() const;  // http://host:port
};

[[nodiscard]] std::filesystem::path CatalogServerFilePath(const std::filesystem::path& db);
[[nodiscard]] std::string RenderCatalogServerInfo(const CatalogServerInfo& info);
[[nodiscard]] std::optional<CatalogServerInfo> ParseCatalogServerInfo(const std::string& text);
[[nodiscard]] long CurrentProcessId();
[[nodiscard]] bool IsProcessAlive(long pid);

// The server of `db`, if its file belongs to this user and its process lives.
[[nodiscard]] std::optional<CatalogServerInfo> FindCatalogServer(const std::filesystem::path& db);

// The discovery file of this process; removed on destruction.
class CatalogServerFile {
public:
    [[nodiscard]] static Result<std::unique_ptr<CatalogServerFile>, Error> Publish(
        const std::filesystem::path& db, const CatalogServerInfo& info);
    ~CatalogServerFile();
    CatalogServerFile(const CatalogServerFile&) = delete;
    CatalogServerFile& operator=(const CatalogServerFile&) = delete;

private:
    CatalogServerFile(std::filesystem::path path, long pid);
    std::filesystem::path path_;
    long pid_;
};

// The /mcp of the process that serves a catalog.
class RemoteCatalog {
public:
    explicit RemoteCatalog(CatalogServerInfo info) : info_(std::move(info)) {}

    // The `result` of a JSON-RPC call.
    [[nodiscard]] Result<nlohmann::json, Error> Rpc(const std::string& method,
                                                    const nlohmann::json& params) const;
    // The structuredContent of a tool call; a tool error is an Error.
    [[nodiscard]] Result<nlohmann::json, Error> CallTool(const std::string& name,
                                                         const nlohmann::json& args) const;
    [[nodiscard]] const CatalogServerInfo& info() const { return info_; }

private:
    CatalogServerInfo info_;
};

// Binds, publishes the discovery file of `db` (none when `db` is empty), calls
// `on_listening`, and serves until SIGINT or SIGTERM. A port that cannot be
// had is an error before anything is announced.
[[nodiscard]] Result<void, Error> ServeCatalog(McpHttpServer& server,
                                               const std::string& host, uint16_t port,
                                               const std::filesystem::path& db,
                                               const std::string& token,
                                               const std::function<void()>& on_listening);

// A catalog opened here, or reached through the process that serves it: exactly
// one of the two is set.
struct CatalogAccess {
    std::shared_ptr<DuckDbCatalogStore> store;
    std::shared_ptr<RemoteCatalog> remote;
};

// For reading and curating an existing catalog. Never creates a file.
[[nodiscard]] Result<CatalogAccess, Error> OpenCatalogAccess(const std::string& db,
                                                             bool read_only);

// For `catalog sync` and `catalog build --db`, which write the file themselves
// and may create it. A served catalog is an error that says what to do.
[[nodiscard]] Result<std::shared_ptr<DuckDbCatalogStore>, Error> OpenCatalogForWriting(
    const std::string& db);

using CatalogOpener = std::function<Result<CatalogAccess, Error>(bool read_only)>;

// The catalog_* tools of a stdio server. Each call opens the catalog, runs and
// closes it, so that other erpl-adt processes can use the file in between; while
// one of them serves it, the call goes through that server. What is curated is
// attributed to `curated_by`.
void RegisterOnDemandCatalogTools(ToolRegistry& registry, CatalogOpener open,
                                  const std::string& curated_by);

// The error for a catalog file that is not there.
[[nodiscard]] Error NoCatalogError(const std::string& db);

} // namespace erpl_adt

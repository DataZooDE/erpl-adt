#include <erpl_adt/mcp/catalog_server.hpp>

#include <erpl_adt/config/atomic_private_file.hpp>
#include <erpl_adt/mcp/tool_metadata.hpp>

#include <erpl_adt/mcp/mcp_http_server.hpp>

#include <httplib.h>

#ifdef _WIN32
#include <process.h>
#include <windows.h>
#else
#include <cerrno>
#include <csignal>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include <atomic>
#include <chrono>
#include <csignal>
#include <ctime>
#include <fstream>
#include <sstream>
#include <iostream>
#include <thread>

namespace erpl_adt {

namespace {

Error RemoteError(const CatalogServerInfo& info, const std::string& message,
                  ErrorCategory category = ErrorCategory::Connection) {
    return Error{"catalog server", info.Url() + "/mcp", std::nullopt, message, std::nullopt,
                 category};
}

// Set by the signal handler, read by the thread that stops the server.
std::atomic<bool> g_stop_requested{false};

void RequestStop(int) { g_stop_requested.store(true); }

std::string Who(const CatalogServerInfo& info) {
    return "erpl-adt process " + std::to_string(info.pid) + " on " + info.Url();
}

} // anonymous namespace

std::string CatalogServerInfo::Url() const {
    const bool v6 = host.find(':') != std::string::npos;
    return "http://" + (v6 ? "[" + host + "]" : host) + ":" + std::to_string(port);
}

std::filesystem::path CatalogServerFilePath(const std::filesystem::path& db) {
    std::error_code ec;
    auto resolved = std::filesystem::weakly_canonical(db, ec);
    if (ec) resolved = db;
    resolved += ".server.json";
    return resolved;
}

std::string RenderCatalogServerInfo(const CatalogServerInfo& info) {
    return nlohmann::json{{"pid", info.pid},
                          {"host", info.host},
                          {"port", info.port},
                          {"token", info.token},
                          {"started_at", info.started_at}}
        .dump();
}

std::optional<CatalogServerInfo> ParseCatalogServerInfo(const std::string& text) {
    const auto j = nlohmann::json::parse(text, nullptr, false);
    if (!j.is_object() || !j.contains("pid") || !j["pid"].is_number_integer() ||
        !j.contains("port") || !j["port"].is_number_integer()) {
        return std::nullopt;
    }
    CatalogServerInfo info;
    info.pid = j["pid"].get<long>();
    const auto port = j["port"].get<long>();
    if (info.pid <= 0 || port <= 0 || port > 65535) return std::nullopt;
    info.port = static_cast<uint16_t>(port);
    const auto text_of = [&j](const char* key) {
        const auto it = j.find(key);
        return it != j.end() && it->is_string() ? it->get<std::string>() : std::string();
    };
    info.host = text_of("host");
    if (info.host.empty()) info.host = "127.0.0.1";
    info.token = text_of("token");
    info.started_at = text_of("started_at");
    return info;
}

long CurrentProcessId() {
#ifdef _WIN32
    return static_cast<long>(_getpid());
#else
    return static_cast<long>(::getpid());
#endif
}

bool IsProcessAlive(long pid) {
    if (pid <= 0) return false;
#ifdef _WIN32
    const HANDLE process =
        OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(pid));
    if (process == nullptr) return false;
    DWORD code = 0;
    const bool running = GetExitCodeProcess(process, &code) != 0 && code == STILL_ACTIVE;
    CloseHandle(process);
    return running;
#else
    return ::kill(static_cast<pid_t>(pid), 0) == 0 || errno == EPERM;
#endif
}

std::optional<CatalogServerInfo> FindCatalogServer(const std::filesystem::path& db) {
    const auto path = CatalogServerFilePath(db);
#ifndef _WIN32
    // A file somebody else put next to the catalog must not get our requests.
    struct stat status {};
    if (::stat(path.c_str(), &status) != 0 || status.st_uid != ::geteuid()) return std::nullopt;
#endif
    std::ifstream in(path, std::ios::binary);
    if (!in) return std::nullopt;
    std::ostringstream text;
    text << in.rdbuf();
    auto info = ParseCatalogServerInfo(text.str());
    if (!info || !IsProcessAlive(info->pid)) return std::nullopt;
    return info;
}

CatalogServerFile::CatalogServerFile(std::filesystem::path path, long pid)
    : path_(std::move(path)), pid_(pid) {}

Result<std::unique_ptr<CatalogServerFile>, Error> CatalogServerFile::Publish(
    const std::filesystem::path& db, const CatalogServerInfo& info) {
    using R = Result<std::unique_ptr<CatalogServerFile>, Error>;
    const auto path = CatalogServerFilePath(db);
    auto written = AtomicWritePrivateFile(path, RenderCatalogServerInfo(info));
    if (written.IsErr()) {
        return R::Err(Error{"catalog server", path.string(), std::nullopt,
                            "Cannot write the server file: " + written.Error().message,
                            std::nullopt, ErrorCategory::Internal});
    }
    return R::Ok(std::unique_ptr<CatalogServerFile>(new CatalogServerFile(path, info.pid)));
}

CatalogServerFile::~CatalogServerFile() {
    // Only our own: a later server may have replaced it.
    std::ifstream in(path_, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    in.close();
    const auto info = ParseCatalogServerInfo(text.str());
    if (info && info->pid == pid_) {
        std::error_code ec;
        std::filesystem::remove(path_, ec);
    }
}

Result<nlohmann::json, Error> RemoteCatalog::Rpc(const std::string& method,
                                                 const nlohmann::json& params) const {
    using R = Result<nlohmann::json, Error>;
    httplib::Client client(info_.host, info_.port);
    client.set_connection_timeout(5);
    client.set_read_timeout(120);
    httplib::Headers headers;
    if (!info_.token.empty()) headers.emplace("Authorization", "Bearer " + info_.token);
    const nlohmann::json body = {
        {"jsonrpc", "2.0"}, {"id", 1}, {"method", method}, {"params", params}};
    const auto response = client.Post(
        "/mcp", headers, body.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace),
        "application/json");
    if (!response) {
        return R::Err(RemoteError(info_, "No answer from " + Who(info_) + ": " +
                                             httplib::to_string(response.error())));
    }
    const auto answer = nlohmann::json::parse(response->body, nullptr, false);
    if (answer.is_object() && answer.contains("error") && answer["error"].is_object()) {
        return R::Err(RemoteError(info_, Who(info_) + " answered: " +
                                             answer["error"].value("message", std::string()),
                                  response->status == 401 ? ErrorCategory::Authentication
                                                          : ErrorCategory::Internal));
    }
    if (response->status != 200 || !answer.is_object() || !answer.contains("result")) {
        return R::Err(RemoteError(info_, Who(info_) + " answered HTTP " +
                                             std::to_string(response->status)));
    }
    return R::Ok(answer["result"]);
}

Result<nlohmann::json, Error> RemoteCatalog::CallTool(const std::string& name,
                                                      const nlohmann::json& args) const {
    using R = Result<nlohmann::json, Error>;
    auto result = Rpc("tools/call", {{"name", name}, {"arguments", args}});
    if (result.IsErr()) return result;
    const auto& value = result.Value();
    if (value.value("isError", false)) {
        std::string text = "The tool failed";
        if (value.contains("content") && value["content"].is_array() &&
            !value["content"].empty()) {
            text = value["content"][0].value("text", text);
        }
        const auto detail = nlohmann::json::parse(text, nullptr, false);
        if (detail.is_object()) {
            const auto& inner = detail.contains("error") ? detail["error"] : detail;
            if (inner.is_object()) text = inner.value("message", text);
        }
        const bool missing = text.rfind("No entity with", 0) == 0;
        return R::Err(Error{name, "", std::nullopt, text, std::nullopt,
                            missing ? ErrorCategory::NotFound : ErrorCategory::Validation});
    }
    if (!value.contains("structuredContent")) {
        return R::Err(RemoteError(info_, "No structured content from " + name));
    }
    return R::Ok(value["structuredContent"]);
}

Result<void, Error> RegisterRemoteCatalogTools(ToolRegistry& registry,
                                               std::shared_ptr<RemoteCatalog> remote,
                                               const std::string& curated_by) {
    using R = Result<void, Error>;
    auto listed = remote->Rpc("tools/list", nlohmann::json::object());
    if (listed.IsErr()) return R::Err(std::move(listed).Error());
    for (const auto& tool : listed.Value().value("tools", nlohmann::json::array())) {
        const auto name = tool.value("name", std::string());
        if (name.rfind("catalog_", 0) != 0) continue;
        registry.Register(
            name, tool.value("description", std::string()),
            tool.value("inputSchema", nlohmann::json::object()),
            [remote, name, curated_by](const nlohmann::json& params) -> ToolResult {
                auto args = params;
                if (name == "catalog_annotate" && args.is_object() &&
                    !args.contains("curated_by")) {
                    args["curated_by"] = curated_by;
                }
                auto result = remote->Rpc("tools/call", {{"name", name}, {"arguments", args}});
                if (result.IsErr()) {
                    return ToolResult{true, nlohmann::json::array({{{"type", "text"},
                                                                    {"text",
                                                                     result.Error().ToJson()}}})};
                }
                const auto& value = result.Value();
                return ToolResult{value.value("isError", false),
                                  value.value("content", nlohmann::json::array()),
                                  value.value("structuredContent", nlohmann::json())};
            });
    }
    ApplyToolMetadata(registry);
    ApplyToolOutputSchemas(registry);
    return R::Ok();
}

Result<void, Error> ServeCatalog(McpHttpServer& server, const std::string& host, uint16_t port,
                                 const std::filesystem::path& db, const std::string& token,
                                 const std::function<void()>& on_listening) {
    using R = Result<void, Error>;
    if (!server.Bind(host, port)) {
        Error error{"catalog webui", "", std::nullopt,
                    "Cannot listen on " + host + ":" + std::to_string(port) +
                        ": the port is in use or the address is not one of this machine.",
                    std::nullopt, ErrorCategory::Connection};
        error.hint = "Choose another port (--port, or --mcp-port for 'mcp --http').";
        return R::Err(std::move(error));
    }
    g_stop_requested.store(false);
    std::signal(SIGINT, RequestStop);
    std::signal(SIGTERM, RequestStop);

    std::unique_ptr<CatalogServerFile> published;
    if (!db.empty()) {
        CatalogServerInfo info;
        info.pid = CurrentProcessId();
        info.host = host == "0.0.0.0" ? "127.0.0.1" : host == "::" ? "::1" : host;
        info.port = port;
        info.token = token;
        std::time_t now = std::time(nullptr);
        struct tm utc {};
#if defined(_WIN32)
        gmtime_s(&utc, &now);
#else
        gmtime_r(&now, &utc);
#endif
        char started[32];
        std::strftime(started, sizeof(started), "%Y-%m-%dT%H:%M:%SZ", &utc);
        info.started_at = started;
        auto file = CatalogServerFile::Publish(db, info);
        if (file.IsErr()) {
            // The server works without it; only other processes cannot find it.
            std::cerr << "warning: " << file.Error().message << "\n";
        } else {
            published = std::move(file).Value();
        }
    }
    on_listening();

    std::atomic<bool> done{false};
    std::thread watcher([&server, &done] {
        while (!done.load() && !g_stop_requested.load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        if (g_stop_requested.load()) server.Stop();
    });
    const bool served = server.Serve();
    done.store(true);
    watcher.join();
    if (!served && !g_stop_requested.load()) {
        return R::Err(Error{"catalog webui", "", std::nullopt, "The server stopped unexpectedly.",
                            std::nullopt, ErrorCategory::Connection});
    }
    return R::Ok();
}

Error NoCatalogError(const std::string& db) {
    Error error{"catalog", db, std::nullopt, "No catalog at " + db + ".", std::nullopt,
                ErrorCategory::NotFound};
    error.hint = "Check the path, or create the catalog with 'erpl-adt catalog sync " + db +
                 " --sid <sid> --package <pkg>' (or --infoarea).";
    return error;
}

Result<CatalogAccess, Error> OpenCatalogAccess(const std::string& db, bool read_only) {
    using R = Result<CatalogAccess, Error>;
    std::error_code ec;
    if (!std::filesystem::is_regular_file(db, ec)) return R::Err(NoCatalogError(db));
    auto opened = DuckDbCatalogStore::Open(db, read_only);
    CatalogAccess access;
    if (opened.IsOk()) {
        access.store = std::move(opened).Value();
        return R::Ok(std::move(access));
    }
    if (opened.Error().category == ErrorCategory::LockConflict) {
        if (auto server = FindCatalogServer(db)) {
            access.remote = std::make_shared<RemoteCatalog>(*server);
            return R::Ok(std::move(access));
        }
    }
    return R::Err(std::move(opened).Error());
}

Result<std::shared_ptr<DuckDbCatalogStore>, Error> OpenCatalogForWriting(const std::string& db) {
    using R = Result<std::shared_ptr<DuckDbCatalogStore>, Error>;
    auto opened = DuckDbCatalogStore::Open(db);
    if (opened.IsOk()) {
        return R::Ok(std::shared_ptr<DuckDbCatalogStore>(std::move(opened).Value()));
    }
    auto error = std::move(opened).Error();
    if (error.category == ErrorCategory::LockConflict) {
        if (auto server = FindCatalogServer(db)) {
            error.message = "The catalog " + db + " is served by " + Who(*server) +
                            " (catalog webui or the desktop app).";
            error.hint = "Stop that server (process " + std::to_string(server->pid) +
                         "), run this command, then start it again. Writing through a "
                         "running server is not supported yet.";
        }
    }
    return R::Err(std::move(error));
}

} // namespace erpl_adt

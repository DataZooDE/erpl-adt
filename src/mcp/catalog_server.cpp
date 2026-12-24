#include <erpl_adt/mcp/catalog_server.hpp>

#include <erpl_adt/config/atomic_private_file.hpp>
#include <erpl_adt/mcp/tool_metadata.hpp>

#include <erpl_adt/mcp/mcp_http_server.hpp>

#include <httplib.h>

#ifdef _WIN32
#include <process.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <aclapi.h>
#else
#include <cerrno>
#include <csignal>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include <algorithm>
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

// Whether `host` is this machine: loopback, or an address one of its
// interfaces has. Only there can the process that holds the lock listen.
bool IsLocalHost(const std::string& host) {
    if (host == "localhost" || host == "::1" || host.rfind("127.", 0) == 0) {
        // "127.example.org" is a name, not an address.
        if (host.find_first_not_of("0123456789.") == std::string::npos || host[0] != '1') {
            return true;
        }
    }
    addrinfo hints{};
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* found = nullptr;
    if (::getaddrinfo(host.c_str(), nullptr, &hints, &found) != 0) return false;
    bool local = found != nullptr;
    for (const addrinfo* a = found; a != nullptr && local; a = a->ai_next) {
        // Only an address of this machine can be bound.
        const auto handle = ::socket(a->ai_family, a->ai_socktype, a->ai_protocol);
#ifdef _WIN32
        if (handle == INVALID_SOCKET) return false;
        local = ::bind(handle, a->ai_addr, static_cast<int>(a->ai_addrlen)) == 0;
        ::closesocket(handle);
#else
        if (handle < 0) return false;
        local = ::bind(handle, a->ai_addr, a->ai_addrlen) == 0;
        ::close(handle);
#endif
    }
    if (found != nullptr) ::freeaddrinfo(found);
    return local;
}

// A file somebody else put next to the catalog must not get our requests.
bool IsOwnFile(const std::filesystem::path& path) {
#ifdef _WIN32
    PSID owner = nullptr;
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    if (GetNamedSecurityInfoW(path.c_str(), SE_FILE_OBJECT, OWNER_SECURITY_INFORMATION, &owner,
                              nullptr, nullptr, nullptr, &descriptor) != ERROR_SUCCESS) {
        return false;
    }
    const std::unique_ptr<void, decltype(&LocalFree)> release(descriptor, &LocalFree);
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return false;
    const std::unique_ptr<void, decltype(&CloseHandle)> close(token, &CloseHandle);
    // The user, or the group an elevated process creates its files as.
    for (const auto kind : {TokenUser, TokenOwner}) {
        DWORD size = 0;
        (void)GetTokenInformation(token, kind, nullptr, 0, &size);
        if (size == 0) continue;
        std::vector<unsigned char> data(size);
        if (!GetTokenInformation(token, kind, data.data(), size, &size)) continue;
        const PSID sid = kind == TokenUser
                             ? reinterpret_cast<const TOKEN_USER*>(data.data())->User.Sid
                             : reinterpret_cast<const TOKEN_OWNER*>(data.data())->Owner;
        if (EqualSid(owner, sid)) return true;
    }
    return false;
#else
    struct stat status {};
    return ::stat(path.c_str(), &status) == 0 && status.st_uid == ::geteuid();
#endif
}

// What a server that was killed left behind. Call only while holding the write
// lock of `db`: nobody else can be serving it then.
void RemoveStaleServerFile(const std::string& db) {
    const auto path = CatalogServerFilePath(db);
    std::ifstream in(path, std::ios::binary);
    if (!in) return;
    std::ostringstream text;
    text << in.rdbuf();
    in.close();
    const auto info = ParseCatalogServerInfo(text.str());
    if (info && info->pid == CurrentProcessId()) return;
    std::error_code ec;
    std::filesystem::remove(path, ec);
}

// The server of `db`, if it is the process that holds the lock. Anything else
// must not be sent the token: the process id of a killed server can be reused,
// and another process can listen on its port.
std::optional<CatalogServerInfo> ServerHolding(const std::string& db,
                                               const std::vector<long>& lock_holders) {
    auto server = FindCatalogServer(db);
    if (!server || std::find(lock_holders.begin(), lock_holders.end(), server->pid) ==
                       lock_holders.end()) {
        return std::nullopt;
    }
    return server;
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
    if (!IsOwnFile(path)) return std::nullopt;
    std::ifstream in(path, std::ios::binary);
    if (!in) return std::nullopt;
    std::ostringstream text;
    text << in.rdbuf();
    auto info = ParseCatalogServerInfo(text.str());
    if (!info || !IsProcessAlive(info->pid) || !IsLocalHost(info->host)) return std::nullopt;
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

namespace {

ToolHandler Forward(std::shared_ptr<RemoteCatalog> remote, std::string name,
                    std::string curated_by) {
    return [remote = std::move(remote), name = std::move(name),
            curated_by = std::move(curated_by)](const nlohmann::json& params) -> ToolResult {
        auto args = params;
        if (name == "catalog_annotate" && args.is_object() && !args.contains("curated_by")) {
            args["curated_by"] = curated_by;
        }
        auto result = remote->Rpc("tools/call", {{"name", name}, {"arguments", args}});
        if (result.IsErr()) {
            return ToolResult{true, nlohmann::json::array(
                                        {{{"type", "text"}, {"text", result.Error().ToJson()}}})};
        }
        const auto& value = result.Value();
        return ToolResult{value.value("isError", false),
                          value.value("content", nlohmann::json::array()),
                          value.value("structuredContent", nlohmann::json())};
    };
}

// One catalog_export for both sources, as when the file is open here: with
// `sid` it is the ADT tool of this process (`live`, may be empty), without, the
// export of the served catalog. The other process never reads SAP for us.
void RegisterRemoteExport(ToolRegistry& registry, const nlohmann::json& tool,
                          const std::shared_ptr<RemoteCatalog>& remote,
                          const std::string& curated_by) {
    // What only the live export takes; a server with SAP lists these too.
    static const char* const kLiveOnly[] = {
        "sid",          "package",          "infoarea",     "max_depth",
        "include_raw_source", "iobj_details", "with_routine_source",
        "service_name", "system_id"};
    auto schema = tool.value("inputSchema", nlohmann::json::object());
    for (const char* key : kLiveOnly) {
        if (schema.contains("properties")) schema["properties"].erase(key);
    }
    nlohmann::json live_properties = nlohmann::json::object();
    for (const auto& local : registry.Tools()) {
        if (local.name == "catalog_export") {
            live_properties =
                local.input_schema.value("properties", nlohmann::json::object());
        }
    }
    for (const auto& [key, value] : live_properties.items()) {
        if (!schema["properties"].contains(key)) schema["properties"][key] = value;
    }
    schema.erase("required");
    auto live = registry.Take("catalog_export");
    const bool has_live = static_cast<bool>(live);
    const auto forward = Forward(remote, "catalog_export", curated_by);
    std::string description = tool.value("description", std::string());
    if (has_live) description += " With sid: read SAP now instead (see catalog_build).";
    registry.Register(
        "catalog_export", description, schema,
        [live = std::move(live), forward](const nlohmann::json& params) -> ToolResult {
            if (!params.contains("sid")) return forward(params);
            if (live) return live(params);
            return ToolResult{true, nlohmann::json::array(
                                        {{{"type", "text"},
                                          {"text", "sid reads SAP, and this server has no SAP "
                                                   "connection; leave it out to export the "
                                                   "stored catalog"}}})};
        });
}

}  // namespace

Result<void, Error> RegisterRemoteCatalogTools(ToolRegistry& registry,
                                               std::shared_ptr<RemoteCatalog> remote,
                                               const std::string& curated_by) {
    using R = Result<void, Error>;
    auto listed = remote->Rpc("tools/list", nlohmann::json::object());
    if (listed.IsErr()) return R::Err(std::move(listed).Error());
    bool export_without_sap = false;
    for (const auto& tool : listed.Value().value("tools", nlohmann::json::array())) {
        const auto name = tool.value("name", std::string());
        // catalog_build reads SAP and nothing of the catalog: it stays local.
        if (name.rfind("catalog_", 0) != 0 || name == "catalog_build") continue;
        if (name == "catalog_export") {
            export_without_sap = !registry.HasTool(name);
            RegisterRemoteExport(registry, tool, remote, curated_by);
            continue;
        }
        registry.Register(name, tool.value("description", std::string()),
                          tool.value("inputSchema", nlohmann::json::object()),
                          Forward(remote, name, curated_by));
    }
    ApplyToolMetadata(registry);
    ApplyToolOutputSchemas(registry);
    // The table describes the ADT tool; alone, the export writes nothing.
    if (export_without_sap) {
        ToolAnnotations reads;
        reads.read_only = true;
        reads.idempotent = true;
        (void)registry.Annotate("catalog_export", reads, "Export the catalog");
    }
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
    std::vector<long> lock_holders;
    auto opened = DuckDbCatalogStore::Open(db, read_only, &lock_holders);
    CatalogAccess access;
    if (opened.IsOk()) {
        if (!read_only) RemoveStaleServerFile(db);
        access.store = std::move(opened).Value();
        return R::Ok(std::move(access));
    }
    if (opened.Error().category == ErrorCategory::LockConflict) {
        if (auto server = ServerHolding(db, lock_holders)) {
            access.remote = std::make_shared<RemoteCatalog>(*server);
            return R::Ok(std::move(access));
        }
    }
    return R::Err(std::move(opened).Error());
}

Result<std::shared_ptr<DuckDbCatalogStore>, Error> OpenCatalogForWriting(const std::string& db) {
    using R = Result<std::shared_ptr<DuckDbCatalogStore>, Error>;
    std::vector<long> lock_holders;
    auto opened = DuckDbCatalogStore::Open(db, /*read_only=*/false, &lock_holders);
    if (opened.IsOk()) {
        RemoveStaleServerFile(db);
        return R::Ok(std::shared_ptr<DuckDbCatalogStore>(std::move(opened).Value()));
    }
    auto error = std::move(opened).Error();
    if (error.category == ErrorCategory::LockConflict) {
        if (auto server = ServerHolding(db, lock_holders)) {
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

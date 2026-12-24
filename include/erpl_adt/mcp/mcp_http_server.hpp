#pragma once

#include <cstddef>

#include <erpl_adt/mcp/http_security.hpp>
#include <erpl_adt/mcp/mcp_server.hpp>
#include <erpl_adt/mcp/tool_registry.hpp>

#include <cstdint>
#include <memory>
#include <string>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// McpHttpServer — thin JSON-RPC-over-HTTP shim around the same
// McpServer::HandleMessage dispatch the stdio transport uses (BRD.md
// FR-MCP-2): identical tool contract on both transports, not a second
// implementation. POST a JSON-RPC 2.0 message to `/mcp`, get the JSON-RPC
// response body back.
// ---------------------------------------------------------------------------
class McpHttpServer {
public:
    // Largest request body read (httplib's default is unlimited). A refused
    // request is read to its end before its 403 (so the 403 arrives); without
    // a limit any page could make the server buffer an unbounded body. 16 MB
    // holds any JSON-RPC call, a large ABAP source included.
    static constexpr std::size_t kMaxRequestBodyBytes = 16u * 1024u * 1024u;

    // serve_webui: also serve the embedded catalog web UI (packages/erpl-adt-ui)
    // at every path other than /mcp and /healthz, same-origin with the JSON-RPC
    // endpoint (erpl-adt catalog webui). If the binary was built without the web
    // UI embedded (see CMakeLists.txt's ERPL_ADT_HAVE_WEBUI guard), those routes
    // return an instructional message instead of 404ing silently.
    explicit McpHttpServer(ToolRegistry registry, bool serve_webui = false);

    // As above, with Origin allowlisting and an optional bearer token; see
    // mcp/http_security.hpp for what the defaults allow and why.
    McpHttpServer(ToolRegistry registry, bool serve_webui,
                  HttpSecurityOptions security);
    ~McpHttpServer();

    // Blocks serving on the given port until Stop() is called (e.g. from a
    // signal handler) or the process is killed.
    [[nodiscard]] bool Run(const std::string& host, uint16_t port);
    // Run in two steps: whoever announces the address does so once it is had.
    [[nodiscard]] bool Bind(const std::string& host, uint16_t port);
    [[nodiscard]] bool Serve();
    void Stop();

    McpHttpServer(const McpHttpServer&) = delete;
    McpHttpServer& operator=(const McpHttpServer&) = delete;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace erpl_adt

#include <erpl_adt/mcp/mcp_http_server.hpp>

#include <httplib.h>
#include <nlohmann/json.hpp>
#ifdef CPPHTTPLIB_BROTLI_SUPPORT
#include <brotli/encode.h>
#endif

#include <algorithm>
#include <cctype>
#include <iostream>
#include <mutex>
#include <set>
#include <string>
#include <string_view>

#ifdef ERPL_ADT_HAVE_WEBUI
#include <cmrc/cmrc.hpp>
CMRC_DECLARE(webui);
#endif

namespace erpl_adt {

namespace {

void AttributeToAgent(nlohmann::json& message) {
    if (!message.is_object() || message.value("method", nlohmann::json()) != "tools/call") return;
    const auto params = message.find("params");
    if (params == message.end() || !params->is_object() ||
        params->value("name", nlohmann::json()) != "catalog_annotate") {
        return;
    }
    auto& args = (*params)["arguments"];
    if (args.is_null()) args = nlohmann::json::object();
    if (args.is_object() && !args.contains("curated_by")) args["curated_by"] = "mcp";
}

}  // namespace

namespace {

std::string ToLowerAscii(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

#ifdef ERPL_ADT_HAVE_WEBUI
// Maps a request path's extension to a Content-Type. The browser loads the web
// UI as an ES module, which it refuses without a JavaScript type — a wrong
// mapping fails silently as a blank page.
std::string_view MimeTypeForPath(const std::string& path) {
    auto dot = path.find_last_of('.');
    if (dot == std::string::npos) {
        return "application/octet-stream";
    }
    auto ext = std::string_view{path}.substr(dot);
    if (ext == ".html") return "text/html; charset=utf-8";
    if (ext == ".js") return "application/javascript";
    if (ext == ".mjs") return "application/javascript";
    if (ext == ".json") return "application/json";
    if (ext == ".wasm") return "application/wasm";
    if (ext == ".css") return "text/css";
    if (ext == ".png") return "image/png";
    if (ext == ".jpg" || ext == ".jpeg") return "image/jpeg";
    if (ext == ".svg") return "image/svg+xml";
    if (ext == ".ico") return "image/x-icon";
    if (ext == ".woff") return "font/woff";
    if (ext == ".woff2") return "font/woff2";
    if (ext == ".ttf") return "font/ttf";
    return "application/octet-stream";
}
#endif

// cpp-httplib compresses a body it is given with brotli at quality 11, which
// takes ten times as long as everything else together. So the body is
// compressed here at a fast quality and handed over as a sized content
// provider, which cpp-httplib sends as it is.
constexpr int kBrotliQuality = 4;
constexpr std::size_t kSmallestCompressed = 1024;

#ifdef CPPHTTPLIB_BROTLI_SUPPORT
bool CompressBrotli(const std::string& in, std::string& out) {
    std::size_t size = BrotliEncoderMaxCompressedSize(in.size());
    if (size == 0) return false;
    out.resize(size);
    if (!BrotliEncoderCompress(kBrotliQuality, BROTLI_DEFAULT_WINDOW, BROTLI_DEFAULT_MODE,
                               in.size(), reinterpret_cast<const uint8_t*>(in.data()), &size,
                               reinterpret_cast<uint8_t*>(&out[0]))) {
        return false;
    }
    out.resize(size);
    return true;
}
#endif

// What cpp-httplib would compress: text, JSON, JavaScript, XML, SVG.
[[maybe_unused]] bool IsCompressible(std::string_view type) {
    type = type.substr(0, type.find(';'));
    return type.rfind("text/", 0) == 0 || type == "application/json" ||
           type == "application/javascript" || type == "application/xml" ||
           type == "image/svg+xml";
}

void SendBody(const httplib::Request& req, httplib::Response& res, std::string body,
              const std::string& content_type) {
#ifdef CPPHTTPLIB_BROTLI_SUPPORT
    if (body.size() >= kSmallestCompressed && IsCompressible(content_type) &&
        req.get_header_value("Accept-Encoding").find("br") != std::string::npos) {
        std::string packed;
        if (CompressBrotli(body, packed)) {
            body.swap(packed);
            res.set_header("Content-Encoding", "br");
            res.set_header("Vary", "Accept-Encoding");
        }
    }
#else
    static_cast<void>(req);
#endif
    if (body.empty()) {
        res.set_content(std::move(body), content_type);
        return;
    }
    const auto size = body.size();
    const auto shared = std::make_shared<const std::string>(std::move(body));
    res.set_content_provider(
        size, content_type,
        [shared](std::size_t offset, std::size_t length, httplib::DataSink& sink) {
            return sink.write(shared->data() + offset, length);
        });
}

// The name part of a Host header, for quoting back in the remedy — the flag
// takes a host, and "buildbox.corp:8383" would work but reads like a typo.
// Does this request carry any Sec-Fetch-* header? Browsers set them on every
// request; nothing else does.
bool HasSecFetchHeader(const httplib::Request& req) {
    for (const auto& [name, value] : req.headers) {
        (void)value;
        if (name.size() >= 10 &&
            ToLowerAscii(name.substr(0, 10)) == "sec-fetch-") {
            return true;
        }
    }
    return false;
}

std::string HostOnly(const std::string& host) {
    if (!host.empty() && host.front() == '[') {
        const auto close = host.find(']');
        return close == std::string::npos ? host : host.substr(0, close + 1);
    }
    const auto colon = host.find(':');
    return colon == std::string::npos ? host : host.substr(0, colon);
}

// Does the request carry a body httplib has not read yet? The pre-routing
// hook runs before the body is read.
bool HasUnreadBody(const httplib::Request& req) {
    if (req.has_header("Transfer-Encoding")) return true;
    const auto length = req.get_header_value("Content-Length");
    return !length.empty() && length != "0";
}

// Answer a refused request with 403 and `body`.
//
// A request without a body is answered at once. One with a body must not be:
// replying and closing the socket while that body is still unread makes TCP
// send a reset, and the client loses the 403 that tells it what to allow
// (seen on Windows in CI, and with a 2 MB body on Linux). So the 403 is only
// prepared here; httplib then reads the body as usual, and the pre-request
// hook (or, for an unknown path, httplib's own "not routed" branch, which
// keeps a status already set) sends it before any handler runs.
httplib::Server::HandlerResponse Refuse(const httplib::Request& req,
                                        httplib::Response& res,
                                        const std::string& body) {
    res.status = 403;
    res.set_content(body, "application/json");
    return HasUnreadBody(req) ? httplib::Server::HandlerResponse::Unhandled
                              : httplib::Server::HandlerResponse::Handled;
}

} // anonymous namespace

struct McpHttpServer::Impl {
    // McpServer's stream parameters are stdio-only concerns (Run()); this
    // transport only ever calls HandleMessage, so the default cin/cout
    // binding is harmless dead weight, not a real dependency.
    McpServer mcp;
    httplib::Server http;
    // httplib::Server dispatches requests on a thread pool by default —
    // McpServer::initialized_ and the underlying DuckDB Connection each
    // catalog_* handler closes over are not safe for concurrent access
    // from multiple threads. Serializing /mcp handling trades request
    // concurrency for correctness; revisit with per-request connections
    // if throughput becomes a bottleneck.
    std::mutex mcp_mutex;

    HttpSecurityOptions security;
    // Hosts already warned about, so a scripted attack cannot flood stderr
    // with one line per request. Guarded by warned_hosts_mutex because the
    // warning is emitted from the pre-routing hook, which runs on httplib's
    // thread pool — before /mcp's own lock is taken.
    std::set<std::string> warned_hosts;
    std::mutex warned_hosts_mutex;

    Impl(ToolRegistry registry, HttpSecurityOptions security_options)
        : mcp(std::move(registry)), security(std::move(security_options)) {}

    // Say something about an unrecognised Host once per distinct value, so a
    // scripted attack cannot flood stderr with one line per request.
    void ReportHostOnce(const std::string& host, bool refused) {
        {
            std::lock_guard<std::mutex> lock(warned_hosts_mutex);
            if (!warned_hosts.insert(host).second) {
                return;
            }
        }
        if (refused) {
            std::cerr << "Refused a browser request for Host '" << host
                      << "': not loopback, an IP literal, or a configured host. "
                         "If that is an address you serve on, allow it with "
                         "--allowed-hosts " << HostOnly(host)
                      << " (or ERPL_ADT_ALLOWED_HOSTS). If it is not, this is "
                         "what a DNS-rebinding attempt looks like.\n";
            return;
        }
        std::cerr << "Note: served a non-browser request for Host '" << host
                  << "', which is not loopback, an IP literal, or a configured "
                     "host. Browsers using that name are refused — allow it "
                     "with --allowed-hosts " << HostOnly(host) << ".\n";
    }
};

McpHttpServer::McpHttpServer(ToolRegistry registry, bool serve_webui)
    : McpHttpServer(std::move(registry), serve_webui, HttpSecurityOptions{}) {}

McpHttpServer::McpHttpServer(ToolRegistry registry, bool serve_webui,
                             HttpSecurityOptions security)
    : impl_(std::make_unique<Impl>(std::move(registry), std::move(security))) {
    // CORS + Origin validation. A browser-based client (the catalog web
    // UI served elsewhere, HLD.md §4 hosted mode) needs CORS headers to reach
    // /mcp at all — but this endpoint executes SAP writes, so the origin
    // asking has to be one we accept, and the answer is never "*" unless the
    // operator asked for it. What is allowed by default (same-origin,
    // loopback, no Origin at all) is in mcp/http_security.hpp; the effect is
    // that non-browser clients and the embedded UI are unaffected, and a
    // random page the developer visits is not.
    //
    // Applied via a pre-routing hook rather than per-handler so a new route
    // can't accidentally omit it.
    impl_->http.set_payload_max_length(kMaxRequestBodyBytes);

    // Refusals are decided here, before the body is read; one with a body is
    // only prepared (Refuse) and sent by the pre-request hook below, which
    // recognises it by res.status == 403.
    impl_->http.set_pre_routing_handler([this](const httplib::Request& req,
                                               httplib::Response& res) {
        // Host first, and on its own: DNS rebinding hands the attacker both
        // the Host and the Origin, so the same-origin rule below cannot see
        // it — checking Host first is what makes a rebound name refusable
        // whatever Origin it claims.
        //
        // Only browser-originated requests are held to it. Rebinding is a
        // browser attack, and a browser announces itself: Origin on every
        // POST, Sec-Fetch-* on everything modern. curl and native MCP clients
        // may go on using whatever hostname they like.
        // No page may frame this one, and no browser may guess a type.
        res.set_header("X-Frame-Options", "DENY");
        res.set_header("Content-Security-Policy", "frame-ancestors 'none'");
        res.set_header("X-Content-Type-Options", "nosniff");
        res.set_header("Referrer-Policy", "no-referrer");

        const auto host = req.get_header_value("Host");
        const auto origin = req.get_header_value("Origin");
        if (!IsAllowed(ClassifyHost(host, impl_->security))) {
            const bool browser = IsBrowserRequest(origin, HasSecFetchHeader(req));
            impl_->ReportHostOnce(host, browser);
            if (browser) {
                return Refuse(req, res,
                              nlohmann::json{
                                  {"error", "host '" + host +
                                                "' not allowed; start the server with "
                                                "--allowed-hosts " + HostOnly(host) +
                                                " (or set ERPL_ADT_ALLOWED_HOSTS) if that "
                                                "is an address you serve on"}}
                                  .dump());
            }
        }

        const auto verdict = ClassifyOrigin(origin, host, impl_->security);

        if (!IsAllowed(verdict)) {
            return Refuse(req, res,
                          R"({"error":"origin not allowed; pass --cors-origin to allow it"})");
        }

        if (!origin.empty()) {
            // Echo the caller's origin, never "*" — except when the operator
            // explicitly configured the wildcard escape hatch.
            res.set_header("Access-Control-Allow-Origin",
                           verdict == OriginVerdict::Wildcard ? "*" : origin);
            res.set_header("Vary", "Origin");
        }
        res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type, Authorization");
        if (req.method == "OPTIONS") {
            res.status = 204;
            return httplib::Server::HandlerResponse::Handled;
        }
        return httplib::Server::HandlerResponse::Unhandled;
    });

    // Runs after httplib has read the body, before a matched route's handler:
    // a request refused above (status already 403, see Refuse) goes out here,
    // so no handler ever runs for it. Coupled to the pre-routing hook through
    // res.status == 403: nothing else may set 403 before routing (crew F10).
    impl_->http.set_pre_request_handler([](const httplib::Request&,
                                           httplib::Response& res) {
        return res.status == 403 ? httplib::Server::HandlerResponse::Handled
                                 : httplib::Server::HandlerResponse::Unhandled;
    });

    impl_->http.Post("/mcp", [this](const httplib::Request& req, httplib::Response& res) {
        // Authenticate before taking the lock and before parsing: a rejected
        // request must not execute a tool or hold up a legitimate one.
        if (!BearerTokenMatches(req.get_header_value("Authorization"),
                                impl_->security.auth_token)) {
            res.status = 401;
            res.set_header("WWW-Authenticate", "Bearer");
            res.set_content(
                R"({"jsonrpc":"2.0","id":null,"error":{"code":-32600,)"
                R"("message":"Unauthorized: missing or invalid bearer token"}})",
                "application/json");
            return;
        }

        nlohmann::json message;
        try {
            message = nlohmann::json::parse(req.body);
        } catch (const nlohmann::json::exception&) {
            nlohmann::json err = {{"jsonrpc", "2.0"},
                                  {"id", nullptr},
                                  {"error", {{"code", -32700}, {"message", "Parse error"}}}};
            res.status = 400;
            res.set_content(err.dump(), "application/json");
            return;
        }

        // What a tool call has to fetch first is fetched before the lock is
        // taken: other calls go on meanwhile.
        impl_->mcp.Prepare(message);
        // A browser names its page in Origin: that is the web UI. Any other
        // client is an agent, also on the web UI's server.
        if (!req.has_header("Origin")) AttributeToAgent(message);

        std::unique_lock<std::mutex> lock(impl_->mcp_mutex);

        std::optional<nlohmann::json> response;
        try {
            response = impl_->mcp.HandleMessage(message);
        } catch (const nlohmann::json::exception& e) {
            auto id = (message.is_object() && message.contains("id")) ? message["id"]
                                                                        : nlohmann::json(nullptr);
            nlohmann::json err = {
                {"jsonrpc", "2.0"},
                {"id", id},
                {"error", {{"code", -32603}, {"message", std::string("Internal error: ") + e.what()}}}};
            res.status = 500;
            res.set_content(err.dump(), "application/json");
            return;
        }
        // Compressing a large answer holds up no other call.
        lock.unlock();

        if (!response.has_value()) {
            // Notification (e.g. notifications/initialized) — no body per
            // JSON-RPC 2.0. The transport spec asks for 202 Accepted: the
            // message was taken, and there is nothing to answer with.
            res.status = 202;
            return;
        }

        // An unimplemented method gets HTTP 404 alongside its -32601 body.
        // The pairing is what a client probes to tell a modern server from a
        // legacy HTTP+SSE one, and it costs nothing to be honest about.
        if (response->contains("error") && response->at("error").is_object() &&
            response->at("error").value("code", 0) == -32601) {
            res.status = 404;
        }
        SendBody(req, res, response->dump(), "application/json");
    });

    // /mcp answers POST only. Registered here, before the web UI's catch-all
    // Get(".*") below, or that catch-all would swallow GET /mcp and serve the
    // SPA's index.html instead of a 405.
    const auto method_not_allowed = [](const httplib::Request&,
                                       httplib::Response& res) {
        res.status = 405;
        res.set_header("Allow", "POST, OPTIONS");
        res.set_content(
            R"({"jsonrpc":"2.0","id":null,"error":{"code":-32600,)"
            R"("message":"/mcp accepts POST only"}})",
            "application/json");
    };
    impl_->http.Get("/mcp", method_not_allowed);
    impl_->http.Delete("/mcp", method_not_allowed);

    impl_->http.Get("/healthz", [](const httplib::Request&, httplib::Response& res) {
        res.set_content(R"({"status":"ok"})", "application/json");
    });

    // Where monitoring looks by habit: not the web page with a 200.
    const auto not_found = [](const httplib::Request&, httplib::Response& res) {
        res.status = 404;
        res.set_content(R"({"error":"not found; the health check is /healthz"})",
                        "application/json");
    };
    impl_->http.Get("/health", not_found);
    impl_->http.Get("/metrics", not_found);

    if (serve_webui) {
#ifdef ERPL_ADT_HAVE_WEBUI
        impl_->http.Get(".*", [](const httplib::Request& req, httplib::Response& res) {
            static const auto fs = cmrc::webui::get_filesystem();
            // Strip the leading '/' — cmrc paths are relative (e.g. "index.html",
            // "assets/foo.png"), not absolute.
            std::string path = req.path.empty() ? "" : req.path.substr(1);
            if (!fs.is_file(path)) {
                // SPA fallback: the app does client-side path routing (e.g.
                // /entity/<id>), so a hard refresh or deep link on any such path
                // must still serve index.html — the app's own router resolves it
                // client-side. A real missing asset (e.g. a stale cached path)
                // also falls through here, but that's indistinguishable from a
                // valid deep link without duplicating the app's route table.
                path = "index.html";
            }
            auto file = fs.open(path);
            SendBody(req, res, std::string(file.begin(), file.end()),
                     std::string(MimeTypeForPath(path)));
        });
#else
        impl_->http.Get(".*", [](const httplib::Request&, httplib::Response& res) {
            res.status = 501;
            res.set_content(
                "Web UI not embedded in this build. Run 'make ui' (requires "
                "Node) and rebuild erpl-adt.\n",
                "text/plain");
        });
#endif
    }
}

McpHttpServer::~McpHttpServer() = default;

bool McpHttpServer::Run(const std::string& host, uint16_t port) {
    return impl_->http.listen(host, port);
}

bool McpHttpServer::Bind(const std::string& host, uint16_t port) {
    // httplib's default sets SO_REUSEPORT: a second server on a taken port would
    // start and take over part of the requests.
    impl_->http.set_socket_options([](socket_t sock) {
#ifdef _WIN32
        const int option = SO_EXCLUSIVEADDRUSE;
#else
        const int option = SO_REUSEADDR;
#endif
        const int yes = 1;
        ::setsockopt(sock, SOL_SOCKET, option, reinterpret_cast<const char*>(&yes), sizeof(yes));
    });
    return impl_->http.bind_to_port(host, port);
}

bool McpHttpServer::Serve() { return impl_->http.listen_after_bind(); }

void McpHttpServer::Stop() { impl_->http.stop(); }

} // namespace erpl_adt

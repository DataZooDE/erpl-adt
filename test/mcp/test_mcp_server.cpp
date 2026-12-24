#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/mcp/mcp_server.hpp>

#include <sstream>

using namespace erpl_adt;

namespace {

ToolRegistry MakeTestRegistry() {
    ToolRegistry registry;
    registry.Register("echo", "Echo the input",
        {{"type", "object"},
         {"properties", {{"message", {{"type", "string"}}}}},
         {"required", nlohmann::json::array({"message"})}},
        [](const nlohmann::json& params) -> ToolResult {
            return {false, nlohmann::json::array({
                {{"type", "text"}, {"text", params.value("message", "")}}
            })};
        });
    return registry;
}

} // anonymous namespace

// ===========================================================================
// HandleMessage
// ===========================================================================

TEST_CASE("McpServer: initialize returns capabilities", "[mcp][server]") {
    std::istringstream in;
    std::ostringstream out;
    McpServer server(MakeTestRegistry(), in, out);

    nlohmann::json msg = {
        {"jsonrpc", "2.0"},
        {"id", 1},
        {"method", "initialize"},
        {"params", {{"protocolVersion", "2024-11-05"}}}
    };

    auto response = server.HandleMessage(msg);
    REQUIRE(response.has_value());

    auto& r = *response;
    CHECK(r["jsonrpc"] == "2.0");
    CHECK(r["id"] == 1);
    CHECK(r["result"]["protocolVersion"] == "2024-11-05");
    CHECK(r["result"]["serverInfo"]["name"] == "erpl-adt");
    CHECK(r["result"]["capabilities"].contains("tools"));
}

TEST_CASE("McpServer: tools/list returns registered tools", "[mcp][server]") {
    std::istringstream in;
    std::ostringstream out;
    McpServer server(MakeTestRegistry(), in, out);

    nlohmann::json msg = {
        {"jsonrpc", "2.0"},
        {"id", 2},
        {"method", "tools/list"}
    };

    auto response = server.HandleMessage(msg);
    REQUIRE(response.has_value());

    auto& tools = (*response)["result"]["tools"];
    REQUIRE(tools.size() == 1);
    CHECK(tools[0]["name"] == "echo");
    CHECK(tools[0]["description"] == "Echo the input");
    CHECK(tools[0]["inputSchema"]["type"] == "object");
}

TEST_CASE("McpServer: tools/call executes tool", "[mcp][server]") {
    std::istringstream in;
    std::ostringstream out;
    McpServer server(MakeTestRegistry(), in, out);

    nlohmann::json msg = {
        {"jsonrpc", "2.0"},
        {"id", 3},
        {"method", "tools/call"},
        {"params", {
            {"name", "echo"},
            {"arguments", {{"message", "hello world"}}}
        }}
    };

    auto response = server.HandleMessage(msg);
    REQUIRE(response.has_value());

    auto& content = (*response)["result"]["content"];
    REQUIRE(content.size() == 1);
    CHECK(content[0]["type"] == "text");
    CHECK(content[0]["text"] == "hello world");
}

TEST_CASE("McpServer: tools/call unknown tool returns invalid-params", "[mcp][server]") {
    std::istringstream in;
    std::ostringstream out;
    McpServer server(MakeTestRegistry(), in, out);

    nlohmann::json msg = {
        {"jsonrpc", "2.0"},
        {"id", 4},
        {"method", "tools/call"},
        {"params", {{"name", "nonexistent"}}}
    };

    auto response = server.HandleMessage(msg);
    REQUIRE(response.has_value());
    REQUIRE((*response).contains("error"));
    // tools/call is implemented; it is the *name* parameter that is wrong, so
    // this is -32602. -32601 stays for a method the server does not implement,
    // which is how a client tells the two apart.
    CHECK((*response)["error"]["code"] == -32602);
}

TEST_CASE("McpServer: unknown method returns error", "[mcp][server]") {
    std::istringstream in;
    std::ostringstream out;
    McpServer server(MakeTestRegistry(), in, out);

    nlohmann::json msg = {
        {"jsonrpc", "2.0"},
        {"id", 5},
        {"method", "unknown/method"}
    };

    auto response = server.HandleMessage(msg);
    REQUIRE(response.has_value());
    CHECK((*response)["error"]["code"] == -32601);
}

TEST_CASE("McpServer: notification returns no response", "[mcp][server]") {
    std::istringstream in;
    std::ostringstream out;
    McpServer server(MakeTestRegistry(), in, out);

    nlohmann::json msg = {
        {"jsonrpc", "2.0"},
        {"method", "notifications/initialized"}
    };

    auto response = server.HandleMessage(msg);
    CHECK_FALSE(response.has_value());
}

TEST_CASE("McpServer: tools/call missing name returns error", "[mcp][server]") {
    std::istringstream in;
    std::ostringstream out;
    McpServer server(MakeTestRegistry(), in, out);

    nlohmann::json msg = {
        {"jsonrpc", "2.0"},
        {"id", 6},
        {"method", "tools/call"},
        {"params", nlohmann::json::object()}
    };

    auto response = server.HandleMessage(msg);
    REQUIRE(response.has_value());
    CHECK((*response)["error"]["code"] == -32602);
}

// ===========================================================================
// Run (stdio loop)
// ===========================================================================

TEST_CASE("McpServer: Run processes multiple messages", "[mcp][server]") {
    std::string input;
    input += nlohmann::json({
        {"jsonrpc", "2.0"}, {"id", 1}, {"method", "initialize"},
        {"params", {{"protocolVersion", "2024-11-05"}}}
    }).dump() + "\n";
    input += nlohmann::json({
        {"jsonrpc", "2.0"}, {"id", 2}, {"method", "tools/list"}
    }).dump() + "\n";

    std::istringstream in(input);
    std::ostringstream out;
    McpServer server(MakeTestRegistry(), in, out);

    server.Run();

    // Parse output lines.
    std::istringstream output(out.str());
    std::string line;

    REQUIRE(std::getline(output, line));
    auto resp1 = nlohmann::json::parse(line);
    CHECK(resp1["id"] == 1);
    CHECK(resp1["result"]["protocolVersion"] == "2024-11-05");

    REQUIRE(std::getline(output, line));
    auto resp2 = nlohmann::json::parse(line);
    CHECK(resp2["id"] == 2);
    CHECK(resp2["result"]["tools"].size() == 1);
}

TEST_CASE("McpServer: Run handles parse errors", "[mcp][server]") {
    std::istringstream in("not json\n");
    std::ostringstream out;
    McpServer server(MakeTestRegistry(), in, out);

    server.Run();

    auto resp = nlohmann::json::parse(out.str());
    CHECK(resp.contains("error"));
    CHECK(resp["error"]["code"] == -32700);
}

// ===========================================================================
// Malformed-input hardening — server must not crash on bad parameter types.
// ===========================================================================

TEST_CASE("McpServer: tools/call with non-string name returns error, no throw",
          "[mcp][server][hardening]") {
    std::istringstream in;
    std::ostringstream out;
    McpServer server(MakeTestRegistry(), in, out);

    nlohmann::json msg = {
        {"jsonrpc", "2.0"},
        {"id", 7},
        {"method", "tools/call"},
        {"params", {{"name", 123}}}  // number instead of string
    };

    std::optional<nlohmann::json> response;
    REQUIRE_NOTHROW(response = server.HandleMessage(msg));
    REQUIRE(response.has_value());
    REQUIRE((*response).contains("error"));
    CHECK((*response)["error"]["code"] == -32602);
}

TEST_CASE("McpServer: tools/call with null name returns error, no throw",
          "[mcp][server][hardening]") {
    std::istringstream in;
    std::ostringstream out;
    McpServer server(MakeTestRegistry(), in, out);

    nlohmann::json msg = {
        {"jsonrpc", "2.0"},
        {"id", 8},
        {"method", "tools/call"},
        {"params", {{"name", nullptr}}}
    };

    std::optional<nlohmann::json> response;
    REQUIRE_NOTHROW(response = server.HandleMessage(msg));
    REQUIRE(response.has_value());
    REQUIRE((*response).contains("error"));
    CHECK((*response)["error"]["code"] == -32602);
}

TEST_CASE("McpServer: tools/call with string params returns error, no throw",
          "[mcp][server][hardening]") {
    std::istringstream in;
    std::ostringstream out;
    McpServer server(MakeTestRegistry(), in, out);

    nlohmann::json msg = {
        {"jsonrpc", "2.0"},
        {"id", 9},
        {"method", "tools/call"},
        {"params", "not-an-object"}  // string instead of object
    };

    std::optional<nlohmann::json> response;
    REQUIRE_NOTHROW(response = server.HandleMessage(msg));
    REQUIRE(response.has_value());
    REQUIRE((*response).contains("error"));
    CHECK((*response)["error"]["code"] == -32602);
}

TEST_CASE("McpServer: method as non-string returns error, no throw",
          "[mcp][server][hardening]") {
    std::istringstream in;
    std::ostringstream out;
    McpServer server(MakeTestRegistry(), in, out);

    nlohmann::json msg = {
        {"jsonrpc", "2.0"},
        {"id", 10},
        {"method", 42}  // number instead of string
    };

    std::optional<nlohmann::json> response;
    REQUIRE_NOTHROW(response = server.HandleMessage(msg));
    REQUIRE(response.has_value());
    REQUIRE((*response).contains("error"));
    // Invalid request shape: -32600.
    CHECK((*response)["error"]["code"] == -32600);
}

TEST_CASE("McpServer: Run continues after a type-error frame",
          "[mcp][server][hardening]") {
    std::string input;
    // First frame: bad shape (non-string name).
    input += nlohmann::json({
        {"jsonrpc", "2.0"}, {"id", 100}, {"method", "tools/call"},
        {"params", {{"name", 999}}}
    }).dump() + "\n";
    // Second frame: valid.
    input += nlohmann::json({
        {"jsonrpc", "2.0"}, {"id", 101}, {"method", "tools/list"}
    }).dump() + "\n";

    std::istringstream in(input);
    std::ostringstream out;
    McpServer server(MakeTestRegistry(), in, out);

    REQUIRE_NOTHROW(server.Run());

    // Both responses must have been emitted, in order.
    std::istringstream output(out.str());
    std::string line;
    REQUIRE(std::getline(output, line));
    auto r1 = nlohmann::json::parse(line);
    CHECK(r1["id"] == 100);
    REQUIRE(r1.contains("error"));
    CHECK(r1["error"]["code"] == -32602);

    REQUIRE(std::getline(output, line));
    auto r2 = nlohmann::json::parse(line);
    CHECK(r2["id"] == 101);
    REQUIRE(r2.contains("result"));
    CHECK(r2["result"]["tools"].size() == 1);
}

// ===========================================================================
// Protocol version negotiation
//
// The version used to be answered as "2024-11-05" regardless of what the
// client asked for, with params ignored entirely.
// ===========================================================================

TEST_CASE("McpServer: initialize echoes a supported version", "[mcp][server][protocol]") {
    std::istringstream in;
    std::ostringstream out;
    McpServer server(MakeTestRegistry(), in, out);

    for (const auto* version : {"2024-11-05", "2025-03-26", "2025-06-18"}) {
        nlohmann::json msg = {{"jsonrpc", "2.0"},
                              {"id", 1},
                              {"method", "initialize"},
                              {"params", {{"protocolVersion", version}}}};
        auto response = server.HandleMessage(msg);
        REQUIRE(response.has_value());
        INFO("requested: " << version);
        CHECK((*response)["result"]["protocolVersion"] == version);
    }
}

TEST_CASE("McpServer: an unknown version negotiates down to the newest supported",
          "[mcp][server][protocol]") {
    std::istringstream in;
    std::ostringstream out;
    McpServer server(MakeTestRegistry(), in, out);

    nlohmann::json msg = {{"jsonrpc", "2.0"},
                          {"id", 1},
                          {"method", "initialize"},
                          {"params", {{"protocolVersion", "2099-01-01"}}}};
    auto response = server.HandleMessage(msg);
    REQUIRE(response.has_value());
    CHECK((*response)["result"]["protocolVersion"] == "2025-06-18");
}

TEST_CASE("McpServer: initialize without params still answers a version",
          "[mcp][server][protocol]") {
    // Older clients that send no params must not regress into an error.
    std::istringstream in;
    std::ostringstream out;
    McpServer server(MakeTestRegistry(), in, out);

    nlohmann::json msg = {{"jsonrpc", "2.0"}, {"id", 1}, {"method", "initialize"}};
    auto response = server.HandleMessage(msg);
    REQUIRE(response.has_value());
    CHECK((*response)["result"]["protocolVersion"] == "2025-06-18");
    CHECK((*response)["result"]["serverInfo"]["name"] == "erpl-adt");
}

TEST_CASE("McpServer: ping is answered with an empty result", "[mcp][server]") {
    std::istringstream in;
    std::ostringstream out;
    McpServer server(MakeTestRegistry(), in, out);
    const auto response =
        server.HandleMessage({{"jsonrpc", "2.0"}, {"id", 7}, {"method", "ping"}});
    REQUIRE(response.has_value());
    CHECK((*response)["result"] == nlohmann::json::object());
}

TEST_CASE("McpServer: over stdio an export cannot be asked for without a limit",
          "[mcp][server]") {
    std::vector<nlohmann::json> seen;
    ToolRegistry registry;
    registry.Register("catalog_export", "", {{"type", "object"}},
                      [&](const nlohmann::json& args) {
                          seen.push_back(args);
                          return ToolResult{false, nlohmann::json::array()};
                      });
    std::string lines;
    for (const long long max_chars : {0LL, 100000000LL, 500LL}) {
        lines += nlohmann::json({{"jsonrpc", "2.0"},
                                 {"id", 1},
                                 {"method", "tools/call"},
                                 {"params",
                                  {{"name", "catalog_export"},
                                   {"arguments", {{"max_chars", max_chars}}}}}})
                     .dump() +
                 "\n";
    }
    std::istringstream in(lines);
    std::ostringstream out;
    McpServer(std::move(registry), in, out).Run();

    REQUIRE(seen.size() == 3);
    CHECK_FALSE(seen[0].contains("max_chars"));
    CHECK_FALSE(seen[1].contains("max_chars"));
    CHECK(seen[2]["max_chars"] == 500);
}

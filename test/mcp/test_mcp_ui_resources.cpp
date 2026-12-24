#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/mcp/mcp_server.hpp>

#include <map>
#include <sstream>
#include <string>
#include <vector>

using namespace erpl_adt;
using Json = nlohmann::json;

namespace {

constexpr const char* kMime = "text/html;profile=mcp-app";

void AddTool(ToolRegistry& registry, const std::string& name) {
    registry.Register(name, name, {{"type", "object"}},
                      [](const Json&) -> ToolResult { return {false, Json::array()}; });
}

ToolRegistry CatalogRegistry() {
    ToolRegistry registry;
    for (const auto* name :
         {"catalog_search", "catalog_object_types", "catalog_object_subtypes", "catalog_get",
          "catalog_where_used", "catalog_edges", "catalog_lineage", "catalog_lineage_diagram",
          "catalog_driver_tree", "catalog_sync_status",
          "catalog_stats", "catalog_annotate", "adt_search"}) {
        AddTool(registry, name);
    }
    return registry;
}

ToolRegistry PlainRegistry() {
    ToolRegistry registry;
    AddTool(registry, "adt_search");
    return registry;
}

Json Rpc(ToolRegistry registry, const std::string& method, const Json& params = Json::object()) {
    std::istringstream in;
    std::ostringstream out;
    McpServer server(std::move(registry), in, out);
    auto response = server.HandleMessage(
        {{"jsonrpc", "2.0"}, {"id", 1}, {"method", method}, {"params", params}});
    REQUIRE(response.has_value());
    return *response;
}

std::vector<std::string> ListedUris(ToolRegistry registry) {
    auto response = Rpc(std::move(registry), "resources/list");
    REQUIRE(response.contains("result"));
    std::vector<std::string> uris;
    for (const auto& r : response["result"]["resources"]) {
        uris.push_back(r["uri"].get<std::string>());
    }
    return uris;
}

const std::vector<std::string> kAllUris = {"ui://erpl-adt/search", "ui://erpl-adt/entity",
                                           "ui://erpl-adt/lineage", "ui://erpl-adt/sync"};

}  // namespace

TEST_CASE("MCP UI: initialize advertises resources and the ui extension", "[mcp][ui]") {
    auto response = Rpc(CatalogRegistry(), "initialize", {{"protocolVersion", "2025-06-18"}});
    const auto& caps = response["result"]["capabilities"];

    CHECK(caps.contains("tools"));
    REQUIRE(caps.contains("resources"));
    CHECK(caps["resources"] == Json{{"subscribe", false}, {"listChanged", false}});
    REQUIRE(caps.contains("extensions"));
    CHECK(caps["extensions"]["io.modelcontextprotocol/ui"] ==
          Json{{"mimeTypes", Json::array({kMime})}});
}

TEST_CASE("MCP UI: resources/list returns the four views", "[mcp][ui]") {
    auto response = Rpc(CatalogRegistry(), "resources/list");
    REQUIRE(response.contains("result"));
    const auto& resources = response["result"]["resources"];
    REQUIRE(resources.size() == 4);
    CHECK(ListedUris(CatalogRegistry()) == kAllUris);
    for (const auto& r : resources) {
        CHECK(r["mimeType"] == kMime);
        CHECK_FALSE(r["name"].get<std::string>().empty());
        CHECK_FALSE(r["description"].get<std::string>().empty());
    }
}

TEST_CASE("MCP UI: a server without catalog tools lists no views", "[mcp][ui]") {
    CHECK(ListedUris(PlainRegistry()).empty());

    auto read = Rpc(PlainRegistry(), "resources/read", {{"uri", "ui://erpl-adt/entity"}});
    CHECK(read["error"]["code"] == -32002);
}

TEST_CASE("MCP UI: only views with a registered tool are listed", "[mcp][ui]") {
    ToolRegistry registry;
    AddTool(registry, "catalog_stats");
    CHECK(ListedUris(std::move(registry)) == std::vector<std::string>{"ui://erpl-adt/sync"});
}

TEST_CASE("MCP UI: resources/read returns self-contained HTML", "[mcp][ui]") {
    for (const auto& uri : kAllUris) {
        INFO(uri);
        auto response = Rpc(CatalogRegistry(), "resources/read", {{"uri", uri}});
        REQUIRE(response.contains("result"));
        const auto& contents = response["result"]["contents"];
        REQUIRE(contents.size() == 1);
        CHECK(contents[0]["uri"] == uri);
        CHECK(contents[0]["mimeType"] == kMime);
        CHECK(contents[0]["_meta"] ==
              Json{{"ui",
                    {{"csp",
                      {{"connectDomains", Json::array()}, {"resourceDomains", Json::array()}}},
                     {"prefersBorder", true}}}});

        auto html = contents[0]["text"].get<std::string>();
        CHECK(html.find("<html") != std::string::npos);
        // XML namespace names (the SVG sanitizer creates elements in the SVG
        // namespace) are identifiers, not URLs anything fetches.
        for (const std::string ns : {"http://www.w3.org/2000/svg", "http://www.w3.org/1999/xlink",
                                     "http://www.w3.org/1999/xhtml", "http://www.w3.org/XML/1998/namespace",
                                     "http://www.w3.org/2000/xmlns/"}) {
            for (auto at = html.find(ns); at != std::string::npos; at = html.find(ns)) {
                html.erase(at, ns.size());
            }
        }
        CHECK(html.find("http://") == std::string::npos);
        CHECK(html.find("https://") == std::string::npos);
    }
}

TEST_CASE("MCP UI: resources/read rejects bad and unknown uris", "[mcp][ui]") {
    for (const auto& params : {Json::object(), Json{{"uri", ""}}, Json{{"uri", 7}}}) {
        INFO(params.dump());
        auto response = Rpc(CatalogRegistry(), "resources/read", params);
        CHECK(response["error"]["code"] == -32602);
    }

    auto unknown = Rpc(CatalogRegistry(), "resources/read", {{"uri", "ui://erpl-adt/nope"}});
    CHECK(unknown["error"]["code"] == -32002);
    CHECK(unknown["error"]["data"]["uri"] == "ui://erpl-adt/nope");
}

TEST_CASE("MCP UI: resources/templates/list is empty", "[mcp][ui]") {
    auto response = Rpc(CatalogRegistry(), "resources/templates/list");
    CHECK(response["result"] == Json{{"resourceTemplates", Json::array()}});
}

TEST_CASE("MCP UI: tools/list links tools to their view", "[mcp][ui]") {
    auto response = Rpc(CatalogRegistry(), "tools/list");
    std::map<std::string, std::string> linked;
    for (const auto& tool : response["result"]["tools"]) {
        if (tool.contains("_meta")) {
            linked[tool["name"].get<std::string>()] =
                tool["_meta"]["ui"]["resourceUri"].get<std::string>();
        }
    }

    const std::map<std::string, std::string> expected = {
        {"catalog_search", "ui://erpl-adt/search"},
        {"catalog_object_types", "ui://erpl-adt/search"},
        {"catalog_object_subtypes", "ui://erpl-adt/search"},
        {"catalog_get", "ui://erpl-adt/entity"},
        {"catalog_where_used", "ui://erpl-adt/lineage"},
        {"catalog_edges", "ui://erpl-adt/lineage"},
        {"catalog_lineage", "ui://erpl-adt/lineage"},
        {"catalog_lineage_diagram", "ui://erpl-adt/lineage"},
        {"catalog_driver_tree", "ui://erpl-adt/lineage"},
        {"catalog_sync_status", "ui://erpl-adt/sync"},
        {"catalog_stats", "ui://erpl-adt/sync"},
    };
    CHECK(linked == expected);
}

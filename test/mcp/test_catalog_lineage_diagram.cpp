#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/catalog_ids.hpp>
#include <erpl_adt/mcp/catalog_lineage_graph.hpp>
#include <erpl_adt/mcp/catalog_tool_handlers.hpp>
#include <erpl_adt/mcp/tool_metadata.hpp>
#include <erpl_adt/storage/duckdb_catalog_store.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <random>
#include <regex>
#include <set>

using namespace erpl_adt;
using Json = nlohmann::json;

namespace {

struct Object {
    std::string name;
    std::string type;
};

EntityId Id(const std::string& name) {
    return DeriveEntityId("A4H", CatalogDomain::Bw, "ADSO", name);
}

// `edges`: {from, to, kind}
std::shared_ptr<ICatalogStore> MakeStore(
    const std::vector<Object>& objects,
    const std::vector<std::array<std::string, 3>>& edges) {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    CatalogFeed feed;
    feed.system_sid = "A4H";
    feed.built_at = "2026-07-19T10:00:00Z";
    for (const auto& object : objects) {
        CatalogEntity entity(Id(object.name));
        entity.system_sid = "A4H";
        entity.domain = CatalogDomain::Bw;
        entity.object_type = object.type;
        entity.technical_name = object.name;
        entity.display_name = "The <" + object.name + "> & more";
        entity.extracted_at = "2026-07-19T10:00:00Z";
        feed.entities.push_back(entity);
    }
    for (const auto& [from, to, kind] : edges) {
        CatalogEdge edge(Id(from), Id(to));
        edge.id = from + "->" + to + ":" + kind;
        edge.kind = kind;
        edge.extracted_at = "2026-07-19T10:00:00Z";
        feed.edges.push_back(edge);
    }
    REQUIRE(store->WriteFeed(feed).IsOk());
    return store;
}

// RSDS -> TRFN -> ADSO -> HCPR -> two queries, plus what is not data flow.
std::shared_ptr<ICatalogStore> MakeFlowStore() {
    return MakeStore({{"SRC", "RSDS"},
                      {"TRF", "TRFN"},
                      {"DSO", "ADSO"},
                      {"CP", "HCPR"},
                      {"Q1", "ELEM"},
                      {"Q2", "ELEM"},
                      {"IO", "IOBJ"},
                      {"FM", "FUGR/FF"}},
                     {{"SRC", "TRF", "lineage"},
                      {"TRF", "DSO", "lineage"},
                      {"DSO", "CP", "hcpr_input"},
                      {"CP", "Q1", "elem-provider"},
                      {"CP", "Q2", "uses"},
                      {"DSO", "IO", "uses_iobj"},
                      {"FM", "DSO", "uses"}});
}

class FakeRenderer : public IDiagramRenderer {
public:
    Result<std::string, std::string> RenderSvg(const LineageGraph&,
                                               DiagramVariant variant) override {
        return Result<std::string, std::string>::Ok(
            variant == DiagramVariant::Dark ? "<svg>dark</svg>" : "<svg>light</svg>");
    }
};

Json Call(const std::shared_ptr<ICatalogStore>& store, Json params,
          std::shared_ptr<IDiagramRenderer> renderer = std::make_shared<FakeRenderer>()) {
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store, std::move(renderer));
    auto result = registry.Execute("catalog_lineage_diagram", params);
    INFO(result.content.dump());
    REQUIRE_FALSE(result.is_error);
    return result.structured;
}

std::map<std::string, int> Depths(const Json& j) {
    std::map<std::string, int> depths;
    for (const auto& node : j.at("nodes")) depths[node.at("technical_name")] = node.at("depth");
    return depths;
}

std::set<std::string> Edges(const Json& j) {
    std::map<std::string, std::string> names;
    for (const auto& node : j.at("nodes")) names[node.at("id")] = node.at("technical_name");
    std::set<std::string> edges;
    for (const auto& edge : j.at("edges")) {
        edges.insert(names.at(edge.at("from_id")) + ">" + names.at(edge.at("to_id")) + " " +
                     edge.at("kind").get<std::string>());
    }
    return edges;
}

// A directory without any extension, so nothing can be loaded and nothing is
// installed: the "offline, never installed" machine.
std::shared_ptr<IDiagramRenderer> UnavailableRenderer() {
    const auto directory = std::filesystem::temp_directory_path() /
                           ("erpl-adt-noext-" + std::to_string(std::random_device{}()));
    std::filesystem::create_directories(directory);
    AnofoxRendererOptions options;
    options.allow_install = false;
    options.extension_directory = directory.string();
    return MakeAnofoxDiagramRenderer(options);
}

std::string XmlEscaped(const std::string& text) {
    std::string out;
    for (const char c : text) {
        if (c == '&') out += "&amp;";
        else if (c == '<') out += "&lt;";
        else if (c == '>') out += "&gt;";
        else if (c == '"') out += "&quot;";
        else out += c;
    }
    return out;
}

} // namespace

TEST_CASE("catalog_lineage_diagram: both directions, with depth and lane",
          "[mcp][catalog][diagram]") {
    auto j = Call(MakeFlowStore(), {{"id", Id("DSO").Value()}});
    CHECK(Depths(j) == std::map<std::string, int>{
                           {"SRC", -2}, {"TRF", -1}, {"DSO", 0}, {"CP", 1}, {"Q1", 2}, {"Q2", 2}});
    CHECK(Edges(j) == std::set<std::string>{"SRC>TRF lineage", "TRF>DSO lineage",
                                            "DSO>CP hcpr_input", "CP>Q1 elem-provider",
                                            "CP>Q2 uses"});
    std::vector<std::string> lanes;
    for (const auto& node : j["nodes"]) lanes.push_back(node["lane"]);
    CHECK(lanes == std::vector<std::string>{"Source", "Transformation", "Storage", "Virtual",
                                            "Query", "Query"});
    CHECK(j["nodes"][0]["object_type"] == "RSDS");
    CHECK(j["nodes"][0]["display_name"] == "The <SRC> & more");
    CHECK(j["truncated"] == false);
    CHECK(j["renderer"] == "anofox");
    CHECK(j["svg"] == "<svg>light</svg>");
    CHECK_FALSE(j.contains("reason"));
    CHECK_FALSE(j.contains("schema_version"));
}

TEST_CASE("catalog_lineage_diagram: down, up, max_depth and variant",
          "[mcp][catalog][diagram]") {
    auto store = MakeFlowStore();
    const auto dso = Id("DSO").Value();
    CHECK(Depths(Call(store, {{"id", dso}, {"direction", "down"}})) ==
          std::map<std::string, int>{{"DSO", 0}, {"CP", 1}, {"Q1", 2}, {"Q2", 2}});
    CHECK(Depths(Call(store, {{"id", dso}, {"direction", "up"}})) ==
          std::map<std::string, int>{{"SRC", -2}, {"TRF", -1}, {"DSO", 0}});
    const auto near = Call(store, {{"id", dso}, {"max_depth", 1}, {"variant", "dark"}});
    CHECK(Depths(near) == std::map<std::string, int>{{"TRF", -1}, {"DSO", 0}, {"CP", 1}});
    CHECK(near["truncated"] == true);
    CHECK(near["svg"] == "<svg>dark</svg>");
}

TEST_CASE("catalog_lineage_diagram: max_depth is at most 8", "[mcp][catalog][diagram]") {
    std::vector<Object> objects;
    std::vector<std::array<std::string, 3>> edges;
    for (int i = 0; i < 12; ++i) {
        objects.push_back({"N" + std::to_string(100 + i), "ADSO"});
        if (i > 0) {
            edges.push_back({"N" + std::to_string(99 + i), "N" + std::to_string(100 + i),
                             "lineage"});
        }
    }
    const auto j = Call(MakeStore(objects, edges), {{"id", Id("N100").Value()}, {"max_depth", 50}});
    CHECK(j["nodes"].size() == 9);
    CHECK(j["truncated"] == true);
}

TEST_CASE("catalog_lineage_diagram: a loop ends and the nearer side counts",
          "[mcp][catalog][diagram]") {
    auto store = MakeStore({{"A", "ADSO"}, {"B", "ADSO"}, {"C", "ADSO"}},
                           {{"A", "B", "lineage"}, {"B", "C", "lineage"}, {"C", "A", "lineage"}});
    const auto j = Call(store, {{"id", Id("A").Value()}});
    CHECK(Depths(j) == std::map<std::string, int>{{"A", 0}, {"B", 1}, {"C", -1}});
    CHECK(j["edges"].size() == 3);
}

TEST_CASE("catalog_lineage_diagram: 150 nodes, the farthest are cut", "[mcp][catalog][diagram]") {
    std::vector<Object> objects = {{"ROOT", "ADSO"}};
    std::vector<std::array<std::string, 3>> edges;
    for (int i = 0; i < 100; ++i) {
        const auto near = "NEAR" + std::to_string(100 + i);
        const auto far = "FAR" + std::to_string(100 + i);
        objects.push_back({near, "ADSO"});
        objects.push_back({far, "ELEM"});
        edges.push_back({"ROOT", near, "lineage"});
        edges.push_back({near, far, "elem-provider"});
    }
    const auto j = Call(MakeStore(objects, edges), {{"id", Id("ROOT").Value()}, {"include_svg", true}});
    CHECK(j["truncated"] == true);
    REQUIRE(j["nodes"].size() == 150);
    int near = 0;
    for (const auto& node : j["nodes"]) near += node["depth"] == 1 ? 1 : 0;
    CHECK(near == 100);
    CHECK(j["edges"].size() == 149);
}

TEST_CASE("catalog_lineage_diagram: at most 300 edges", "[mcp][catalog][diagram]") {
    std::vector<Object> objects = {{"ROOT", "ADSO"}};
    std::vector<std::array<std::string, 3>> edges;
    for (int i = 0; i < 120; ++i) {
        const auto name = "N" + std::to_string(100 + i);
        objects.push_back({name, "ADSO"});
        for (const char* kind : {"lineage", "xref", "field_mapping"}) {
            edges.push_back({"ROOT", name, kind});
        }
    }
    const auto j = Call(MakeStore(objects, edges), {{"id", Id("ROOT").Value()}, {"include_svg", true}});
    CHECK(j["truncated"] == true);
    CHECK(j["edges"].size() == 300);
    CHECK(j["nodes"].size() == 101);
}

TEST_CASE("catalog_lineage_diagram: a cut is shared between both sides and counted",
          "[mcp][catalog][diagram]") {
    const auto hub = [](int feeders, int consumers) {
        std::vector<Object> objects = {{"ROOT", "ADSO"}};
        std::vector<std::array<std::string, 3>> edges;
        for (int i = 0; i < feeders; ++i) {
            objects.push_back({"UP" + std::to_string(1000 + i), "ADSO"});
            edges.push_back({objects.back().name, "ROOT", "lineage"});
        }
        for (int i = 0; i < consumers; ++i) {
            objects.push_back({"DOWN" + std::to_string(1000 + i), "ELEM"});
            edges.push_back({"ROOT", objects.back().name, "xref"});
        }
        return Call(MakeStore(objects, edges),
                    {{"id", Id("ROOT").Value()}, {"include_svg", true}});
    };
    const auto sides = [](const Json& j) {
        std::pair<int, int> count{0, 0};
        for (const auto& node : j["nodes"]) {
            if (node["depth"] < 0) ++count.first;
            if (node["depth"] > 0) ++count.second;
        }
        return count;
    };
    auto j = hub(150, 300);
    CHECK(j["truncated"] == true);
    CHECK(sides(j) == std::pair{75, 74});
    CHECK(j["omitted"] == Json{{"upstream", 75}, {"downstream", 226}});
    // What one side does not need goes to the other.
    j = hub(5, 300);
    CHECK(sides(j) == std::pair{5, 144});
    CHECK(j["omitted"] == Json{{"upstream", 0}, {"downstream", 156}});
}

TEST_CASE("catalog_lineage_diagram: the default answer fits a model", "[mcp][catalog][diagram]") {
    class BigRenderer : public IDiagramRenderer {
    public:
        Result<std::string, std::string> RenderSvg(const LineageGraph& graph,
                                                   DiagramVariant) override {
            return Result<std::string, std::string>::Ok(std::string(graph.nodes.size() * 4000, 's'));
        }
    };
    std::vector<Object> objects = {{"ROOT", "ADSO"}};
    std::vector<std::array<std::string, 3>> edges;
    for (int i = 0; i < 149; ++i) {
        objects.push_back({"N" + std::to_string(1000 + i), "ADSO"});
        edges.push_back({"ROOT", objects.back().name, "lineage"});
    }
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, MakeStore(objects, edges),
                              std::make_shared<BigRenderer>());
    const auto id = Id("ROOT").Value();
    const auto size = [](const ToolResult& r) {
        return r.content.dump().size() + r.structured.dump().size();
    };

    auto result = registry.Execute("catalog_lineage_diagram", {{"id", id}});
    REQUIRE_FALSE(result.is_error);
    CHECK(size(result) <= 80000);
    CHECK(result.structured["svg"].is_null());
    CHECK(result.structured["reason"].get<std::string>().find("include_svg") != std::string::npos);
    CHECK(result.structured["truncated"] == true);
    CHECK(result.structured["omitted"]["downstream"].get<int>() > 0);

    result = registry.Execute("catalog_lineage_diagram", {{"id", id}, {"include_svg", true}});
    CHECK(result.structured["svg"].get<std::string>().size() == 150 * 4000);
    CHECK(result.structured["nodes"].size() == 150);

    result = registry.Execute("catalog_lineage_diagram", {{"id", id}, {"max_nodes", 10}});
    CHECK(result.structured["nodes"].size() == 10);
    CHECK(result.structured["svg"].get<std::string>().size() == 10 * 4000);
}

TEST_CASE("catalog_lineage_diagram: every edge says what it is", "[mcp][catalog][diagram]") {
    const auto j = Call(MakeFlowStore(), {{"id", Id("DSO").Value()}});
    std::map<std::string, std::string> names;
    for (const auto& node : j.at("nodes")) names[node.at("id")] = node.at("technical_name");
    std::map<std::string, std::string> labels;
    for (const auto& edge : j.at("edges")) {
        labels[names.at(edge.at("from_id")) + ">" + names.at(edge.at("to_id"))] =
            edge.at("label");
    }
    CHECK(labels == std::map<std::string, std::string>{{"SRC>TRF", "transform"},
                                                       {"TRF>DSO", "transform"},
                                                       {"DSO>CP", "input"},
                                                       {"CP>Q1", "provides"},
                                                       {"CP>Q2", "provides"}});
}

TEST_CASE("lineage edge labels: kind, ends and field count", "[mcp][catalog][diagram]") {
    CHECK(LineageEdgeLabel("lineage", "RSDS", "DTPA", "", 0) == "DTP load");
    CHECK(LineageEdgeLabel("lineage", "TRFN", "ADSO", "", 12) == "transform \xc2\xb7 12 fields");
    CHECK(LineageEdgeLabel("lineage", "ADSO", "ADSO", "", 0) == "load");
    CHECK(LineageEdgeLabel("hcpr_input", "ADSO", "HCPR", "union", 1) == "union \xc2\xb7 1 field");
    CHECK(LineageEdgeLabel("hcpr_input", "ADSO", "HCPR", "join", 0) == "join");
    CHECK(LineageEdgeLabel("lineage", "HCPR", "ELEM", "", 5) == "provides \xc2\xb7 5 fields");
    CHECK(LineageEdgeLabel("xref", "HCPR", "ELEM", "", 0) == "provides");
    CHECK(LineageEdgeLabel("xref", "CUBE", "MPRO", "", 0) == "used by");
    CHECK(LineageEdgeLabel("trfn_lookup", "ADSO", "TRFN", "", 0) == "lookup");
}

TEST_CASE("catalog_lineage_diagram: parameters are checked", "[mcp][catalog][diagram]") {
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, MakeFlowStore(), std::make_shared<FakeRenderer>());
    const auto dso = Id("DSO").Value();
    for (const auto& params :
         {Json::object(), Json{{"id", "nonexistent"}}, Json{{"id", dso}, {"direction", "left"}},
          Json{{"id", dso}, {"variant", "blue"}}}) {
        INFO(params.dump());
        CHECK(registry.Execute("catalog_lineage_diagram", params).is_error);
    }
}

TEST_CASE("catalog_lineage_diagram: without the extension there is no picture but the graph",
          "[mcp][catalog][diagram]") {
    const auto j = Call(MakeFlowStore(), {{"id", Id("DSO").Value()}}, UnavailableRenderer());
    CHECK(j["renderer"] == "none");
    CHECK(j["svg"].is_null());
    CHECK(j["reason"].get<std::string>().find("anofox_visualization") != std::string::npos);
    CHECK(j["nodes"].size() == 6);
    CHECK(j["edges"].size() == 5);
}

TEST_CASE("catalog_lineage_diagram: read-only, with an output schema and a view",
          "[mcp][catalog][diagram]") {
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, MakeFlowStore(), std::make_shared<FakeRenderer>());
    ApplyToolMetadata(registry);
    ApplyToolOutputSchemas(registry);
    bool found = false;
    for (const auto& tool : registry.Tools()) {
        if (tool.name != "catalog_lineage_diagram") continue;
        found = true;
        CHECK_FALSE(tool.output_schema.is_null());
        CHECK(tool.title == "Draw catalog lineage");
    }
    CHECK(found);
    auto result = registry.Execute("catalog_lineage_diagram", {{"id", Id("DSO").Value()}});
    // The text block does not repeat the picture.
    CHECK(Json::parse(result.content[0]["text"].get<std::string>())["svg"] ==
          "(in structuredContent)");
}

TEST_CASE("lineage diagram: a query element's pill says which kind it is",
          "[mcp][catalog][diagram]") {
    LineageNode node;
    node.object_type = "ELEM";
    CHECK(LineageNodePill(node) == "ELEM");
    node.subtype = "CKF";
    CHECK(LineageNodePill(node) == "CKF");
}

TEST_CASE("lineage diagram: the display name starts a line of its own",
          "[mcp][catalog][diagram]") {
    const std::string zws = "\xE2\x80\x8B";
    LineageNode node;
    node.technical_name = "ZSDR01";
    node.display_name = "Sales ADSO";
    // 6 + 1 + 12 + 5 characters are one more than anofox's line of 23.
    std::string padding;
    for (int i = 0; i < 12; ++i) padding += zws;
    CHECK(LineageNodeLabel(node) == "ZSDR01 " + padding + "Sales ADSO");
    node.display_name = "ZSDR01";
    CHECK(LineageNodeLabel(node) == "ZSDR01");
    node.display_name = "A display name that is far too long for any box of the diagram";
    CHECK(LineageNodeLabel(node).find("A display name that is far\xE2\x80\xA6") !=
          std::string::npos);
}

TEST_CASE("lineage diagram: colours, the current entity and the second line",
          "[mcp][catalog][diagram]") {
    LineageGraph graph;
    graph.nodes = {{"a&b", "SRC", "RSDS", "Source one", "Source", -1},
                   {"b", "DSO", "ADSO", "The store", "Storage", 0},
                   {"c", "Q", "ELEM", "Q", "Query", 1}};
    graph.edges = {{"a&b", "b", "lineage"}, {"b", "c", "uses"}};
    const std::string zws = "\xE2\x80\x8B";
    const std::string svg =
        "<svg><polyline stroke=\"#111111\" fill=\"none\" data-from=\"a&amp;b\" data-to=\"b\" "
        "class=\"gg-mark dp-edge\"><title>x " + zws + "y</title></polyline>"
        "<polygon fill=\"#111111\" stroke=\"#111111\" data-from=\"b\" data-to=\"c\" "
        "class=\"gg-mark dp-edge\"/>"
        "<rect stroke=\"#222222\" stroke-width=\"1.20\" data-node=\"a&amp;b\" class=\"gg-mark dp-node\"/>"
        "<rect stroke=\"#222222\" stroke-width=\"1.20\" data-node=\"b\" class=\"gg-mark dp-node\"/>"
        "<g data-of=\"b\"><text font-weight=\"bold\" fill=\"#333333\" class=\"dp-node-label\">DSO</text>"
        "<text font-weight=\"bold\" fill=\"#333333\" class=\"dp-node-label\">" + zws + "The store</text>"
        "</g></svg>";
    const auto out = StyleLineageSvg(svg, graph, {"#AA0000", "#BBBBBB"});
    CHECK(out ==
          "<svg><polyline stroke=\"#AA0000\" fill=\"none\" data-from=\"a&amp;b\" data-to=\"b\" "
          "class=\"gg-mark dp-edge\"><title>x y</title></polyline>"
          "<polygon fill=\"#BBBBBB\" stroke=\"#BBBBBB\" data-from=\"b\" data-to=\"c\" "
          "class=\"gg-mark dp-edge\"/>"
          "<rect stroke=\"#222222\" stroke-width=\"1.20\" data-node=\"a&amp;b\" class=\"gg-mark dp-node\"/>"
          "<rect stroke=\"#AA0000\" stroke-width=\"2.50\" data-node=\"b\" class=\"gg-mark dp-node\" data-current=\"true\"/>"
          "<g data-of=\"b\"><text font-weight=\"bold\" fill=\"#333333\" class=\"dp-node-label\">DSO</text>"
          "<text font-weight=\"normal\" fill=\"#BBBBBB\" class=\"dp-node-label\">The store</text>"
          "</g></svg>");
}

TEST_CASE("lineage diagram: an edge that names its width keeps it", "[mcp][catalog][diagram]") {
    LineageGraph graph;
    graph.nodes = {{"a", "A", "RSDS", "A", "Source", -1}, {"b", "B", "ADSO", "B", "Storage", 0}};
    graph.edges = {{"a", "b", "lineage", "f", 4.0}};
    const std::string svg =
        "<svg><polyline stroke=\"#111111\" stroke-width=\"1.60\" fill=\"none\" data-from=\"a\" "
        "data-to=\"b\" class=\"gg-mark dp-edge\"/>"
        "<polygon fill=\"#111111\" stroke=\"#111111\" stroke-width=\"1.00\" data-from=\"a\" "
        "data-to=\"b\" class=\"gg-mark dp-edge\"/></svg>";
    const auto out = StyleLineageSvg(svg, graph, {"#AA0000", "#BBBBBB"});
    CHECK(out.find("stroke-width=\"4.00\" fill=\"none\"") != std::string::npos);
    CHECK(out.find("stroke-width=\"1.00\" data-from") != std::string::npos);  // the arrowhead
}

TEST_CASE("lineage diagram renderer: loads first, installs only then, and remembers a failure",
          "[mcp][catalog][diagram]") {
    // A regular file where the extension directory should be: nothing can be
    // installed there, with or without a network.
    const auto blocked = std::filesystem::temp_directory_path() / "erpl_adt_diagram_block";
    std::ofstream(blocked) << "not a directory";
    std::vector<std::string> statements;
    AnofoxRendererOptions options;
    options.extension_directory = (blocked / "sub").string();
    options.on_extension_statement = [&](const std::string& verb) { statements.push_back(verb); };
    const LineageGraph graph;

    SECTION("installing allowed") {
        auto renderer = MakeAnofoxDiagramRenderer(options);
        const auto first = renderer->RenderSvg(graph, DiagramVariant::Light);
        REQUIRE(first.IsErr());
        CHECK(statements == std::vector<std::string>{"LOAD", "INSTALL"});
        renderer->Prepare();
        const auto second = renderer->RenderSvg(graph, DiagramVariant::Light);
        REQUIRE(second.IsErr());
        CHECK(second.Error() == first.Error());
        CHECK(statements.size() == 2);
    }
    SECTION("tried again after a while") {
        options.retry_after = std::chrono::seconds(0);
        auto renderer = MakeAnofoxDiagramRenderer(options);
        renderer->Prepare();
        renderer->Prepare();
        CHECK(statements.size() == 4);
    }
    SECTION("installing switched off") {
        options.allow_install = false;
        auto renderer = MakeAnofoxDiagramRenderer(options);
        const auto drawn = renderer->RenderSvg(graph, DiagramVariant::Light);
        REQUIRE(drawn.IsErr());
        CHECK(drawn.Error().find("switched off") != std::string::npos);
        CHECK(statements == std::vector<std::string>{"LOAD"});
    }
    std::filesystem::remove(blocked);
}

// Installs anofox_visualization from the DuckDB community repository.
TEST_CASE("catalog_lineage_diagram: anofox draws every node with its id",
          "[mcp][catalog][diagram][network]") {
    const char* enabled = std::getenv("ADT_TEST_NETWORK_EXTENSIONS");
    if (enabled == nullptr || std::string(enabled) != "1") {
        SKIP("set ADT_TEST_NETWORK_EXTENSIONS=1 to install and run anofox_visualization");
    }
    std::shared_ptr<IDiagramRenderer> renderer = MakeAnofoxDiagramRenderer({});
    auto store = MakeFlowStore();
    for (const char* variant : {"light", "dark"}) {
        const auto j =
            Call(store, {{"id", Id("DSO").Value()}, {"variant", variant}}, renderer);
        INFO(j.value("reason", ""));
        REQUIRE(j["renderer"] == "anofox");
        const auto svg = j["svg"].get<std::string>();
        for (const auto& node : j["nodes"]) {
            CHECK(svg.find("data-node=\"" + XmlEscaped(node["id"]) + "\"") != std::string::npos);
        }
        CHECK(svg.find("<script") == std::string::npos);
        CHECK(svg.find("SRC") != std::string::npos);
        // Lanes from top to bottom in the order of the layers.
        static const std::regex lane_band("<rect x=\"[^\"]*\" y=\"([0-9.]+)\"[^>]*data-lane=\"([^\"]*)\"");
        std::vector<std::pair<double, std::string>> bands;
        for (std::sregex_iterator it(svg.begin(), svg.end(), lane_band), end; it != end; ++it) {
            bands.emplace_back(std::stod((*it)[1]), (*it)[2]);
        }
        std::sort(bands.begin(), bands.end());
        std::vector<std::string> lanes;
        for (const auto& [y, lane] : bands) lanes.push_back(lane);
        CHECK(lanes == std::vector<std::string>{"Source", "Transformation", "Storage", "Virtual",
                                                "Query"});
        CHECK(svg.find("data-current=\"true\"") != std::string::npos);
        CHECK(svg.find("\xE2\x80\x8B") == std::string::npos);
    }
    // A single box, no edges.
    auto lonely = MakeStore({{"ALONE", "ADSO"}}, {});
    const auto j = Call(lonely, {{"id", Id("ALONE").Value()}}, renderer);
    CHECK(j["renderer"] == "anofox");
}

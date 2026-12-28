#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/catalog_ids.hpp>
#include <erpl_adt/mcp/catalog_field_lineage.hpp>
#include <erpl_adt/mcp/catalog_lineage_edge.hpp>
#include <erpl_adt/mcp/catalog_tool_handlers.hpp>
#include <erpl_adt/mcp/diagram_renderer.hpp>
#include <erpl_adt/storage/duckdb_catalog_store.hpp>

#include <nlohmann/json.hpp>

#include <filesystem>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <string>
#include <vector>

// What an arrow of the lineage diagram carries (catalog_lineage_edge), and one
// field's way as a picture (catalog_field_lineage_diagram).

using namespace erpl_adt;
using Json = nlohmann::json;

namespace {

EntityId Id(const std::string& type, const std::string& name) {
    return DeriveEntityId("A4H", CatalogDomain::Bw, type, name);
}

const auto kSrc = Id("RSDS", "SRC");
const auto kTrf = Id("TRFN", "0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG");
const auto kDso = Id("ADSO", "DSO");
const auto kDtp = Id("DTPA", "DTP_04TFNXDAAVGWBNWRLUQWMB4A1");
const auto kCp = Id("HCPR", "CP");
const auto kQuery = Id("ELEM", "Q");
const auto kIobj = Id("IOBJ", "0A");

CatalogBwRow Row(const std::string& table, Json values) {
    return CatalogBwRow{table, std::move(values)};
}

// RSDS -> TRFN -> ADSO -> HCPR -> query, and a DTP from the DataSource to the
// ADSO. The transformation has a direct rule, a formula, a constant and a
// routine, and a start routine.
std::shared_ptr<ICatalogStore> MakeStore() {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    CatalogFeed feed;
    feed.system_sid = "A4H";
    feed.built_at = "2026-12-26T00:00:00Z";
    const auto add = [&](const EntityId& id, const std::string& type, const std::string& name,
                         const std::string& display, std::vector<CatalogBwRow> rows = {}) {
        CatalogEntity e(id);
        e.system_sid = "A4H";
        e.domain = CatalogDomain::Bw;
        e.object_type = type;
        e.technical_name = name;
        e.display_name = display;
        e.extracted_at = feed.built_at;
        if (type == "ELEM") e.object_subtype = "REP";
        if (!rows.empty()) e.bw = CatalogBwDetail{std::move(rows)};
        feed.entities.push_back(e);
    };
    add(kSrc, "RSDS", "SRC", "Sales from the file");
    // A generated name and no description: the ends from its settings name it.
    add(kTrf, "TRFN", "0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG", "0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG",
        {Row("bw_trfn_settings", {{"source_name", "SRC"}, {"source_type", "RSDS"},
                                  {"target_name", "DSO"}, {"target_type", "ADSO"}}),
         Row("bw_trfn_rules", {{"ordinal", 3},
                               {"rule_id", "4"},
                               {"rule_type", "StepRoutine"},
                               {"kind", "routine"},
                               {"source_fields", {"A"}},
                               {"target_fields", {"0D"}},
                               {"routine_class", "ZCL_TR"},
                               {"routine_method", "R4"}}),
         Row("bw_trfn_rules", {{"ordinal", 1},
                               {"rule_id", "2"},
                               {"rule_type", "StepFormula"},
                               {"kind", "formula"},
                               {"source_fields", {"B"}},
                               {"target_fields", {"0B"}},
                               {"formula", "B * 2"},
                               {"steps", Json::array({{{"kind", "conversion"}}})}}),
         Row("bw_trfn_routines", {{"ordinal", 0},
                                  {"kind", "rule"},
                                  {"class_name", "ZCL_TR"},
                                  {"method", "R4"},
                                  {"rule_id", "4"},
                                  {"abap_source", "result = source_fields-a."},
                                  {"extracted", true}}),
         Row("bw_trfn_routines", {{"ordinal", 1},
                                  {"kind", "start"},
                                  {"class_name", "ZCL_TR"},
                                  {"method", "START_ROUTINE"},
                                  {"abap_source", "DELETE source_package WHERE a IS INITIAL."},
                                  {"language", "sqlscript"},
                                  {"extracted", true}})});
    add(kDso, "ADSO", "DSO", "Sales");
    add(kDtp, "DTPA", "DTP_04TFNXDAAVGWBNWRLUQWMB4A1", "SRC -> DSO",
        {Row("bw_dtp_settings", {{"dtp_type", "standard"},
                                 {"source_name", "SRC"},
                                 {"source_type", "RSDS"},
                                 {"target_name", "DSO"},
                                 {"target_type", "ADSO"},
                                 {"source_system", "FILE"},
                                 {"request_selection_mode", "delta"},
                                 {"extraction", {{"extraction_mode", "delta"}}},
                                 {"error_handling", {{"max_errors", "100"}}},
                                 {"media_type", "bw-tables:RSBKDTP"}})});
    add(kCp, "HCPR", "CP", "Sales view");
    add(kQuery, "ELEM", "Q", "Sales query");
    add(kIobj, "IOBJ", "0A", "A");

    const auto edge = [&](const EntityId& from, const EntityId& to, const std::string& kind,
                          const std::string& mapping, const std::string& detail = "") {
        CatalogEdge e(from, to);
        e.id = from.Value() + "->" + to.Value() + "#" + kind;
        e.kind = kind;
        e.field_mapping_json = mapping;
        if (!detail.empty()) e.detail_json = detail;
        e.extracted_at = feed.built_at;
        feed.edges.push_back(e);
    };
    edge(kSrc, kTrf, "lineage",
         R"([{"from_field":"A","to_field":"A"},{"from_field":"B","to_field":"B"}])");
    edge(kTrf, kDso, "lineage",
         R"([{"from_field":"A","to_field":"0A","rule":"1","rule_type":"StepDirect","kind":"direct"},)"
         R"({"from_field":"B","to_field":"0B","rule":"2","rule_type":"StepFormula","kind":"formula","formula":"B * 2"},)"
         R"({"from_field":"A","to_field":"0B","rule":"2","rule_type":"StepFormula","kind":"formula","formula":"B * 2"},)"
         R"({"to_field":"0C","rule":"3","rule_type":"StepConstant","kind":"constant","constant":"EUR"},)"
         R"({"from_field":"A","to_field":"0D","rule":"4","rule_type":"StepRoutine","kind":"routine"}])");
    edge(kSrc, kDtp, "lineage", "");
    edge(kDtp, kDso, "lineage", "");
    edge(kDso, kCp, "hcpr_input", R"([{"from_field":"0A","to_field":"0A"}])",
         R"({"node":"U1","node_type":"union"})");
    edge(kDso, kCp, "xref", "");
    edge(kCp, kQuery, "lineage", R"([{"from_field":"0A","to_field":"0A","role":"row"}])");
    edge(kDso, kIobj, "uses", "");
    REQUIRE(store->WriteFeed(feed).IsOk());
    return store;
}

Json EdgeOf(ICatalogStore& store, const EntityId& from, const EntityId& to) {
    auto j = CatalogLineageEdgeJson(store, from, to);
    REQUIRE(j.IsOk());
    REQUIRE(j.Value().has_value());
    INFO(j.Value()->dump(2));
    return *j.Value();
}

const Json& FieldRow(const Json& j, const std::string& to_field) {
    for (const auto& row : j.at("fields")) {
        if (row.at("to_field") == to_field) return row;
    }
    FAIL("no row for " << to_field);
    static const Json none;
    return none;
}

class CapturingRenderer : public IDiagramRenderer {
public:
    LineageGraph graph;
    Result<std::string, std::string> RenderSvg(const LineageGraph& g, DiagramVariant) override {
        graph = g;
        return Result<std::string, std::string>::Ok("<svg>field</svg>");
    }
};

std::shared_ptr<IDiagramRenderer> UnavailableRenderer() {
    const auto directory = std::filesystem::temp_directory_path() /
                           ("erpl-adt-noext-" + std::to_string(std::random_device{}()));
    std::filesystem::create_directories(directory);
    AnofoxRendererOptions options;
    options.allow_install = false;
    options.extension_directory = directory.string();
    return MakeAnofoxDiagramRenderer(options);
}

ToolResult Execute(const std::shared_ptr<ICatalogStore>& store, const std::string& tool,
                   const Json& params,
                   std::shared_ptr<IDiagramRenderer> renderer = nullptr) {
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store,
                              renderer ? renderer : std::make_shared<CapturingRenderer>());
    return registry.Execute(tool, params);
}

// "TECHNICAL_NAME#FIELD" of each node, by node id.
std::map<std::string, std::string> Names(const Json& diagram) {
    std::map<std::string, std::string> names;
    for (const auto& n : diagram.at("nodes")) {
        names[n.at("id")] = n.at("technical_name").get<std::string>() + "#" +
                            n.at("field").get<std::string>();
    }
    return names;
}

std::set<std::string> Arrows(const Json& diagram) {
    const auto names = Names(diagram);
    std::set<std::string> arrows;
    for (const auto& e : diagram.at("edges")) {
        arrows.insert(names.at(e.at("from_id")) + " > " + names.at(e.at("to_id")) + " : " +
                      e.at("label").get<std::string>());
    }
    return arrows;
}

}  // namespace

TEST_CASE("FieldRuleOf: the rule kind, else copied or renamed", "[mcp][catalog][lineage][edge]") {
    CHECK(FieldRuleOf({{"from_field", "A"}, {"to_field", "A"}}).kind == "copied");
    CHECK_FALSE(FieldRuleOf({{"from_field", "A"}, {"to_field", "A"}}).changes);
    CHECK(FieldRuleOf({{"from_field", "A"}, {"to_field", "0A"}}).kind == "renamed");
    CHECK(FieldRuleOf({{"from_field", "A"}, {"to_field", "0A"}, {"kind", "direct"}}).kind ==
          "direct");
    CHECK(FieldRuleOf({{"to_field", "0C"}, {"constant", "EUR"}}).kind == "constant");
    CHECK(FieldRuleOf({{"to_field", "0C"}, {"constant", "EUR"}}).changes);
    CHECK(FieldRuleOf({{"from_field", "B"}, {"to_field", "0B"}, {"formula", "B * 2"}}).kind ==
          "formula");
    CHECK(FieldRuleOf({{"from_field", "B"}, {"to_field", "0B"}, {"kind", "routine"}}).changes);
    CHECK(FieldRuleOf({{"from_field", "B"}, {"to_field", "0B"}, {"kind", "read"}}).changes);
    CHECK_FALSE(
        FieldRuleOf({{"from_field", "CALDAY"}, {"to_field", "0CALDAY"}, {"kind", "time"}})
            .changes);
    CHECK(FieldRuleOf({{"from_field", "CALDAY"}, {"to_field", "0CALMONTH"}, {"kind", "time"}})
              .changes);

    CHECK(FieldRuleLabel({"direct", false}) == "= direct");
    CHECK(FieldRuleLabel({"copied", false}) == "= copied");
    CHECK(FieldRuleLabel({"renamed", false}) == "N renamed");
    CHECK(FieldRuleLabel({"formula", true}) == "\xc6\x92 formula");
    CHECK(FieldRuleLabel({"constant", true}) == "1 constant");
    CHECK(FieldRuleLabel({"routine", true}) == "routine");
    CHECK(FieldRuleLabel({"read", true}) == "lookup");
}

TEST_CASE("catalog_lineage_edge: a transformation's arrow lists its rules field by field",
          "[mcp][catalog][lineage][edge]") {
    auto store = MakeStore();
    const auto j = EdgeOf(*store, kTrf, kDso);
    CHECK(j["from"]["object_type"] == "TRFN");
    CHECK(j["to"]["technical_name"] == "DSO");
    CHECK(j["label"] == "transform \xc2\xb7 4 fields");
    CHECK(j["kinds"] == Json::array({"lineage"}));
    REQUIRE(j["fields"].size() == 4);
    CHECK(j["fields"][0]["to_field"] == "0A");  // in the order of the mapping

    const auto& direct = FieldRow(j, "0A");
    CHECK(direct["from_fields"] == Json::array({"A"}));
    CHECK(direct["kind"] == "direct");
    CHECK(direct["rule_type"] == "StepDirect");
    CHECK(direct["changes"] == false);

    const auto& formula = FieldRow(j, "0B");
    CHECK(formula["kind"] == "formula");
    CHECK(formula["from_fields"] == Json::array({"B", "A"}));  // one rule, two source fields
    CHECK(formula["formula"] == "B * 2");
    CHECK(formula["changes"] == true);
    CHECK(formula["steps"].size() == 1);  // the conversion after it, from bw_trfn_rules

    const auto& constant = FieldRow(j, "0C");
    CHECK(constant["from_fields"] == Json::array());
    CHECK(constant["constant"] == "EUR");

    const auto& routine = FieldRow(j, "0D");
    CHECK(routine["kind"] == "routine");
    CHECK(routine["routine"]["class"] == "ZCL_TR");
    CHECK(routine["routine"]["method"] == "R4");
    CHECK(routine["routine"]["code"] == "result = source_fields-a.");

    CHECK(j["transformation"]["id"] == kTrf.Value());
    CHECK(j["from"]["display_name"] == "SRC \xe2\x86\x92 DSO");
    REQUIRE(j["routines"].size() == 1);  // the start routine works on every field
    CHECK(j["routines"][0]["kind"] == "start");
    CHECK(j["routines"][0]["code"] == "DELETE source_package WHERE a IS INITIAL.");
    CHECK(j["routines"][0]["language"] == "sqlscript");
    CHECK_FALSE(routine["routine"].contains("language"));  // read by an older version
    CHECK_FALSE(j.contains("note"));
}

TEST_CASE("catalog_lineage_edge: the fields a transformation reads arrive as they are",
          "[mcp][catalog][lineage][edge]") {
    auto store = MakeStore();
    const auto j = EdgeOf(*store, kSrc, kTrf);
    REQUIRE(j["fields"].size() == 2);
    CHECK(FieldRow(j, "B")["kind"] == "copied");
    CHECK(FieldRow(j, "B")["from_fields"] == Json::array({"B"}));
    CHECK(j["transformation"]["id"] == kTrf.Value());
    CHECK_FALSE(j.contains("routines"));  // the routines belong to the arrow out of it
}

TEST_CASE("catalog_lineage_edge: a DTP's arrow says it maps no fields and shows its settings",
          "[mcp][catalog][lineage][edge]") {
    auto store = MakeStore();
    for (const auto& [from, to] : {std::pair{kSrc, kDtp}, std::pair{kDtp, kDso}}) {
        const auto j = EdgeOf(*store, from, to);
        CHECK(j["label"] == "DTP load");
        CHECK(j["fields"] == Json::array());
        CHECK(j["note"].get<std::string>().find("maps no fields") != std::string::npos);
        const auto& dtp = j["dtp"];
        CHECK(dtp["id"] == kDtp.Value());
        CHECK(dtp["type"] == "standard");
        CHECK(dtp["source"]["name"] == "SRC");
        CHECK(dtp["target"]["name"] == "DSO");
        CHECK(dtp["source_system"] == "FILE");
        CHECK(dtp["extraction_mode"] == "delta");
        CHECK(dtp["settings"]["error_handling"]["max_errors"] == "100");
        CHECK(dtp["filters"] == Json::array());
        CHECK(dtp["filter_note"].get<std::string>().find("not in the catalog") !=
              std::string::npos);
        REQUIRE(j["transformations"].size() == 1);
        CHECK(j["transformations"][0]["id"] == kTrf.Value());
        CHECK(j["transformations"][0]["from_id"] == kSrc.Value());
        CHECK(j["transformations"][0]["to_id"] == kDso.Value());
    }
}

TEST_CASE("catalog_lineage_edge: a union input, and an arrow without fields",
          "[mcp][catalog][lineage][edge]") {
    auto store = MakeStore();
    const auto input = EdgeOf(*store, kDso, kCp);
    CHECK(input["label"] == "union \xc2\xb7 1 field");
    CHECK(input["kinds"] == Json::array({"hcpr_input", "xref"}));
    REQUIRE(input["fields"].size() == 1);
    CHECK(input["fields"][0]["kind"] == "copied");

    const auto query = EdgeOf(*store, kCp, kQuery);
    CHECK(query["label"] == "provides \xc2\xb7 1 field");
    CHECK(query["fields"][0]["role"] == "row");

    const auto uses = EdgeOf(*store, kDso, kIobj);
    CHECK(uses["fields"] == Json::array());
    CHECK(uses["note"].get<std::string>().find("no field mapping") != std::string::npos);

    const auto none = EdgeOf(*store, kQuery, kSrc);
    CHECK(none["kinds"] == Json::array());
    CHECK(none["note"].get<std::string>().find("No data flow edge") != std::string::npos);

    auto missing = CatalogLineageEdgeJson(*store, kSrc, Id("ADSO", "NOPE"));
    REQUIRE(missing.IsOk());
    CHECK_FALSE(missing.Value().has_value());
}

TEST_CASE("catalog_lineage_edge: the tool", "[mcp][catalog][lineage][edge]") {
    auto store = MakeStore();
    const auto ok = Execute(store, "catalog_lineage_edge",
                            {{"from_id", kTrf.Value()}, {"to_id", kDso.Value()}});
    INFO(ok.content.dump());
    REQUIRE_FALSE(ok.is_error);
    CHECK(ok.structured["fields"].size() == 4);
    CHECK(Execute(store, "catalog_lineage_edge", {{"from_id", kTrf.Value()}}).is_error);
    CHECK(Execute(store, "catalog_lineage_edge", {{"from_id", "nope"}, {"to_id", kDso.Value()}})
              .is_error);
}

TEST_CASE("catalog_lineage_diagram: a transformation with a generated name is called by its ends",
          "[mcp][catalog][lineage][edge]") {
    auto store = MakeStore();
    const auto diagram = Execute(store, "catalog_lineage_diagram", {{"id", kDso.Value()}});
    REQUIRE_FALSE(diagram.is_error);
    bool seen = false;
    for (const auto& node : diagram.structured["nodes"]) {
        if (node["id"] != kTrf.Value()) continue;
        seen = true;
        CHECK(node["technical_name"] == "0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG");
        CHECK(node["display_name"] == "SRC \xe2\x86\x92 DSO");
    }
    CHECK(seen);
}

TEST_CASE("catalog_field_lineage_diagram: the way up from a query field, drawn by field",
          "[mcp][catalog][lineage][fieldtrace]") {
    auto store = MakeStore();
    auto renderer = std::make_shared<CapturingRenderer>();
    const auto result = Execute(store, "catalog_field_lineage_diagram",
                                {{"technical_name", "Q"}, {"field", "0a"}}, renderer);
    INFO(result.content.dump());
    REQUIRE_FALSE(result.is_error);
    const auto& j = result.structured;
    CHECK(j["field"] == "0A");
    CHECK(j["renderer"] == "anofox");
    CHECK(j["svg"] == "<svg>field</svg>");
    CHECK(Arrows(j) == std::set<std::string>{
                           "CP#0A > Q#0A : = copied",
                           "DSO#0A > CP#0A : = copied",
                           "0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG#A > DSO#0A : = direct",
                           "SRC#A > 0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG#A : = copied",
                       });
    REQUIRE(j["hops"].size() == 5);  // the same way as catalog_field_lineage
    CHECK(j["hops"][4]["technical_name"] == "SRC");

    std::map<std::string, Json> nodes;
    for (const auto& n : j["nodes"]) nodes[Names(j).at(n["id"])] = n;
    CHECK(nodes.at("Q#0A")["depth"] == 0);
    CHECK(nodes.at("SRC#A")["depth"] == -4);
    CHECK(nodes.at("SRC#A")["entity_id"] == kSrc.Value());
    CHECK(nodes.at("SRC#A")["lane"] == "Source");
    CHECK(nodes.at("Q#0A")["subtype"] == "REP");
    // A generated name says nothing: the box shows the description.
    CHECK(nodes.at("0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG#A")["object_label"] == "SRC \xe2\x86\x92 DSO");

    // The picture: one box per object and field, the field first.
    const auto& graph = renderer->graph;
    REQUIRE(graph.nodes.size() == 5);
    for (const auto& node : graph.nodes) {
        if (node.id != nodes.at("SRC#A")["id"]) continue;
        CHECK(node.technical_name == "A");
        CHECK(node.display_name == "SRC");
        CHECK(node.object_type == "RSDS");
        CHECK(node.lane == "Source");
    }
    for (const auto& edge : graph.edges) CHECK(edge.width == kFieldLineThin);
}

TEST_CASE("catalog_field_lineage_diagram: a changed value is a thick line, and the way down",
          "[mcp][catalog][lineage][fieldtrace]") {
    auto store = MakeStore();
    auto renderer = std::make_shared<CapturingRenderer>();
    const auto up = Execute(store, "catalog_field_lineage_diagram",
                            {{"id", kDso.Value()}, {"field", "0B"}}, renderer);
    REQUIRE_FALSE(up.is_error);
    // Both source fields of the formula, not only the first.
    CHECK(Arrows(up.structured) ==
          std::set<std::string>{"0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG#B > DSO#0B : \xc6\x92 formula",
                                "0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG#A > DSO#0B : \xc6\x92 formula",
                                "SRC#B > 0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG#B : = copied",
                                "SRC#A > 0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG#A : = copied"});
    bool thick = false;
    for (const auto& edge : renderer->graph.edges) thick = thick || edge.width == kFieldLineThick;
    CHECK(thick);
    for (const auto& edge : up.structured["edges"]) {
        if (edge["label"] == "\xc6\x92 formula") {
            CHECK(edge["changes"] == true);
            CHECK(edge["formula"] == "B * 2");
        }
    }

    const auto down = Execute(store, "catalog_field_lineage_diagram",
                              {{"id", kSrc.Value()}, {"field", "A"}, {"direction", "down"}});
    REQUIRE_FALSE(down.is_error);
    CHECK(Arrows(down.structured) == std::set<std::string>{
                                         "SRC#A > 0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG#A : = copied",
                                         "0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG#A > DSO#0A : = direct",
                                         "0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG#A > DSO#0D : routine",
                                         "0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG#A > DSO#0B : \xc6\x92 formula",
                                         "DSO#0A > CP#0A : = copied",
                                         "CP#0A > Q#0A : = copied",
                                     });
    CHECK(down.structured["hops"].size() == 1);  // nothing upstream asked for

    const auto constant = Execute(store, "catalog_field_lineage_diagram",
                                  {{"id", kDso.Value()}, {"field", "0C"}});
    REQUIRE_FALSE(constant.is_error);
    CHECK(constant.structured["edges"] == Json::array());
    REQUIRE(constant.structured["constants"].size() == 1);
    CHECK(constant.structured["constants"][0]["constant"] == "EUR");
    CHECK_FALSE(constant.structured.contains("note"));
    for (const auto& n : down.structured["nodes"]) CHECK(n["depth"].get<int>() >= 0);
}

TEST_CASE("catalog_field_lineage_diagram: without the renderer, the hops are there",
          "[mcp][catalog][lineage][fieldtrace]") {
    auto store = MakeStore();
    const auto result = Execute(store, "catalog_field_lineage_diagram",
                                {{"technical_name", "Q"}, {"field", "0A"}},
                                UnavailableRenderer());
    REQUIRE_FALSE(result.is_error);
    const auto& j = result.structured;
    CHECK(j["renderer"] == "none");
    CHECK(j["svg"].is_null());
    CHECK_FALSE(j["reason"].get<std::string>().empty());
    CHECK(j["nodes"].size() == 5);
    CHECK(j["hops"].size() == 5);

    const auto alone = Execute(store, "catalog_field_lineage_diagram",
                               {{"id", kSrc.Value()}, {"field", "NOPE"}});
    REQUIRE_FALSE(alone.is_error);
    CHECK(alone.structured["edges"] == Json::array());
    CHECK(alone.structured["nodes"].size() == 1);
    CHECK(alone.structured.contains("note"));
    CHECK(Execute(store, "catalog_field_lineage_diagram", {{"id", kSrc.Value()}}).is_error);
}

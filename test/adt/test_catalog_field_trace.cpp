#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_export.hpp>
#include <erpl_adt/adt/bw_flow_tables.hpp>
#include <erpl_adt/adt/bw_query.hpp>
#include <erpl_adt/adt/catalog_ids.hpp>
#include <erpl_adt/adt/catalog_lineage.hpp>
#include <erpl_adt/adt/data_preview.hpp>
#include <erpl_adt/mcp/catalog_field_lineage.hpp>
#include <erpl_adt/mcp/catalog_tool_handlers.hpp>
#include <erpl_adt/storage/duckdb_catalog_store.hpp>
#include "../../src/adt/catalog_bw_map.hpp"

#include <nlohmann/json.hpp>

#include <fstream>
#include <sstream>
#include <memory>
#include <string>
#include <tuple>

// A field followed from the query back to the DataSource: the edges of a
// transformation, of a query and of a CompositeProvider carry field mappings.

using namespace erpl_adt;
using nlohmann::json;

namespace {

const std::string kSid = "A4H";
const char* kTrfn = "0KC49AEVDJSQDZREQL9B8VEXEGOG4ZSG";

std::string Fixture(const std::string& filename) {
    const std::string this_file = __FILE__;
    const auto test_dir = this_file.substr(0, this_file.find_last_of("/\\"));
    std::ifstream in(test_dir + "/../testdata/bw/" + filename, std::ios::binary);
    REQUIRE(in.good());
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

BwTableRows Rows(const std::string& table) {
    auto preview = ParseDataPreview(Fixture("live_dp_" + table + "_ZERPL.xml"));
    REQUIRE(preview.IsOk());
    BwTableRows rows;
    for (const auto& values : preview.Value().rows) {
        std::map<std::string, std::string> row;
        for (std::size_t i = 0; i < preview.Value().columns.size(); ++i) {
            auto v = values[i];
            while (!v.empty() && v.back() == ' ') v.pop_back();
            row[preview.Value().columns[i].name] = v;
        }
        rows.push_back(std::move(row));
    }
    return rows;
}

BwTransformationDetail ZerplTransformation() {
    BwTrfnTables t;
    t.rstran = Rows("RSTRAN");
    t.rules = Rows("RSTRANRULE");
    t.fields = Rows("RSTRANFIELD");
    t.steps = Rows("RSTRANRULESTEP");
    auto d = BuildBwTransformationFromTables(t, kTrfn);
    REQUIRE(d.IsOk());
    return std::move(d).Value();
}

EntityId Id(const std::string& type, const std::string& name) {
    return DeriveEntityId(kSid, CatalogDomain::Bw, type, name);
}

CatalogFeed Map(const BwExportedObject& object,
                const std::map<std::string, std::string>& names = {}) {
    const BwInfoareaExport exported;
    const catalog_bw::Context context{kSid, exported, names, false, "2026-12-26T00:00:00Z"};
    CatalogEntity entity(Id(object.type, object.name));
    entity.system_sid = kSid;
    entity.domain = CatalogDomain::Bw;
    entity.object_type = object.type;
    entity.technical_name = object.name;
    entity.display_name = object.name;
    entity.extracted_at = context.extracted_at;
    CatalogFeed feed;
    catalog_bw::MapObject(context, object, entity, feed);
    return feed;
}

const CatalogEdge* EdgeBetween(const CatalogFeed& feed, const EntityId& from, const EntityId& to) {
    for (const auto& e : feed.edges) {
        if (e.from_id.Value() == from.Value() && e.to_id.Value() == to.Value() &&
            e.kind == "lineage") {
            return &e;
        }
    }
    return nullptr;
}

json Entry(const CatalogEdge& edge, const std::string& to_field) {
    for (const auto& e : json::parse(edge.field_mapping_json)) {
        if (e.value("to_field", "") == to_field) return e;
    }
    return json();
}

}  // namespace

TEST_CASE("Field trace: a transformation's edges carry its rules field by field",
          "[adt][catalog][lineage][fieldtrace]") {
    BwExportedObject object;
    object.type = "TRFN";
    object.name = kTrfn;
    object.definition = BwDefinition::Read;
    object.detail.trfn = ZerplTransformation();
    const auto feed = Map(object);

    const auto* in = EdgeBetween(feed, Id("RSDS", "ZERPL_DS_SALES"), Id("TRFN", kTrfn));
    REQUIRE(in != nullptr);
    REQUIRE_FALSE(in->field_mapping_json.empty());
    CHECK(Entry(*in, "D_NW_NETV").value("from_field", "") == "D_NW_NETV");

    const auto* out = EdgeBetween(feed, Id("TRFN", kTrfn), Id("ADSO", "ZERPL_SAL"));
    REQUIRE(out != nullptr);
    const auto value = Entry(*out, "0D_NW_NETV");
    CHECK(value.value("from_field", "") == "D_NW_NETV");
    CHECK(value.value("rule_type", "") == "StepDirect");
    CHECK(value.value("rule", "") == "5");
    CHECK(Entry(*out, "0CALDAY").value("rule_type", "") == "StepTime");
}

TEST_CASE("Field trace: a query reads its fields from its InfoProvider",
          "[adt][catalog][lineage][fieldtrace]") {
    BwExportedObject object;
    object.type = "ELEM";
    object.name = "ZERPL_Q_SALES";
    object.definition = BwDefinition::Read;
    BwQueryComponentDetail query;
    query.name = "ZERPL_Q_SALES";
    query.component_type = "QUERY";
    query.info_provider = "ZERPL_HCPR";
    object.detail.query = query;
    object.iobj_refs = {{"1KYFNM", "column", std::nullopt, std::nullopt},
                        {"0D_NW_SOLD", "row", std::nullopt, std::nullopt},
                        {"0D_NW_NETV", "key_figure", std::nullopt, std::nullopt}};
    const auto feed = Map(object, {{"ZERPL_HCPR", "HCPR"}});

    const auto* read = EdgeBetween(feed, Id("HCPR", "ZERPL_HCPR"), Id("ELEM", "ZERPL_Q_SALES"));
    REQUIRE(read != nullptr);
    const auto mapping = json::parse(read->field_mapping_json);
    CHECK(mapping.size() == 2);  // the structure 1KYFNM is no field of the provider
    CHECK(Entry(*read, "0D_NW_NETV").value("from_field", "") == "0D_NW_NETV");
    CHECK(Entry(*read, "0D_NW_NETV").value("role", "") == "key_figure");
}

TEST_CASE("Field trace: query, CompositeProvider, ADSO, transformation, DataSource",
          "[adt][catalog][lineage][fieldtrace]") {
    const auto rsds = Id("RSDS", "ZERPL_DS_SALES");
    const auto trfn = Id("TRFN", kTrfn);
    const auto adso = Id("ADSO", "ZERPL_SAL");
    const auto hcpr = Id("HCPR", "ZERPL_HCPR");
    const auto query = Id("ELEM", "ZERPL_Q_SALES");
    const auto edge = [](const EntityId& from, const EntityId& to, const char* kind,
                         const char* mapping) {
        CatalogEdge e(from, to);
        e.id = from.Value() + "->" + to.Value() + "#" + kind;
        e.kind = kind;
        e.field_mapping_json = mapping;
        return e;
    };
    CatalogFeed feed;
    feed.edges = {
        edge(hcpr, query, "lineage", R"([{"from_field":"0D_NW_NETV","to_field":"0D_NW_NETV"}])"),
        edge(adso, hcpr, "xref", ""),
        edge(adso, hcpr, "hcpr_input", R"([{"from_field":"0D_NW_NETV","to_field":"0D_NW_NETV"}])"),
        edge(Id("DTPA", "DTP_1"), adso, "lineage", ""),
        edge(trfn, adso, "lineage",
             R"([{"to_field":"0D_NW_SOLD","from_field":"D_NW_SOLD"},{"to_field":"0D_NW_NETV","from_field":"D_NW_NETV","rule_type":"StepDirect"}])"),
        edge(rsds, trfn, "lineage", R"([{"from_field":"D_NW_NETV","to_field":"D_NW_NETV"}])"),
    };

    const auto chain = CatalogColumnLineage(feed, query, "0D_NW_NETV");
    REQUIRE(chain.size() == 5);
    CHECK(chain[0].entity_id.Value() == query.Value());
    CHECK(chain[0].edge_kind == "lineage");
    CHECK(chain[1].entity_id.Value() == hcpr.Value());
    CHECK(chain[1].edge_kind == "hcpr_input");
    CHECK(chain[2].entity_id.Value() == adso.Value());
    CHECK(chain[2].field_name == "0D_NW_NETV");
    CHECK(json::parse(chain[2].mapping_json).value("rule_type", "") == "StepDirect");
    CHECK(chain[3].entity_id.Value() == trfn.Value());
    CHECK(chain[3].field_name == "D_NW_NETV");
    CHECK(chain[4].entity_id.Value() == rsds.Value());
    CHECK(chain[4].field_name == "D_NW_NETV");
    CHECK(chain[4].edge_id.empty());
}

TEST_CASE("Field trace: a constant has no source field to follow",
          "[adt][catalog][lineage][fieldtrace]") {
    const auto trfn = Id("TRFN", "ZT");
    const auto adso = Id("ADSO", "ZA");
    CatalogEdge e(trfn, adso);
    e.id = "e";
    e.kind = "lineage";
    e.field_mapping_json = R"([{"to_field":"ZPLANT","constant":"1000"}])";
    CatalogFeed feed;
    feed.edges = {e};
    const auto chain = CatalogColumnLineage(feed, adso, "ZPLANT");
    CHECK(chain.size() == 1);
}

TEST_CASE("Field trace: with the transformation in a DTP graph, fields go through it",
          "[adt][catalog][lineage][fieldtrace]") {
    BwLineageGraph graph;
    graph.root_type = "DTPA";
    graph.root_name = "ZDTP";
    graph.nodes = {
        {"obj:DTPA:ZDTP", "DTPA", "ZDTP", "dtp", "", "a", {}},
        {"obj:RSDS:ZSRC", "RSDS", "ZSRC", "source_object", "", "a", {}},
        {"obj:ADSO:ZADSO", "ADSO", "ZADSO", "target_object", "", "a", {}},
        {"obj:TRFN:ZT", "TRFN", "ZT", "transformation", "", "a", {}},
        {"field:RSDS:ZSRC:MATNR", "RSDS_FIELD", "MATNR", "source_field", "", "a", {}},
        {"field:ADSO:ZADSO:0MATERIAL", "ADSO_FIELD", "0MATERIAL", "target_field", "", "a", {}},
    };
    graph.edges = {
        {"e1", "obj:RSDS:ZSRC", "obj:TRFN:ZT", "trfn_source", {}},
        {"e2", "obj:TRFN:ZT", "obj:ADSO:ZADSO", "trfn_target", {}},
        {"e3", "field:RSDS:ZSRC:MATNR", "field:ADSO:ZADSO:0MATERIAL", "field_mapping",
         {{"rule_type", "StepDirect"}}},
    };
    const auto conversion = ConvertBwLineageGraph(kSid, graph, {});
    const auto rsds = Id("RSDS", "ZSRC");
    const auto trfn = Id("TRFN", "ZT");
    const auto adso = Id("ADSO", "ZADSO");
    CatalogFeed feed;
    feed.edges = conversion.edges;
    CHECK(EdgeBetween(feed, rsds, adso) == nullptr);  // no short cut past the transformation
    const auto* in = EdgeBetween(feed, rsds, trfn);
    REQUIRE(in != nullptr);
    CHECK(in->field_mapping_json.find(R"("to_field":"MATNR")") != std::string::npos);
    const auto* out = EdgeBetween(feed, trfn, adso);
    REQUIRE(out != nullptr);
    CHECK(out->field_mapping_json.find(R"("from_field":"MATNR","to_field":"0MATERIAL")") !=
          std::string::npos);
    CHECK(out->field_mapping_json.find(R"("rule_type":"StepDirect")") != std::string::npos);

    const auto chain = CatalogColumnLineage(feed, adso, "0MATERIAL");
    REQUIRE(chain.size() == 3);  // through the transformation, not past it
    CHECK(chain[1].entity_id.Value() == trfn.Value());
    CHECK(chain[2].entity_id.Value() == rsds.Value());
}

TEST_CASE("Field trace: catalog_field_lineage walks the stored edges",
          "[mcp][catalog][lineage][fieldtrace]") {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    const auto rsds = Id("RSDS", "ZERPL_DS_SALES");
    const auto trfn = Id("TRFN", kTrfn);
    const auto adso = Id("ADSO", "ZERPL_SAL");
    CatalogFeed feed;
    feed.system_sid = kSid;
    feed.built_at = "2026-12-26T00:00:00Z";
    for (const auto& [id, type, name] :
         {std::tuple{rsds, "RSDS", "ZERPL_DS_SALES"}, std::tuple{trfn, "TRFN", kTrfn},
          std::tuple{adso, "ADSO", "ZERPL_SAL"}}) {
        CatalogEntity e(id);
        e.system_sid = kSid;
        e.domain = CatalogDomain::Bw;
        e.object_type = type;
        e.technical_name = name;
        e.display_name = name;
        e.extracted_at = feed.built_at;
        feed.entities.push_back(e);
    }
    const auto edge = [&](const EntityId& from, const EntityId& to, const char* mapping) {
        CatalogEdge e(from, to);
        e.id = from.Value() + "->" + to.Value();
        e.kind = "lineage";
        e.field_mapping_json = mapping;
        e.extracted_at = feed.built_at;
        return e;
    };
    feed.edges = {edge(rsds, trfn, R"([{"from_field":"D_NW_NETV","to_field":"D_NW_NETV"}])"),
                  edge(trfn, adso,
                       R"([{"from_field":"D_NW_NETV","to_field":"0D_NW_NETV","rule_type":"StepDirect"}])")};
    REQUIRE(store->WriteFeed(feed).IsOk());

    const auto trace = CatalogFieldLineageJson(*store, adso, "0d_nw_netv");
    REQUIRE(trace.IsOk());
    const auto& j = trace.Value();
    INFO(j.dump(2));
    CHECK(j["field"] == "0D_NW_NETV");
    REQUIRE(j["hops"].size() == 3);
    CHECK(j["hops"][0]["technical_name"] == "ZERPL_SAL");
    CHECK(j["hops"][0]["via"]["mapping"]["rule_type"] == "StepDirect");
    CHECK(j["hops"][1]["object_type"] == "TRFN");
    CHECK(j["hops"][2]["field"] == "D_NW_NETV");
    CHECK_FALSE(j["hops"][2].contains("via"));
    CHECK(j["complete"] == true);
    CHECK_FALSE(j.contains("note"));

    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);
    const auto result =
        registry.Execute("catalog_field_lineage", {{"technical_name", "ZERPL_SAL"},
                                                    {"field", "0D_NW_NETV"}});
    REQUIRE_FALSE(result.is_error);
    CHECK(result.structured["hops"].size() == 3);
    CHECK(registry.Execute("catalog_field_lineage", {{"id", adso.Value()}}).is_error);
    const auto none =
        registry.Execute("catalog_field_lineage", {{"id", rsds.Value()}, {"field", "X"}});
    REQUIRE_FALSE(none.is_error);
    CHECK(none.structured["hops"].size() == 1);
    CHECK(none.structured.contains("note"));
}

namespace {

BwExportedObject Transformation(const std::string& name, const std::string& source,
                                const std::string& target, std::vector<std::string> from,
                                std::vector<std::string> to) {
    BwExportedObject object;
    object.type = "TRFN";
    object.name = name;
    object.definition = BwDefinition::Read;
    BwTransformationDetail d;
    d.name = name;
    d.source_type = d.target_type = "ADSO";
    d.source_name = source;
    d.target_name = target;
    for (const auto& f : from) {
        d.source_fields.emplace_back();
        d.source_fields.back().name = f;
    }
    for (const auto& f : to) {
        d.target_fields.emplace_back();
        d.target_fields.back().name = f;
    }
    BwTransformationRule rule;
    rule.id = "5";
    rule.rule_type = "StepDirect";
    rule.step.kind = "direct";
    rule.source_fields = std::move(from);
    rule.target_fields = std::move(to);
    d.rules.push_back(rule);
    object.detail.trfn = d;
    return object;
}

}  // namespace

TEST_CASE("Field trace: an amount is followed to the amount, not to its currency",
          "[adt][catalog][lineage][fieldtrace]") {
    // The provider says that WAERK is the currency of NETWR; the rule does not.
    BwInfoareaExport exported;
    BwExportedObject source;
    source.type = "ADSO";
    source.name = "ZSDA01";
    BwExportedField netwr;
    netwr.name = "NETWR";
    netwr.element.emplace();
    netwr.element->unit_element = "WAERK";
    source.fields = {netwr};
    exported.objects.push_back(source);
    BwInfoObjectDetail value;
    value.name = "ZORDVAL";
    value.iobj_type = "KYF";
    value.unit_iobj = "0CURRENCY";
    exported.iobjects["ZORDVAL"] = value;

    const std::map<std::string, std::string> names;
    catalog_bw::Context context{kSid, exported, names, false, "2026-12-26T00:00:00Z"};
    catalog_bw::AddIndexes(context);
    CatalogFeed feed;
    for (const auto& object :
         {Transformation("ZT1", "ZSDA01", "ZSDP01", {"NETWR", "WAERK"}, {"0CURRENCY", "ZORDVAL"}),
          Transformation("ZT2", "ZSDP01", "ZSDR01", {"0CURRENCY", "ZORDVAL"},
                         {"0CURRENCY", "ZORDVAL"})}) {
        CatalogEntity entity(Id("TRFN", object.name));
        catalog_bw::MapObject(context, object, entity, feed);
    }
    const auto ends = [&](const std::string& field) {
        const auto chain = CatalogColumnLineage(feed, Id("ADSO", "ZSDR01"), field);
        REQUIRE(chain.size() == 5);
        CHECK(chain[4].entity_id.Value() == Id("ADSO", "ZSDA01").Value());
        return chain[4].field_name;
    };
    CHECK(ends("ZORDVAL") == "NETWR");
    CHECK(ends("0CURRENCY") == "WAERK");
}

TEST_CASE("Field trace: the transformation's own mapping wins over the graph of its DTP",
          "[adt][catalog][lineage][fieldtrace]") {
    const auto trfn = Id("TRFN", "ZT");
    const auto adso = Id("ADSO", "ZA");
    const auto edge = [&](const std::string& owner, const std::string& mapping) {
        CatalogEdge e(trfn, adso);
        e.id = "e";
        e.kind = "lineage";
        e.owner_id = owner;
        e.field_mapping_json = mapping;
        return e;
    };
    const auto of_graph = edge(trfn.Value(), "[1]");
    const auto own = edge(DefinitionOwnerId(trfn), "[2]");
    CHECK(UniqueEdges({of_graph, own}).at(0).field_mapping_json == "[2]");
    CHECK(UniqueEdges({own, of_graph}).at(0).field_mapping_json == "[2]");
    // Without a mapping there is nothing better.
    CHECK(UniqueEdges({of_graph, edge(DefinitionOwnerId(trfn), "")}).at(0).field_mapping_json ==
          "[1]");
}

TEST_CASE("Field trace: the fields a hop does not follow are named",
          "[mcp][catalog][lineage][fieldtrace]") {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    const auto trfn = Id("TRFN", "ZT");
    const auto adso = Id("ADSO", "ZA");
    CatalogFeed feed;
    feed.system_sid = kSid;
    feed.built_at = "2026-12-26T00:00:00Z";
    for (const auto& id : {trfn, adso}) {
        CatalogEntity e(id);
        e.system_sid = kSid;
        e.domain = CatalogDomain::Bw;
        e.object_type = id.Value() == trfn.Value() ? "TRFN" : "ADSO";
        e.technical_name = e.display_name = e.object_type;
        e.extracted_at = feed.built_at;
        feed.entities.push_back(e);
    }
    CatalogEdge e(trfn, adso);
    e.id = "e";
    e.kind = "lineage";
    e.extracted_at = feed.built_at;
    e.field_mapping_json =
        R"([{"from_field":"ZBILVAL","to_field":"ZBILUSD","rule":"3"},)"
        R"({"from_field":"0CURRENCY","to_field":"ZBILUSD","rule":"3","role":"unit"},)"
        R"({"from_field":"X","to_field":"Y"}])";
    feed.edges = {e};
    REQUIRE(store->WriteFeed(feed).IsOk());
    const auto trace = CatalogFieldLineageJson(*store, adso, "ZBILUSD", 10);
    REQUIRE(trace.IsOk());
    const auto& hops = trace.Value()["hops"];
    REQUIRE(hops.size() == 2);
    CHECK(hops[1]["field"] == "ZBILVAL");
    CHECK(hops[0]["via"]["also_from"] ==
          json::parse(R"([{"field":"0CURRENCY","role":"unit","rule":"3"}])"));
}

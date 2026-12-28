#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/catalog_build.hpp>
#include <erpl_adt/adt/catalog_bw.hpp>
#include <erpl_adt/adt/catalog_ids.hpp>
#include <erpl_adt/adt/catalog_export.hpp>
#include <erpl_adt/adt/catalog_store_export.hpp>
#include <erpl_adt/adt/catalog_sync.hpp>
#include <erpl_adt/mcp/catalog_tool_handlers.hpp>
#include <erpl_adt/mcp/mcp_tool_handlers.hpp>
#include <erpl_adt/storage/duckdb_catalog_store.hpp>

#include "../../test/mocks/mock_adt_session.hpp"
#include "../../test/mocks/table_session.hpp"

#include <duckdb.hpp>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace erpl_adt;
using namespace erpl_adt::testing;

namespace {

std::string Fixture(const std::string& name) {
    const std::string this_file = __FILE__;
    const auto dir = this_file.substr(0, this_file.find_last_of("/\\"));
    std::ifstream in(dir + "/../testdata/bw/" + name, std::ios::binary);
    REQUIRE(in.good());
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::string Lower(std::string text) {
    for (auto& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

// Answers GETs by the first matching part of the path; everything else is 404.
class BwStub : public TableSession {
public:
    BwStub() {  // nothing in the BW tables
        for (const char* table : {"RSPCCHAIN", "RSTRAN", "RSBKDTP"}) tables[table] = {};
    }
    void Route(const std::string& part, const std::string& body) {
        routes_.emplace_back(Lower(part), body);
    }
    Result<HttpResponse, Error> Get(std::string_view path, const HttpHeaders&) override {
        requests.push_back(Lower(std::string(path)));
        for (const auto& part : broken_) {
            if (requests.back().find(part) != std::string::npos) {
                return Result<HttpResponse, Error>::Ok({500, {}, ""});
            }
        }
        for (const auto& [part, body] : routes_) {
            if (requests.back().find(part) != std::string::npos) {
                return Result<HttpResponse, Error>::Ok({200, {}, body});
            }
        }
        return Result<HttpResponse, Error>::Ok({404, {}, ""});
    }
    void Break(const std::string& part) { broken_.push_back(Lower(part)); }
    int Count(const std::string& part) const {
        return static_cast<int>(std::count_if(
            requests.begin(), requests.end(), [&](const std::string& path) {
                return path.find(Lower(part)) != std::string::npos;
            }));
    }
    std::vector<std::string> requests;

private:
    std::vector<std::pair<std::string, std::string>> routes_;
    std::vector<std::string> broken_;
};

std::string Nodes(const std::vector<std::pair<std::string, std::string>>& nodes) {
    std::string xml = R"(<atom:feed xmlns:atom="http://www.w3.org/2005/Atom" )"
                      R"(xmlns:bwModel="http://www.sap.com/bw/modeling">)";
    for (const auto& [type, name] : nodes) {
        xml += "<atom:entry><atom:content type=\"application/xml\"><bwModel:object objectName=\"" +
               name + "\" objectType=\"" + type +
               "\" objectVersion=\"A\" objectStatus=\"ACT\"/></atom:content><atom:id>/sap/bw/x/" +
               name + "/a</atom:id><atom:title>" + name + "</atom:title></atom:entry>";
    }
    return xml + "</atom:feed>";
}

const char* kAdso = R"(<adso:dataStore xmlns:adso="http://www.sap.com/bw/modeling/adso.ecore"
    xmlns:adtcore="http://www.sap.com/adt/core" name="ZADSO" activateData="true"
    writeChangelog="false" newFlag="7">
  <element name="CUSTOMER" infoObjectName="0D_FC_CUST">
    <inlineType name="CHAR" length="10"/>
    <consumptionViewProperties objectType="CHA"/>
  </element>
  <element name="0CURRENCY" infoObjectName="0CURRENCY">
    <consumptionViewProperties objectType="UNI"/>
  </element>
  <element name="PRICE" infoObjectName="0D_FC_PRICE" aggregationBehavior="SUM">
    <inlineType name="CURR" precision="17" scale="2"/>
    <unitCurrencyElement>#///0CURRENCY</unitCurrencyElement>
    <consumptionViewProperties objectType="KYF"/>
  </element>
  <element name="STOCK" infoObjectName="0D_FC_N_STK">
    <fixedUnit>MON</fixedUnit>
    <consumptionViewProperties objectType="KYF" nonCumulative="true"/>
  </element>
  <keyElement>#///CUSTOMER</keyElement>
  <tlogoProperties adtcore:createdBy="DEVELOPER" adtcore:changedBy="OTHER"
      adtcore:changedAt="2026-12-01T10:00:00Z">
    <adtcore:packageRef adtcore:name="ZBW"/>
  </tlogoProperties>
</adso:dataStore>)";

void RouteIobjs(BwStub& sap) {
    for (const char* name : {"0D_FC_CUST", "0D_FC_PRICE", "0D_FC_N_STK", "0CURRENCY",
                             "0D_FC_DAREA", "0D_FC_DREG"}) {
        sap.Route(std::string("/modeling/iobj/") + name + "/",
                  Fixture(std::string("live_iobj_") + name + ".xml"));
    }
}

void AdsoArea(BwStub& sap) {
    sap.Route("infoproviderstructure/area/0area", Nodes({{"ADSO", "ZADSO"}}));
    sap.Route("/modeling/adso/zadso/", kAdso);
    sap.Route("is/xref?objecttype=adso", Nodes({}));
    RouteIobjs(sap);
}

CatalogBuildOptions Options(std::vector<std::string> areas = {"0AREA"}) {
    CatalogBuildOptions options;
    options.system_sid = "A4H";
    options.infoareas = std::move(areas);
    return options;
}

CatalogFeed Build(IAdtSession& sap, const CatalogBuildOptions& options) {
    auto feed = CatalogBuild(sap, options);
    REQUIRE(feed.IsOk());
    return std::move(feed).Value();
}

EntityId Id(const std::string& type, const std::string& name) {
    return DeriveEntityId("A4H", CatalogDomain::Bw, type, name);
}

const CatalogEntity* Entity(const CatalogFeed& feed, const std::string& type,
                            const std::string& name) {
    for (const auto& e : feed.entities) {
        if (e.id.Value() == Id(type, name).Value()) return &e;
    }
    return nullptr;
}

CatalogField Field(const CatalogFeed& feed, const std::string& type, const std::string& name,
                   const std::string& field) {
    for (const auto& f : feed.fields) {
        if (f.entity_id.Value() == Id(type, name).Value() && f.name == field) return f;
    }
    FAIL("no field " << name << "." << field);
    return CatalogField(Id(type, name));
}

nlohmann::json Annotations(const CatalogField& field) {
    REQUIRE(field.annotations_json.has_value());
    return nlohmann::json::parse(*field.annotations_json);
}

std::vector<CatalogEdge> Edges(const CatalogFeed& feed, const std::string& kind,
                               const EntityId& from) {
    std::vector<CatalogEdge> out;
    for (const auto& e : feed.edges) {
        if (e.kind == kind && e.from_id.Value() == from.Value()) out.push_back(e);
    }
    return out;
}

std::optional<nlohmann::json> Edge(const CatalogFeed& feed, const std::string& kind,
                                   const EntityId& from, const EntityId& to) {
    for (const auto& e : Edges(feed, kind, from)) {
        if (e.to_id.Value() != to.Value()) continue;
        return e.detail_json.has_value() ? nlohmann::json::parse(*e.detail_json)
                                         : nlohmann::json::object();
    }
    return std::nullopt;
}

std::vector<nlohmann::json> Rows(const CatalogEntity& entity, const std::string& table) {
    std::vector<nlohmann::json> out;
    if (!entity.bw.has_value()) return out;
    for (const auto& row : entity.bw->rows) {
        if (row.table == table) out.push_back(row.values);
    }
    return out;
}

}  // namespace

TEST_CASE("CatalogBuild BW: provider fields get roles, keys, aggregation and units",
          "[adt][catalog][bw]") {
    BwStub sap;
    AdsoArea(sap);
    const auto feed = Build(sap, Options());

    const auto customer = Field(feed, "ADSO", "ZADSO", "CUSTOMER");
    CHECK(customer.role == "characteristic");
    CHECK(customer.is_key);
    CHECK_FALSE(customer.aggregation.has_value());
    CHECK(Annotations(customer).at("info_object") == "0D_FC_CUST");
    CHECK(Annotations(customer).at("conversion_routine") == "ALPHA");

    CHECK(Field(feed, "ADSO", "ZADSO", "0CURRENCY").role == "unit");

    const auto price = Field(feed, "ADSO", "ZADSO", "PRICE");
    CHECK(price.role == "key_figure");
    CHECK_FALSE(price.is_key);
    CHECK(price.aggregation == "SUM");
    CHECK(price.unit == "0CURRENCY");
    CHECK(Annotations(price).at("exception_aggregation").at("type") == "AV0");
    CHECK(Annotations(price).at("exception_aggregation").at("ref_characteristic") == "0CALDAY");
    CHECK(Annotations(price).at("precision") == 17);
    CHECK(Annotations(price).at("scale") == 2);

    const auto stock = Field(feed, "ADSO", "ZADSO", "STOCK");
    CHECK(stock.aggregation == "SUM");  // from the InfoObject
    CHECK(stock.unit == "fixed:MON");
    CHECK(Annotations(stock).at("non_cumulative") == true);
    CHECK(Annotations(stock).at("exception_aggregation").at("type") == "LAS");

    const auto* adso = Entity(feed, "ADSO", "ZADSO");
    REQUIRE(adso != nullptr);
    CHECK(adso->created_by == "DEVELOPER");
    CHECK(adso->changed_by == "OTHER");
    CHECK(adso->changed_at == "2026-12-01T10:00:00Z");
    CHECK(adso->raw_json.empty());
    const auto settings = Rows(*adso, "bw_adso_settings");
    REQUIRE(settings.size() == 1);
    CHECK(settings[0].at("activate_data") == true);
    CHECK(settings[0].at("write_changelog") == false);
    CHECK(settings[0].at("settings").at("newFlag") == "7");
    const auto rows = Rows(*adso, "bw_provider_fields");
    REQUIRE(rows.size() == 4);
    CHECK(rows[2].at("name") == "PRICE");
    CHECK(rows[2].at("unit_element") == "0CURRENCY");
    CHECK(Rows(*adso, "bw_raw").empty());
}

TEST_CASE("CatalogBuild BW: referenced InfoObjects become entities and edges",
          "[adt][catalog][bw]") {
    BwStub sap;
    AdsoArea(sap);
    const auto feed = Build(sap, Options());

    const auto* price = Entity(feed, "IOBJ", "0D_FC_PRICE");
    REQUIRE(price != nullptr);
    CHECK(price->object_subtype == "KYF");
    CHECK(price->detail == CatalogDetail::Full);
    CHECK_FALSE(price->package_or_infoarea.has_value());
    const auto value = Field(feed, "IOBJ", "0D_FC_PRICE", "0D_FC_PRICE");
    CHECK(value.role == "key_figure");
    CHECK(value.aggregation == "SUM");
    CHECK(value.unit == "0CURRENCY");
    REQUIRE(Rows(*price, "bw_infoobjects").size() == 1);
    CHECK(Rows(*price, "bw_infoobjects")[0].at("exception_ref_iobj") == "0CALDAY");
    CHECK(Rows(*price, "bw_texts").size() == 2);

    const auto* customer = Entity(feed, "IOBJ", "0D_FC_CUST");
    REQUIRE(customer != nullptr);
    CHECK(customer->object_subtype == "CHA");
    const auto industry = Field(feed, "IOBJ", "0D_FC_CUST", "0D_FC_INDUS");
    CHECK(industry.role == "navigation_attribute");
    CHECK(Annotations(industry).at("time_dependent") == true);
    CHECK(Rows(*customer, "bw_iobj_attributes").size() == 2);

    const auto adso = Id("ADSO", "ZADSO");
    CHECK(Edge(feed, "uses_iobj", adso, Id("IOBJ", "0D_FC_CUST")).has_value());
    CHECK(Edge(feed, "uses_iobj", adso, Id("IOBJ", "0CURRENCY")).has_value());
    const auto attribute = Edge(feed, "attribute", Id("IOBJ", "0D_FC_CUST"),
                                Id("IOBJ", "0D_FC_INDUS"));
    REQUIRE(attribute.has_value());
    CHECK(attribute->at("type") == "NAV");
    CHECK(attribute->at("time_dependent") == true);
    const auto inflow = Edge(feed, "noncumulative_flow", Id("IOBJ", "0D_FC_N_STK"),
                             Id("IOBJ", "0D_FC_K_IN"));
    REQUIRE(inflow.has_value());
    CHECK(inflow->at("flow") == "inflow");
    CHECK(Edge(feed, "exception_ref", Id("IOBJ", "0D_FC_PRICE"), Id("IOBJ", "0CALDAY"))
              .has_value());
    CHECK(Edge(feed, "unit_of", Id("IOBJ", "0D_FC_PRICE"), Id("IOBJ", "0CURRENCY"))
              .has_value());

    // Read once each, although 0CURRENCY is a field and the unit of a key figure.
    CHECK(sap.Count("/iobj/0currency/") == 1);
    // Referenced InfoObjects of referenced InfoObjects are read too.
    CHECK(sap.Count("/iobj/0d_fc_indus/") == 1);
}

TEST_CASE("CatalogBuild BW: --max-depth bounds the InfoObject discovery",
          "[adt][catalog][bw]") {
    BwStub sap;
    AdsoArea(sap);
    auto options = Options();
    options.max_depth = 1;
    Build(sap, options);
    CHECK(sap.Count("/iobj/0d_fc_cust/") == 1);
    CHECK(sap.Count("/iobj/0d_fc_indus/") == 0);
}

TEST_CASE("CatalogBuild BW: InfoObjects are read once across infoareas",
          "[adt][catalog][bw]") {
    BwStub sap;
    AdsoArea(sap);
    sap.Route("infoproviderstructure/area/0other", Nodes({{"ADSO", "ZADSO2"}}));
    sap.Route("/modeling/adso/zadso2/", kAdso);
    const auto feed = Build(sap, Options({"0AREA", "0OTHER"}));
    CHECK(sap.Count("/iobj/0d_fc_price/") == 1);
    CHECK(sap.Count("/iobj/0calday/") == 1);  // not found is remembered too
    CHECK(Field(feed, "ADSO", "ZADSO2", "STOCK").aggregation == "SUM");
}

TEST_CASE("CatalogBuild BW: without InfoObject details nothing is read",
          "[adt][catalog][bw]") {
    BwStub sap;
    AdsoArea(sap);
    auto options = Options();
    options.iobj_details = false;
    const auto feed = Build(sap, options);
    CHECK(sap.Count("/modeling/iobj/") == 0);
    CHECK(Edge(feed, "uses_iobj", Id("ADSO", "ZADSO"), Id("IOBJ", "0D_FC_CUST")).has_value());
    const auto* customer = Entity(feed, "IOBJ", "0D_FC_CUST");
    REQUIRE(customer != nullptr);
    CHECK(customer->detail == CatalogDetail::Reference);
}

TEST_CASE("catalog_driver_tree: the object's own formula, and only formulas",
          "[adt][catalog][bw][driver]") {
    BwStub sap;
    sap.Route("infoproviderstructure/area/0area",
              Nodes({{"ELEM", "0TCTHP24_CK_100"}, {"ELEM", "0D_FC_NW_C01_Q0007"}}));
    sap.Route("/modeling/query/0tcthp24_ck_100/", Fixture("bw_object_query_ckf.xml"));
    sap.Route("/modeling/query/0d_fc_nw_c01_q0007/",
              Fixture("live_query_0D_FC_NW_C01_Q0007.xml"));
    const auto feed = Build(sap, Options());

    // Variables and filter values are no formulas; they stay as annotations.
    const auto variable = Field(feed, "ELEM", "0D_FC_NW_C01_Q0007", "0D_NW_ACTCMON");
    CHECK_FALSE(variable.formula.has_value());
    CHECK(Annotations(variable).at("variable") == "SAPExit, optional, SingleValue");
    const auto filter = Field(feed, "ELEM", "0D_FC_NW_C01_Q0007", "0D_NW_SORG");
    CHECK_FALSE(filter.formula.has_value());
    CHECK(Annotations(filter).at("selection").get<std::string>().rfind("IN (1514", 0) == 0);

    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    REQUIRE(store->WriteFeed(feed).IsOk());
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);
    const auto drivers = [&](const std::string& name) {
        const auto result =
            registry.Execute("catalog_driver_tree", {{"id", Id("ELEM", name).Value()}});
        REQUIRE_FALSE(result.is_error);
        std::map<std::string, std::string> out;
        const auto j = nlohmann::json::parse(result.content[0].at("text").get<std::string>());
        for (const auto& f : j.at("fields")) {
            out[f.at("name").get<std::string>()] = f.at("formula").get<std::string>();
        }
        return out;
    };
    const auto ckf = drivers("0TCTHP24_CK_100");
    REQUIRE(ckf.count("0TCTHP24_CK_100") == 1);
    CHECK(ckf.at("0TCTHP24_CK_100").find("0TCTHP24_CK_109") != std::string::npos);
    CHECK(ckf.count("0TCTHP24_CK_109") == 1);
    CHECK(drivers("0D_FC_NW_C01_Q0007").empty());
}

TEST_CASE("catalog export keeps the SAP column order of a provider",
          "[adt][catalog][bw][export]") {
    BwStub sap;
    AdsoArea(sap);
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    REQUIRE(store->WriteFeed(Build(sap, Options())).IsOk());
    CatalogStoreExportOptions options;
    for (const std::string format : {"json", "csv"}) {
        options.format = format;
        const auto exported = ExportCatalogStore(*store, options);
        REQUIRE(exported.IsOk());
        if (format != "json") continue;
        std::vector<std::pair<std::string, int>> order;
        const auto j = nlohmann::json::parse(exported.Value().text);
        for (const auto& f : j.at("fields")) {
            if (f.at("entity_id") != Id("ADSO", "ZADSO").Value()) continue;
            order.emplace_back(f.at("name"), f.value("ordinal", -1));
        }
        CHECK(order == std::vector<std::pair<std::string, int>>{
                           {"CUSTOMER", 0}, {"0CURRENCY", 1}, {"PRICE", 2}, {"STOCK", 3}});
    }
}

TEST_CASE("CatalogBuild BW: a provider listed among its own users gets no self-loop",
          "[adt][catalog][bw]") {
    BwStub sap;
    sap.Route("infoproviderstructure/area/0area", Nodes({{"MPRO", "ZMP"}}));
    sap.Route("is/xref?objecttype=mpro", Nodes({{"RRCA", "ZMP"}}));
    const auto feed = Build(sap, Options());
    for (const auto& edge : feed.edges) {
        CHECK(edge.from_id.Value() != edge.to_id.Value());
        if (edge.kind == "xref") FAIL("xref edge from ZMP to itself");
    }
}

TEST_CASE("CatalogBuild BW: raw XML only on request", "[adt][catalog][bw]") {
    BwStub sap;
    AdsoArea(sap);
    auto options = Options();
    options.include_raw_source = true;
    const auto feed = Build(sap, options);
    const auto* adso = Entity(feed, "ADSO", "ZADSO");
    REQUIRE(adso != nullptr);
    const auto raw = nlohmann::json::parse(adso->raw_json);
    CHECK(raw.at("xml").get<std::string>() == kAdso);
    REQUIRE(Rows(*adso, "bw_raw").size() == 1);
    CHECK(Rows(*adso, "bw_raw")[0].at("xml").get<std::string>() == kAdso);
    CHECK_FALSE(Rows(*Entity(feed, "IOBJ", "0D_FC_CUST"), "bw_raw").empty());
}

TEST_CASE("CatalogBuild BW: compounding", "[adt][catalog][bw]") {
    BwStub sap;
    sap.Route("infoproviderstructure/area/0area", Nodes({{"IOBJ", "0D_FC_DAREA"}}));
    RouteIobjs(sap);
    const auto feed = Build(sap, Options());
    CHECK(Edge(feed, "compounding", Id("IOBJ", "0D_FC_DAREA"), Id("IOBJ", "0D_FC_DREG"))
              .has_value());
    const auto* listed = Entity(feed, "IOBJ", "0D_FC_DAREA");
    REQUIRE(listed != nullptr);
    CHECK(listed->package_or_infoarea == "0AREA");
    CHECK(listed->object_subtype == "CHA");
    CHECK(Rows(*listed, "bw_iobj_compounding").size() == 1);
    CHECK(sap.Count("/iobj/0d_fc_darea/") == 1);
}

TEST_CASE("CatalogBuild BW: CompositeProvider inputs become hcpr_input edges",
          "[adt][catalog][bw]") {
    BwStub sap;
    sap.Route("infoproviderstructure/area/0area", Nodes({{"HCPR", "ZJOIN"}}));
    sap.Route("/modeling/hcpr/zjoin/", Fixture("bw_object_hcpr_join_spec.xml"));
    sap.Route("is/xref", Nodes({}));
    const auto feed = Build(sap, Options());

    const auto* hcpr = Entity(feed, "HCPR", "ZJOIN");
    REQUIRE(hcpr != nullptr);
    CHECK(Rows(*hcpr, "bw_hcpr_nodes").size() == 2);
    CHECK(Rows(*hcpr, "bw_hcpr_inputs").size() == 3);
    CHECK(Rows(*hcpr, "bw_hcpr_mappings").size() == 5);
    CHECK(Field(feed, "HCPR", "ZJOIN", "ZCUSTOMER").name == "ZCUSTOMER");

    std::vector<CatalogEdge> inputs;
    for (const auto& e : feed.edges) {
        if (e.kind == "hcpr_input") inputs.push_back(e);
    }
    REQUIRE(inputs.size() == 2);  // the node input is internal
    const auto sdr = std::find_if(inputs.begin(), inputs.end(), [](const CatalogEdge& e) {
        return e.from_id.Value() == Id("ADSO", "ZSDR01").Value();
    });
    REQUIRE(sdr != inputs.end());
    CHECK(sdr->to_id.Value() == Id("HCPR", "ZJOIN").Value());
    const auto mapping = nlohmann::json::parse(sdr->field_mapping_json);
    CHECK(mapping.at(0).at("from_field") == "ZCUSTOMER");
    CHECK(mapping.at(0).at("to_field") == "ZCUSTOMER");
    const auto detail = nlohmann::json::parse(*sdr->detail_json);
    CHECK(detail.at("node") == "J1");
    CHECK(detail.at("node_type") == "join");
    CHECK(detail.at("alias") == "J1.ADSO.1");
    CHECK(detail.at("join").at(0).at("joinType") == "leftOuter");
    CHECK(Entity(feed, "ADSO", "ZSDR01") != nullptr);
}

TEST_CASE("CatalogBuild BW: transformation rules, routines and lookups, DTP filters",
          "[adt][catalog][bw]") {
    BwStub sap;
    sap.Route("infoproviderstructure/area/0area",
              Nodes({{"TRFN", "ZTRFN_COMPLEX"}, {"DTPA", "ZDTP_COMPLEX"}}));
    sap.Route("/modeling/trfn/ztrfn_complex/", Fixture("bw_object_trfn_complex.xml"));
    sap.Route("/modeling/dtpa/zdtp_complex/", Fixture("bw_object_dtp_complex.xml"));
    sap.Route("/oo/classes/zcl_trfn_routine/source/main",
              "METHOD map_field.\n  e = 1.\nENDMETHOD.\n");
    auto options = Options();

    SECTION("without routine source") {
        const auto feed = Build(sap, options);
        CHECK(sap.Count("/oo/classes/") == 0);
        const auto* trfn = Entity(feed, "TRFN", "ZTRFN_COMPLEX");
        REQUIRE(trfn != nullptr);
        CHECK(Rows(*trfn, "bw_trfn_rules").size() == 6);
        CHECK_FALSE(Rows(*trfn, "bw_trfn_routines").empty());
        for (const auto& routine : Rows(*trfn, "bw_trfn_routines")) {
            CHECK_FALSE(routine.contains("abap_source"));
        }
        const auto lookup = Edge(feed, "trfn_lookup", trfn->id, Id("IOBJ", "0MATERIAL"));
        REQUIRE(lookup.has_value());
        CHECK(lookup->at("rule") == "6");

        const auto* dtp = Entity(feed, "DTPA", "ZDTP_COMPLEX");
        REQUIRE(dtp != nullptr);
        REQUIRE(Rows(*dtp, "bw_dtp_settings").size() == 1);
        CHECK(Rows(*dtp, "bw_dtp_settings")[0].at("request_selection_mode") == "DELTA");
        const auto filters = Rows(*dtp, "bw_dtp_filters");
        REQUIRE(filters.size() == 3);
        CHECK(filters[2].at("field") == "0COMP_CODE");
        CHECK(filters[2].at("excluding") == true);
    }
    SECTION("with routine source") {
        options.with_routine_source = true;
        const auto feed = Build(sap, options);
        const auto routines =
            Rows(*Entity(feed, "TRFN", "ZTRFN_COMPLEX"), "bw_trfn_routines");
        const auto field = std::find_if(
            routines.begin(), routines.end(),
            [](const nlohmann::json& r) { return r.at("kind") == "field"; });
        REQUIRE(field != routines.end());
        CHECK(field->at("abap_source").get<std::string>().find("e = 1.") !=
              std::string::npos);
    }
}

TEST_CASE("CatalogBuild BW: a transformation is a data flow from source to target",
          "[adt][catalog][bw]") {
    BwStub sap;
    sap.Route("infoproviderstructure/area/0area", Nodes({{"TRFN", "ZTRFN_COMPLEX"}}));
    sap.Route("/modeling/trfn/ztrfn_complex/", Fixture("bw_object_trfn_complex.xml"));
    const auto feed = Build(sap, Options());

    const auto source = Id("RSDS", "ZRSDS_ERP");
    const auto trfn = Id("TRFN", "ZTRFN_COMPLEX");
    const auto target = Id("ADSO", "ZADSO_STAGE");
    CHECK(Edge(feed, "lineage", source, trfn).has_value());
    CHECK(Edge(feed, "lineage", trfn, target).has_value());
    CHECK(Entity(feed, "RSDS", "ZRSDS_ERP") != nullptr);
    CHECK(Entity(feed, "ADSO", "ZADSO_STAGE") != nullptr);
    for (const auto& e : feed.edges) {
        if (e.kind == "lineage") CHECK(e.resolution == "resolved");
    }
}

TEST_CASE("CatalogBuild BW: a transformation and its DTP give each data flow edge once",
          "[adt][catalog][bw]") {
    BwStub sap;
    sap.Route("infoproviderstructure/area/0area",
              Nodes({{"DTPA", "ZDTP_COMPLEX"}, {"TRFN", "ZTRFN_COMPLEX"}}));
    sap.Route("/modeling/trfn/ztrfn_complex/", Fixture("bw_object_trfn_complex.xml"));
    sap.Route("/modeling/dtpa/zdtp_complex/", Fixture("bw_object_dtp_complex.xml"));
    sap.Route("associatedobjecttype=trfn", Nodes({{"TRFN", "ZTRFN_COMPLEX"}}));
    const auto feed = Build(sap, Options());

    const auto count = [&](const EntityId& from, const EntityId& to) {
        int n = 0;
        for (const auto& e : feed.edges) {
            if (e.from_id.Value() == from.Value() && e.to_id.Value() == to.Value() &&
                e.kind == "lineage") {
                ++n;
            }
        }
        return n;
    };
    const auto trfn = Id("TRFN", "ZTRFN_COMPLEX");
    CHECK(count(Id("RSDS", "ZRSDS_ERP"), trfn) == 1);
    CHECK(count(trfn, Id("ADSO", "ZADSO_STAGE")) == 1);
}

TEST_CASE("CatalogBwToJson groups the rows per table", "[adt][catalog][bw]") {
    BwStub sap;
    AdsoArea(sap);
    const auto feed = Build(sap, Options());
    const auto bw = CatalogBwToJson(Entity(feed, "ADSO", "ZADSO")->bw->rows);
    CHECK(bw.at("adso_settings").at("activate_data") == true);
    CHECK(bw.at("provider_fields").size() == 4);
}

TEST_CASE("CatalogSync BW: detail is stored and InfoObjects keep their infoarea",
          "[adt][catalog][sync][bw]") {
    BwStub sap;
    AdsoArea(sap);
    sap.Route("infoproviderstructure/area/0iobj", Nodes({{"IOBJ", "0D_FC_PRICE"}}));
    auto opened = DuckDbCatalogStore::Open(":memory:");
    REQUIRE(opened.IsOk());
    auto& store = *opened.Value();
    REQUIRE(CatalogSync(sap, store, Options({"0IOBJ"}), "").IsOk());
    REQUIRE(CatalogSync(sap, store, Options(), "").IsOk());

    const auto price = store.GetEntity(Id("IOBJ", "0D_FC_PRICE")).Value();
    REQUIRE(price.has_value());
    CHECK(price->package_or_infoarea == "0IOBJ");
    CHECK_FALSE(store.GetBwRows(Id("ADSO", "ZADSO")).Value().empty());

    const auto edges = store.GetEdgesFrom(Id("ADSO", "ZADSO"), 100).Value();
    const auto count = edges.size();
    REQUIRE(CatalogSync(sap, store, Options(), "").IsOk());
    CHECK(store.GetEdgesFrom(Id("ADSO", "ZADSO"), 100).Value().size() == count);
}

// What is left of the area after ZADSO was deleted: an object that only has a
// currency.
void WithoutZadso(BwStub& sap) {
    sap.Route("infoproviderstructure/area/0area", Nodes({{"ADSO", "ZKEEP"}}));
    sap.Route("/modeling/adso/zkeep/",
              R"(<adso:dataStore xmlns:adso="http://www.sap.com/bw/modeling/adso.ecore" )"
              R"(name="ZKEEP"><element name="0CURRENCY" infoObjectName="0CURRENCY"/>)"
              R"(</adso:dataStore>)");
    sap.Route("is/xref?objecttype=adso", Nodes({}));
    RouteIobjs(sap);
}

TEST_CASE("CatalogSync BW: InfoObjects nothing refers to any more are removed",
          "[adt][catalog][sync][bw]") {
    BwStub sap;
    AdsoArea(sap);
    auto opened = DuckDbCatalogStore::Open(":memory:");
    REQUIRE(opened.IsOk());
    auto& store = *opened.Value();
    const auto stored = [&](const std::string& name) {
        return store.GetEntity(Id("IOBJ", name)).Value().has_value();
    };
    REQUIRE(CatalogSync(sap, store, Options(), "").IsOk());
    for (const auto* name : {"0D_FC_CUST", "0D_FC_INDUS", "0D_FC_PRICE", "0D_FC_K_IN"}) {
        REQUIRE(stored(name));
    }

    // Nothing changed: nothing is removed.
    CHECK(CatalogSync(sap, store, Options(), "").Value().removed == 0);

    SECTION("the only object using them is deleted") {
        BwStub rest;
        WithoutZadso(rest);
        const auto run = CatalogSync(rest, store, Options(), "").Value();
        CHECK(run.status == "ok");
        CHECK(run.removed > 1);
        for (const auto* name : {"0D_FC_CUST", "0D_FC_INDUS", "0D_FC_PRICE", "0D_FC_K_IN"}) {
            CHECK_FALSE(stored(name));
        }
        CHECK(stored("0CURRENCY"));
        CHECK(store.GetBwRows(Id("IOBJ", "0D_FC_CUST")).Value().empty());
        CHECK(store.GetFields(Id("IOBJ", "0D_FC_CUST")).Value().empty());
        CHECK(store.GetEdgesFrom(Id("IOBJ", "0D_FC_CUST"), 100).Value().empty());
    }
    SECTION("one an infoarea lists stays, with what it refers to") {
        BwStub listed;
        AdsoArea(listed);
        listed.Route("infoproviderstructure/area/0iobj", Nodes({{"IOBJ", "0D_FC_PRICE"}}));
        REQUIRE(CatalogSync(listed, store, Options({"0IOBJ"}), "").IsOk());
        BwStub rest;
        WithoutZadso(rest);
        REQUIRE(CatalogSync(rest, store, Options(), "").IsOk());
        CHECK(stored("0D_FC_PRICE"));
        CHECK(stored("0CALDAY"));
        CHECK_FALSE(stored("0D_FC_CUST"));
    }
    SECTION("an incomplete run removes none") {
        BwStub broken;
        WithoutZadso(broken);
        const auto run = CatalogSync(broken, store, Options({"0AREA", "0OTHER"}), "").Value();
        CHECK(run.status == "partial");
        CHECK(stored("0D_FC_CUST"));
    }
}

TEST_CASE("Catalog feed JSON carries the bw block without repeating the raw XML",
          "[adt][catalog][bw]") {
    BwStub sap;
    AdsoArea(sap);
    auto options = Options();
    options.include_raw_source = true;
    const auto j = nlohmann::json::parse(RenderCatalogFeedJson(Build(sap, options)));

    bool seen = false;
    for (const auto& entity : j.at("entities")) {
        if (entity.at("technical_name") != "ZADSO") continue;
        seen = true;
        CHECK(entity.at("bw").at("adso_settings").at("activate_data") == true);
        CHECK(entity.at("bw").at("provider_fields").size() == 4);
        CHECK_FALSE(entity.at("bw").contains("raw"));
        CHECK(entity.contains("raw_source"));
    }
    CHECK(seen);
}

TEST_CASE("catalog_get returns the stored bw block", "[mcp][catalog][handlers][bw]") {
    BwStub sap;
    AdsoArea(sap);
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    REQUIRE(store->WriteFeed(Build(sap, Options())).IsOk());
    ToolRegistry registry;
    RegisterCatalogStoreTools(registry, store);

    const auto result = registry.Execute("catalog_get", {{"id", Id("ADSO", "ZADSO").Value()}});
    REQUIRE_FALSE(result.is_error);
    const auto j = nlohmann::json::parse(result.content[0].at("text").get<std::string>());
    CHECK(j.at("bw").at("adso_settings").at("write_changelog") == false);
    CHECK(j.at("bw").at("provider_fields").size() == 4);
}

TEST_CASE("MCP catalog_build takes the BW options", "[mcp][catalog][bw]") {
    BwStub sap;
    AdsoArea(sap);
    ToolRegistry registry;
    RegisterAdtTools(registry, sap);

    const auto result = registry.Execute("catalog_build", {{"sid", "A4H"},
                                                           {"infoarea", "0AREA"},
                                                           {"include_raw_source", true},
                                                           {"iobj_details", false}});
    REQUIRE_FALSE(result.is_error);
    const auto j = nlohmann::json::parse(result.content[0].at("text").get<std::string>());
    CHECK(sap.Count("/modeling/iobj/") == 0);
    bool raw = false;
    for (const auto& entity : j.at("entities")) raw = raw || entity.contains("raw_source");
    CHECK(raw);
}

TEST_CASE("BW export JSON names the exception aggregation of each field", "[adt][bw][export]") {
    BwStub sap;
    AdsoArea(sap);
    BwExportOptions options;
    options.infoarea_name = "0AREA";
    options.include_iobj_details = true;
    auto exported = BwExportInfoarea(sap, options);
    REQUIRE(exported.IsOk());
    const auto j = nlohmann::json::parse(BwRenderExportCatalogJson(exported.Value()));

    bool seen = false;
    for (const auto& object : j.at("objects")) {
        for (const auto& field : object.value("fields", nlohmann::json::array())) {
            if (field.at("name") != "STOCK") continue;
            seen = true;
            CHECK(field.contains("exception_aggregation"));
            CHECK(field.at("aggregation") == "SUM");
        }
    }
    CHECK(seen);
}

TEST_CASE("CatalogBuild BW: an X__Y element is a navigation attribute of X",
          "[adt][catalog][bw][nav]") {
    BwStub sap;
    sap.Route("infoproviderstructure/area/0area", Nodes({{"ADSO", "ZNAV"}}));
    sap.Route("/modeling/adso/znav/",
              R"(<adso:dataStore xmlns:adso="http://www.sap.com/bw/modeling/adso.ecore" name="ZNAV">
  <element name="0D_FC_DAREA__0D_FC_DREG" infoObjectName="0D_FC_DAREA__0D_FC_DREG">
    <consumptionViewProperties objectType="CHA"/>
  </element>
</adso:dataStore>)");
    sap.Route("is/xref?objecttype=adso", Nodes({}));
    RouteIobjs(sap);
    const auto feed = Build(sap, Options());

    const auto field = Field(feed, "ADSO", "ZNAV", "0D_FC_DAREA__0D_FC_DREG");
    CHECK(field.role == "navigation_attribute");
    CHECK(Annotations(field).at("nav_attribute_of") == "0D_FC_DAREA");
    CHECK(Edge(feed, "uses_iobj", Id("ADSO", "ZNAV"), Id("IOBJ", "0D_FC_DREG")).has_value());
    CHECK(Edge(feed, "uses_iobj", Id("ADSO", "ZNAV"), Id("IOBJ", "0D_FC_DAREA")).has_value());
    CHECK(Entity(feed, "IOBJ", "0D_FC_DAREA__0D_FC_DREG") == nullptr);
    CHECK(sap.Count("0d_fc_darea__0d_fc_dreg/") == 0);
}

TEST_CASE("CatalogBuild BW: a query found through xref keeps its definition",
          "[adt][catalog][bw][xrefquery]") {
    BwStub sap;
    sap.Route("infoproviderstructure/area/0area", Nodes({{"ADSO", "ZADSO"}}));
    sap.Route("/modeling/adso/zadso/", kAdso);
    sap.Route("is/xref?objecttype=adso", Nodes({{"ELEM", "0D_FC_NW_C01_Q0007"}}));
    sap.Route("/modeling/query/0d_fc_nw_c01_q0007/",
              Fixture("live_query_0D_FC_NW_C01_Q0007.xml"));
    RouteIobjs(sap);
    const auto feed = Build(sap, Options());

    const auto* query = Entity(feed, "ELEM", "0D_FC_NW_C01_Q0007");
    REQUIRE(query != nullptr);
    CHECK_FALSE(Rows(*query, "bw_query_components").empty());
    CHECK(query->changed_by.has_value());
}

TEST_CASE("CatalogSync BW: a run without InfoObject details keeps their descriptions",
          "[adt][catalog][sync][bw][noiobj]") {
    BwStub sap;
    AdsoArea(sap);
    sap.Route("infoproviderstructure/area/0iobj", Nodes({{"IOBJ", "0D_FC_PRICE"}}));
    auto opened = DuckDbCatalogStore::Open(":memory:");
    REQUIRE(opened.IsOk());
    auto& store = *opened.Value();
    REQUIRE(CatalogSync(sap, store, Options({"0IOBJ"}), "").IsOk());
    const auto price = Id("IOBJ", "0D_FC_PRICE");
    const auto described = store.GetEntity(price).Value()->display_name;
    REQUIRE(described != "0D_FC_PRICE");

    auto options = Options({"0IOBJ"});
    options.iobj_details = false;
    const auto second = CatalogSync(sap, store, options, "");
    REQUIRE(second.IsOk());
    CHECK(store.GetEntity(price).Value()->display_name == described);
    CHECK(second.Value().changed == 0);
}

TEST_CASE("CatalogSync BW: a run without InfoObject details deletes nothing they defined",
          "[adt][catalog][sync][bw][noiobj]") {
    BwStub sap;
    AdsoArea(sap);
    sap.Route("infoproviderstructure/area/0iobj", Nodes({{"IOBJ", "0D_FC_CUST"}}));
    auto opened = DuckDbCatalogStore::Open(":memory:");
    REQUIRE(opened.IsOk());
    auto& store = *opened.Value();
    REQUIRE(CatalogSync(sap, store, Options({"0IOBJ"}), "").IsOk());

    const auto cust = Id("IOBJ", "0D_FC_CUST");
    const auto edges = store.GetEdgesFrom(cust, 100).Value().size();
    const auto fields = store.GetFields(cust).Value().size();
    const auto rows = store.GetBwRows(cust).Value().size();
    REQUIRE(edges > 0);
    REQUIRE(fields > 0);
    REQUIRE(rows > 0);
    REQUIRE(store.GetEntity(Id("IOBJ", "0D_FC_INDUS")).Value().has_value());

    // The listing alone is read through the generic route, the node's own URI.
    sap.Route("/sap/bw/x/0d_fc_cust/", Fixture("live_iobj_0D_FC_CUST.xml"));
    auto options = Options({"0IOBJ"});
    options.iobj_details = false;
    const auto run = CatalogSync(sap, store, options, "").Value();
    CHECK(run.status == "ok");
    CHECK(run.removed == 0);
    CHECK(store.GetEdgesFrom(cust, 100).Value().size() == edges);
    CHECK(store.GetFields(cust).Value().size() == fields);
    CHECK(store.GetBwRows(cust).Value().size() == rows);
    CHECK(store.GetEntity(Id("IOBJ", "0D_FC_INDUS")).Value().has_value());
}

TEST_CASE("CatalogBuild BW: value change, reference InfoObject and time granularity are followed",
          "[adt][catalog][bw][valuechange]") {
    BwStub sap;
    sap.Route("infoproviderstructure/area/0area",
              Nodes({{"IOBJ", "0D_FC_N_ACC"}, {"IOBJ", "0D_FC_STCV2"}, {"IOBJ", "ZC"}}));
    for (const char* name : {"0D_FC_N_ACC", "0D_FC_STCV2"}) {
        sap.Route(std::string("/modeling/iobj/") + name + "/",
                  Fixture(std::string("live_iobj_") + name + ".xml"));
    }
    sap.Route("/modeling/iobj/zc/",
              R"(<iobj:infoObject xmlns:iobj="x" name="ZC" baseInfoObjectName="ZREF">)"
              R"(<infoObjectType>CHA</infoObjectType><dataType>CHAR</dataType></iobj:infoObject>)");
    const auto feed = Build(sap, Options());

    const auto delta = Edge(feed, "noncumulative_flow", Id("IOBJ", "0D_FC_N_ACC"),
                            Id("IOBJ", "0D_FC_K_DLT"));
    REQUIRE(delta.has_value());
    CHECK(delta->at("flow") == "value_change");
    const auto rows = Rows(*Entity(feed, "IOBJ", "0D_FC_N_ACC"), "bw_infoobjects");
    REQUIRE(rows.size() == 1);
    CHECK(rows[0].value("value_change_iobj", "") == "0D_FC_K_DLT");

    CHECK(Edge(feed, "reference", Id("IOBJ", "ZC"), Id("IOBJ", "ZREF")).has_value());
    const auto time = Edge(feed, "stock_coverage", Id("IOBJ", "0D_FC_STCV2"),
                           Id("IOBJ", "0CALMONTH"));
    REQUIRE(time.has_value());
    CHECK(time->at("role") == "time_granularity");

    for (const char* name : {"0d_fc_k_dlt", "zref", "0calmonth"}) {
        INFO(name);
        CHECK(sap.Count(std::string("/iobj/") + name + "/") == 1);
    }
}

// Everything the catalog holds about an object, as comparable text.
std::string Stored(DuckDbCatalogStore& store, const EntityId& id) {
    std::vector<std::string> lines;
    for (const auto& f : store.GetFields(id).Value()) {
        const auto number = [](const std::optional<int>& value) {
            return value ? std::to_string(*value) : std::string("-");
        };
        lines.push_back("field " + f.name + " role=" + f.role.value_or("-") + " type=" +
                        f.data_type.value_or("-") + " length=" + number(f.length) +
                        " decimals=" + number(f.decimals) + " key=" + (f.is_key ? "X" : "-") +
                        " description=" + f.description.value_or("-") +
                        " agg=" + f.aggregation.value_or("-") +
                        " unit=" + f.unit.value_or("-") + " notes=" +
                        f.annotations_json.value_or("-"));
    }
    for (const auto& r : store.GetBwRows(id).Value()) {
        lines.push_back("row " + r.table + " " + r.values.dump());
    }
    const auto edge = [](const CatalogEdge& e) {
        return e.id + " " + e.detail_json.value_or("-") + " " + e.field_mapping_json;
    };
    for (const auto& e : store.GetEdgesFrom(id, 100).Value()) lines.push_back("from " + edge(e));
    for (const auto& e : store.GetEdgesTo(id, 100).Value()) lines.push_back("to " + edge(e));
    std::sort(lines.begin(), lines.end());
    std::string out;
    for (const auto& line : lines) out += line + "\n";
    return out;
}

std::shared_ptr<DuckDbCatalogStore> SyncedAdso() {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    BwStub sap;
    AdsoArea(sap);
    REQUIRE(CatalogSync(sap, *store, Options(), "").IsOk());
    return store;
}

TEST_CASE("CatalogSync BW: bw_provider_fields holds what the element itself says",
          "[adt][catalog][sync][bw][policy]") {
    BwStub sap;
    AdsoArea(sap);
    const auto feed = Build(sap, Options());
    for (const auto& row : Rows(*Entity(feed, "ADSO", "ZADSO"), "bw_provider_fields")) {
        const auto name = row.at("name").get<std::string>();
        INFO(name);
        CHECK_FALSE(row.contains("conversion_routine"));  // CUSTOMER: ALPHA is the IOBJ's
        CHECK_FALSE(row.contains("compounding"));
        if (name == "STOCK") {
            CHECK_FALSE(row.contains("aggregation"));
        }
    }
    // The generic fields are the effective ones.
    CHECK(Field(feed, "ADSO", "ZADSO", "STOCK").aggregation == "SUM");
    CHECK(Annotations(Field(feed, "ADSO", "ZADSO", "CUSTOMER")).at("conversion_routine") ==
          "ALPHA");
}

TEST_CASE("CatalogSync BW: an InfoObject that cannot be read blanks nothing",
          "[adt][catalog][sync][bw][policy]") {
    auto store = SyncedAdso();
    const auto adso = Id("ADSO", "ZADSO");
    const auto before = Stored(*store, adso);
    const auto stock = Stored(*store, Id("IOBJ", "0D_FC_N_STK"));

    SECTION("HTTP 500") {
        BwStub sap;
        for (const char* name : {"0d_fc_cust", "0d_fc_price", "0d_fc_n_stk"}) {
            sap.Break(std::string("/modeling/iobj/") + name + "/");
        }
        AdsoArea(sap);
        const auto run = CatalogSync(sap, *store, Options(), "").Value();
        CHECK(run.status == "partial");
        CHECK(Stored(*store, adso) == before);
        CHECK(Stored(*store, Id("IOBJ", "0D_FC_N_STK")) == stock);
    }
    SECTION("not asked for") {
        BwStub sap;
        AdsoArea(sap);
        auto options = Options();
        options.iobj_details = false;
        REQUIRE(CatalogSync(sap, *store, options, "").IsOk());
        CHECK(Stored(*store, adso) == before);
    }
}

TEST_CASE("CatalogSync BW: a definition that cannot be read changes nothing",
          "[adt][catalog][sync][bw][policy]") {
    auto store = SyncedAdso();
    const auto adso = Id("ADSO", "ZADSO");
    const auto before = Stored(*store, adso);

    BwStub sap;
    sap.Route("/modeling/adso/zadso/",
              R"(<adso:dataStore xmlns:adso="http://www.sap.com/bw/modeling/adso.ecore" )"
              R"(name="ZADSO" writeChangelog="true"/>)");
    AdsoArea(sap);
    const auto run = CatalogSync(sap, *store, Options(), "").Value();
    CHECK(run.status == "partial");
    CHECK(Stored(*store, adso) == before);
}

std::string Hcpr(const std::vector<std::string>& providers) {
    std::string inputs;
    for (const auto& p : providers) {
        inputs += "<input name=\"" + p + "\" alias=\"" + p +
                  "\"><entity>" + p + ".composite#//</entity>"
                  "<mapping xsi:type=\"Composite:ElementMapping\" targetName=\"F\" "
                  "sourceName=\"F\"/></input>";
    }
    return R"(<Composite:compositeView xmlns:Composite="c" xmlns:View="v" )"
           R"(xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" name="ZHCPR" )"
           R"(defaultNode="#///U"><viewNode xsi:type="View:Union" name="U">)"
           R"(<element name="F" infoObjectName="0CURRENCY"/><somethingNew/>)" +
           inputs + "</viewNode></Composite:compositeView>";
}

void HcprArea(BwStub& sap, const std::vector<std::string>& providers) {
    sap.Route("infoproviderstructure/area/0area", Nodes({{"HCPR", "ZHCPR"}}));
    sap.Route("/modeling/hcpr/zhcpr/", Hcpr(providers));
    sap.Route("is/xref?objecttype=hcpr", Nodes({}));
    RouteIobjs(sap);
}

TEST_CASE("CatalogSync BW: an unknown element of a newer release is not a failed read",
          "[adt][catalog][sync][bw][policy][hcpr]") {
    auto opened = DuckDbCatalogStore::Open(":memory:");
    REQUIRE(opened.IsOk());
    auto& store = *opened.Value();
    const auto hcpr = Id("HCPR", "ZHCPR");

    BwStub first;
    HcprArea(first, {"ZA", "ZB"});
    const auto one = CatalogSync(first, store, Options(), "").Value();
    CHECK(one.status == "ok");
    CHECK(std::any_of(one.warnings.begin(), one.warnings.end(), [](const std::string& w) {
        return w.find("somethingNew") != std::string::npos;
    }));
    const auto before = Stored(store, hcpr);
    INFO(before);
    CHECK(before.find("#hcpr_input#U#ZB") != std::string::npos);

    BwStub same;
    HcprArea(same, {"ZA", "ZB"});
    CHECK(CatalogSync(same, store, Options(), "").Value().status == "ok");
    CHECK(Stored(store, hcpr) == before);

    // What was understood is the definition: an input that is gone leaves.
    BwStub fewer;
    HcprArea(fewer, {"ZA"});
    REQUIRE(CatalogSync(fewer, store, Options(), "").IsOk());
    CHECK(Stored(store, hcpr).find("ZB") == std::string::npos);

    BwExportOptions options;
    options.infoarea_name = "0AREA";
    BwStub again;
    HcprArea(again, {"ZA"});
    const auto exported = BwExportInfoarea(again, options);
    REQUIRE(exported.IsOk());
    const auto j = nlohmann::json::parse(BwRenderExportCatalogJson(exported.Value()));
    CHECK(j.at("objects")[0].value("incomplete", false));
}

TEST_CASE("CatalogSync BW: a CompositeProvider document that fails keeps the stored one",
          "[adt][catalog][sync][bw][policy][hcpr]") {
    auto opened = DuckDbCatalogStore::Open(":memory:");
    REQUIRE(opened.IsOk());
    auto& store = *opened.Value();
    BwStub first;
    HcprArea(first, {"ZA", "ZB"});
    REQUIRE(CatalogSync(first, store, Options(), "").IsOk());
    const auto before = Stored(store, Id("HCPR", "ZHCPR"));

    BwStub broken;
    broken.Break("/modeling/hcpr/zhcpr/");
    broken.Route("/modeling/infoprov/zhcpr",
                 R"(<iprov:infoProvider xmlns:iprov="i" name="ZHCPR" type="HCPR"/>)");
    HcprArea(broken, {});
    const auto run = CatalogSync(broken, store, Options(), "").Value();
    CHECK(run.status == "partial");
    CHECK(Stored(store, Id("HCPR", "ZHCPR")) == before);
}

TEST_CASE("CatalogBuild BW: CompositeProvider navigation attributes are named once",
          "[adt][catalog][bw][hcpr]") {
    BwStub sap;
    sap.Route("infoproviderstructure/area/0area", Nodes({{"HCPR", "ZSDC01"}}));
    sap.Route("/modeling/hcpr/zsdc01/", Fixture("live_hcpr_ZSDC01.xml"));
    sap.Route("is/xref", Nodes({}));
    const auto feed = Build(sap, Options());

    const auto country = Field(feed, "HCPR", "ZSDC01", "ZCUSTOMER__ZCOUNTRY");
    CHECK(country.role == "navigation_attribute");
    CHECK(Annotations(country).at("info_object") == "ZCOUNTRY");
    CHECK(Annotations(country).at("nav_attribute_of") == "ZCUSTOMER");
    for (const auto& field : feed.fields) {
        INFO(field.name);
        CHECK(field.name.find("__") == field.name.rfind("__"));
    }
    const auto* hcpr = Entity(feed, "HCPR", "ZSDC01");
    REQUIRE(hcpr != nullptr);
    const auto rows = Rows(*hcpr, "bw_provider_fields");
    const auto row = std::find_if(rows.begin(), rows.end(), [](const nlohmann::json& r) {
        return r.at("name") == "ZCUSTOMER__ZCOUNTRY";
    });
    REQUIRE(row != rows.end());
    CHECK(row->at("info_object") == "ZCOUNTRY");
    CHECK(row->at("alias") == "ZCUSTOMER__ZCOUNTRY");

    // The characteristic and its attribute are both used and both looked up.
    for (const char* name : {"ZCUSTOMER", "ZCOUNTRY"}) {
        INFO(name);
        CHECK(Edge(feed, "uses_iobj", Id("HCPR", "ZSDC01"), Id("IOBJ", name)).has_value());
        CHECK(sap.Count("/iobj/" + Lower(name) + "/") == 1);
    }
}

TEST_CASE("CatalogSync BW: an InfoObject SAP's answer does not describe blanks nothing",
          "[adt][catalog][sync][bw][policy]") {
    auto store = SyncedAdso();
    const auto adso = Id("ADSO", "ZADSO");
    const auto before = Stored(*store, adso);
    const auto stock = Stored(*store, Id("IOBJ", "0D_FC_N_STK"));

    BwStub sap;
    sap.Route("/modeling/iobj/0d_fc_n_stk/", R"(<infoObject name="0D_FC_N_STK"/>)");
    AdsoArea(sap);
    REQUIRE(CatalogSync(sap, *store, Options(), "").IsOk());
    CHECK(Stored(*store, adso) == before);
    CHECK(Stored(*store, Id("IOBJ", "0D_FC_N_STK")) == stock);
}

TEST_CASE("CatalogSync BW: what the provider itself says is not restored from the store",
          "[adt][catalog][sync][bw][policy]") {
    auto store = SyncedAdso();
    const auto price = [&] {
        for (const auto& field : store->GetFields(Id("ADSO", "ZADSO")).Value()) {
            if (field.name == "PRICE") return field;
        }
        FAIL("no field PRICE");
        return CatalogField(Id("ADSO", "ZADSO"));
    };
    REQUIRE(price().decimals == 2);

    std::string rescaled = kAdso;
    const std::string before = R"(precision="17" scale="2")";
    rescaled.replace(rescaled.find(before), before.size(), R"(precision="17" scale="0")");
    BwStub sap;
    sap.Route("/modeling/adso/zadso/", rescaled);
    AdsoArea(sap);
    auto options = Options();
    options.iobj_details = false;
    REQUIRE(CatalogSync(sap, *store, options, "").IsOk());

    CHECK_FALSE(price().decimals.has_value());
    CHECK(price().aggregation == "SUM");
    CHECK(price().unit == "0CURRENCY");
}

namespace {

std::string Replaced(std::string text, const std::string& what, const std::string& with) {
    const auto at = text.find(what);
    REQUIRE(at != std::string::npos);
    return text.replace(at, what.size(), with);
}

// The join fixture with a key figure that only its inner node has.
std::string JoinWithAmount(const std::string& aggregation, const std::string& scale) {
    return Replaced(
        Fixture("bw_object_hcpr_join_spec.xml"),
        R"(<input xsi:type="Composite:CompositeInput" name="ZSDR01")",
        R"(<element xsi:type="BwCore:BwElement" name="ZAMOUNT" aggregationBehavior=")" +
            aggregation + R"("><inlineType name="DEC" length="7" precision="13" scale=")" + scale +
            R"("/></element><input xsi:type="Composite:CompositeInput" name="ZSDR01")");
}

void SyncJoin(DuckDbCatalogStore& store, const std::string& document) {
    BwStub sap;
    sap.Route("infoproviderstructure/area/0area", Nodes({{"HCPR", "ZJOIN"}}));
    sap.Route("/modeling/hcpr/zjoin/", document);
    sap.Route("is/xref", Nodes({}));
    REQUIRE(CatalogSync(sap, store, Options(), "").IsOk());
}

std::vector<nlohmann::json> StoredRows(DuckDbCatalogStore& store, const EntityId& id,
                                       const std::string& table) {
    std::vector<nlohmann::json> out;
    for (const auto& row : store.GetBwRows(id).Value()) {
        if (row.table == table) out.push_back(row.values);
    }
    return out;
}

}  // namespace

TEST_CASE("CatalogSync BW: the elements of every CompositeProvider node are stored",
          "[adt][catalog][sync][bw][hcpr]") {
    auto opened = DuckDbCatalogStore::Open(":memory:");
    REQUIRE(opened.IsOk());
    auto& store = *opened.Value();
    const auto amount = [&store] {
        for (const auto& node : StoredRows(store, Id("HCPR", "ZJOIN"), "bw_hcpr_nodes")) {
            if (node.at("node") != "J1") continue;
            for (const auto& element : node.at("elements")) {
                if (element.is_object() && element.at("name") == "ZAMOUNT") return element;
            }
        }
        FAIL("node J1 has no definition of ZAMOUNT");
        return nlohmann::json();
    };

    SyncJoin(store, JoinWithAmount("SUM", "2"));
    CHECK(amount().at("aggregation") == "SUM");
    CHECK(amount().at("data_type") == "DEC");
    CHECK(amount().at("length") == 7);
    CHECK(amount().at("precision") == 13);
    CHECK(amount().at("scale") == 2);
    CHECK(amount().at("key") == false);

    SyncJoin(store, JoinWithAmount("MAX", "3"));
    CHECK(amount().at("aggregation") == "MAX");
    CHECK(amount().at("scale") == 3);
}

TEST_CASE("CatalogSync BW: CompositeProvider settings survive a default node that is not there",
          "[adt][catalog][sync][bw][hcpr]") {
    auto opened = DuckDbCatalogStore::Open(":memory:");
    REQUIRE(opened.IsOk());
    auto& store = *opened.Value();
    const auto document = Replaced(Fixture("bw_object_hcpr_join_spec.xml"),
                                   R"(defaultNode="#///U1")", R"(defaultNode="#///GONE")");
    SyncJoin(store, document);

    const auto id = Id("HCPR", "ZJOIN");
    const auto settings = StoredRows(store, id, "bw_hcpr_settings");
    REQUIRE(settings.size() == 1);
    CHECK(settings[0].at("default_node") == "GONE");
    CHECK(settings[0].at("fields_node") == "U1");
    CHECK(settings[0].at("settings").at("temporalJoin") == "true");
    for (const auto& node : StoredRows(store, id, "bw_hcpr_nodes")) {
        CHECK(node.at("is_default") == (node.at("node") == "U1"));
    }
    CHECK(CatalogBwToJson(store.GetBwRows(id).Value()).at("hcpr_settings").is_object());
}

TEST_CASE("MCP catalog_build ignores an option that is no boolean", "[mcp][catalog][bw]") {
    BwStub sap;
    AdsoArea(sap);
    ToolRegistry registry;
    RegisterAdtTools(registry, sap);

    const auto result = registry.Execute("catalog_build", {{"sid", "A4H"},
                                                           {"infoarea", "0AREA"},
                                                           {"include_raw_source", "yes"},
                                                           {"iobj_details", "no"}});
    REQUIRE_FALSE(result.is_error);
    CHECK(sap.Count("/modeling/iobj/") > 0);  // the default
}

TEST_CASE("CatalogBuild BW: an object with unknown parts is flagged and warned about",
          "[adt][catalog][bw][unknown]") {
    BwStub sap;
    AdsoArea(sap);  // kAdso has newFlag, which no release has
    const auto feed = Build(sap, Options());
    const auto& adso = *Entity(feed, "ADSO", "ZADSO");
    const auto j = CatalogBwToJson(adso.bw->rows);
    CHECK(j.value("schema_complete", true) == false);
    CHECK(j.at("unknown_parts") == nlohmann::json::array({"newFlag"}));
    CHECK(std::count(feed.warnings.begin(), feed.warnings.end(),
                     "1 ADSO objects have parts this erpl-adt does not know; update erpl-adt") ==
          1);
    CHECK_FALSE(CatalogBwToJson(Entity(feed, "IOBJ", "0D_FC_CUST")->bw->rows)
                    .contains("schema_complete"));
}

TEST_CASE("CatalogSync BW: the unknown-parts flag is stored, warned once and replaced",
          "[adt][catalog][sync][bw][unknown]") {
    auto opened = DuckDbCatalogStore::Open(":memory:");
    REQUIRE(opened.IsOk());
    auto& store = *opened.Value();
    const std::string warning =
        "1 ADSO objects have parts this erpl-adt does not know; update erpl-adt";

    BwStub sap;
    AdsoArea(sap);
    const auto first = CatalogSync(sap, store, Options(), "").Value();
    // The stub answers 404 for the InfoObjects the ADSO refers to.
    CHECK(first.status == "partial");
    CHECK(std::count(first.warnings.begin(), first.warnings.end(), warning) == 1);
    CHECK(CatalogBwToJson(store.GetBwRows(Id("ADSO", "ZADSO")).Value())
              .value("schema_complete", true) == false);

    BwStub fixed;
    fixed.Route("/modeling/adso/zadso/", Replaced(kAdso, " newFlag=\"7\"", ""));
    AdsoArea(fixed);
    const auto second = CatalogSync(fixed, store, Options(), "").Value();
    CHECK(std::count(second.warnings.begin(), second.warnings.end(), warning) == 0);
    CHECK_FALSE(CatalogBwToJson(store.GetBwRows(Id("ADSO", "ZADSO")).Value())
                    .contains("schema_complete"));
}

TEST_CASE("CatalogBuild BW: a transformation the system cannot deliver says why",
          "[adt][catalog][bw][unavailable]") {
    BwStub sap;
    sap.Route("infoproviderstructure/area/0area", Nodes({{"ADSO", "ZADSO"}}));
    sap.Route("/modeling/adso/zadso/", kAdso);
    sap.Route("is/xref?objecttype=adso", Nodes({{"TRFN", "ZT"}}));
    sap.Route("is/xref?objecttype=trfn", Nodes({}));
    RouteIobjs(sap);
    const auto feed = Build(sap, Options());

    CHECK(sap.Count("/modeling/trfn/zt/") == 1);
    const auto* trfn = Entity(feed, "TRFN", "ZT");
    REQUIRE(trfn != nullptr);
    const auto rows = Rows(*trfn, "bw_availability");
    REQUIRE(rows.size() == 1);
    CHECK(rows[0].at("http_status") == 404);
    const auto block = CatalogBwToJson(trfn->bw->rows);
    CHECK(block.at("details_unavailable").at("reason").get<std::string>().rfind(
              "Transformation details are not available from this system", 0) == 0);
}

TEST_CASE("CatalogBuild BW: a provider in its own where-used list is no data flow to itself",
          "[adt][catalog][bw][selfedge]") {
    BwStub sap;
    sap.Route("infoproviderstructure/area/0area", Nodes({{"ADSO", "ZADSO"}}));
    sap.Route("/modeling/adso/zadso/", kAdso);
    sap.Route("is/xref?objecttype=adso", Nodes({{"ADSO", "ZADSO"}, {"HCPR", "ZCP"}}));
    RouteIobjs(sap);
    const auto feed = Build(sap, Options());

    const auto self = Id("ADSO", "ZADSO").Value();
    CHECK(std::none_of(feed.edges.begin(), feed.edges.end(), [&](const CatalogEdge& e) {
        return e.from_id.Value() == self && e.to_id.Value() == self;
    }));
    CHECK(Edge(feed, "xref", Id("ADSO", "ZADSO"), Id("HCPR", "ZCP")).has_value());
}

TEST_CASE("CatalogSync BW: an InfoObject curated here is kept when nothing refers to it",
          "[adt][catalog][sync][bw]") {
    BwStub sap;
    AdsoArea(sap);
    auto opened = DuckDbCatalogStore::Open(":memory:");
    REQUIRE(opened.IsOk());
    auto& store = *opened.Value();
    REQUIRE(CatalogSync(sap, store, Options(), "").IsOk());
    ICatalogStore::OverlayFields fields;
    fields.definition = "The customer we bill";
    REQUIRE(store.ApplyOverlay(Id("IOBJ", "0D_FC_CUST"), fields, "steward").IsOk());

    BwStub rest;
    WithoutZadso(rest);
    REQUIRE(CatalogSync(rest, store, Options(), "").IsOk());

    const auto curated = store.GetEntity(Id("IOBJ", "0D_FC_CUST")).Value();
    REQUIRE(curated.has_value());
    CHECK(curated->biz_definition == "The customer we bill");
    // What it leads to stays with it; the other orphans go.
    CHECK(store.GetEntity(Id("IOBJ", "0D_FC_INDUS")).Value().has_value());
    CHECK_FALSE(store.GetEntity(Id("IOBJ", "0D_FC_PRICE")).Value().has_value());
}

TEST_CASE("CatalogSync BW: a failed InfoObject read counts for every infoarea that needs it",
          "[adt][catalog][sync][bw][resume]") {
    BwStub sap;
    AdsoArea(sap);
    sap.Route("infoproviderstructure/area/0other", Nodes({{"ADSO", "ZADSO2"}}));
    sap.Route("/modeling/adso/zadso2/", kAdso);
    sap.Break("/modeling/iobj/0d_fc_price/");
    auto opened = DuckDbCatalogStore::Open(":memory:");
    REQUIRE(opened.IsOk());
    auto& store = *opened.Value();

    const auto run = CatalogSync(sap, store, Options({"0AREA", "0OTHER"}), "").Value();
    CHECK(run.status == "partial");
    CHECK(run.incomplete_scopes ==
          std::vector<std::string>{"infoarea:0AREA", "infoarea:0OTHER"});
    CHECK(store.LoadSyncCheckpoint().Value().completed_infoareas.empty());

    // SAP answers again: --resume reads both.
    BwStub back;
    AdsoArea(back);
    back.Route("infoproviderstructure/area/0other", Nodes({{"ADSO", "ZADSO2"}}));
    back.Route("/modeling/adso/zadso2/", kAdso);
    CatalogSyncPipelineOptions pipeline;
    pipeline.resume = true;
    const auto again = CatalogSync(back, store, Options({"0AREA", "0OTHER"}), "", pipeline);
    REQUIRE(again.IsOk());
    CHECK(back.Count("/modeling/adso/zadso2/") == 1);
    CHECK(store.LoadSyncCheckpoint().Value().completed_infoareas ==
          std::set<std::string>{"0AREA", "0OTHER"});
}

TEST_CASE("CatalogSync BW: a scope is written as a whole or not at all",
          "[adt][catalog][sync][bw]") {
    const auto dir = std::filesystem::temp_directory_path() /
                     ("erpl-scope-atomic-" +
                      std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(dir);
    const auto db = (dir / "catalog.duckdb").string();
    REQUIRE(DuckDbCatalogStore::Open(db).IsOk());
    {
        // The last write of a scope, its checkpoint, fails.
        duckdb::DuckDB raw(db);
        duckdb::Connection con(raw);
        REQUIRE_FALSE(con.Query("DROP TABLE sync_checkpoint_items; "
                                "CREATE TABLE sync_checkpoint_items(kind VARCHAR, name VARCHAR, "
                                "entities INTEGER CHECK (entities < 0), fields INTEGER, "
                                "completed_at TIMESTAMP, PRIMARY KEY (kind, name))")
                          ->HasError());
    }
    BwStub sap;
    AdsoArea(sap);
    {
        auto opened = DuckDbCatalogStore::Open(db);
        REQUIRE(opened.IsOk());
        auto& store = *opened.Value();
        CHECK(CatalogSync(sap, store, Options(), "").IsErr());
        CHECK(store.EntityCount().Value() == 0);
        CHECK(store.GetEdgesFrom(Id("ADSO", "ZADSO"), 100).Value().empty());
        CHECK(store.GetFields(Id("ADSO", "ZADSO")).Value().empty());
        CHECK(store.GetBwRows(Id("ADSO", "ZADSO")).Value().empty());
        const auto runs = store.RecentSyncRuns(1).Value();
        REQUIRE(runs.size() == 1);
        CHECK(runs[0].added == 0);
    }
    std::filesystem::remove_all(dir);
}

TEST_CASE("Progress is due every 25 objects and every few seconds", "[adt][catalog_build]") {
    const auto start = std::chrono::steady_clock::time_point{};
    ProgressThrottle throttle(std::chrono::seconds(5), start);
    CHECK_FALSE(throttle.Due(1, start + std::chrono::seconds(4)));
    CHECK(throttle.Due(2, start + std::chrono::seconds(5)));
    CHECK_FALSE(throttle.Due(3, start + std::chrono::seconds(9)));
    CHECK(throttle.Due(25, start + std::chrono::seconds(9)));
    CHECK_FALSE(throttle.Due(26, start + std::chrono::seconds(13)));
    CHECK(throttle.Due(27, start + std::chrono::seconds(14)));
}

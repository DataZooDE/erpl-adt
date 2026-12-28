#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/catalog_bw.hpp>
#include <erpl_adt/adt/catalog_ids.hpp>
#include <erpl_adt/adt/catalog_sync.hpp>
#include <erpl_adt/storage/duckdb_catalog_store.hpp>
#include "../../test/mocks/mock_adt_session.hpp"
#include "../../test/mocks/table_session.hpp"

#include <duckdb.hpp>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

using namespace erpl_adt;
using namespace erpl_adt::testing;

namespace {

CatalogEntity MakeEntity(const std::string& name,
                          std::optional<std::string> package_or_infoarea = std::nullopt) {
    auto id = DeriveEntityId("A4H", CatalogDomain::Ddic, "TABL", name);
    CatalogEntity e(id);
    e.system_sid = "A4H";
    e.domain = CatalogDomain::Ddic;
    e.object_type = "TABL";
    e.technical_name = name;
    e.display_name = name;
    e.package_or_infoarea = std::move(package_or_infoarea);
    e.extracted_at = "2026-07-19T12:00:00Z";
    return e;
}

const char* kEmptyTreeXml =
    "<asx:abap xmlns:asx=\"http://www.sap.com/abapxml\">"
    "<asx:values><DATA><TREE_CONTENT></TREE_CONTENT></DATA></asx:values></asx:abap>";

Error MakeConnectionError() {
    return Error{"ListPackageTree", "/sap/bc/adt/repository/nodestructure", std::nullopt,
                 "Connection refused", std::nullopt, ErrorCategory::Connection};
}

} // anonymous namespace

TEST_CASE("CatalogSync: writes only the delta and records a sync_runs row",
          "[adt][catalog][sync]") {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());

    // Seed the store with one entity that will be "removed" this sync (not
    // present in the fresh build) and one that will be "changed" (present
    // in both).
    CatalogFeed seed;
    // Must carry package_or_infoarea="ZTEST" — CatalogSync now scopes its
    // removal candidates to the sync's own packages/infoareas, so an entity
    // outside that scope (package_or_infoarea unset or different) is never
    // considered for removal regardless of whether it's in the fresh feed.
    seed.entities = {MakeEntity("ZTEST_SUB_STALE", "ZTEST")};
    // Give ZCL_EXAMPLE (from package_contents.xml) a pre-existing row so the
    // sync counts it as "changed" rather than "added".
    // CatalogBuild derives IDs from the entry's full object_type string
    // ("CLAS/OC" from the SEU_ADT_REPOSITORY_OBJ_NODE fixture below), not a
    // shortened "CLAS" — the seeded row must match that exactly for the
    // sync to see it as "changed" rather than "added".
    auto clas_id = DeriveEntityId("A4H", CatalogDomain::Abap, "CLAS/OC", "ZCL_EXAMPLE");
    CatalogEntity stale_clas(clas_id);
    stale_clas.system_sid = "A4H";
    stale_clas.domain = CatalogDomain::Abap;
    stale_clas.object_type = "CLAS/OC";
    stale_clas.technical_name = "ZCL_EXAMPLE";
    stale_clas.display_name = "stale description";
    stale_clas.package_or_infoarea = "ZTEST";  // must be in-scope to be seen as "changed"
    stale_clas.extracted_at = "2026-07-19T09:00:00Z";
    seed.entities.push_back(stale_clas);
    REQUIRE(store->WriteFeed(seed).IsOk());

    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {}, R"(<asx:abap xmlns:asx="http://www.sap.com/abapxml">
<asx:values><DATA><TREE_CONTENT>
<SEU_ADT_REPOSITORY_OBJ_NODE><OBJECT_TYPE>CLAS/OC</OBJECT_TYPE>
<OBJECT_NAME>ZCL_EXAMPLE</OBJECT_NAME><OBJECT_URI>/sap/bc/adt/oo/classes/zcl_example</OBJECT_URI>
<EXPANDABLE></EXPANDABLE><DESCRIPTION>Example class</DESCRIPTION></SEU_ADT_REPOSITORY_OBJ_NODE>
</TREE_CONTENT></DATA></asx:values></asx:abap>)"}));

    CatalogBuildOptions options;
    options.system_sid = "A4H";
    options.packages = {"ZTEST"};

    auto result = CatalogSync(mock, *store, options, "package:ZTEST");
    REQUIRE(result.IsOk());
    const auto& summary = result.Value();
    CHECK(summary.added == 0);
    CHECK(summary.changed == 1);   // ZCL_EXAMPLE
    CHECK(summary.removed == 1);   // ZTEST_SUB_STALE
    CHECK(summary.mode == "incremental");
    CHECK(summary.scope == "package:ZTEST");

    // Store reflects the delta.
    auto stale_id = DeriveEntityId("A4H", CatalogDomain::Ddic, "TABL", "ZTEST_SUB_STALE");
    auto stale_after = store->GetEntity(stale_id);
    REQUIRE(stale_after.IsOk());
    CHECK_FALSE(stale_after.Value().has_value());  // removed

    auto clas_after = store->GetEntity(clas_id);
    REQUIRE(clas_after.IsOk());
    REQUIRE(clas_after.Value().has_value());
    CHECK(clas_after.Value()->display_name == "Example class");  // updated, not stale

    auto runs = store->RecentSyncRuns(10);
    REQUIRE(runs.IsOk());
    REQUIRE(runs.Value().size() == 1);
    CHECK(runs.Value()[0].mode == "incremental");
}

TEST_CASE("CatalogSync: never removes an entity outside its own scope, even if a "
          "same-named entity from a different package is stale",
          "[adt][catalog][sync]") {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());

    // Seed an entity belonging to a DIFFERENT package than the one about to
    // be synced. A correct sync of --package ZTEST must leave it untouched.
    CatalogFeed seed;
    seed.entities = {MakeEntity("OTHER_PKG_TABLE", "SOME_OTHER_PACKAGE")};
    REQUIRE(store->WriteFeed(seed).IsOk());

    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {200, {}, "<asx:abap xmlns:asx=\"http://www.sap.com/abapxml\">"
                  "<asx:values><DATA><TREE_CONTENT></TREE_CONTENT></DATA></asx:values></asx:abap>"}));

    CatalogBuildOptions options;
    options.system_sid = "A4H";
    options.packages = {"ZTEST"};

    auto result = CatalogSync(mock, *store, options, "package:ZTEST");
    REQUIRE(result.IsOk());
    CHECK(result.Value().removed == 0);  // OTHER_PKG_TABLE must survive

    auto other_id = DeriveEntityId("A4H", CatalogDomain::Ddic, "TABL", "OTHER_PKG_TABLE");
    auto still_there = store->GetEntity(other_id);
    REQUIRE(still_there.IsOk());
    CHECK(still_there.Value().has_value());
}

TEST_CASE("CatalogSync: a fatal error mid-scope checkpoints prior items, and --resume completes "
          "the rest without redoing them",
          "[adt][catalog][sync][resume]") {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());

    CatalogBuildOptions options;
    options.system_sid = "A4H";
    options.packages = {"ZA", "ZB", "ZC"};

    // First attempt: ZA succeeds, ZB fails fatally — ZC must never be reached.
    {
        MockAdtSession mock;
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, kEmptyTreeXml}));
        mock.EnqueuePost(Result<HttpResponse, Error>::Err(MakeConnectionError()));

        auto result = CatalogSync(mock, *store, options, "package:ZA,ZB,ZC", {});
        REQUIRE(result.IsErr());
        CHECK(mock.PostCallCount() == 2);  // ZA + ZB attempted, ZC never reached

        auto runs = store->RecentSyncRuns(10);
        REQUIRE(runs.IsOk());
        REQUIRE(runs.Value().size() == 1);
        CHECK(runs.Value()[0].status == "interrupted");
    }

    auto loaded = store->LoadSyncCheckpoint();
    REQUIRE(loaded.IsOk());
    CHECK(loaded.Value().interrupted);
    CHECK(loaded.Value().completed_packages == std::set<std::string>{"ZA"});

    // Resume: only ZB and ZC should be (re)attempted — ZA must not be redone.
    {
        MockAdtSession mock;
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, kEmptyTreeXml}));
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, kEmptyTreeXml}));

        CatalogSyncPipelineOptions pipeline;
        pipeline.resume = true;
        std::vector<CatalogSyncProgress> progress_calls;
        pipeline.on_progress = [&](const CatalogSyncProgress& p) { progress_calls.push_back(p); };

        auto result = CatalogSync(mock, *store, options, "package:ZA,ZB,ZC", pipeline);
        REQUIRE(result.IsOk());
        CHECK(mock.PostCallCount() == 2);  // ZA skipped — only ZB and ZC hit ADT this time
        REQUIRE(progress_calls.size() == 2);
        CHECK(progress_calls[0].item_name == "ZB");
        CHECK(progress_calls[1].item_name == "ZC");
    }

    auto final_state = store->LoadSyncCheckpoint();
    REQUIRE(final_state.IsOk());
    CHECK_FALSE(final_state.Value().interrupted);
    CHECK(final_state.Value().completed_packages == std::set<std::string>{"ZA", "ZB", "ZC"});
}

TEST_CASE("CatalogSync: removal detection is skipped on a resumed run", "[adt][catalog][sync][resume]") {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());

    // A stale entity in-scope that a full (non-resumed) sync of {ZA,ZB}
    // would normally remove, since neither package's fresh walk reports it.
    CatalogFeed seed;
    seed.entities = {MakeEntity("STALE_IN_SCOPE", "ZA")};
    REQUIRE(store->WriteFeed(seed).IsOk());

    CatalogBuildOptions options;
    options.system_sid = "A4H";
    options.packages = {"ZA", "ZB"};

    // First attempt: ZA succeeds, ZB fails fatally.
    {
        MockAdtSession mock;
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, kEmptyTreeXml}));
        mock.EnqueuePost(Result<HttpResponse, Error>::Err(MakeConnectionError()));

        REQUIRE(CatalogSync(mock, *store, options, "package:ZA,ZB", {}).IsErr());
    }

    // Resume: ZB succeeds this time — the run completes, but since it was
    // resumed, removal must be skipped.
    {
        MockAdtSession mock;
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, kEmptyTreeXml}));

        CatalogSyncPipelineOptions pipeline;
        pipeline.resume = true;

        auto result = CatalogSync(mock, *store, options, "package:ZA,ZB", pipeline);
        REQUIRE(result.IsOk());
        CHECK(result.Value().removed == 0);
    }

    auto stale_id = DeriveEntityId("A4H", CatalogDomain::Ddic, "TABL", "STALE_IN_SCOPE");
    auto still_there = store->GetEntity(stale_id);
    REQUIRE(still_there.IsOk());
    CHECK(still_there.Value().has_value());  // removal never attempted — must survive
}

TEST_CASE("CatalogSync: a checkpoint recorded for a different scope refuses to resume",
          "[adt][catalog][sync][resume]") {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    REQUIRE(store->ResetSyncCheckpoint("A4H", {"ZOLD"}, {}).IsOk());

    CatalogBuildOptions options;
    options.system_sid = "A4H";
    options.packages = {"ZNEW"};  // different scope than the checkpoint

    MockAdtSession mock;  // no responses enqueued — must fail before any ADT call
    CatalogSyncPipelineOptions pipeline;
    pipeline.resume = true;

    auto result = CatalogSync(mock, *store, options, "package:ZNEW", pipeline);
    REQUIRE(result.IsErr());
    CHECK(mock.PostCallCount() == 0);
}

// ===========================================================================
// What could not be read is neither removed nor reported as synced (#133)
// ===========================================================================

namespace {

Result<HttpResponse, Error> Http(int status, std::string body) {
    return Result<HttpResponse, Error>::Ok({status, {}, std::move(body)});
}

struct Node {
    std::string type;
    std::string name;
    std::string uri;
};

std::string Tree(const std::vector<Node>& nodes) {
    std::string xml = "<asx:abap xmlns:asx=\"http://www.sap.com/abapxml\">"
                      "<asx:values><DATA><TREE_CONTENT>";
    for (const auto& node : nodes) {
        xml += "<SEU_ADT_REPOSITORY_OBJ_NODE><OBJECT_TYPE>" + node.type +
               "</OBJECT_TYPE><OBJECT_NAME>" + node.name + "</OBJECT_NAME><OBJECT_URI>" +
               node.uri + "</OBJECT_URI></SEU_ADT_REPOSITORY_OBJ_NODE>";
    }
    return xml + "</TREE_CONTENT></DATA></asx:values></asx:abap>";
}

CatalogEntity StoredEntity(CatalogDomain domain, const std::string& type,
                           const std::string& name, const std::string& package) {
    CatalogEntity entity(DeriveEntityId("A4H", domain, type, name));
    entity.system_sid = "A4H";
    entity.domain = domain;
    entity.object_type = type;
    entity.technical_name = name;
    entity.display_name = name;
    entity.package_or_infoarea = package;
    entity.biz_definition = "curated " + name;
    entity.extracted_at = "2026-07-19T12:00:00Z";
    return entity;
}

CatalogField StoredField(const CatalogEntity& entity, const std::string& name) {
    CatalogField field(entity.id);
    field.id = entity.id.Value() + "#" + name;
    field.name = name;
    return field;
}

std::shared_ptr<DuckDbCatalogStore> StoreWith(const CatalogFeed& feed) {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    REQUIRE(store->WriteFeed(feed).IsOk());
    return store;
}

bool IsStored(DuckDbCatalogStore& store, const CatalogEntity& entity) {
    auto found = store.GetEntity(entity.id);
    REQUIRE(found.IsOk());
    if (!found.Value().has_value()) return false;
    CHECK(found.Value()->biz_definition == entity.biz_definition);
    return true;
}

CatalogBuildOptions Scope(std::vector<std::string> packages) {
    CatalogBuildOptions options;
    options.system_sid = "A4H";
    options.packages = std::move(packages);
    return options;
}

} // anonymous namespace

TEST_CASE("CatalogSync: a package that could not be listed keeps its entities",
          "[adt][catalog][sync][partial]") {
    const auto kept = StoredEntity(CatalogDomain::Ddic, "TABL/DT", "ZKEPT", "ZA");
    const auto gone = StoredEntity(CatalogDomain::Ddic, "TABL/DT", "ZGONE", "ZB");
    CatalogFeed seed;
    seed.entities = {kept, gone};
    auto store = StoreWith(seed);

    MockAdtSession mock;
    SECTION("nodestructure fails") { mock.EnqueuePost(Http(500, "")); }
    SECTION("empty answer, and the existence check fails too") {
        mock.EnqueuePost(Http(200, ""));
        mock.EnqueueGet(Http(500, ""));
    }
    SECTION("the answer is not a node structure") { mock.EnqueuePost(Http(200, "<html/>")); }
    SECTION("SAP could not render one of the nodes") {
        mock.EnqueuePost(Http(200, Tree({{"", "Error loading node:", ""}})));
    }
    SECTION("the function modules of a group could not be listed") {
        mock.EnqueuePost(Http(200, Tree({{"FUGR/F", "ZGROUP", "/sap/bc/adt/functions/groups/z"}})));
        mock.EnqueuePost(Http(500, ""));
    }
    mock.EnqueuePost(Http(200, Tree({})));  // ZB was read and is empty

    auto result = CatalogSync(mock, *store, Scope({"ZA", "ZB"}), "package:ZA,package:ZB");
    REQUIRE(result.IsOk());
    CHECK(IsStored(*store, kept));
    CHECK_FALSE(IsStored(*store, gone));  // the scope that was read is still cleaned up
    CHECK(result.Value().removed == 1);
    CHECK(result.Value().status == "partial");

    auto runs = store->RecentSyncRuns(1);
    REQUIRE(runs.IsOk());
    REQUIRE(runs.Value().size() == 1);
    CHECK(runs.Value()[0].status == "partial");
    CHECK(runs.Value()[0].incomplete_scopes == std::vector<std::string>{"package:ZA"});
    CHECK_FALSE(runs.Value()[0].warnings.empty());

    // A resumed run reads ZA again, and only ZA.
    MockAdtSession again;
    again.EnqueuePost(Http(200, Tree({{"PROG/P", "ZNEW", "/p/znew"}})));
    CatalogSyncPipelineOptions pipeline;
    pipeline.resume = true;
    auto resumed = CatalogSync(again, *store, Scope({"ZA", "ZB"}), "", pipeline);
    REQUIRE(resumed.IsOk());
    CHECK(resumed.Value().status == "ok");
    CHECK(resumed.Value().added == 1);
    CHECK(again.PostCallCount() == 1);
}

TEST_CASE("CatalogSync: an object whose definition could not be read keeps its old fields",
          "[adt][catalog][sync][partial]") {
    auto table = StoredEntity(CatalogDomain::Ddic, "TABL/DT", "ZTAB", "ZA");
    auto view = StoredEntity(CatalogDomain::Cds, "DDLS/DF", "ZVIEW", "ZA");
    view.source_table = "ZTAB";
    auto module = StoredEntity(CatalogDomain::Abap, "FUGR/FF", "ZFM", "ZA");
    CatalogFeed seed;
    seed.entities = {table, view, module};
    seed.fields = {StoredField(table, "CARRID"), StoredField(view, "Carrier"),
                   StoredField(module, "IV_CARRID")};
    auto store = StoreWith(seed);

    MockAdtSession mock;
    mock.EnqueuePost(Http(200, Tree({{"TABL/DT", "ZTAB", "/sap/bc/adt/ddic/tables/ztab"},
                                     {"DDLS/DF", "ZVIEW", "/sap/bc/adt/ddic/ddl/sources/zview"},
                                     {"FUGR/F", "ZGROUP", "/sap/bc/adt/functions/groups/z"}})));
    mock.EnqueuePost(Http(200, Tree({{"FUGR/FF", "ZFM", "/sap/bc/adt/functions/groups/z/f"}})));
    for (int i = 0; i < 3; ++i) mock.EnqueueGet(Http(500, ""));

    auto result = CatalogSync(mock, *store, Scope({"ZA"}), "package:ZA");
    REQUIRE(result.IsOk());
    CHECK(result.Value().status == "partial");
    for (const auto* entity : {&table, &view, &module}) {
        CHECK(IsStored(*store, *entity));
        auto fields = store->GetFields(entity->id);
        REQUIRE(fields.IsOk());
        CHECK(fields.Value().size() == 1);
    }
    CHECK(store->GetEntity(view.id).Value()->source_table == "ZTAB");
}

TEST_CASE("CatalogSync: an infoarea that could not be read keeps its entities",
          "[adt][catalog][sync][partial]") {
    const auto query = StoredEntity(CatalogDomain::Bw, "ELEM", "0QUERY", "0AREA");
    auto adso = StoredEntity(CatalogDomain::Bw, "ADSO", "ZADSO_SALES", "ZBWPACKAGE");
    CatalogFeed seed;
    seed.entities = {query, adso};
    seed.fields = {StoredField(adso, "CALMONTH")};
    auto store = StoreWith(seed);
    auto options = Scope({});
    options.infoareas = {"0AREA"};

    MockAdtSession mock;  // everything that is not enqueued fails
    // Nothing at all read: the run failed (O3). With the listing read, partial.
    std::string status = "partial";
    SECTION("the infoarea itself") {
        mock.EnqueueGet(Http(500, ""));
        status = "failed";
    }
    SECTION("the objects in it") {
        mock.EnqueueGet(Http(200, R"(<atom:feed xmlns:atom="http://www.w3.org/2005/Atom"
            xmlns:bwModel="http://www.sap.com/bw/modeling"><atom:entry>
            <atom:content type="application/xml"><bwModel:object objectName="ZADSO_SALES"
              objectType="ADSO" objectVersion="A" objectStatus="ACT"/></atom:content>
            <atom:id>/sap/bw/modeling/adso/zadso_sales/a</atom:id>
            <atom:title>Sales</atom:title></atom:entry></atom:feed>)"));
    }

    auto result = CatalogSync(mock, *store, options, "infoarea:0AREA");
    REQUIRE(result.IsOk());
    CHECK(result.Value().status == status);
    CHECK(result.Value().incomplete_scopes == std::vector<std::string>{"infoarea:0AREA"});
    CHECK_FALSE(result.Value().warnings.empty());
    CHECK(IsStored(*store, query));
    CHECK(IsStored(*store, adso));
    CHECK(store->GetEntity(adso.id).Value()->package_or_infoarea == "ZBWPACKAGE");
    CHECK(store->GetFields(adso.id).Value().size() == 1);
}

TEST_CASE("CatalogSync: a failing sub-package does not hide its parent's objects",
          "[adt][catalog][sync][partial]") {
    const auto kept = StoredEntity(CatalogDomain::Abap, "PROG/P", "ZKEPT", "ZSUB");
    const auto gone = StoredEntity(CatalogDomain::Abap, "PROG/P", "ZGONE", "ZA");
    CatalogFeed seed;
    seed.entities = {kept, gone};
    auto store = StoreWith(seed);

    MockAdtSession mock;
    auto options = Scope({"ZA"});
    std::string status = "partial";
    mock.EnqueuePost(Http(200, Tree({{"DEVC/K", "ZSUB", ""}, {"PROG/P", "ZNEW", "/p/znew"}})));
    SECTION("nodestructure fails for it") { mock.EnqueuePost(Http(500, "")); }
    SECTION("it lies below max_depth") {
        options.max_depth = 1;
        status = "ok";  // what the user asked for
    }

    auto result = CatalogSync(mock, *store, options, "package:ZA");
    REQUIRE(result.IsOk());
    CHECK(result.Value().status == status);
    CHECK(result.Value().added == 1);
    CHECK(IsStored(*store, kept));
    CHECK_FALSE(IsStored(*store, gone));  // ZA itself was listed completely
}

TEST_CASE("CatalogSync: a resumed run refreshes what the interrupted one did not reach",
          "[adt][catalog][sync][resume]") {
    const auto stale = StoredEntity(CatalogDomain::Abap, "PROG/P", "ZPROG", "ZB");
    CatalogFeed seed;
    seed.entities = {stale};
    auto store = StoreWith(seed);
    const auto options = Scope({"ZA", "ZB"});
    {
        MockAdtSession mock;
        mock.EnqueuePost(Http(200, Tree({})));
        mock.EnqueuePost(Result<HttpResponse, Error>::Err(MakeConnectionError()));
        REQUIRE(CatalogSync(mock, *store, options, "").IsErr());
    }
    MockAdtSession mock;
    mock.EnqueuePost(Http(200, Tree({{"PROG/P", "ZPROG", "/p/zprog"}})));
    CatalogSyncPipelineOptions pipeline;
    pipeline.resume = true;
    auto result = CatalogSync(mock, *store, options, "", pipeline);
    REQUIRE(result.IsOk());
    CHECK(result.Value().changed == 0);  // read again, and the same
    CHECK(store->GetEntity(stale.id).Value()->extracted_at != stale.extracted_at);
}

TEST_CASE("CatalogSync: raw source that could not be read again is kept",
          "[adt][catalog][sync][partial]") {
    auto program = StoredEntity(CatalogDomain::Abap, "PROG/P", "ZPROG", "ZA");
    program.raw_json = "REPORT zprog.";
    CatalogFeed seed;
    seed.entities = {program};
    auto store = StoreWith(seed);

    MockAdtSession mock;
    mock.EnqueuePost(Http(200, Tree({{"PROG/P", "ZPROG", "/p/zprog"}})));
    mock.EnqueueGet(Http(500, ""));
    auto options = Scope({"ZA"});
    options.include_raw_source = true;
    auto result = CatalogSync(mock, *store, options, "package:ZA");
    REQUIRE(result.IsOk());
    CHECK(result.Value().warnings.size() == 1);
    CHECK(store->GetEntity(program.id).Value()->raw_json == "REPORT zprog.");
}

// ===========================================================================
// Only what was listed completely is removed, only what was read is replaced
// ===========================================================================

namespace {

// Answers by path instead of by order: the first route whose text is part of
// the request wins. GET of anything else is 404, as for a missing object. A
// data preview is answered from `tables`, once there are some.
class SapStub : public TableSession {
public:
    void Route(const std::string& text, int status, const std::string& body = "") {
        routes_.insert(routes_.begin(), {Lower(text), {status, body}});
    }

    Result<HttpResponse, Error> Get(std::string_view path, const HttpHeaders&) override {
        return Answer(path);
    }
    Result<HttpResponse, Error> Post(std::string_view path, std::string_view body,
                                     std::string_view type, const HttpHeaders& headers) override {
        if (!tables.empty() && path.find("/datapreview/") != std::string_view::npos) {
            return TableSession::Post(path, body, type, headers);
        }
        return Answer(path);
    }

    std::vector<std::string> requests;

private:
    static std::string Lower(std::string text) {
        for (auto& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return text;
    }
    Result<HttpResponse, Error> Answer(std::string_view path) {
        requests.emplace_back(path);
        const auto request = Lower(std::string(path));
        for (const auto& [text, answer] : routes_) {
            if (request.find(text) != std::string::npos) return Http(answer.first, answer.second);
        }
        return Http(404, "");
    }

    std::vector<std::pair<std::string, std::pair<int, std::string>>> routes_;
};

struct BwNode {
    std::string type;
    std::string name;
};

// The feed of an infoarea, and of a where-used list.
std::string BwFeed(const std::vector<BwNode>& nodes, bool incomplete = false) {
    std::string xml = R"(<atom:feed xmlns:atom="http://www.w3.org/2005/Atom" )"
                      R"(xmlns:bwModel="http://www.sap.com/bw/modeling")";
    if (incomplete) xml += R"( bwModel:feedIncomplete="true")";
    xml += ">";
    for (const auto& node : nodes) {
        xml += "<atom:entry><atom:content type=\"application/xml\"><bwModel:object objectName=\"" +
               node.name + "\" objectType=\"" + node.type +
               "\" objectVersion=\"A\" objectStatus=\"ACT\"/></atom:content><atom:id>/sap/bw/x/" +
               node.name + "/a</atom:id><atom:title>" + node.name + "</atom:title></atom:entry>";
    }
    return xml + "</atom:feed>";
}

std::string AdsoXml(const std::string& name, const std::string& field) {
    return R"(<adso:dataStore xmlns:adso="http://www.sap.com/bw/modeling/adso.ecore")"
           R"( xmlns:adtcore="http://www.sap.com/adt/core" name=")" + name + R"("><element name=")" +
           field + R"("/><tlogoProperties><adtcore:packageRef adtcore:name="ZBW"/>)"
           R"(</tlogoProperties></adso:dataStore>)";
}

std::string ProviderXml(const std::string& name, const std::string& field) {
    return R"(<InfoProvider:infoProvider xmlns:InfoProvider="http://www.sap.com/bw/modeling/BwInfoProvider.ecore" name=")" +
           name + R"("><element name=")" + field + R"("/></InfoProvider:infoProvider>)";
}

std::string QueryXml(const std::string& name, const std::string& characteristic) {
    return R"(<Qry:queryResource xmlns:Qry="http://www.sap.com/bw/Query.ecore" )"
           R"(xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance"><Qry:mainComponent )"
           R"(xsi:type="Qry:Query" technicalName=")" + name +
           R"("><Qry:rows infoObjectName=")" + characteristic + R"("/></Qry:mainComponent>)"
           R"(</Qry:queryResource>)";
}

constexpr const char* kArea = "infoproviderstructure/area/";

void RouteArea(SapStub& sap, const std::string& area, const std::vector<BwNode>& nodes) {
    sap.Route(kArea + area, 200, BwFeed(nodes));
}
void RouteAdso(SapStub& sap, const std::string& name, const std::string& field) {
    sap.Route("/modeling/adso/" + name + "/", 200, AdsoXml(name, field));
}
void RouteUsers(SapStub& sap, const std::string& provider, const std::vector<BwNode>& users) {
    sap.Route("is/xref?objecttype=adso&objectname=" + provider + "&", 200, BwFeed(users));
}

CatalogBuildOptions Areas(std::vector<std::string> infoareas,
                          std::vector<std::string> packages = {}) {
    auto options = Scope(std::move(packages));
    options.infoareas = std::move(infoareas);
    return options;
}

CatalogSyncRunSummary Sync(IAdtSession& sap, DuckDbCatalogStore& store,
                           const CatalogBuildOptions& options, bool resume = false) {
    CatalogSyncPipelineOptions pipeline;
    pipeline.resume = resume;
    auto result = CatalogSync(sap, store, options, "", pipeline);
    REQUIRE(result.IsOk());
    return result.Value();
}

// Field names of a stored entity, "-" if it is not stored.
std::vector<std::string> Fields(DuckDbCatalogStore& store, CatalogDomain domain,
                                const std::string& type, const std::string& name) {
    const auto id = DeriveEntityId("A4H", domain, type, name);
    if (!store.GetEntity(id).Value().has_value()) return {"-"};
    std::vector<std::string> names;
    for (const auto& field : store.GetFields(id).Value()) names.push_back(field.name);
    return names;
}

std::shared_ptr<DuckDbCatalogStore> EmptyStore() { return StoreWith(CatalogFeed{}); }

using Names = std::vector<std::string>;
const Names kNotStored = {"-"};

} // anonymous namespace

TEST_CASE("CatalogSync: a package sync leaves BW objects of that package alone",
          "[adt][catalog][sync][scope]") {
    SapStub sap;
    RouteArea(sap, "0AREA", {{"ADSO", "ZADSO"}});
    RouteAdso(sap, "ZADSO", "CALMONTH");
    RouteUsers(sap, "ZADSO", {});
    sap.Route("parent_name=ZBW", 200, Tree({}));
    auto store = EmptyStore();
    REQUIRE(Sync(sap, *store, Areas({"0AREA"})).status == "ok");
    REQUIRE(Fields(*store, CatalogDomain::Bw, "ADSO", "ZADSO") == Names{"CALMONTH"});

    SECTION("the package alone") {
        CHECK(Sync(sap, *store, Scope({"ZBW"})).removed == 0);
    }
    SECTION("together with an infoarea that fails") {
        sap.Route(kArea + std::string("0AREA"), 500);
        const auto run = Sync(sap, *store, Areas({"0AREA"}, {"ZBW"}));
        CHECK(run.removed == 0);
        CHECK(run.status == "partial");
    }
    CHECK(Fields(*store, CatalogDomain::Bw, "ADSO", "ZADSO") == Names{"CALMONTH"});
}

TEST_CASE("CatalogSync: BW objects stored under their ABAP package by an older version",
          "[adt][catalog][sync][scope]") {
    auto listed = StoredEntity(CatalogDomain::Bw, "ADSO", "ZADSO", "ZBW");
    auto unlisted = StoredEntity(CatalogDomain::Bw, "ADSO", "ZOTHER", "ZBW");
    CatalogFeed seed;
    seed.entities = {listed, unlisted};
    seed.fields = {StoredField(listed, "CALMONTH")};
    auto store = StoreWith(seed);
    SapStub sap;
    sap.Route("parent_name=ZBW", 200, Tree({}));
    RouteArea(sap, "0AREA", {{"ADSO", "ZADSO"}});
    RouteAdso(sap, "ZADSO", "CALMONTH");
    RouteUsers(sap, "ZADSO", {});

    // Their scope is not known, so nothing proves that they are gone.
    CHECK(Sync(sap, *store, Areas({"0AREA"}, {"ZBW"})).removed == 0);
    CHECK(IsStored(*store, listed));
    CHECK(IsStored(*store, unlisted));
    CHECK(store->GetEntity(listed.id).Value()->package_or_infoarea == "0AREA");

    // Read once, the object is cleaned up like any other.
    RouteArea(sap, "0AREA", {{"ADSO", "ZNEW"}});
    RouteAdso(sap, "ZNEW", "CALMONTH");
    RouteUsers(sap, "ZNEW", {});
    CHECK(Sync(sap, *store, Areas({"0AREA"})).removed == 1);
    CHECK_FALSE(IsStored(*store, listed));
    CHECK(IsStored(*store, unlisted));
}

TEST_CASE("CatalogSync: a deleted infoarea object is removed, a query only if it is gone",
          "[adt][catalog][sync][scope]") {
    SapStub sap;
    RouteArea(sap, "0AREA", {{"ADSO", "ZADSO"}, {"ADSO", "ZGONE"}});
    for (const auto* name : {"ZADSO", "ZGONE"}) {
        RouteAdso(sap, name, "CALMONTH");
        RouteUsers(sap, name, {});
    }
    RouteUsers(sap, "ZGONE", {{"ELEM", "ZQUERY_GONE"}, {"ELEM", "ZQUERY_MOVED"}});
    sap.Route("/query/ZQUERY_GONE/", 200, QueryXml("ZQUERY_GONE", "0CALDAY"));
    sap.Route("/query/ZQUERY_MOVED/", 200, QueryXml("ZQUERY_MOVED", "0CALDAY"));
    auto store = EmptyStore();
    // Two DataStore objects, two queries, and a reference to the InfoObject the
    // queries use (0CALDAY).
    CHECK(Sync(sap, *store, Areas({"0AREA"})).added == 5);

    RouteArea(sap, "0AREA", {{"ADSO", "ZADSO"}});
    sap.Route("/query/ZQUERY_GONE/", 404);
    const auto run = Sync(sap, *store, Areas({"0AREA"}));
    CHECK(run.status == "ok");
    CHECK(run.removed == 2);
    CHECK(Fields(*store, CatalogDomain::Bw, "ADSO", "ZGONE") == kNotStored);
    CHECK(Fields(*store, CatalogDomain::Bw, "ELEM", "ZQUERY_GONE") == kNotStored);
    // It left the where-used lists of this infoarea, but it still exists.
    CHECK(Fields(*store, CatalogDomain::Bw, "ELEM", "ZQUERY_MOVED") == Names{"0CALDAY"});
}

TEST_CASE("CatalogSync: infoareas below --max-depth are kept, and that is no failure",
          "[adt][catalog][sync][scope]") {
    SapStub sap;
    RouteArea(sap, "0AREA", {{"AREA", "0SUB"}});
    RouteArea(sap, "0SUB", {{"AREA", "0DEEP"}});
    RouteArea(sap, "0DEEP", {{"MPRO", "ZDEEP"}});
    sap.Route("/infoprov/ZDEEP/", 200, ProviderXml("ZDEEP", "CALMONTH"));
    sap.Route("objectname=ZDEEP&", 200, BwFeed({}));
    auto store = EmptyStore();
    REQUIRE(Sync(sap, *store, Areas({"0AREA"})).added == 1);

    auto options = Areas({"0AREA"});
    options.max_depth = 1;
    const auto run = Sync(sap, *store, options);
    CHECK(run.removed == 0);
    CHECK(run.status == "ok");
    CHECK(Fields(*store, CatalogDomain::Bw, "MPRO", "ZDEEP") == Names{"CALMONTH"});
}

TEST_CASE("CatalogSync: a reference never replaces an object that was read",
          "[adt][catalog][sync][scope]") {
    SapStub sap;
    RouteArea(sap, "0A", {{"ADSO", "ZADSO"}});
    RouteArea(sap, "0B", {{"MPRO", "ZMULTI"}});
    RouteAdso(sap, "ZADSO", "CALMONTH");
    RouteUsers(sap, "ZADSO", {{"MPRO", "ZMULTI"}});  // ZMULTI lies in 0B
    sap.Route("/infoprov/ZMULTI/", 200, ProviderXml("ZMULTI", "0PLANT"));
    sap.Route("objectname=ZMULTI&", 200, BwFeed({}));
    auto store = EmptyStore();

    SECTION("0A first") { CHECK(Sync(sap, *store, Areas({"0A", "0B"})).status == "ok"); }
    SECTION("0B first") { CHECK(Sync(sap, *store, Areas({"0B", "0A"})).status == "ok"); }
    SECTION("separate runs, 0A last") {
        Sync(sap, *store, Areas({"0B"}));
        Sync(sap, *store, Areas({"0A"}));
        Sync(sap, *store, Areas({"0B"}));
        Sync(sap, *store, Areas({"0A"}));
    }
    SECTION("a resumed run, 0B done") {
        sap.Route(kArea + std::string("0A"), 500);
        Sync(sap, *store, Areas({"0B", "0A"}));
        RouteArea(sap, "0A", {{"ADSO", "ZADSO"}});
        CHECK(Sync(sap, *store, Areas({"0B", "0A"}), true).status == "ok");
    }
    CHECK(Fields(*store, CatalogDomain::Bw, "MPRO", "ZMULTI") == Names{"0PLANT"});
    const auto multi = DeriveEntityId("A4H", CatalogDomain::Bw, "MPRO", "ZMULTI");
    CHECK(store->GetEntity(multi).Value()->package_or_infoarea == "0B");

    // The same in the feed of one build.
    for (const auto& order : {Areas({"0A", "0B"}), Areas({"0B", "0A"})}) {
        auto feed = CatalogBuild(sap, order);
        REQUIRE(feed.IsOk());
        int found = 0;
        for (const auto& entity : feed.Value().entities) {
            if (entity.id.Value() != multi.Value()) continue;
            ++found;
            CHECK(entity.package_or_infoarea == "0B");
        }
        CHECK(found == 1);
    }
}

TEST_CASE("CatalogSync: a query found through its provider is refreshed or kept",
          "[adt][catalog][sync][scope]") {
    SapStub sap;
    RouteArea(sap, "0AREA", {{"ADSO", "ZADSO"}});
    RouteAdso(sap, "ZADSO", "CALMONTH");
    RouteUsers(sap, "ZADSO", {{"ELEM", "ZQUERY"}});
    sap.Route("/query/ZQUERY/", 200, QueryXml("ZQUERY", "0CALDAY"));
    auto store = EmptyStore();
    Sync(sap, *store, Areas({"0AREA"}));
    REQUIRE(Fields(*store, CatalogDomain::Bw, "ELEM", "ZQUERY") == Names{"0CALDAY"});

    SECTION("its read fails") {
        sap.Route("/query/ZQUERY/", 500);
        CHECK(Sync(sap, *store, Areas({"0AREA"})).status == "partial");
        CHECK(Fields(*store, CatalogDomain::Bw, "ELEM", "ZQUERY") == Names{"0CALDAY"});
    }
    SECTION("it changed") {
        sap.Route("/query/ZQUERY/", 200, QueryXml("ZQUERY", "0PLANT"));
        CHECK(Sync(sap, *store, Areas({"0AREA"})).status == "ok");
        CHECK(Fields(*store, CatalogDomain::Bw, "ELEM", "ZQUERY") == Names{"0PLANT"});
    }
}

TEST_CASE("CatalogSync: a where-used list that SAP cut removes nothing",
          "[adt][catalog][sync][scope]") {
    SapStub sap;
    RouteArea(sap, "0AREA", {{"ADSO", "ZADSO"}});
    RouteAdso(sap, "ZADSO", "CALMONTH");
    RouteUsers(sap, "ZADSO", {{"ELEM", "ZQUERY"}});
    sap.Route("/query/ZQUERY/", 200, QueryXml("ZQUERY", "0CALDAY"));
    auto store = EmptyStore();
    Sync(sap, *store, Areas({"0AREA"}));

    sap.Route("is/xref?objecttype=adso&objectname=ZADSO&", 200, BwFeed({}, /*incomplete=*/true));
    sap.Route("/query/ZQUERY/", 404);
    const auto run = Sync(sap, *store, Areas({"0AREA"}));
    CHECK(run.removed == 0);
    CHECK(run.status == "partial");
    CHECK(Fields(*store, CatalogDomain::Bw, "ELEM", "ZQUERY") == Names{"0CALDAY"});
}

namespace {

const char* kTransformation =
    R"(<trfn:transformation xmlns:trfn="http://www.sap.com/bw/modeling/Trfn.ecore"
     xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" name="ZTRFN">
     <source name="ZSRC" type="ADSO" id="1"><segment><element name="MATNR"/></segment></source>
     <target name="ZTGT" type="ADSO" id="2"><segment><element name="MATERIAL"/></segment></target>
     <group id="1"><rule id="1"><source>#///source/MATNR</source>
     <target>#///target/MATERIAL</target><step xsi:type="trfn:StepDirect"/></rule></group>
     </trfn:transformation>)";

void RouteDtps(SapStub& sap) {
    RouteArea(sap, "0AREA", {{"ADSO", "ZSRC"}, {"ADSO", "ZTGT"}, {"TRFN", "ZTRFN"},
                             {"DTPA", "ZDTP_FULL"}, {"DTPA", "ZDTP_DELTA"}});
    RouteAdso(sap, "ZSRC", "MATNR");
    RouteAdso(sap, "ZTGT", "MATERIAL");
    RouteUsers(sap, "ZSRC", {});
    RouteUsers(sap, "ZTGT", {{"TRFN", "ZTRFN"}});
    sap.Route("/trfn/ZTRFN/", 200, kTransformation);
    for (const std::string name : {"ZDTP_FULL", "ZDTP_DELTA"}) {
        sap.Route("/dtpa/" + name + "/", 200,
                  R"(<dtpa:dataTransferProcess xmlns:dtpa="http://www.sap.com/bw/modeling/DataTransferProcess.ecore" name=")" +
                      name + R"("><source><dataStoreObject name="ZSRC"/></source>)"
                             R"(<target><dataStoreObject name="ZTGT"/></target>)"
                             R"(</dtpa:dataTransferProcess>)");
    }
}

Names EdgesFrom(DuckDbCatalogStore& store, CatalogDomain domain, const std::string& type,
                const std::string& name) {
    Names out;
    for (const auto& edge :
         store.GetEdgesFrom(DeriveEntityId("A4H", domain, type, name), 100).Value()) {
        const auto target = store.GetEntity(edge.to_id).Value();
        out.push_back(target.has_value() ? target->technical_name : "?");
    }
    std::sort(out.begin(), out.end());
    return out;
}

} // anonymous namespace

TEST_CASE("CatalogSync: two DTPs on one transformation", "[adt][catalog][sync][scope]") {
    SapStub sap;
    RouteDtps(sap);
    auto store = EmptyStore();
    CHECK(Sync(sap, *store, Areas({"0AREA"})).status == "ok");
    // Source to both DTPs and to the transformation, which maps the fields to the target.
    const Names from_source = {"ZDTP_DELTA", "ZDTP_FULL", "ZTRFN"};
    CHECK(EdgesFrom(*store, CatalogDomain::Bw, "ADSO", "ZSRC") == from_source);
    CHECK(Sync(sap, *store, Areas({"0AREA"})).status == "ok");
    CHECK(EdgesFrom(*store, CatalogDomain::Bw, "ADSO", "ZSRC") == from_source);
    // The node ids of the lineage graph are no objects.
    const auto all = store->ListEntityIds({}).Value();
    CHECK(all.size() == 5);

    SECTION("the transformation cannot be read again") {
        sap.Route("/trfn/ZTRFN/", 500);
        CHECK(Sync(sap, *store, Areas({"0AREA"})).status == "partial");
        CHECK(EdgesFrom(*store, CatalogDomain::Bw, "ADSO", "ZSRC") == from_source);
    }
    SECTION("one DTP is deleted") {
        RouteArea(sap, "0AREA", {{"ADSO", "ZSRC"}, {"ADSO", "ZTGT"}, {"TRFN", "ZTRFN"},
                                 {"DTPA", "ZDTP_FULL"}});
        CHECK(Sync(sap, *store, Areas({"0AREA"})).removed == 1);
        CHECK(EdgesFrom(*store, CatalogDomain::Bw, "ADSO", "ZSRC") ==
              Names{"ZDTP_FULL", "ZTRFN"});
    }
    SECTION("the infoarea of another object is synced") {
        RouteArea(sap, "0OTHER", {{"ADSO", "ZSRC"}});
        CHECK(Sync(sap, *store, Areas({"0OTHER"})).status == "ok");
        CHECK(EdgesFrom(*store, CatalogDomain::Bw, "ADSO", "ZSRC") == from_source);
    }
}

namespace {

// ZLOAD: start -> ZDTP_FULL -> ZHELP, a chain that loads nothing.
void AddChains(SapStub& sap) {
    const auto process = [](const char* chain, const char* type, const char* variant,
                            const char* starts_on, const char* green) {
        return TableSession::Row{{"CHAIN_ID", chain},        {"OBJVERS", "A"},
                                 {"TYPE", type},             {"VARIANTE", variant},
                                 {"LNR", "1"},               {"EVENT_START", starts_on},
                                 {"EVENT_GREEN", green}};
    };
    sap.tables["RSPCCHAIN"] = {process("ZLOAD", "TRIGGER", "ZSTART", "", "E1"),
                               process("ZLOAD", "DTP_LOAD", "ZDTP_FULL", "E1", "E2"),
                               process("ZLOAD", "CHAIN", "ZHELP", "E2", ""),
                               process("ZHELP", "ABAP", "ZREPORT", "", "")};
    sap.tables["RSPCCHAINT"] = {{{"LANGU", "E"}, {"CHAIN_ID", "ZLOAD"}, {"OBJVERS", "A"},
                                 {"TXTLG", "Daily load"}}};
    sap.tables["RSPCCHAINATTR"] = {
        {{"CHAIN_ID", "ZLOAD"}, {"OBJVERS", "A"}, {"TSTPNM", "SOMEONE"}},
        {{"CHAIN_ID", "ZHELP"}, {"OBJVERS", "A"}, {"TSTPNM", "SOMEONE"}}};
    sap.tables["RSPCTRIGGER"] = {{{"VARIANTE", "ZSTART"}, {"OBJVERS", "A"}, {"STARTDTTYP", "I"}}};
    sap.tables["RSPCVARIANT"] = {};
    sap.tables["RSBKDTP"] = {{{"DTP", "ZDTP_FULL"}, {"OBJVERS", "A"}, {"SRC", "ZSRC"},
                              {"SRCTLOGO", "ADSO"}, {"TGT", "ZTGT"}, {"TGTTLOGO", "ADSO"}}};
}

bool HasChain(DuckDbCatalogStore& store, const std::string& name) {
    return Fields(store, CatalogDomain::Bw, "RSPC", name) != kNotStored;
}

}  // namespace

TEST_CASE("CatalogSync: process chains are objects of the catalog",
          "[adt][catalog][sync][chain]") {
    SapStub sap;
    RouteDtps(sap);
    AddChains(sap);
    auto store = EmptyStore();
    const auto first = Sync(sap, *store, Areas({"0AREA"}));
    INFO(nlohmann::json(first.warnings).dump(2));
    CHECK(first.status == "ok");
    CHECK(first.added == 7);  // 5 objects of the flow, 2 chains
    const auto id = DeriveEntityId("A4H", CatalogDomain::Bw, "RSPC", "ZLOAD");
    const auto chain = store->GetEntity(id).Value();
    REQUIRE(chain.has_value());
    CHECK(chain->display_name == "Daily load");
    CHECK(chain->package_or_infoarea == "0AREA");
    CHECK(chain->changed_by == "SOMEONE");
    CHECK(EdgesFrom(*store, CatalogDomain::Bw, "RSPC", "ZLOAD") == Names{"ZDTP_FULL", "ZHELP"});
    const auto bw = CatalogBwToJson(store->GetBwRows(id).Value());
    CHECK(bw["chain_settings"]["start_type"] == "immediate");
    REQUIRE(bw["chain_steps"].size() == 3);
    CHECK(bw["chain_steps"][1]["position"] == 2);
    CHECK(bw["chain_steps"][1]["load_target"] == "ZTGT");
    CHECK(bw["chain_steps"][2]["after_success"][0]["variant"] == "ZDTP_FULL");

    const auto again = Sync(sap, *store, Areas({"0AREA"}));
    CHECK(again.added + again.changed + again.removed == 0);

    SECTION("a deleted chain is removed") {
        sap.tables["RSPCCHAIN"].clear();
        sap.tables["RSPCCHAINATTR"].clear();
        CHECK(Sync(sap, *store, Areas({"0AREA"})).removed == 2);
        CHECK_FALSE(HasChain(*store, "ZLOAD"));
    }
    SECTION("one that no longer loads this infoarea still exists") {
        sap.tables["RSPCCHAIN"].erase(sap.tables["RSPCCHAIN"].begin() + 1);
        const auto run = Sync(sap, *store, Areas({"0AREA"}));
        CHECK(run.removed == 0);
        CHECK(run.changed == 1);
        REQUIRE(HasChain(*store, "ZLOAD"));
        // ... and is not said to load it any more.
        CHECK(EdgesFrom(*store, CatalogDomain::Bw, "RSPC", "ZLOAD") == Names{"ZHELP"});
        CHECK(CatalogBwToJson(store->GetBwRows(id).Value())["chain_steps"].size() == 2);
        CHECK(Sync(sap, *store, Areas({"0AREA"})).changed == 0);
    }
    SECTION("a system that stops serving the tables does not lose its chains") {
        sap.refused = {{"RSPCCHAIN", 404}};
        CHECK(Sync(sap, *store, Areas({"0AREA"})).removed == 0);
        CHECK(HasChain(*store, "ZLOAD"));
    }
    SECTION("chains that must not be read stay, and the run says so") {
        sap.refused = {{"RSPCCHAIN", 403}, {"RSPCCHAINATTR", 403}};
        const auto run = Sync(sap, *store, Areas({"0AREA"}));
        CHECK(run.status == "partial");
        CHECK(run.incomplete_scopes.empty());  // nothing a --resume could add
        CHECK(run.removed == 0);
        CHECK(HasChain(*store, "ZLOAD"));
    }
    SECTION("a failure is one to resume") {
        sap.refused = {{"RSPCCHAINT", 500}};
        const auto run = Sync(sap, *store, Areas({"0AREA"}));
        CHECK(run.status == "partial");
        CHECK(run.incomplete_scopes == Names{"infoarea:0AREA"});
        CHECK(HasChain(*store, "ZLOAD"));
    }
    SECTION("chains are removed only after they were read for every infoarea") {
        RouteArea(sap, "0OTHER", {{"DTPA", "ZDTP_DELTA"}});
        REQUIRE(Sync(sap, *store, Areas({"0AREA", "0OTHER"})).status == "ok");
        sap.tables["RSPCCHAIN"].erase(sap.tables["RSPCCHAIN"].begin() + 3);  // ZHELP
        sap.tables["RSPCCHAINATTR"].pop_back();
        sap.refused = {{"RSPCCHAINT", 500}};
        CHECK(Sync(sap, *store, Areas({"0AREA", "0OTHER"})).removed == 0);
        CHECK(HasChain(*store, "ZHELP"));
        sap.refused.clear();
        CHECK(Sync(sap, *store, Areas({"0AREA", "0OTHER"})).status == "ok");
        CHECK(HasChain(*store, "ZLOAD"));
    }
    SECTION("the infoarea of a chain that loads two stays the first") {
        RouteArea(sap, "0OTHER", {{"DTPA", "ZDTP_FULL"}});
        Sync(sap, *store, Areas({"0OTHER"}));
        CHECK(store->GetEntity(id).Value()->package_or_infoarea == "0AREA");
    }
}

TEST_CASE("CatalogSync: routine source that was asked for and not read makes a run partial",
          "[adt][catalog][sync][scope]") {
    SapStub sap;
    RouteDtps(sap);
    std::string with_start = kTransformation;
    with_start.replace(with_start.find("name=\"ZTRFN\""), 12,
                       "name=\"ZTRFN\" startRoutine=\"START\" classNameM=\"ZCL_GONE\"");
    sap.Route("/trfn/ZTRFN/", 200, with_start);
    auto store = EmptyStore();
    CHECK(Sync(sap, *store, Areas({"0AREA"})).status == "ok");  // not asked for
    auto options = Areas({"0AREA"});
    options.with_routine_source = true;
    const auto run = Sync(sap, *store, options);
    CHECK(run.status == "partial");
    CHECK(run.incomplete_scopes.empty());
    CHECK(std::any_of(run.warnings.begin(), run.warnings.end(), [](const std::string& w) {
        return w.find("the source of 1 transformation routines") != std::string::npos &&
               w.find("ZTRFN") != std::string::npos;
    }));
    sap.Route("/oo/classes/zcl_gone/source/main", 200,
              "CLASS x IMPLEMENTATION.\nMETHOD start.\n  x = 1.\nENDMETHOD.\nENDCLASS.\n");
    CHECK(Sync(sap, *store, options).status == "ok");
}

TEST_CASE("CatalogSync: a table that fails does not cost a transformation its details",
          "[adt][catalog][sync][scope]") {
    SapStub sap;
    RouteDtps(sap);
    sap.Route("/trfn/ZTRFN/", 404);
    const TableSession::Row key = {{"TRANID", "ZTRFN"}, {"OBJVERS", "A"}, {"RULEID", "1"},
                                   {"STEPID", "1"}, {"STEPTYPE", "ROUTINE"},
                                   {"RULETYPE", "ROUTINE"}};
    const auto with = [&](TableSession::Row more) {
        more.insert(key.begin(), key.end());
        return std::vector<TableSession::Row>{more};
    };
    sap.tables["RSTRAN"] = with({{"SOURCETYPE", "ADSO"}, {"SOURCENAME", "ZSRC"},
                                 {"TARGETTYPE", "ADSO"}, {"TARGETNAME", "ZTGT"}});
    sap.tables["RSTRANRULE"] = with({});
    sap.tables["RSTRANRULESTEP"] = with({});
    sap.tables["RSTRANFIELD"] = {with({{"STEPID", "0"}, {"PARAMTYPE", "0"}, {"FIELDNM", "S1"}})[0],
                                 with({{"STEPID", "0"}, {"PARAMTYPE", "1"}, {"FIELDNM", "T1"}})[0]};
    sap.tables["RSTRANSTEPSCRIPT"] = with({{"CODEID", "C1"}, {"SCRIPT", "METHOD m BY DATABASE PROCEDURE."}});
    for (const char* table : {"RSTRANT", "RSTRANRULET", "RSTRANSTEPCNST", "RSTRANSTEPROUT",
                              "RSTRANSTEPMASTER", "RSTRANGROUPT", "RSAABAP", "RSPCCHAIN"}) {
        sap.tables[table] = {};
    }
    auto store = EmptyStore();
    auto options = Areas({"0AREA"});
    options.with_routine_source = true;
    const auto first = Sync(sap, *store, options);
    INFO(nlohmann::json(first.warnings).dump(2));
    REQUIRE(first.status == "ok");
    const auto id = DeriveEntityId("A4H", CatalogDomain::Bw, "TRFN", "ZTRFN");
    const auto stored = [&] { return CatalogBwToJson(store->GetBwRows(id).Value()); };
    const auto before = stored();
    REQUIRE(before["trfn_rules"].size() == 1);
    REQUIRE(before["trfn_routines"][0]["language"] == "sqlscript");

    SECTION("failed: nothing of it is written") {
        sap.refused = {{"RSTRANFIELD", 500}};
        const auto run = Sync(sap, *store, options);
        CHECK(run.status == "partial");
        CHECK(run.incomplete_scopes == Names{"infoarea:0AREA"});
        CHECK(stored() == before);
    }
    SECTION("refused code: what was read of it stays") {
        sap.refused = {{"RSTRANSTEPSCRIPT", 403}};
        const auto run = Sync(sap, *store, options);
        CHECK(run.status == "partial");
        CHECK(run.incomplete_scopes.empty());
        CHECK(stored()["trfn_routines"][0]["abap_source"] ==
              before["trfn_routines"][0]["abap_source"]);
    }
    SECTION("a refused table of the core: nothing is lost, and a --resume could not add it") {
        // The where-used list still names the ends of the flow.
        sap.Route("objecttype=trfn&objectname=ZTRFN&", 200, BwFeed({}));
        const auto edges = [&] {
            Names out;
            for (const char* name : {"ZSRC", "ZTRFN", "ZDTP_FULL"}) {
                const std::string type = name[1] == 'S' ? "ADSO" : name[1] == 'T' ? "TRFN" : "DTPA";
                for (const auto& edge : store->GetEdgesFrom(DeriveEntityId(
                         "A4H", CatalogDomain::Bw, type, name), 100).Value()) {
                    out.push_back(edge.from_id.Value() + edge.to_id.Value() + edge.kind +
                                  edge.field_mapping_json);
                }
            }
            std::sort(out.begin(), out.end());
            return out;
        };
        const auto edges_before = edges();
        for (const char* table : {"RSTRAN", "RSTRANFIELD"}) {
            INFO(table);
            sap.refused = {{table, 403}};
            const auto run = Sync(sap, *store, options);
            CHECK(run.status == "partial");
            CHECK(run.incomplete_scopes.empty());
            CHECK(stored() == before);
            CHECK(edges() == edges_before);
            CHECK(std::count_if(run.warnings.begin(), run.warnings.end(),
                                [](const std::string& w) {
                                    return w.find("1 TRFN objects") != std::string::npos;
                                }) == 1);
        }
        auto fresh = EmptyStore();
        CHECK(Sync(sap, *fresh, options).incomplete_scopes.empty());
        const auto rows = CatalogBwToJson(fresh->GetBwRows(id).Value());
        CHECK(rows.dump().find("403") != std::string::npos);  // the reason, for the reader
    }
    SECTION("a refused DTP keeps what is stored") {
        sap.Route("objecttype=dtpa&objectname=ZDTP_FULL&", 200, BwFeed({}));
        sap.Route("/dtpa/ZDTP_FULL/", 404);
        sap.tables["RSBKDTP"] = {{{"DTP", "ZDTP_FULL"}, {"OBJVERS", "A"}, {"SRC", "ZSRC"},
                                  {"SRCTLOGO", "ADSO"}, {"TGT", "ZTGT"}, {"TGTTLOGO", "ADSO"}}};
        sap.tables["RSBKDTPT"] = {{{"DTP", "ZDTP_FULL"}, {"OBJVERS", "A"}, {"LANGU", "E"},
                                   {"TXTLG", "Full load"}}};
        REQUIRE(Sync(sap, *store, options).status == "ok");
        const auto dtp = DeriveEntityId("A4H", CatalogDomain::Bw, "DTPA", "ZDTP_FULL");
        const auto name = [&] { return store->GetEntity(dtp).Value()->display_name; };
        const auto rows = [&] { return CatalogBwToJson(store->GetBwRows(dtp).Value()); };
        const auto dtp_before = rows();
        REQUIRE(name() == "Full load");
        for (const char* table : {"RSBKDTP", "RSBKDTPT"}) {
            INFO(table);
            sap.refused = {{table, 403}};
            const auto run = Sync(sap, *store, options);
            CHECK(run.status == "partial");
            CHECK(run.incomplete_scopes.empty());
            CHECK(name() == "Full load");
            CHECK(rows()["dtp_settings"]["source_name"] == "ZSRC");
            if (std::string(table) == "RSBKDTP") CHECK(rows() == dtp_before);
        }
        sap.refused.clear();
        REQUIRE(Sync(sap, *store, options).status == "ok");
        sap.refused = {{"RSBKDTPT", 500}};
        const auto run = Sync(sap, *store, options);
        CHECK(run.incomplete_scopes == Names{"infoarea:0AREA"});
        CHECK(name() == "Full load");
        CHECK(rows() == dtp_before);
    }
    SECTION("code that does not exist is no gap of the run") {
        sap.tables["RSTRANSTEPSCRIPT"].clear();
        sap.tables["RSTRAN"][0]["GLBCODE2"] = "C_NONE";
        const auto run = Sync(sap, *store, options);
        CHECK(run.status == "ok");
        CHECK(std::any_of(run.warnings.begin(), run.warnings.end(), [](const std::string& w) {
            return w.find("C_NONE") != std::string::npos;
        }));
    }
    SECTION("refused detail: the run says so, asked for source or not") {
        sap.refused = {{"RSTRANRULET", 403}};
        options.with_routine_source = false;
        CHECK(Sync(sap, *store, options).status == "partial");
    }
}

// --- Packages --------------------------------------------------------------

TEST_CASE("CatalogSync: an object deleted from a sub-package is removed",
          "[adt][catalog][sync][scope]") {
    SapStub sap;
    sap.Route("parent_name=ZA&", 200, Tree({{"DEVC/K", "ZSUB", ""}, {"PROG/P", "ZTOP", "/p/a"}}));
    sap.Route("parent_name=ZSUB", 200,
              Tree({{"PROG/P", "ZKEPT", "/p/b"}, {"PROG/P", "ZGONE", "/p/c"}}));
    auto store = EmptyStore();
    CHECK(Sync(sap, *store, Scope({"ZA"})).added == 3);

    sap.Route("parent_name=ZSUB", 200, Tree({{"PROG/P", "ZKEPT", "/p/b"}}));
    const auto run = Sync(sap, *store, Scope({"ZA"}));
    CHECK(run.added == 0);
    CHECK(run.changed == 0);
    CHECK(run.removed == 1);
    CHECK(Fields(*store, CatalogDomain::Abap, "PROG/P", "ZGONE") == kNotStored);
    CHECK(Fields(*store, CatalogDomain::Abap, "PROG/P", "ZKEPT").empty());
}

TEST_CASE("CatalogSync: what the user left out is protected, and the run is complete",
          "[adt][catalog][sync][scope]") {
    SapStub sap;
    sap.Route("parent_name=ZA&", 200, Tree({{"DEVC/K", "ZSUB", ""}, {"PROG/P", "ZTOP", "/p/a"},
                                            {"CLAS/OC", "ZCL", "/c/a"}}));
    sap.Route("parent_name=ZSUB", 200, Tree({{"PROG/P", "ZKEPT", "/p/b"}}));
    auto store = EmptyStore();
    REQUIRE(Sync(sap, *store, Scope({"ZA"})).added == 3);

    auto options = Scope({"ZA"});
    SECTION("by --max-depth") { options.max_depth = 1; }
    SECTION("by a type filter") { options.type_filter = "CLAS"; }
    const auto run = Sync(sap, *store, options);
    CHECK(run.status == "ok");
    CHECK(run.incomplete_scopes.empty());
    CHECK(run.removed == 0);
    CHECK(Fields(*store, CatalogDomain::Abap, "PROG/P", "ZKEPT").empty());
    CHECK(Fields(*store, CatalogDomain::Abap, "PROG/P", "ZTOP").empty());
}

namespace {

// Table ZTAB: one own field, an include, an append, a data element with domain.
void RouteTable(SapStub& sap) {
    sap.Route("parent_name=ZA&", 200, Tree({{"TABL/DT", "ZTAB", "/sap/bc/adt/ddic/tables/ztab"}}));
    sap.Route("/ddic/tables/ZTAB", 200,
              R"(<blue:blueSource xmlns:blue="http://www.sap.com/wbobj/blue" name="ZTAB"/>)");
    sap.Route("/ddic/tables/ZTAB/source/main", 200,
              "define table ztab { key id : abap.char(10) not null; state : zstate;\n"
              "  include zinc; }");
    sap.Route("/structures/ZINC/source/main", 200, "define structure zinc { inc : abap.char(1); }");
    sap.Route("/structures/ZAPP/source/main", 200, "extend type ztab with zapp { app : abap.char(1); }");
    const std::string info = R"(<abapsource:elementInfo xmlns:abapsource="http://www.sap.com/adt/abapsource" )"
                             R"(xmlns:adtcore="http://www.sap.com/adt/core" adtcore:name="X">)";
    for (const auto* name : {"ZINC", "ZAPP"}) {
        sap.Route(std::string("/structures/") + name + "/enhancement/elements", 200,
                  info + "</abapsource:elementInfo>");
    }
    sap.Route("/structures/ZTAB/enhancement/elements", 200,
              info + R"(<abapsource:elementInfo adtcore:name="ZAPP"/></abapsource:elementInfo>)");
    sap.Route("/dataelements/zstate", 200,
              R"(<blue:wbobj xmlns:blue="http://www.sap.com/wbobj/dictionary/dtel" )"
              R"(xmlns:adtcore="http://www.sap.com/adt/core" adtcore:description="State" )"
              R"(xmlns:dtel="http://www.sap.com/adt/dictionary/dataelements"><dtel:dataElement>)"
              R"(<dtel:typeKind>domain</dtel:typeKind><dtel:typeName>ZSTATE_D</dtel:typeName>)"
              R"(<dtel:dataType>CHAR</dtel:dataType><dtel:dataTypeLength>1</dtel:dataTypeLength>)"
              R"(</dtel:dataElement></blue:wbobj>)");
    sap.Route("/domains/ZSTATE_D", 200,
              R"(<doma:domain xmlns:doma="http://www.sap.com/dictionary/domain"><doma:content>)"
              R"(<doma:valueInformation><doma:fixValues><doma:fixValue><doma:low>O</doma:low>)"
              R"(</doma:fixValue></doma:fixValues></doma:valueInformation></doma:content></doma:domain>)");
}

// "name length description values" of every field of ZTAB.
Names TableFields(DuckDbCatalogStore& store) {
    Names out;
    for (const auto& f :
         store.GetFields(DeriveEntityId("A4H", CatalogDomain::Ddic, "TABL/DT", "ZTAB")).Value()) {
        out.push_back(f.name + " " + std::to_string(f.length.value_or(0)) + " " +
                      f.description.value_or("") + " " + f.fixed_values_json.value_or(""));
    }
    return out;
}

} // anonymous namespace

TEST_CASE("CatalogSync: details of a table that were not looked up are kept",
          "[adt][catalog][sync][scope]") {
    SapStub sap;
    RouteTable(sap);
    auto store = EmptyStore();
    auto options = Scope({"ZA"});
    options.resolve_ddic_types = true;
    REQUIRE(Sync(sap, *store, options).status == "ok");
    const auto all = TableFields(*store);
    REQUIRE(all == Names{"app 1  ", "id 10  ", "inc 1  ", R"(state 1 State [{"low":"O"}])"});

    SECTION("without --resolve-ddic-types") {
        options.resolve_ddic_types = false;
        CHECK(Sync(sap, *store, options).status == "ok");
        CHECK(TableFields(*store) == all);
    }
    SECTION("a lookup fails: the run is partial") {
        SECTION("append list") { sap.Route("/structures/ZTAB/enhancement/elements", 500); }
        SECTION("append") { sap.Route("/structures/ZAPP/source/main", 500); }
        SECTION("include") { sap.Route("/structures/ZINC/source/main", 500); }
        SECTION("data element") { sap.Route("/dataelements/zstate", 500); }
        SECTION("domain") { sap.Route("/domains/ZSTATE_D", 500); }
        CHECK(Sync(sap, *store, options).status == "partial");
        CHECK(TableFields(*store) == all);
    }
    SECTION("the release does not serve it: the run is complete") {
        SECTION("append list") { sap.Route("/enhancement/elements", 404); }
        SECTION("domain") { sap.Route("/domains/ZSTATE_D", 404); }
        CHECK(Sync(sap, *store, options).status == "ok");
        CHECK(TableFields(*store) == all);
    }
    SECTION("a field that was looked up and is gone is removed") {
        sap.Route("/structures/ZINC/source/main", 200,
                  "define structure zinc { inc2 : abap.char(1); }");
        CHECK(Sync(sap, *store, options).status == "ok");
        CHECK(TableFields(*store) ==
              Names{"app 1  ", "id 10  ", "inc2 1  ", R"(state 1 State [{"low":"O"}])"});
    }
}

TEST_CASE("CatalogSync: a dropped column leaves the catalog without --resolve-ddic-types, too",
          "[adt][catalog][sync][scope]") {
    SapStub sap;
    RouteTable(sap);
    auto store = EmptyStore();
    Sync(sap, *store, Scope({"ZA"}));
    REQUIRE(TableFields(*store) == Names{"id 0  ", "state 0  "});

    // ZTAB can have appends nobody looked at, but none was ever stored.
    sap.Route("/ddic/tables/ZTAB/source/main", 200,
              "define table ztab { key id : abap.char(10) not null; include zinc; }");
    CHECK(Sync(sap, *store, Scope({"ZA"})).status == "ok");
    CHECK(TableFields(*store) == Names{"id 0  "});
}

TEST_CASE("CatalogSync: a relationship that is gone leaves the catalog",
          "[adt][catalog][sync][scope]") {
    SapStub sap;
    const auto table = [&](const std::string& source) {
        sap.Route("/ddic/tables/ZTAB", 200,
                  R"(<blue:blueSource xmlns:blue="http://www.sap.com/wbobj/blue" name="ZTAB"/>)");
        sap.Route("/ddic/tables/ZTAB/source/main", 200, source);
    };
    const std::string head = "@AbapCatalog.enhancement.category : #NOT_EXTENSIBLE\n";
    sap.Route("parent_name=ZA&", 200, Tree({{"TABL/DT", "ZTAB", "/t"}, {"PROG/P", "ZP", "/p"}}));
    table(head + "define table ztab { a : s_a with foreign key scarr; b : s_b with foreign key t000; }");
    auto store = EmptyStore();
    Sync(sap, *store, Scope({"ZA"}));
    REQUIRE(EdgesFrom(*store, CatalogDomain::Ddic, "TABL/DT", "ZTAB") == Names{"SCARR", "T000"});

    SECTION("one foreign key") {
        table(head + "define table ztab { a : s_a with foreign key scarr; b : s_b; }");
        Sync(sap, *store, Scope({"ZA"}));
        CHECK(EdgesFrom(*store, CatalogDomain::Ddic, "TABL/DT", "ZTAB") == Names{"SCARR"});
    }
    SECTION("the table itself") {
        sap.Route("parent_name=ZA&", 200, Tree({{"PROG/P", "ZP", "/p"}}));
        CHECK(Sync(sap, *store, Scope({"ZA"})).removed == 1);
        CHECK(EdgesFrom(*store, CatalogDomain::Ddic, "TABL/DT", "ZTAB").empty());
    }
    SECTION("not if the table cannot be read") {
        sap.Route("/ddic/tables/ZTAB", 500);
        Sync(sap, *store, Scope({"ZA"}));
        CHECK(EdgesFrom(*store, CatalogDomain::Ddic, "TABL/DT", "ZTAB") == Names{"SCARR", "T000"});
    }
}

// --- Resume ----------------------------------------------------------------

TEST_CASE("CatalogSync: --resume without an open scope is a new sync",
          "[adt][catalog][sync][resume]") {
    SapStub sap;
    sap.Route("parent_name=ZA&", 200, Tree({{"PROG/P", "ZP", "/p"}, {"PROG/P", "ZGONE", "/q"}}));
    auto store = EmptyStore();
    Sync(sap, *store, Scope({"ZA"}));

    sap.Route("parent_name=ZA&", 200, Tree({{"PROG/P", "ZP", "/p"}}));
    sap.requests.clear();
    const auto run = Sync(sap, *store, Scope({"ZA"}), /*resume=*/true);
    CHECK_FALSE(sap.requests.empty());
    CHECK(run.changed == 0);
    CHECK(run.removed == 1);
}

TEST_CASE("CatalogSync: --resume refuses to mix read options", "[adt][catalog][sync][resume]") {
    SapStub sap;
    sap.Route("parent_name=ZA&", 200, Tree({{"PROG/P", "ZP", "/p"}}));
    sap.Route("parent_name=ZB&", 500);
    auto store = EmptyStore();
    REQUIRE(Sync(sap, *store, Scope({"ZA", "ZB"})).status == "partial");

    auto options = Scope({"ZA", "ZB"});
    std::string flag;
    SECTION("depth") { options.max_depth = 1; flag = "--max-depth"; }
    SECTION("types") { options.resolve_ddic_types = true; flag = "--resolve-ddic-types"; }
    SECTION("source") { options.include_raw_source = true; flag = "--include-raw-source"; }
    CatalogSyncPipelineOptions pipeline;
    pipeline.resume = true;
    auto result = CatalogSync(sap, *store, options, "", pipeline);
    REQUIRE(result.IsErr());
    CHECK(result.Error().message.find(flag) != std::string::npos);
    CHECK(Sync(sap, *store, Scope({"ZA", "ZB"}), true).status == "partial");

    // An older version did not store the options: what is open can be resumed.
    REQUIRE(store->ResetSyncCheckpoint("A4H", {"ZA", "ZB"}, {}).IsOk());
    REQUIRE(store->RecordSyncCheckpointItem("package", "ZA", 1, 0).IsOk());
    sap.requests.clear();
    Sync(sap, *store, options, true);
    for (const auto& request : sap.requests) CHECK(request.find("ZA") == std::string::npos);
}

// ===========================================================================
// An object with the same content is not written again
// ===========================================================================

namespace {

// A catalog file that can be looked into between two syncs.
class CatalogFile {
public:
    // A name of its own: ctest runs the test cases side by side.
    CatalogFile()
        : path_((std::filesystem::temp_directory_path() /
                 ("erpl_adt_test_unchanged_" +
                  std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) +
                  ".duckdb"))
                    .string()) {}
    ~CatalogFile() {
        std::error_code ignored;
        std::filesystem::remove(path_, ignored);
    }

    CatalogSyncRunSummary Run(SapStub& sap, const CatalogBuildOptions& options) {
        auto store = DuckDbCatalogStore::Open(path_).Value();
        return Sync(sap, *store, options);
    }

    // One text per row, the columns separated by '|'.
    Names Query(const std::string& sql) {
        duckdb::DuckDB db(path_);
        duckdb::Connection con(db);
        const auto result = con.Query(sql);
        INFO(result->GetError());
        REQUIRE_FALSE(result->HasError());
        Names rows;
        const auto cells = result->Collection().GetRows();
        for (duckdb::idx_t r = 0; r < result->RowCount(); ++r) {
            std::string row;
            for (duckdb::idx_t c = 0; c < result->ColumnCount(); ++c) {
                row += (c > 0 ? "|" : "") + cells.GetValue(c, r).ToString();
            }
            rows.push_back(std::move(row));
        }
        return rows;
    }

    // Where each row is: a row that was written again is somewhere else.
    Names Positions() {
        Names out;
        for (const auto* sql :
             {"SELECT 'entity', rowid, id FROM entities ORDER BY id",
              "SELECT 'field', rowid, id FROM fields ORDER BY id",
              "SELECT 'edge', rowid, id FROM edges ORDER BY id",
              "SELECT 'bw', rowid, entity_id, name FROM bw_provider_fields ORDER BY entity_id"}) {
            const auto rows = Query(sql);
            out.insert(out.end(), rows.begin(), rows.end());
        }
        return out;
    }

private:
    std::string path_;
};

// A table with a foreign key in package ZA, a DataStore object with a query in
// infoarea 0AREA.
void RouteBoth(SapStub& sap) {
    sap.Route("parent_name=ZA&", 200, Tree({{"TABL/DT", "ZTAB", "/t"}}));
    sap.Route("/ddic/tables/ZTAB", 200,
              R"(<blue:blueSource xmlns:blue="http://www.sap.com/wbobj/blue" name="ZTAB"/>)");
    sap.Route("/ddic/tables/ZTAB/source/main", 200,
              "define table ztab { a : s_a with foreign key scarr; }");
    RouteArea(sap, "0AREA", {{"ADSO", "ZADSO"}});
    RouteAdso(sap, "ZADSO", "CALMONTH");
    RouteUsers(sap, "ZADSO", {{"ELEM", "ZQUERY"}});
    sap.Route("/query/ZQUERY/", 200, QueryXml("ZQUERY", "0CALDAY"));
}

int Stored(const CatalogSyncRunSummary& run) { return run.added + run.changed; }

const std::string kOldTime = "2020-01-01 00:00:00";

} // anonymous namespace

TEST_CASE("CatalogSync: the same content a second time is not written again",
          "[adt][catalog][sync][unchanged]") {
    SapStub sap;
    RouteBoth(sap);
    CatalogFile file;
    const auto options = Areas({"0AREA"}, {"ZA"});
    REQUIRE(file.Run(sap, options).added > 2);

    // A curated annotation and the time of the last read are no content.
    file.Query("UPDATE entities SET biz_definition = 'curated', extracted_at = '" + kOldTime +
               "'");
    const auto before = file.Positions();
    REQUIRE_FALSE(before.empty());
    const auto run = file.Run(sap, options);
    CHECK(run.status == "ok");
    CHECK(run.added == 0);
    CHECK(run.changed == 0);
    CHECK(run.removed == 0);
    // The three objects read and the two they only refer to.
    CHECK(run.unchanged == 5);
    CHECK(file.Query("SELECT added, changed, unchanged FROM sync_runs ORDER BY started_at DESC, "
                     "id DESC LIMIT 1") == Names{"0|0|5"});
    CHECK(file.Positions() == before);
    // Everything that was read again says so.
    CHECK(file.Query("SELECT count(*) FROM entities WHERE technical_name IN ('ZTAB', 'ZADSO', "
                     "'ZQUERY') AND extracted_at > '" + kOldTime + "'") == Names{"3"});
    CHECK(file.Query("SELECT DISTINCT biz_definition FROM entities") == Names{"curated"});
}

TEST_CASE("CatalogSync: only the object that changed is written",
          "[adt][catalog][sync][unchanged]") {
    SapStub sap;
    RouteBoth(sap);
    CatalogFile file;
    const auto options = Areas({"0AREA"}, {"ZA"});
    file.Run(sap, options);
    // A row that is written again is written from the feed, which has no author:
    // a mark on the stored row survives only where nothing is written. (rowid
    // does not tell: DuckDB renumbers rows when others are deleted.)
    file.Query("UPDATE entities SET created_by = 'untouched'");
    const std::string marked =
        "SELECT technical_name FROM entities WHERE created_by = 'untouched' AND "
        "technical_name IN ('ZTAB', 'ZADSO', 'ZQUERY') ORDER BY 1";

    SECTION("a field") {
        sap.Route("/ddic/tables/ZTAB/source/main", 200,
                  "define table ztab { b : s_a with foreign key scarr; }");
    }
    SECTION("a relationship only") {
        sap.Route("/ddic/tables/ZTAB/source/main", 200,
                  "define table ztab { a : s_a with foreign key t000; }");
    }
    const auto run = file.Run(sap, options);
    CHECK(run.changed == 1);
    CHECK(run.unchanged >= 3);  // the two others read, and what they refer to
    CHECK(file.Query(marked) == Names{"ZADSO", "ZQUERY"});
}

TEST_CASE("CatalogSync: rows without a hash are written once",
          "[adt][catalog][sync][unchanged]") {
    SapStub sap;
    RouteBoth(sap);
    CatalogFile file;
    const auto options = Areas({"0AREA"}, {"ZA"});
    file.Run(sap, options);
    // As a file of schema version 3 has them.
    file.Query("UPDATE entities SET content_hash = NULL");
    const auto first = file.Run(sap, options);
    CHECK(first.changed == 3);
    CHECK(first.unchanged == 2);  // what is only referred to has no hash to compare
    CHECK(Stored(file.Run(sap, options)) == 0);
}

TEST_CASE("CatalogSync: a definition that cannot be read is no change",
          "[adt][catalog][sync][unchanged]") {
    SapStub sap;
    RouteBoth(sap);
    CatalogFile file;
    const auto options = Areas({"0AREA"}, {"ZA"});
    file.Run(sap, options);
    const auto before = file.Positions();

    sap.Route("/modeling/adso/ZADSO/", 500);
    const auto run = file.Run(sap, options);
    CHECK(Stored(run) == 0);
    CHECK(run.unchanged == 4);  // the table, the query and the referred ones; not the ADSO
    CHECK(file.Positions() == before);
    // And the next read finds what it left.
    RouteAdso(sap, "ZADSO", "CALMONTH");
    CHECK(Stored(file.Run(sap, options)) == 0);
    CHECK(file.Positions() == before);
}

TEST_CASE("CatalogSync: a sync right after a build finds nothing to write",
          "[adt][catalog][sync][unchanged]") {
    SapStub sap;
    RouteBoth(sap);
    const auto options = Areas({"0AREA"}, {"ZA"});
    auto feed = CatalogBuild(sap, options);
    REQUIRE(feed.IsOk());
    auto store = StoreWith(feed.Value());
    CHECK(Stored(Sync(sap, *store, options)) == 0);
}

TEST_CASE("CatalogSync: an object listed in two scopes does not change by being listed twice",
          "[adt][catalog][sync][unchanged]") {
    SapStub sap;
    RouteArea(sap, "0A", {{"ADSO", "ZADSO"}});
    RouteArea(sap, "0B", {{"ADSO", "ZADSO"}});
    RouteAdso(sap, "ZADSO", "CALMONTH");
    RouteUsers(sap, "ZADSO", {});
    auto store = EmptyStore();
    const auto first = Sync(sap, *store, Areas({"0A", "0B"}));
    CHECK(first.added == 1);
    CHECK(first.changed == 0);
    const auto second = Sync(sap, *store, Areas({"0A", "0B"}));
    CHECK(second.added == 0);
    CHECK(second.changed == 0);
    CHECK(second.unchanged == 1);
}

// A signal asks the run to stop: what was committed stays, the item in progress
// is not written, and the run is on record (O5).
TEST_CASE("CatalogSync: a stopped run is recorded as interrupted", "[adt][catalog][sync]") {
    auto store = StoreWith(CatalogFeed{});
    MockAdtSession mock;
    mock.EnqueuePost(Http(200, Tree({{"PROG/P", "ZONE", "/p/zone"}})));
    int checks = 0;
    CatalogSyncPipelineOptions pipeline;
    bool stop = false;
    pipeline.interrupted = [&] {
        static_cast<void>(++checks);
        return stop;
    };
    SECTION("before anything was committed") { stop = true; }
    SECTION("after the first item") {
        pipeline.on_progress = [&](const CatalogSyncProgress&) { stop = true; };
    }

    auto result = CatalogSync(mock, *store, Scope({"ZA", "ZB"}), "package:ZA,package:ZB",
                              pipeline);
    CHECK(result.IsErr());
    CHECK(mock.PostCallCount() <= 1);  // nothing is read after the stop
    const auto runs = store->RecentSyncRuns(1).Value();
    REQUIRE(runs.size() == 1);
    CHECK(runs[0].status == "interrupted");
}

// Every read timed out: a cron job must not report success (O3).
TEST_CASE("CatalogSync: a run in which every scope failed is failed", "[adt][catalog][sync]") {
    auto store = StoreWith(CatalogFeed{});
    MockAdtSession mock;  // everything that is not enqueued fails
    mock.EnqueuePost(Http(500, ""));
    mock.EnqueuePost(Http(500, ""));

    auto result = CatalogSync(mock, *store, Scope({"ZA", "ZB"}), "package:ZA,package:ZB");
    REQUIRE(result.IsOk());
    CHECK(result.Value().status == "failed");
    CHECK(store->RecentSyncRuns(1).Value()[0].status == "failed");
}

TEST_CASE("CatalogSync: curation of an object that vanished is kept and comes back",
          "[adt][catalog][sync][curation]") {
    std::shared_ptr<DuckDbCatalogStore> store(DuckDbCatalogStore::Open(":memory:").Value());
    const auto listing = [](const std::string& name) {
        return Result<HttpResponse, Error>::Ok(
            {200, {}, "<asx:abap xmlns:asx=\"http://www.sap.com/abapxml\"><asx:values><DATA>"
                      "<TREE_CONTENT><SEU_ADT_REPOSITORY_OBJ_NODE><OBJECT_TYPE>CLAS/OC</OBJECT_TYPE>"
                      "<OBJECT_NAME>" + name + "</OBJECT_NAME><OBJECT_URI>/sap/bc/adt/oo/classes/x"
                      "</OBJECT_URI><EXPANDABLE></EXPANDABLE><DESCRIPTION>A class</DESCRIPTION>"
                      "</SEU_ADT_REPOSITORY_OBJ_NODE></TREE_CONTENT></DATA></asx:values></asx:abap>"});
    };
    CatalogBuildOptions options;
    options.system_sid = "A4H";
    options.packages = {"ZTEST"};
    const auto sync = [&](const std::string& name) {
        MockAdtSession mock;
        mock.EnqueuePost(listing(name));
        auto result = CatalogSync(mock, *store, options, "package:ZTEST");
        REQUIRE(result.IsOk());
        return result.Value();
    };
    const auto id = DeriveEntityId("A4H", CatalogDomain::Abap, "CLAS/OC", "ZCL_CURATED");

    sync("ZCL_CURATED");
    REQUIRE(store->ApplyOverlay(id, {"Mine", std::nullopt, std::nullopt, std::nullopt}, "steward")
                .IsOk());

    const auto away = sync("ZCL_OTHER");
    CHECK(away.removed == 1);
    CHECK(std::any_of(away.warnings.begin(), away.warnings.end(), [](const std::string& w) {
        return w.find("ZCL_CURATED") != std::string::npos;
    }));
    CHECK_FALSE(store->GetEntity(id).Value().has_value());

    sync("ZCL_CURATED");
    auto back = store->GetEntity(id);
    REQUIRE(back.Value().has_value());
    CHECK(back.Value()->biz_definition == std::optional<std::string>("Mine"));
    CHECK(back.Value()->biz_curated_by == std::optional<std::string>("steward"));
}

TEST_CASE("catalog sync session passes a request time limit on", "[catalog][sync]") {
    erpl_adt::testing::MockAdtSession mock;
    const auto session = erpl_adt::MakeInterruptibleSession(mock, [] { return false; });
    session->SetReadTimeout(std::chrono::seconds(120));
    session->SetReadTimeout(std::nullopt);
    REQUIRE(mock.ReadTimeouts().size() == 2);
    CHECK(mock.ReadTimeouts()[0] == std::chrono::seconds(120));
    CHECK_FALSE(mock.ReadTimeouts()[1].has_value());
}

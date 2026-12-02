#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/catalog_ids.hpp>
#include <erpl_adt/adt/catalog_sync.hpp>
#include <erpl_adt/storage/duckdb_catalog_store.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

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

TEST_CASE("DiffFeedAgainstStore: classifies added/changed/removed", "[adt][catalog][sync]") {
    CatalogFeed feed;
    feed.entities = {MakeEntity("EXISTING"), MakeEntity("BRANDNEW")};

    auto existing_id = DeriveEntityId("A4H", CatalogDomain::Ddic, "TABL", "EXISTING");
    auto removed_id = DeriveEntityId("A4H", CatalogDomain::Ddic, "TABL", "GONE");
    std::vector<std::string> existing_ids = {existing_id.Value(), removed_id.Value()};

    auto diff = DiffFeedAgainstStore(feed, existing_ids);

    REQUIRE(diff.added.size() == 1);
    CHECK(diff.added[0].technical_name == "BRANDNEW");

    REQUIRE(diff.changed.size() == 1);
    CHECK(diff.changed[0].technical_name == "EXISTING");

    REQUIRE(diff.removed.size() == 1);
    CHECK(diff.removed[0].Value() == removed_id.Value());
}

TEST_CASE("DiffFeedAgainstStore: an empty store means everything is added",
          "[adt][catalog][sync]") {
    CatalogFeed feed;
    feed.entities = {MakeEntity("A"), MakeEntity("B")};

    auto diff = DiffFeedAgainstStore(feed, {});
    CHECK(diff.added.size() == 2);
    CHECK(diff.changed.empty());
    CHECK(diff.removed.empty());
}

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
    SECTION("the infoarea itself") { mock.EnqueueGet(Http(500, "")); }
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
    CHECK(result.Value().status == "partial");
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
    mock.EnqueuePost(Http(200, Tree({{"DEVC/K", "ZSUB", ""}, {"PROG/P", "ZNEW", "/p/znew"}})));
    SECTION("nodestructure fails for it") { mock.EnqueuePost(Http(500, "")); }
    SECTION("it lies below max_depth") { options.max_depth = 1; }

    auto result = CatalogSync(mock, *store, options, "package:ZA");
    REQUIRE(result.IsOk());
    CHECK(result.Value().status == "partial");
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
    CHECK(result.Value().changed == 1);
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

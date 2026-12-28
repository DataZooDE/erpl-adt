// What the BW modules send, and what they say about a refused request (#133).
// Bodies marked "captured" come from S/4HANA 2025 (SAP_BASIS 816).

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <erpl_adt/adt/bw_dataflow.hpp>
#include <erpl_adt/adt/bw_hints.hpp>
#include <erpl_adt/adt/bw_jobs.hpp>
#include <erpl_adt/adt/bw_lineage.hpp>
#include <erpl_adt/adt/bw_object.hpp>
#include <erpl_adt/adt/bw_query.hpp>
#include <erpl_adt/adt/bw_rsds.hpp>
#include <erpl_adt/adt/bw_search.hpp>
#include <erpl_adt/adt/bw_transport.hpp>
#include <erpl_adt/adt/bw_transport_collect.hpp>
#include <erpl_adt/adt/bw_valuehelp.hpp>
#include <erpl_adt/adt/bw_xref.hpp>
#include <erpl_adt/mcp/mcp_tool_handlers.hpp>
#include <erpl_adt/mcp/tool_registry.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <functional>
#include <string>
#include <vector>

using namespace erpl_adt;
using namespace erpl_adt::testing;

namespace {

Result<HttpResponse, Error> Http(int status, const std::string& body = "") {
    return Result<HttpResponse, Error>::Ok({status, {}, body});
}

std::string Exception(const std::string& type, const std::string& text,
                      const std::string& properties) {
    return "<?xml version=\"1.0\" encoding=\"utf-8\"?><exc:exception "
           "xmlns:exc=\"http://www.sap.com/abapxml/types/communicationframework\">"
           "<namespace id=\"com.sap.adt\"/><type id=\"" + type + "\"/><message lang=\"EN\">" + text +
           "</message><properties>" + properties + "</properties></exc:exception>";
}

std::string Key(const std::string& name, const std::string& value) {
    return "<entry key=\"T100KEY-" + name + "\">" + value + "</entry>";
}

// Captured: GET /sap/bw/modeling/adso/zzz_none/a
const std::string kObjectMissing = Exception(
    "ExceptionResourceNotFound",
    "Version 'A' of DataStore object 'ZZZ_NONE' does not exist or cannot be loaded",
    Key("ID", "RSO_RES_ADSO") + Key("NO", "003") + Key("V1", "ZZZ_NONE") + Key("V2", "A"));

// Captured: GET /sap/bw/modeling/trfn/06o1.../m. The search lists this
// transformation; the release has no /trfn route. SAP cuts V2 at 50 characters.
const std::string kRouteMissing = Exception(
    "ExceptionResourceNotFound",
    "Resource  /sap/bw/modeling/trfn/06o1qa40764hk1b78yvrnkauxi5f does not exist.",
    Key("ID", "SADT_RESOURCE") + Key("NO", "002") +
        Key("V2", "/sap/bw/modeling/trfn/06o1qa40764hk1b78yvrnkauxi5f"));

// Captured: GET /sap/bw/modeling/dmod/zzz_none/a. Translated by SAP, so the
// text says nothing a program could use.
const std::string kNoResource = "No suitable resource found";

// Captured, shortened: what ICF answers for a node that is not there (404) or
// not active (403).
const std::string kIcfPage =
    "<html><head><title>Service cannot be reached</title><style>body { x }</style></head>"
    "<body><div>Service cannot be reached</div><p>The termination occurred in system A4H"
    "</p></body></html>";

// Captured: the two ways BW refuses a media type. Both name the one it serves.
const std::string kOutdated = Exception(
    "ExceptionResourceNotAcceptable",
    "Your BW client is outdated. Back end supports vnd.sap-bw-modeling.iobj-v2_3_0 but client "
    "requested vnd.sap-bw-modeling.iobj-v2_1_0.",
    Key("ID", "RSO_RES_FRMW") + Key("NO", "013") + Key("V1", "vnd.sap-bw-modeling.iobj-v2_3_0") +
        Key("V2", "vnd.sap-bw-modeling.iobj-v2_1_0"));
const std::string kMismatch = Exception(
    "BWResourceException",
    "Requested content type application/vnd.sap.bw.modeling.rsds-v1_0_0+xml does not match "
    "back-end content type application/vnd.sap.bw.modeling.hcpr-v1_13_0+xml",
    Key("ID", "RSO_RES_FRMW") + Key("NO", "009") +
        Key("V1", "application/vnd.sap.bw.modeling.hcpr-v1_13_0+xml") +
        Key("V2", "application/vnd.sap.bw.modeling.rsds-v1_0_0+xml"));

struct Reader {
    std::string type;
    std::function<Result<void, Error>(IAdtSession&, const std::string&)> read;
};

template <typename T>
Result<void, Error> Outcome(const Result<T, Error>& result) {
    return result.IsOk() ? Result<void, Error>::Ok() : Result<void, Error>::Err(result.Error());
}

const std::vector<Reader>& Readers() {
    static const std::vector<Reader> readers = {
        {"adso", [](IAdtSession& s, const std::string& n) {
             BwReadOptions o;
             o.object_type = "ADSO";
             o.object_name = n;
             return Outcome(BwReadObject(s, o));
         }},
        {"adso", [](IAdtSession& s, const std::string& n) { return Outcome(BwReadAdsoDetail(s, n)); }},
        {"trfn", [](IAdtSession& s, const std::string& n) { return Outcome(BwReadTransformation(s, n)); }},
        {"dtpa", [](IAdtSession& s, const std::string& n) { return Outcome(BwReadDtpDetail(s, n)); }},
        {"infoprov", [](IAdtSession& s, const std::string& n) {
             return Outcome(BwReadInfoProviderDetail(s, n, "a"));
         }},
        {"query", [](IAdtSession& s, const std::string& n) {
             return Outcome(BwReadQueryComponent(s, "QUERY", n, "a", ""));
         }},
        {"dmod", [](IAdtSession& s, const std::string& n) { return Outcome(BwReadDataFlow(s, n, "a", "")); }},
        {"rsds", [](IAdtSession& s, const std::string& n) { return Outcome(BwReadRsdsDetail(s, n, "LS1")); }},
    };
    return readers;
}

// An Atom feed with `count` objects, as search and xref answer.
std::string Feed(int count, bool incomplete) {
    std::string xml = "<atom:feed xmlns:atom=\"http://www.w3.org/2005/Atom\" "
                      "xmlns:bwModel=\"http://www.sap.com/bw/modeling\"";
    if (incomplete) xml += " bwModel:feedIncomplete=\"true\"";
    xml += ">";
    for (int i = 0; i < count; ++i) {
        xml += "<atom:entry><atom:content><bwModel:object objectName=\"Z" + std::to_string(i) +
               "\" objectType=\"IOBJ\"/></atom:content></atom:entry>";
    }
    return xml + "</atom:feed>";
}

BwCreateOptions CreateIobj() {
    BwCreateOptions options;
    options.object_type = "IOBJ";
    options.object_name = "ZNEW";
    options.content = "<iobj/>";
    return options;
}

}  // namespace

// ---------------------------------------------------------------------------
// F10: names in a path
// ---------------------------------------------------------------------------

TEST_CASE("BW readers: a namespaced name is one path segment", "[adt][bw][requests]") {
    for (const auto& reader : Readers()) {
        INFO(reader.type);
        MockAdtSession mock;
        mock.EnqueueGet(Http(404));
        (void)reader.read(mock, "/BIC/AZFOO");
        REQUIRE(mock.GetCallCount() == 1);
        if (reader.type == "rsds") continue;  // encoded before, keeps the case
        CHECK(mock.GetCalls()[0].path == "/sap/bw/modeling/" + reader.type + "/%2Fbic%2Fazfoo/a");
    }
}

TEST_CASE("BW writes: a namespaced name is one path segment", "[adt][bw][requests]") {
    const std::string object = "/sap/bw/modeling/adso/%2Fbic%2Fazfoo";
    MockAdtSession mock;

    (void)BwLockObject(mock, "ADSO", "/BIC/AZFOO");
    (void)BwUnlockObject(mock, "ADSO", "/BIC/AZFOO");
    CHECK(mock.PostCalls().at(0).path == object + "?action=lock");
    CHECK(mock.PostCalls().at(1).path == object + "?action=unlock");

    BwSaveOptions save;
    save.object_type = "ADSO";
    save.object_name = "/BIC/AZFOO";
    save.content = "<x/>";
    save.lock_handle = "H&1";
    save.transport = "K 1";
    save.timestamp = "2026 #1";
    (void)BwSaveObject(mock, save);
    CHECK(mock.PutCalls().at(0).path ==
          object + "/m?lockHandle=H%261&corrNr=K%201&timestamp=2026%20%231");

    (void)BwDeleteObject(mock, "ADSO", "/BIC/AZFOO", "H&1", "K 1");
    CHECK(mock.DeleteCalls().at(0).path == object + "?lockHandle=H%261&corrNr=K%201");
}

TEST_CASE("BwReadObject: a version is added to an encoded URI without one",
          "[adt][bw][requests]") {
    BwReadOptions options;
    options.object_type = "ADSO";
    options.object_name = "/BIC/AZFOO";
    options.version = "m";
    options.uri = "/sap/bw/modeling/adso/%2FBIC%2FAZFOO";
    MockAdtSession mock;
    mock.EnqueueGet(Http(404));
    (void)BwReadObject(mock, options);
    CHECK(mock.GetCalls().at(0).path == "/sap/bw/modeling/adso/%2FBIC%2FAZFOO/m");
}

// ---------------------------------------------------------------------------
// F12: other values in a URL
// ---------------------------------------------------------------------------

TEST_CASE("BW value help, jobs and transport: values are encoded", "[adt][bw][requests]") {
    MockAdtSession mock;
    BwValueHelpOptions help;
    help.domain = "a b&c";
    (void)BwGetValueHelp(mock, help);
    (void)BwGetJobStatus(mock, "g/1?x");
    (void)BwGetJobStep(mock, "g1", "s/1");
    CHECK(mock.GetCalls().at(0).path == "/sap/bw/modeling/is/values/a%20b%26c");
    CHECK(mock.GetCalls().at(1).path == "/sap/bw/modeling/jobs/g%2F1%3Fx/status");
    CHECK(mock.GetCalls().at(2).path == "/sap/bw/modeling/jobs/g1/steps/s%2F1");

    BwTransportWriteOptions write;
    write.object_type = "ADSO";
    write.object_name = "ZX";
    write.transport = "K&1";
    write.package_name = "/BIC/P&1";
    (void)BwTransportWrite(mock, write);
    BwTransportCollectOptions collect;
    collect.object_type = "ADSO";
    collect.object_name = "ZX";
    collect.transport = "K&1";
    (void)BwTransportCollect(mock, collect);
    CHECK(mock.PostCalls().at(0).path ==
          "/sap/bw/modeling/cto?corrnum=K%261&package=%2FBIC%2FP%261");
    CHECK(mock.PostCalls().at(1).path.find("&corrnum=K%261") != std::string::npos);
}

// ---------------------------------------------------------------------------
// F4: what a 404 proves
// ---------------------------------------------------------------------------

TEST_CASE("BW readers: 'not found' only if the application says so", "[adt][bw][requests]") {
    for (const auto& reader : Readers()) {
        INFO(reader.type);
        MockAdtSession mock;
        mock.EnqueueGet(Http(404, kObjectMissing));
        for (int i = 0; i < 2; ++i) mock.EnqueuePost(Http(404, ""));  // no data preview
        auto result = reader.read(mock, "ZZZ_NONE");
        REQUIRE(result.IsErr());
        CHECK(result.Error().not_found == NotFoundKind::ObjectMissing);
        CHECK(result.Error().message.find("not found") != std::string::npos);
        CHECK(result.Error().message.find("ZZZ_NONE") != std::string::npos);
        CHECK(result.Error().sap_error.has_value());
        CHECK_FALSE(result.Error().hint.has_value());
        CHECK(result.Error().ExitCode() == 2);
    }
}

TEST_CASE("BW readers: a route this release does not serve is named", "[adt][bw][requests]") {
    for (const auto& reader : Readers()) {
        INFO(reader.type);
        MockAdtSession mock;
        mock.EnqueueGet(Http(404, kRouteMissing));
        for (int i = 0; i < 2; ++i) mock.EnqueuePost(Http(404, ""));  // no data preview
        auto result = reader.read(mock, "06O1");
        REQUIRE(result.IsErr());
        CHECK(result.Error().not_found == NotFoundKind::RouteMissing);
        CHECK(result.Error().message.find("not found") == std::string::npos);
        CHECK(result.Error().message.find("does not offer") != std::string::npos);
        REQUIRE(result.Error().hint.has_value());
        CHECK(result.Error().hint->find("bw discover") != std::string::npos);
    }
}

TEST_CASE("BW readers: an inactive BW service is not a missing object", "[adt][bw][requests]") {
    const auto body = GENERATE(std::string(), kIcfPage);
    for (const auto& reader : Readers()) {
        INFO(reader.type);
        MockAdtSession mock;
        mock.EnqueueGet(Http(404, body));
        for (int i = 0; i < 2; ++i) mock.EnqueuePost(Http(404, ""));  // no data preview
        auto result = reader.read(mock, "ZZZ_NONE");
        REQUIRE(result.IsErr());
        CHECK(result.Error().not_found == NotFoundKind::Unknown);
        CHECK(result.Error().message.find("not found") == std::string::npos);
        REQUIRE(result.Error().hint.has_value());
        CHECK(result.Error().hint->find("SICF") != std::string::npos);
    }
}

TEST_CASE("BW readers: a plain text 404 comes from a running BW service",
          "[adt][bw][requests]") {
    for (const auto& reader : Readers()) {
        INFO(reader.type);
        MockAdtSession mock;
        mock.EnqueueGet(Http(404, kNoResource));
        for (int i = 0; i < 2; ++i) mock.EnqueuePost(Http(404, ""));  // no data preview
        auto result = reader.read(mock, "ZZZ_NONE");
        REQUIRE(result.IsErr());
        CHECK(result.Error().message.find("not found") == std::string::npos);
        CHECK(result.Error().sap_error == kNoResource);
        REQUIRE(result.Error().hint.has_value());
        CHECK(result.Error().hint->find("SICF") == std::string::npos);
        CHECK(result.Error().hint->find("bw discover") != std::string::npos);
    }
}

TEST_CASE("AddBwHint: the plain text 404 of the BW service is a missing route everywhere",
          "[adt][bw][requests][bw_hints]") {
    // Captured: GET /sap/bw/modeling/repo/is/chginfo
    auto error = Error::FromHttpStatus("BwGetChangeability", "/sap/bw/modeling/repo/is/chginfo",
                                       404, kNoResource);
    AddBwHint(error);
    CHECK(error.not_found == NotFoundKind::RouteMissing);
    CHECK(error.message ==
          "This system does not offer the BW resource /sap/bw/modeling/repo/is/chginfo");
    CHECK(error.hint->find("SICF") == std::string::npos);
}

TEST_CASE("AddBwHint: the text of an ICF error page does not hide the SICF hint",
          "[adt][bw][requests][bw_hints]") {
    const int status = GENERATE(403, 404);
    auto error = Error::FromHttpStatus("BwDiscover", "/sap/bw/modeling/discovery", status, kIcfPage);
    REQUIRE(error.sap_error.has_value());
    AddBwHint(error);
    REQUIRE(error.hint.has_value());
    CHECK(error.hint->find("SICF") != std::string::npos);
}

// ---------------------------------------------------------------------------
// F27: media types
// ---------------------------------------------------------------------------

TEST_CASE("BW readers: retry once with the media type the backend names",
          "[adt][bw][requests]") {
    const bool outdated = GENERATE(true, false);
    for (const auto& reader : Readers()) {
        INFO(reader.type);
        MockAdtSession mock;
        mock.EnqueueGet(Http(outdated ? 406 : 415, outdated ? kOutdated : kMismatch));
        mock.EnqueueGet(Http(200, "<root name=\"X\"/>"));
        // The dummy body is no definition of any type; only the requests matter.
        const auto result = reader.read(mock, "X");
        CHECK((result.IsOk() || (result.Error().http_status != 406 &&
                                 result.Error().http_status != 415)));
        REQUIRE(mock.GetCallCount() == 2);
        CHECK(mock.GetCalls()[1].path == mock.GetCalls()[0].path);
        CHECK(mock.GetCalls()[1].headers.at("Accept") ==
              (outdated ? "application/vnd.sap-bw-modeling.iobj-v2_3_0+xml"
                        : "application/vnd.sap.bw.modeling.hcpr-v1_13_0+xml"));
    }
}

TEST_CASE("BW readers: a media type that stays refused ends the read", "[adt][bw][requests]") {
    MockAdtSession mock;
    mock.EnqueueGet(Http(406, kOutdated));
    mock.EnqueueGet(Http(406, kOutdated));
    auto result = Outcome(BwReadAdsoDetail(mock, "X"));
    REQUIRE(result.IsErr());
    CHECK(mock.GetCallCount() == 2);
    REQUIRE(result.Error().hint.has_value());
    CHECK(result.Error().hint->find("adso-v1_2_0") != std::string::npos);
    CHECK(result.Error().hint->find("iobj-v2_3_0") != std::string::npos);
}

TEST_CASE("BW writes: a refused media type is named and not retried", "[adt][bw][requests]") {
    MockAdtSession mock;
    mock.EnqueuePost(Http(406, kOutdated));
    auto result = BwLockObject(mock, "IOBJ", "0CALDAY");
    REQUIRE(result.IsErr());
    CHECK(mock.PostCallCount() == 1);
    REQUIRE(result.Error().hint.has_value());
    CHECK(result.Error().hint->find("iobj-v2_3_0") != std::string::npos);
}

// ---------------------------------------------------------------------------
// F26: create
// ---------------------------------------------------------------------------

TEST_CASE("BwCreateObject: the refused PUT is what the user sees", "[adt][bw][requests]") {
    MockAdtSession mock;
    mock.EnqueuePost(Http(404, "<e><message>Resource IOBJ ZNEW does not exist.</message></e>"));
    mock.EnqueuePut(Http(403, "<e><message>No authorization for InfoObject</message></e>"));
    auto result = BwCreateObject(mock, CreateIobj());
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status == 403);
    CHECK(result.Error().sap_error == "No authorization for InfoObject");
    REQUIRE(result.Error().hint.has_value());
    CHECK(result.Error().hint->find("Resource IOBJ ZNEW does not exist.") != std::string::npos);
}

TEST_CASE("BwCreateObject: a PUT without its own reason leaves the POST answer",
          "[adt][bw][requests]") {
    MockAdtSession mock;
    mock.EnqueuePost(Http(404, "<e><message>POST reason</message></e>"));
    mock.EnqueuePut(Http(GENERATE(404, 405), "<e><message>PUT reason</message></e>"));
    auto result = BwCreateObject(mock, CreateIobj());
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status == 404);
    CHECK(result.Error().sap_error == "POST reason");
}

TEST_CASE("BwCreateObject: the copy source is not searched further after a real error",
          "[adt][bw][requests]") {
    auto options = CreateIobj();
    options.content = std::nullopt;
    options.copy_from_name = "0CALDAY";
    MockAdtSession mock;
    mock.EnqueueGet(Http(403, "<e><message>No authorization</message></e>"));
    auto result = BwCreateObject(mock, options);
    REQUIRE(result.IsErr());
    CHECK(mock.GetCallCount() == 1);
    CHECK(result.Error().http_status == 403);
    CHECK(mock.PostCallCount() == 0);
}

// ---------------------------------------------------------------------------
// F56
// ---------------------------------------------------------------------------

TEST_CASE("BwReadObject: the version comes from the URI that was read",
          "[adt][bw][requests]") {
    BwReadOptions options;
    options.uri = GENERATE(std::string("/sap/bw/modeling/adso/znew/m"),
                           std::string("/sap/bw/modeling/adso/znew/M?x=1"));
    MockAdtSession mock;
    mock.EnqueueGet(Http(200, "<adso name=\"ZNEW\"/>"));
    auto result = BwReadObject(mock, options);
    REQUIRE(result.IsOk());
    CHECK(result.Value().version == "m");
}

TEST_CASE("BwReadObject: an object named like a version, and a URI without one",
          "[adt][bw][requests]") {
    BwReadOptions options;
    options.uri = "/sap/bw/modeling/adso/m";
    MockAdtSession mock;
    mock.EnqueueGet(Http(200, "<adso name=\"M\"/>"));
    auto result = BwReadObject(mock, options);
    REQUIRE(result.IsOk());
    CHECK(result.Value().version == "a");
}

TEST_CASE("BwReadObject: a DataSource without source system is not requested",
          "[adt][bw][requests]") {
    BwReadOptions options;
    options.object_type = "RSDS";
    options.object_name = "ZDS";
    MockAdtSession mock;
    auto result = BwReadObject(mock, options);
    REQUIRE(result.IsErr());
    CHECK(mock.GetCallCount() == 0);
    CHECK(result.Error().category == ErrorCategory::Validation);
    CHECK(result.Error().message.find("source system") != std::string::npos);
}

TEST_CASE("BwLockObject: 409 and 423 keep the reason SAP gives", "[adt][bw][requests]") {
    MockAdtSession mock;
    mock.EnqueuePost(Http(GENERATE(409, 423), "<e><message>Request K1 is released</message></e>"));
    auto result = BwLockObject(mock, "ADSO", "ZX");
    REQUIRE(result.IsErr());
    CHECK(result.Error().category == ErrorCategory::LockConflict);
    CHECK(result.Error().sap_error == "Request K1 is released");
    CHECK(result.Error().message.find("another user") == std::string::npos);
}

TEST_CASE("BwGetValueHelp: an unreadable answer is not an empty list", "[adt][bw][requests]") {
    BwValueHelpOptions help;
    help.domain = "infoareas";
    MockAdtSession mock;
    mock.EnqueueGet(Http(200, "<html><body>Logon"));
    CHECK(BwGetValueHelp(mock, help).IsErr());
}

TEST_CASE("BwTransportCheck: a missing Writing-Enabled header is not 'no'",
          "[adt][bw][requests]") {
    MockAdtSession mock;
    mock.EnqueueGet(Http(200, "<t/>"));
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {{"Writing-Enabled", "false"}}, "<t/>"}));
    CHECK_FALSE(BwTransportCheck(mock).Value().writing_enabled_known);
    CHECK(BwTransportCheck(mock).Value().writing_enabled_known);
}

// ---------------------------------------------------------------------------
// F42, F46: transport write
// ---------------------------------------------------------------------------

TEST_CASE("BwTransportWrite: reads messages like the check does", "[adt][bw][requests]") {
    BwTransportWriteOptions options;
    options.object_type = "ADSO";
    options.object_name = "ZX";
    options.transport = "K1";
    MockAdtSession mock;

    SECTION("text and attribute") {
        mock.EnqueuePost(Http(200, "<t><messages><m>one</m><m text=\"two\"/></messages></t>"));
        auto result = BwTransportWrite(mock, options);
        REQUIRE(result.IsOk());
        CHECK(result.Value().success);
        CHECK(result.Value().messages == std::vector<std::string>{"one", "two"});
    }
    SECTION("no body") {
        mock.EnqueuePost(Http(204));
        auto result = BwTransportWrite(mock, options);
        REQUIRE(result.IsOk());
        CHECK(result.Value().success);
    }
    SECTION("unreadable body: not a success") {
        mock.EnqueuePost(Http(200, "<html><body>Logon"));
        auto result = BwTransportWrite(mock, options);
        REQUIRE(result.IsErr());
        CHECK(result.Error().category == ErrorCategory::TransportError);
    }
    // docs/bw-protocol-spec.md 22.3; not measured, the trial has no /cto route.
    SECTION("result status E: not a success") {
        mock.EnqueuePost(Http(200, "<t><result recording=\"false\" status=\"E\"/></t>"));
        auto result = BwTransportWrite(mock, options);
        REQUIRE(result.IsOk());
        CHECK_FALSE(result.Value().success);
    }
}

// ---------------------------------------------------------------------------
// F22, F39: limits
// ---------------------------------------------------------------------------

TEST_CASE("BwGetXrefs: the limit holds even if the backend ignores it", "[adt][bw][requests]") {
    BwXrefOptions options;
    options.object_type = "IOBJ";
    options.object_name = "0TCTUSERNM";
    options.max_results = 2;
    MockAdtSession mock;
    mock.EnqueueGet(Http(200, Feed(3, false)));
    auto result = BwGetXrefs(mock, options);
    REQUIRE(result.IsOk());
    CHECK(result.Value().size() == 2);
    CHECK(mock.GetCalls().at(0).path.find("&maxSize=2") != std::string::npos);
}

// Measured: with objectVersion the backend stops at maxSize and does not say so.
TEST_CASE("BwSearchObjectsDetailed: a full list with a version filter is incomplete",
          "[adt][bw][requests]") {
    BwSearchOptions options;
    options.query = "0*";
    options.max_results = 2;
    MockAdtSession mock;
    for (int i = 0; i < 3; ++i) mock.EnqueueGet(Http(200, Feed(2, false)));
    CHECK_FALSE(BwSearchObjectsDetailed(mock, options).Value().feed_incomplete);
    options.object_version = "A";
    CHECK(BwSearchObjectsDetailed(mock, options).Value().feed_incomplete);
    options.max_results = 3;
    CHECK_FALSE(BwSearchObjectsDetailed(mock, options).Value().feed_incomplete);
}

TEST_CASE("MCP bw_search and bw_xref say that the list was cut", "[adt][bw][requests][mcp]") {
    const std::string tool = GENERATE(std::string("bw_search"), std::string("bw_xref"));
    const bool incomplete = GENERATE(true, false);
    MockAdtSession mock;
    mock.EnqueueGet(Http(200, Feed(2, incomplete)));
    ToolRegistry registry;
    RegisterAdtTools(registry, mock);
    const auto result = registry.Execute(
        tool, {{"query", "Z*"}, {"object_type", "IOBJ"}, {"object_name", "X"}, {"max_results", 2}});
    REQUIRE_FALSE(result.is_error);
    CHECK(result.structured.size() == 2);
    REQUIRE(result.content.size() == (incomplete ? 2U : 1U));
    if (incomplete) {
        CHECK(result.content[1]["text"].get<std::string>().find("max_results") !=
              std::string::npos);
    }
}

// ---------------------------------------------------------------------------
// F10, F27, F42 through the MCP tools
// ---------------------------------------------------------------------------

TEST_CASE("MCP bw_activate: encoded URI, and the mode in the answer",
          "[adt][bw][requests][mcp]") {
    MockAdtSession mock;
    mock.EnqueuePost(Http(200, "<atom:feed xmlns:atom=\"http://www.w3.org/2005/Atom\"/>"));
    ToolRegistry registry;
    RegisterAdtTools(registry, mock);
    const nlohmann::json objects = {{{"name", "/BIC/AZFOO"}, {"type", "ADSO"}}};

    auto result = registry.Execute("bw_activate", {{"objects", objects}, {"mode", "simulate"}});
    REQUIRE_FALSE(result.is_error);
    CHECK(result.structured.value("mode", "") == "simulate");
    CHECK(mock.PostCalls().at(0).path == "/sap/bw/modeling/checkruns");
    CHECK(mock.PostCalls().at(0).body.find("\"/sap/bw/modeling/adso/%2Fbic%2Fazfoo/m\"") !=
          std::string::npos);

    // A mode we do not know must not activate.
    result = registry.Execute("bw_activate", {{"objects", objects}, {"mode", "check"}});
    CHECK(result.is_error);
    CHECK(mock.PostCallCount() == 1);
}

TEST_CASE("MCP lock, unlock, save and delete send the media type the system lists",
          "[adt][bw][requests][mcp]") {
    const std::string type = "application/vnd.sap-bw-modeling.iobj-v2_3_0+xml";
    const std::string discovery =
        "<app:service xmlns:app=\"http://www.w3.org/2007/app\" "
        "xmlns:atom=\"http://www.w3.org/2005/Atom\"><app:workspace>"
        "<app:collection href=\"/sap/bw/modeling/infoobject\"><app:accept>" + type +
        "</app:accept><atom:category term=\"iobj\" "
        "scheme=\"http://www.sap.com/bw/modeling/iobj\"/></app:collection>"
        "</app:workspace></app:service>";
    MockAdtSession mock;
    for (int i = 0; i < 4; ++i) mock.EnqueueGet(Http(200, discovery));
    mock.EnqueuePost(Http(200, "<LOCK_HANDLE>H1</LOCK_HANDLE>"));
    mock.EnqueuePost(Http(200));
    mock.EnqueuePut(Http(200));
    mock.EnqueueDelete(Http(200));
    ToolRegistry registry;
    RegisterAdtTools(registry, mock);
    const nlohmann::json args = {{"object_type", "IOBJ"}, {"object_name", "ZX"},
                                 {"lock_handle", "H1"}, {"content", "<x/>"}};
    for (const char* tool :
         {"bw_lock_object", "bw_unlock_object", "bw_save_object", "bw_delete_object"}) {
        INFO(tool);
        CHECK_FALSE(registry.Execute(tool, args).is_error);
    }
    CHECK(mock.PostCalls().at(0).headers.at("Accept") == type);
    CHECK(mock.PostCalls().at(1).headers.at("Accept") == type);
    CHECK(mock.PutCalls().at(0).content_type == type);
    CHECK(mock.DeleteCalls().at(0).headers.at("Accept") == type);
}

// ---------------------------------------------------------------------------
// F39: filters that the backend reads differently than we sent them
// ---------------------------------------------------------------------------

TEST_CASE("MCP bw_search: filters in the form the backend reads", "[adt][bw][requests][mcp]") {
    MockAdtSession mock;
    mock.EnqueueGet(Http(200, Feed(0, false)));
    ToolRegistry registry;
    RegisterAdtTools(registry, mock);

    SECTION("status") {
        CHECK_FALSE(registry.Execute("bw_search", {{"query", "*"}, {"status", "ACT"}}).is_error);
        CHECK(mock.GetCalls().at(0).path.find("&objectStatus=active") != std::string::npos);
    }
    SECTION("a lower date limit alone is compared for equality") {
        CHECK_FALSE(registry.Execute("bw_search", {{"query", "*"}, {"changed_on_from", "20200131"},
                                                   {"created_on_from", "2020-01-31"}}).is_error);
        const auto& path = mock.GetCalls().at(0).path;
        CHECK(path.find("&changedOnFrom=2020-01-31T00%3A00%3A00Z"
                        "&changedOnTo=9999-12-31T23%3A59%3A59Z") != std::string::npos);
        CHECK(path.find("&createdOnTo=9999-12-31T23%3A59%3A59Z") != std::string::npos);
    }
    SECTION("an upper limit includes the day") {
        CHECK_FALSE(registry.Execute("bw_search", {{"query", "*"},
                                                   {"changed_on_to", "2020-01-31"}}).is_error);
        CHECK(mock.GetCalls().at(0).path.find("&changedOnTo=2020-01-31T23%3A59%3A59Z") !=
              std::string::npos);
    }
    SECTION("dependencies on HANA objects work") {
        CHECK_FALSE(registry.Execute("bw_search", {{"query", "*"}, {"depends_on_name", "P::V"},
                                                   {"depends_on_type", "HAOB"}}).is_error);
    }
    SECTION("what the backend ignores or cannot read is refused") {
        for (const nlohmann::json& filter : std::vector<nlohmann::json>{
                 {{"status", "gone"}}, {{"changed_on_from", "yesterday"}},
                 {{"depends_on_name", "0D_NW_C01"}},
                 {{"depends_on_name", "0D_NW_C01"}, {"depends_on_type", "CUBE"}}}) {
            INFO(filter.dump());
            nlohmann::json args = filter;
            args["query"] = "*";
            CHECK(registry.Execute("bw_search", args).is_error);
        }
        CHECK(mock.GetCallCount() == 0);
    }
}

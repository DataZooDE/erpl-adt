#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_discovery.hpp>
#include <erpl_adt/adt/bw_lineage.hpp>
#include <erpl_adt/adt/bw_media_types.hpp>
#include <erpl_adt/adt/bw_object.hpp>
#include <erpl_adt/adt/bw_query.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <string>

using namespace erpl_adt;
using namespace erpl_adt::testing;

namespace {

Result<HttpResponse, Error> Http(int status, const std::string& body) {
    return Result<HttpResponse, Error>::Ok({status, {}, body});
}

std::string Collection(const std::string& term, const std::string& accepts) {
    return "<app:collection href=\"/sap/bw/modeling/" + term + "\">"
           "<atom:category term=\"" + term + "\" scheme=\"http://www.sap.com/bw/modeling/" +
           term + "\"/>" + accepts + "</app:collection>";
}

std::string Accept(const std::string& type) { return "<app:accept>" + type + "</app:accept>"; }

std::string Discovery(const std::string& collections) {
    return "<app:service xmlns:app=\"http://www.w3.org/2007/app\" "
           "xmlns:atom=\"http://www.w3.org/2005/Atom\"><app:workspace>" +
           collections + "</app:workspace></app:service>";
}

const std::string kIobj29 = "application/vnd.sap-bw-modeling.iobj-v2_9_0+xml";

// What a 406 of a BW resource says: the served type in T100KEY-V1.
std::string Refusal(const std::string& served) {
    return "<exc:exception xmlns:exc=\"http://www.sap.com/abapxml/types/communicationframework\">"
           "<properties><entry key=\"T100KEY-V1\">" + served + "</entry></properties>"
           "</exc:exception>";
}

Result<BwObjectMetadata, Error> ReadIobj(IAdtSession& session) {
    BwReadOptions options;
    options.object_type = "IOBJ";
    options.object_name = "ZX";
    return BwReadObject(session, options);
}

}  // namespace

TEST_CASE("BwDefaultMediaType: the versions A4H serves", "[adt][bw][mediatype]") {
    CHECK(BwDefaultMediaType("IOBJ") == "application/vnd.sap-bw-modeling.iobj-v2_3_0+xml");
    CHECK(BwDefaultMediaType("HCPR") == "application/vnd.sap.bw.modeling.hcpr-v1_13_0+xml");
    CHECK(BwDefaultMediaType("INFOPROV") == "application/vnd.sap.bw.modeling.iprov-v1_13_0+xml");
}

TEST_CASE("BW negotiation: a newer version announced by discovery is requested",
          "[adt][bw][mediatype]") {
    MockAdtSession mock;
    mock.EnableDiscoveryCache();
    mock.EnqueueGet(Http(200, Discovery(Collection(
        "iobj", Accept("application/vnd.sap-bw-modeling.iobj-v2_3_0+xml") + Accept(kIobj29)))));
    mock.EnqueueGet(Http(200, "<infoObject name=\"ZX\"/>"));
    mock.EnqueueGet(Http(200, "<infoObject name=\"ZX\"/>"));

    auto first = ReadIobj(mock);
    REQUIRE(first.IsOk());
    REQUIRE(ReadIobj(mock).IsOk());

    REQUIRE(mock.GetCallCount() == 3);  // discovery is read once per session
    CHECK(mock.GetCalls()[0].path == "/sap/bw/modeling/discovery");
    CHECK(mock.GetCalls()[1].headers.at("Accept") == kIobj29);
    CHECK(mock.GetCalls()[2].headers.at("Accept") == kIobj29);
    CHECK(first.Value().media_type == kIobj29);
}

TEST_CASE("BW negotiation: a refused discovered type falls back to the built-in one",
          "[adt][bw][mediatype]") {
    MockAdtSession mock;
    mock.EnableDiscoveryCache();
    mock.EnqueueGet(Http(200, Discovery(Collection("iobj", Accept(kIobj29)))));
    mock.EnqueueGet(Http(406, "refused"));
    mock.EnqueueGet(Http(200, "<infoObject name=\"ZX\"/>"));

    auto result = ReadIobj(mock);
    REQUIRE(result.IsOk());
    CHECK(mock.GetCalls()[2].headers.at("Accept") == BwDefaultMediaType("IOBJ"));
    CHECK(result.Value().media_type == BwDefaultMediaType("IOBJ"));
}

TEST_CASE("BW negotiation: a caller passing on the discovered type keeps the fallback",
          "[adt][bw][mediatype]") {
    MockAdtSession mock;
    mock.EnableDiscoveryCache();
    mock.EnqueueGet(Http(200, Discovery(Collection("iobj", Accept(kIobj29)))));
    mock.EnqueueGet(Http(406, "refused"));
    mock.EnqueueGet(Http(200, "<infoObject name=\"ZX\"/>"));

    BwReadOptions options;
    options.object_type = "IOBJ";
    options.object_name = "ZX";
    options.content_type = kIobj29;
    REQUIRE(BwReadObject(mock, options).IsOk());
    CHECK(mock.GetCalls()[2].headers.at("Accept") == BwDefaultMediaType("IOBJ"));
}

TEST_CASE("BW negotiation: without discovery the 406 answer names the type",
          "[adt][bw][mediatype]") {
    MockAdtSession mock;
    mock.EnableDiscoveryCache();
    mock.EnqueueGet(Http(404, ""));
    mock.EnqueueGet(Http(406, Refusal("vnd.sap.bw.modeling.iprov-v1_20_0")));
    mock.EnqueueGet(Http(200, "<infoprovider name=\"ZX\"/>"));
    mock.EnqueueGet(Http(200, "<infoprovider name=\"ZX\"/>"));

    auto result = BwReadInfoProviderDetail(mock, "ZX");
    REQUIRE(result.IsOk());
    CHECK(mock.GetCalls()[2].headers.at("Accept") ==
          "application/vnd.sap.bw.modeling.iprov-v1_20_0+xml");
    CHECK(result.Value().media_type == "application/vnd.sap.bw.modeling.iprov-v1_20_0+xml");

    // A backend without discovery is not asked again.
    REQUIRE(BwReadInfoProviderDetail(mock, "ZX").IsOk());
    CHECK(mock.GetCallCount() == 4);
}

TEST_CASE("BW negotiation: every typed reader asks discovery", "[adt][bw][mediatype]") {
    const std::string adso = "application/vnd.sap.bw.modeling.adso-v1_9_0+xml";
    const std::string query = "application/vnd.sap.bw.modeling.query-v1_20_0+xml";
    MockAdtSession mock;
    mock.EnableDiscoveryCache();
    mock.EnqueueGet(Http(200, Discovery(Collection("adso", Accept(adso)) +
                                        Collection("query", Accept(query)))));
    mock.EnqueueGet(Http(200, "<dataStore name=\"ZA\"/>"));
    mock.EnqueueGet(Http(404, ""));

    auto detail = BwReadAdsoDetail(mock, "ZA");
    REQUIRE(detail.IsOk());
    CHECK(mock.GetCalls()[1].headers.at("Accept") == adso);
    CHECK(detail.Value().media_type == adso);

    CHECK(BwReadQueryComponent(mock, "QUERY", "ZQ", "a", "").IsErr());
    CHECK(mock.GetCalls()[2].headers.at("Accept") == query);
}

TEST_CASE("BW negotiation: the response Content-Type is reported when SAP sends one",
          "[adt][bw][mediatype]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {{"content-type", kIobj29 + "; charset=utf-8"}}, "<infoObject name=\"ZX\"/>"}));
    auto result = ReadIobj(mock);
    REQUIRE(result.IsOk());
    CHECK(result.Value().media_type == kIobj29);
}

TEST_CASE("BW negotiation: a malformed version does not displace a valid one",
          "[adt][bw][mediatype][version]") {
    const std::string base = "application/vnd.sap-bw-modeling.iobj";
    const auto chosen = [&](const std::string& first, const std::string& second) {
        MockAdtSession mock;
        mock.EnqueueGet(Http(200, Discovery(Collection(
            "iobj", Accept(base + first) + Accept(base + second)))));
        auto discovery = BwDiscover(mock);
        REQUIRE(discovery.IsOk());
        return BwResolveContentType(discovery.Value(), "IOBJ");
    };
    for (const char* bad : {"-v4294967305_0_0+xml",   // wraps to 9 in 32 bits
                            "-v2_4294967305_0+xml",   // likewise in a later part
                            "-v99999999999999999999+xml",
                            "-v9_0_0junk+xml", "-v9__0+xml", "-v9_+xml", "-v9_0_0_0+xml",
                            "-v+xml"}) {
        INFO(bad);
        CHECK(chosen("-v2_3_0+xml", bad) == base + "-v2_3_0+xml");
        CHECK(chosen(bad, "-v2_3_0+xml") == base + "-v2_3_0+xml");
    }
    // Parts left out count as zero.
    CHECK(chosen("-v2_3_0+xml", "-v3+xml") == base + "-v3+xml");
    CHECK(chosen("-v2_3_0+xml", "-v2_4+xml") == base + "-v2_4+xml");
}

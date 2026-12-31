#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_repo_utils.hpp>

#include "../../test/mocks/mock_adt_session.hpp"

#include <cstdlib>
#include <ctime>
#include <optional>
#include <string>

using namespace erpl_adt;
using namespace erpl_adt::testing;

TEST_CASE("BwGetSearchMetadata: parses atom entries", "[adt][bw][repo-utils]") {
    MockAdtSession mock;
    std::string xml = R"(
        <feed xmlns="http://www.w3.org/2005/Atom">
            <entry>
                <title>Object Type</title>
                <content type="application/xml">
                    <properties name="objectType" value="ADSO" category="basic"/>
                </content>
            </entry>
        </feed>
    )";
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = BwGetSearchMetadata(mock);
    REQUIRE(result.IsOk());
    REQUIRE(result.Value().size() == 1);
    CHECK(result.Value()[0].name == "objectType");
    CHECK(result.Value()[0].value == "ADSO");
    CHECK(result.Value()[0].category == "basic");
}

TEST_CASE("BwGetSearchMetadata: uses metadata endpoint", "[adt][bw][repo-utils]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "<feed/>"}));

    auto result = BwGetSearchMetadata(mock);
    REQUIRE(result.IsOk());

    REQUIRE(mock.GetCallCount() == 1);
    CHECK(mock.GetCalls()[0].path == "/sap/bw/modeling/repo/is/bwsearch/metadata");
    CHECK(mock.GetCalls()[0].headers.at("Accept") == "application/atom+xml");
}

TEST_CASE("BwListBackendFavorites: parses favorites", "[adt][bw][repo-utils]") {
    MockAdtSession mock;
    std::string xml = R"(
        <feed xmlns="http://www.w3.org/2005/Atom">
            <entry>
                <title>Sales ADSO</title>
                <id>/sap/bw/modeling/adso/ZSALES/a</id>
                <content type="application/xml">
                    <properties objectName="ZSALES" objectType="ADSO"/>
                </content>
            </entry>
        </feed>
    )";
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = BwListBackendFavorites(mock);
    REQUIRE(result.IsOk());
    REQUIRE(result.Value().size() == 1);
    CHECK(result.Value()[0].name == "ZSALES");
    CHECK(result.Value()[0].type == "ADSO");
    CHECK(result.Value()[0].uri == "/sap/bw/modeling/adso/ZSALES/a");
}

TEST_CASE("BwDeleteAllBackendFavorites: uses delete endpoint", "[adt][bw][repo-utils]") {
    MockAdtSession mock;
    mock.EnqueueDelete(Result<HttpResponse, Error>::Ok({204, {}, ""}));

    auto result = BwDeleteAllBackendFavorites(mock);
    REQUIRE(result.IsOk());

    REQUIRE(mock.DeleteCallCount() == 1);
    CHECK(mock.DeleteCalls()[0].path == "/sap/bw/modeling/repo/backendfavorites");
}

TEST_CASE("BwGetNodePath: encodes objectUri query", "[adt][bw][repo-utils]") {
    MockAdtSession mock;
    std::string xml = R"(
        <nodepath>
            <node objectName="BW" objectType="AREA" objectUri="/sap/bw/modeling/area/BW/a"/>
            <node objectName="ZSALES" objectType="ADSO" objectUri="/sap/bw/modeling/adso/ZSALES/a"/>
        </nodepath>
    )";
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = BwGetNodePath(mock, "/sap/bw/modeling/adso/ZSALES/a");
    REQUIRE(result.IsOk());
    REQUIRE(result.Value().size() == 2);

    CHECK(mock.GetCalls()[0].path ==
          "/sap/bw/modeling/repo/nodepath?objectUri=%2Fsap%2Fbw%2Fmodeling%2Fadso%2FZSALES%2Fa");
}

TEST_CASE("BwGetApplicationLog: supports filters", "[adt][bw][repo-utils]") {
    MockAdtSession mock;
    std::string xml = R"(
        <feed xmlns="http://www.w3.org/2005/Atom">
            <entry>
                <title>Activation warning</title>
                <content type="application/xml">
                    <properties identifier="A1" username="DEVELOPER" severity="W"/>
                </content>
            </entry>
        </feed>
    )";
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    BwApplicationLogOptions opts;
    opts.username = "DEVELOPER";
    opts.start_timestamp = "20260101000000";
    opts.end_timestamp = "20260131235959";

    auto result = BwGetApplicationLog(mock, opts);
    REQUIRE(result.IsOk());
    REQUIRE(result.Value().size() == 1);
    CHECK(result.Value()[0].identifier == "A1");

    CHECK(mock.GetCalls()[0].path ==
          "/sap/bw/modeling/repo/is/applicationlog?username=DEVELOPER&starttimestamp=20260101000000&endtimestamp=20260131235959");
}

TEST_CASE("BwGetMessageText: builds message URL with variables", "[adt][bw][repo-utils]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "Resolved message"}));

    BwMessageTextOptions opts;
    opts.identifier = "RSDHA";
    opts.text_type = "001";
    opts.msgv1 = "ZSALES";
    opts.msgv2 = "ADSO";

    auto result = BwGetMessageText(mock, opts);
    REQUIRE(result.IsOk());
    CHECK(result.Value().text == "Resolved message");

    CHECK(mock.GetCalls()[0].path ==
          "/sap/bw/modeling/repo/is/message/RSDHA/001?msgv1=ZSALES&msgv2=ADSO");
}

TEST_CASE("BwGetMessageText: validates required parameters", "[adt][bw][repo-utils]") {
    MockAdtSession mock;
    BwMessageTextOptions opts;
    opts.identifier = "";
    opts.text_type = "001";

    auto result = BwGetMessageText(mock, opts);
    REQUIRE(result.IsErr());
}


// ===========================================================================
// The application-log route needs username, starttimestamp and endtimestamp;
// without them it answers HTTP 400. Defaulting them in the ADT layer rather
// than in the CLI handler is deliberate: when the defaults lived in the CLI,
// the MCP tool called the route with nothing and stayed broken.
// ===========================================================================

TEST_CASE("BwGetApplicationLog: defaults the mandatory parameters",
          "[adt][bw][repo_utils]") {
    MockAdtSession mock;
    mock.SetLogonUserName("TESTUSER");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, R"(<feed xmlns="http://www.w3.org/2005/Atom"/>)"}));

    auto result = BwGetApplicationLog(mock, BwApplicationLogOptions{});
    REQUIRE(result.IsOk());

    REQUIRE(mock.GetCallCount() == 1);
    const auto& path = mock.GetCalls()[0].path;
    CHECK(path.find("username=TESTUSER") != std::string::npos);
    CHECK(path.find("starttimestamp=") != std::string::npos);
    CHECK(path.find("endtimestamp=") != std::string::npos);
}

TEST_CASE("BwGetApplicationLog: explicit values win over the defaults",
          "[adt][bw][repo_utils]") {
    MockAdtSession mock;
    mock.SetLogonUserName("TESTUSER");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, R"(<feed xmlns="http://www.w3.org/2005/Atom"/>)"}));

    BwApplicationLogOptions options;
    options.username = "SOMEONE";
    options.start_timestamp = "20260101000000";
    options.end_timestamp = "20261231235959";

    auto result = BwGetApplicationLog(mock, options);
    REQUIRE(result.IsOk());

    const auto& path = mock.GetCalls()[0].path;
    CHECK(path.find("username=SOMEONE") != std::string::npos);
    CHECK(path.find("starttimestamp=20260101000000") != std::string::npos);
    CHECK(path.find("endtimestamp=20261231235959") != std::string::npos);
}

// Captured from S/4HANA 2025. The answer has no `properties` element and no
// title, so every entry was dropped and the list was always empty.
TEST_CASE("BwGetApplicationLog: reads the header SAP sends", "[adt][bw][repo_utils]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, R"(<?xml version="1.0" encoding="utf-8"?>
<atom:feed xml:lang="E" xmlns:atom="http://www.w3.org/2005/Atom" xmlns:bwModel="http://www.sap.com/bw/modeling">
<atom:title>Application Log</atom:title><atom:updated>2026-12-29T22:35:17Z</atom:updated>
<atom:entry><atom:content type="application/xml"><bwModel:applicationlogHeader objectText="Delta Queue"
 subObjectText="Delta Queue Administration" user="DEVELOPER" utctimestamp="2026-12-29T01:24:00Z"
 processing="Batch processing" problemclass="Medium"/></atom:content>
<atom:id>/sap/bw/modeling/repo/is/applicationlog/00000000000000027088</atom:id></atom:entry>
<atom:entry><atom:content type="application/xml"><bwModel:applicationlogHeader objectText="DHCDC"
 user="DEVELOPER" utctimestamp="2026-12-29T13:00:14Z"/></atom:content>
<atom:id>/sap/bw/modeling/repo/is/applicationlog/00000000000000027096</atom:id></atom:entry>
</atom:feed>)"}));
    BwApplicationLogOptions options;
    options.username = "DEVELOPER";
    const auto result = BwGetApplicationLog(mock, options);
    REQUIRE(result.IsOk());
    REQUIRE(result.Value().size() == 2);
    const auto& first = result.Value()[0];
    CHECK(first.identifier == "00000000000000027088");
    CHECK(first.user == "DEVELOPER");
    CHECK(first.timestamp == "2026-12-29T01:24:00Z");
    CHECK(first.severity == "Medium");
    CHECK(first.text == "Delta Queue: Delta Queue Administration");
    CHECK(result.Value()[1].text == "DHCDC");
}

TEST_CASE("BwGetApplicationLog: an entry it does not understand is not dropped", "[adt][bw][repo_utils]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {},
        R"(<feed xmlns="http://www.w3.org/2005/Atom"><entry><content><other/></content></entry></feed>)"}));
    BwApplicationLogOptions options;
    options.username = "DEVELOPER";
    const auto result = BwGetApplicationLog(mock, options);
    REQUIRE(result.IsOk());
    CHECK(result.Value().size() == 1);
}

#ifndef _WIN32
TEST_CASE("BwGetApplicationLog: the default window is the last day in UTC", "[adt][bw][repo_utils]") {
    const char* previous = std::getenv("TZ");
    const std::optional<std::string> saved = previous ? std::optional<std::string>(previous) : std::nullopt;
    ::setenv("TZ", "PST8", 1);
    ::tzset();
    MockAdtSession mock;
    mock.SetLogonUserName("TESTUSER");
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, R"(<feed xmlns="http://www.w3.org/2005/Atom"/>)"}));
    const auto before = std::time(nullptr);
    const auto result = BwGetApplicationLog(mock, BwApplicationLogOptions{});
    const auto after = std::time(nullptr);
    if (saved) ::setenv("TZ", saved->c_str(), 1);
    else ::unsetenv("TZ");
    ::tzset();
    REQUIRE(result.IsOk());
    const auto& path = mock.GetCalls()[0].path;
    const auto seconds = [&path](const std::string& parameter) {
        std::tm parsed{};
        const auto at = path.find(parameter + "=");
        REQUIRE(at != std::string::npos);
        ::strptime(path.c_str() + at + parameter.size() + 1, "%Y%m%d%H%M%S", &parsed);
        return ::timegm(&parsed);
    };
    CHECK(seconds("endtimestamp") >= before);
    CHECK(seconds("endtimestamp") <= after);
    CHECK(seconds("endtimestamp") - seconds("starttimestamp") == 24 * 60 * 60);
}
#endif

TEST_CASE("BwGetApplicationLog: too much log for SAP's memory says what to do", "[adt][bw][repo_utils]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({500, {}, "<html><body>500 Internal Server Error "
        "No more memory available to add rows to an internal table.</body></html>"}));
    BwApplicationLogOptions options;
    options.username = "DEVELOPER";
    const auto result = BwGetApplicationLog(mock, options);
    REQUIRE(result.IsErr());
    REQUIRE(result.Error().hint.has_value());
    CHECK(result.Error().hint->find("shorter time window") != std::string::npos);
}

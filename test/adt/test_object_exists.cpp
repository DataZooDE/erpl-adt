#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <erpl_adt/adt/object_exists.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

using namespace erpl_adt;
using namespace erpl_adt::testing;

namespace {

const char* const kUri = "/sap/bc/adt/packages/%2faif%2fmain";

void Enqueue(MockAdtSession& mock, int status, const std::string& body) {
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({status, {}, body}));
}

std::string Hits(const std::string& uri = "") {
    return "<adtcore:objectReferences xmlns:adtcore=\"http://www.sap.com/adt/core\">" +
           (uri.empty() ? "" : "<adtcore:objectReference adtcore:uri=\"" + uri +
                                   "\" adtcore:type=\"DEVC/K\" adtcore:name=\"X\"/>") +
           "</adtcore:objectReferences>";
}

std::string T100(const std::string& id, const std::string& no, const std::string& v2) {
    return "<e><properties><entry key=\"T100KEY-ID\">" + id + "</entry><entry key=\"T100KEY-NO\">" +
           no + "</entry><entry key=\"T100KEY-V2\">" + v2 + "</entry></properties></e>";
}

}  // namespace

TEST_CASE("EnsureObjectExists: the application saying no is proof", "[adt][exists]") {
    MockAdtSession mock;
    Enqueue(mock, 404, T100("SADT_RESOURCE", "002", "CL_X"));
    auto result = EnsureObjectExists(mock, kUri, "Op", "Object X");
    REQUIRE(result.IsErr());
    CHECK(result.Error().not_found == NotFoundKind::ObjectMissing);
    CHECK(result.Error().message == "Object X does not exist");
    CHECK(mock.GetCallCount() == 1);
}

// SAP_BASIS 7.40 answers 404 on /packages/<name> for every package (#35).
TEST_CASE("EnsureObjectExists: a 404 that proves nothing is settled by the search",
          "[adt][exists]") {
    const auto body = GENERATE(T100("SADT_RESOURCE", "002", "/sap/bc/adt/packages/x"),
                               std::string("Not Found"), std::string());
    MockAdtSession mock;
    Enqueue(mock, 404, body);

    SECTION("found") {
        Enqueue(mock, 200, Hits("/sap/bc/adt/packages/%2FAIF%2FMAIN"));
        CHECK(EnsureObjectExists(mock, kUri, "Op", "Object X").IsOk());
    }
    SECTION("only a similar name") {
        Enqueue(mock, 200, Hits("/sap/bc/adt/packages/%2faif%2fmain_2"));
        auto result = EnsureObjectExists(mock, kUri, "Op", "Object X");
        REQUIRE(result.IsErr());
        CHECK(result.Error().not_found == NotFoundKind::ObjectMissing);
        CHECK(result.Error().message == "Object X does not exist");
    }
    SECTION("a full list without the name: the search cuts before it sorts") {
        std::string list = "<adtcore:objectReferences xmlns:adtcore=\"http://www.sap.com/adt/core\">";
        for (int i = 0; i < 1000; ++i) {
            list += "<adtcore:objectReference adtcore:uri=\"/sap/bc/adt/packages/x\" "
                    "adtcore:type=\"DEVC/K\" adtcore:name=\"X\"/>";
        }
        Enqueue(mock, 200, list + "</adtcore:objectReferences>");
        auto result = EnsureObjectExists(mock, kUri, "Op", "Object X");
        REQUIRE(result.IsErr());
        CHECK(result.Error().not_found != NotFoundKind::ObjectMissing);
        CHECK(result.Error().message.find("too many names match") != std::string::npos);
    }
    SECTION("the search answers with something else") {
        Enqueue(mock, 200, "<html xmlns=\"http://www.w3.org/1999/xhtml\"><body>Logon</body></html>");
        auto result = EnsureObjectExists(mock, kUri, "Op", "Object X");
        REQUIRE(result.IsErr());
        CHECK(result.Error().not_found != NotFoundKind::ObjectMissing);
    }
    SECTION("the search fails: not proven, and never a reason to create") {
        Enqueue(mock, 500, "");
        auto result = EnsureObjectExists(mock, kUri, "Op", "Object X");
        REQUIRE(result.IsErr());
        CHECK(result.Error().not_found != NotFoundKind::ObjectMissing);
        CHECK(result.Error().message.find("could confirm it failed") != std::string::npos);
    }
    CHECK(mock.GetCalls().back().path.find("%2Faif%2Fmain") != std::string::npos);
}

TEST_CASE("EnsureObjectExists: a source URI is searched by its object", "[adt][exists]") {
    MockAdtSession mock;
    Enqueue(mock, 404, "Not Found");
    Enqueue(mock, 200, Hits("/sap/bc/adt/programs/programs/zfoo"));
    CHECK(EnsureObjectExists(mock, "/sap/bc/adt/programs/programs/zfoo/source/main?version=active#start=1",
                             "Op", "Object X").IsOk());
    CHECK(mock.GetCalls().back().path.find("query=zfoo&") != std::string::npos);
}

#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/bw_search.hpp>
#include <erpl_adt/adt/bw_xref.hpp>
#include <erpl_adt/adt/search.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <functional>

using namespace erpl_adt;
using namespace erpl_adt::testing;

// A logon page or a gateway answers HTTP 200 as well. Reading it as a list
// without hits says "nothing there" (#133).
TEST_CASE("Lists: XML that is not the list is an error, an empty list is not",
          "[adt][unexpected-xml]") {
    struct List {
        const char* name;
        const char* empty;
        std::function<bool(IAdtSession&)> read;  // true: Ok and empty
    };
    const char* const feed = "<atom:feed xmlns:atom=\"http://www.w3.org/2005/Atom\"/>";
    const std::vector<List> lists = {
        {"search", "<a:objectReferences xmlns:a=\"http://www.sap.com/adt/core\"/>",
         [](IAdtSession& s) {
             SearchOptions options;
             options.query = "X";
             const auto r = SearchObjects(s, options);
             return r.IsOk() && r.Value().empty();
         }},
        {"bw search", feed,
         [](IAdtSession& s) {
             BwSearchOptions options;
             options.query = "X";
             const auto r = BwSearchObjects(s, options);
             return r.IsOk() && r.Value().empty();
         }},
        {"bw xref", feed,
         [](IAdtSession& s) {
             BwXrefOptions options;
             options.object_type = "ADSO";
             options.object_name = "X";
             const auto r = BwGetXrefs(s, options);
             return r.IsOk() && r.Value().empty();
         }}};
    for (const auto& list : lists) {
        INFO(list.name);
        for (const char* body : {"<?xml version=\"1.0\"?>", "<!-- c -->",
                                 "<html xmlns=\"http://www.w3.org/1999/xhtml\"><body>Logon</body></html>"}) {
            INFO(body);
            MockAdtSession mock;
            mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, body}));
            CHECK_FALSE(list.read(mock));
        }
        MockAdtSession mock;
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, list.empty}));
        CHECK(list.read(mock));
    }
}

TEST_CASE("SearchObjects: attributes are read whatever their prefix", "[adt][unexpected-xml]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, "<q:objectReferences xmlns:q=\"http://www.sap.com/adt/core\">"
                  "<q:objectReference q:uri=\"/u\" q:type=\"CLAS/OC\" q:name=\"ZCL\"/></q:objectReferences>"}));
    SearchOptions options;
    options.query = "ZCL";
    const auto result = SearchObjects(mock, options);
    REQUIRE(result.IsOk());
    REQUIRE(result.Value().size() == 1);
    CHECK(result.Value()[0].name == "ZCL");
    CHECK(result.Value()[0].uri == "/u");
}

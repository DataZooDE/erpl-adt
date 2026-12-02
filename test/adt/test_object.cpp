#include <catch2/catch_test_macros.hpp>
#include <tinyxml2.h>

#include <erpl_adt/adt/object.hpp>
#include <erpl_adt/adt/locking.hpp>
#include "../../test/mocks/mock_adt_session.hpp"

#include <fstream>
#include <sstream>
#include <string>

using namespace erpl_adt;
using namespace erpl_adt::testing;

namespace {

std::string TestDataPath(const std::string& filename) {
    std::string this_file = __FILE__;
    auto last_slash = this_file.find_last_of("/\\");
    auto test_dir = this_file.substr(0, last_slash);
    auto test_root = test_dir.substr(0, test_dir.find_last_of("/\\"));
    return test_root + "/testdata/" + filename;
}

std::string LoadFixture(const std::string& filename) {
    std::ifstream in(TestDataPath(filename));
    REQUIRE(in.good());
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

} // anonymous namespace

// ===========================================================================
// GetObjectStructure
// ===========================================================================

TEST_CASE("GetObjectStructure: parses class metadata", "[adt][object]") {
    MockAdtSession mock;
    auto xml = LoadFixture("object/class_metadata.xml");
    auto uri = ObjectUri::Create("/sap/bc/adt/oo/classes/ZCL_EXAMPLE").Value();
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, xml}));

    auto result = GetObjectStructure(mock, uri);
    REQUIRE(result.IsOk());

    auto& structure = result.Value();
    CHECK(structure.info.name == "ZCL_EXAMPLE");
    CHECK(structure.info.type == "CLAS/OC");
    CHECK(structure.info.description == "Example class");
    CHECK(structure.info.source_uri == "source/main");
    CHECK(structure.info.version == "active");
    CHECK(structure.info.language == "EN");
    CHECK(structure.info.responsible == "DEVELOPER");
    CHECK(structure.info.changed_by == "DEVELOPER");
    CHECK(structure.info.changed_at == "2026-01-15T10:30:00Z");
    CHECK(structure.info.created_at == "2026-01-01T08:00:00Z");

    REQUIRE(structure.includes.size() == 2);
    CHECK(structure.includes[0].include_type == "main");
    CHECK(structure.includes[0].source_uri == "source/main");
    CHECK(structure.includes[1].include_type == "definitions");
    CHECK(structure.includes[1].source_uri == "includes/definitions");
}

TEST_CASE("GetObjectStructure: sends GET to correct URI", "[adt][object]") {
    MockAdtSession mock;
    auto uri = ObjectUri::Create("/sap/bc/adt/oo/classes/ZCL_TEST").Value();
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok(
        {200, {}, "<class:abapClass xmlns:adtcore=\"http://www.sap.com/adt/core\" "
                  "xmlns:class=\"http://www.sap.com/adt/oo/classes\" "
                  "adtcore:name=\"ZCL_TEST\" adtcore:type=\"CLAS/OC\"/>"}));

    auto result = GetObjectStructure(mock, uri);
    REQUIRE(result.IsOk());

    REQUIRE(mock.GetCallCount() == 1);
    CHECK(mock.GetCalls()[0].path == "/sap/bc/adt/oo/classes/ZCL_TEST");
}

TEST_CASE("GetObjectStructure: HTTP error propagated", "[adt][object]") {
    MockAdtSession mock;
    auto uri = ObjectUri::Create("/sap/bc/adt/oo/classes/ZCL_MISSING").Value();
    mock.EnqueueGet(Result<HttpResponse, Error>::Err(
        Error{"Get", "/sap/bc/adt/oo/classes/ZCL_MISSING",
              std::nullopt, "connection refused", std::nullopt}));

    auto result = GetObjectStructure(mock, uri);
    REQUIRE(result.IsErr());
}

TEST_CASE("GetObjectStructure: 404 returns error", "[adt][object]") {
    MockAdtSession mock;
    auto uri = ObjectUri::Create("/sap/bc/adt/oo/classes/ZCL_NOTFOUND").Value();
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, ""}));

    auto result = GetObjectStructure(mock, uri);
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status.value() == 404);
}

TEST_CASE("GetObjectStructure: invalid XML returns error", "[adt][object]") {
    MockAdtSession mock;
    auto uri = ObjectUri::Create("/sap/bc/adt/oo/classes/ZCL_BAD").Value();
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, "not xml"}));

    auto result = GetObjectStructure(mock, uri);
    REQUIRE(result.IsErr());
}

// ===========================================================================
// CreateObject
// ===========================================================================

TEST_CASE("CreateObject: RAP XML and media types match SAP collections", "[adt][object][rap]") {
    CreateObjectParams params;
    params.name = "Z_RAP_TEST";
    params.package_name = "$TMP";
    params.description = "RAP & XML <escaping>";
    std::string path;
    std::string root_name;
    std::string xml_namespace;
    std::string media;
    SECTION("behavior definition") {
        params.object_type = "BDEF/BDO";
        path = "bo/behaviordefinitions";
        root_name = "blue:blueSource";
        xml_namespace = "http://www.sap.com/wbobj/blue";
        media = "application/vnd.sap.adt.blues.v1+xml";
    }
    SECTION("service definition") {
        params.object_type = "SRVD/SRV";
        path = "ddic/srvd/sources";
        root_name = "srvd:srvdSource";
        xml_namespace = "http://www.sap.com/adt/ddic/srvdsources";
        media = "application/vnd.sap.adt.ddic.srvd.v1+xml";
    }
    SECTION("service binding") {
        params.object_type = "SRVB/SVB";
        params.binding_type = "ODATA";
        params.binding_version = "V4";
        params.binding_category = "1";
        params.service_definition = "Z_SERVICE";
        path = "businessservices/bindings";
        root_name = "srvb:serviceBinding";
        xml_namespace = "http://www.sap.com/adt/ddic/ServiceBindings";
        media = "application/vnd.sap.adt.businessservices.servicebinding.v2+xml";
    }
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({201, {}, ""}));
    const auto result = CreateObject(mock, params);
    REQUIRE(result.IsOk());
    CHECK(result.Value().Value() == "/sap/bc/adt/" + path + "/z_rap_test");
    REQUIRE(mock.PostCallCount() == 1);
    const auto& call = mock.PostCalls().front();
    CHECK(call.path == "/sap/bc/adt/" + path);
    CHECK(call.content_type == media);
    CHECK(call.headers.at("Accept") == media);
    tinyxml2::XMLDocument doc;
    REQUIRE(doc.Parse(call.body.c_str()) == tinyxml2::XML_SUCCESS);
    const auto* root = doc.RootElement();
    REQUIRE(root != nullptr);
    CHECK(std::string(root->Name()) == root_name);
    CHECK(std::string(root->Attribute(("xmlns:" + root_name.substr(0, root_name.find(':'))).c_str())) == xml_namespace);
    CHECK(std::string(root->Attribute("adtcore:description")) == params.description);
    if (params.object_type == "SRVD/SRV") {
        CHECK(std::string(root->Attribute("srvd:srvdSourceType")) == "S");
    }
    if (params.object_type == "SRVB/SVB") {
        const auto* binding = root->FirstChildElement("srvb:binding");
        REQUIRE(binding != nullptr);
        CHECK(std::string(binding->Attribute("srvb:type")) == "ODATA");
        CHECK(std::string(binding->Attribute("srvb:version")) == "V4");
        CHECK(std::string(binding->Attribute("srvb:category")) == "1");
        const auto* services = root->FirstChildElement("srvb:services");
        REQUIRE(services != nullptr);
        const auto* content = services->FirstChildElement("srvb:content");
        REQUIRE(content != nullptr);
        const auto* definition = content->FirstChildElement("srvb:serviceDefinition");
        REQUIRE(definition != nullptr);
        CHECK(std::string(definition->Attribute("adtcore:name")) == "Z_SERVICE");
    }
}

TEST_CASE("CreateObject: rejects missing or misplaced binding metadata before HTTP", "[adt][object][rap]") {
    CreateObjectParams params;
    params.object_type = "SRVB/SVB";
    params.binding_type = "ODATA";
    params.binding_version = "V4";
    params.binding_category = "0";
    params.service_definition = "Z_SERVICE";
    SECTION("missing type") { params.binding_type.reset(); }
    SECTION("missing version") { params.binding_version.reset(); }
    SECTION("missing category") { params.binding_category.reset(); }
    SECTION("missing service definition") { params.service_definition.reset(); }
    SECTION("empty category") { params.binding_category = ""; }
    SECTION("wrong object type") { params.object_type = "CLAS/OC"; }
    MockAdtSession mock;
    const auto result = CreateObject(mock, params);
    REQUIRE(result.IsErr());
    CHECK(mock.PostCallCount() == 0);
}

TEST_CASE("CreateObject: creates class and returns URI from response", "[adt][object]") {
    MockAdtSession mock;
    auto xml = LoadFixture("object/create_class_response.xml");
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({201, {}, xml}));

    CreateObjectParams params;
    params.object_type = "CLAS/OC";
    params.name = "ZCL_NEW_CLASS";
    params.package_name = "ZTEST_PKG";
    params.description = "A new test class";
    params.transport_number = "NPLK900001";

    auto result = CreateObject(mock, params);
    REQUIRE(result.IsOk());
    CHECK(result.Value().Value() == "/sap/bc/adt/oo/classes/zcl_new_class");

    REQUIRE(mock.PostCallCount() == 1);
    auto& call = mock.PostCalls()[0];
    CHECK(call.path.find("/sap/bc/adt/oo/classes") != std::string::npos);
    CHECK(call.path.find("corrNr=NPLK900001") != std::string::npos);
}

TEST_CASE("CreateObject: dictionary structure (TABL/DS) like Eclipse creates it", "[adt][object]") {
    // POST /sap/bc/adt/ddic/structures with a blue:blueSource; the source (`define structure`) is written
    // afterwards like a table's. Measured on A4H (2026-11-21).
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {201, {},
         "<blue:blueSource xmlns:blue=\"http://www.sap.com/wbobj/blue\" "
         "xmlns:adtcore=\"http://www.sap.com/adt/core\" adtcore:name=\"ZFFD_S_ITEM\" "
         "adtcore:type=\"TABL/DS\"/>"}));
    CreateObjectParams params;
    params.object_type = "TABL/DS";
    params.name = "ZFFD_S_ITEM";
    params.package_name = "$ZFFDEMO";
    params.description = "BAPI item";
    auto result = CreateObject(mock, params);
    REQUIRE(result.IsOk());
    CHECK(result.Value().Value() == "/sap/bc/adt/ddic/structures/zffd_s_item");
    const auto& call = mock.PostCalls()[0];
    CHECK(call.path.find("/sap/bc/adt/ddic/structures") == 0);
    CHECK(call.content_type == "application/vnd.sap.adt.structures.v2+xml");
    CHECK(call.body.find("blue:blueSource") != std::string::npos);
    CHECK(call.body.find("adtcore:type=\"TABL/DS\"") != std::string::npos);
}

TEST_CASE("CreateObject: sends correct XML body", "[adt][object]") {
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {201, {},
         "<class:abapClass xmlns:adtcore=\"http://www.sap.com/adt/core\" "
         "adtcore:name=\"ZCL_TEST\" adtcore:type=\"CLAS/OC\" "
         "adtcore:uri=\"/sap/bc/adt/oo/classes/zcl_test\"/>"}));

    CreateObjectParams params;
    params.object_type = "CLAS/OC";
    params.name = "ZCL_TEST";
    params.package_name = "ZTEST";
    params.description = "Test class";

    auto result = CreateObject(mock, params);
    REQUIRE(result.IsOk());

    auto& body = mock.PostCalls()[0].body;
    CHECK(body.find("adtcore:name=\"ZCL_TEST\"") != std::string::npos);
    CHECK(body.find("adtcore:description=\"Test class\"") != std::string::npos);
    CHECK(body.find("adtcore:packageRef") != std::string::npos);
    CHECK(body.find("adtcore:name=\"ZTEST\"") != std::string::npos);
}

// A package is only transportable if it belongs to a real software component.
// The DEVC/K payload hard-coded pak:softwareComponent="LOCAL", so every package
// erpl-adt created was local-only: supplying a transport made SAP reject it with
// "Package Z... may not be assigned to software component LOCAL", and there was no
// flag to say otherwise.
TEST_CASE("CreateObject: package uses the requested software component", "[adt][object]") {
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {201, {},
         "<pak:package xmlns:adtcore=\"http://www.sap.com/adt/core\" "
         "adtcore:name=\"ZJR_ODP\" adtcore:type=\"DEVC/K\" "
         "adtcore:uri=\"/sap/bc/adt/packages/zjr_odp\"/>"}));

    CreateObjectParams params;
    params.object_type = "DEVC/K";
    params.name = "ZJR_ODP";
    params.package_name = "ZPARENT";
    params.description = "Transportable package";
    params.software_component = "HOME";

    auto result = CreateObject(mock, params);
    REQUIRE(result.IsOk());

    auto& body = mock.PostCalls()[0].body;
    CHECK(body.find("pak:name=\"HOME\"") != std::string::npos);
    CHECK(body.find("pak:name=\"LOCAL\"") == std::string::npos);
    // A transportable package records its objects' changes on requests;
    // without the flag SAP refuses it ("Change recording must be activated
    // for package ZJR_ODP", measured on A4H).
    CHECK(body.find("pak:recordChanges=\"true\"") != std::string::npos);
}

TEST_CASE("CreateObject: package defaults to the LOCAL software component", "[adt][object]") {
    // Unchanged behaviour when the caller says nothing: a local, non-transportable
    // package is the right default for $TMP-style scratch work.
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {201, {},
         "<pak:package xmlns:adtcore=\"http://www.sap.com/adt/core\" "
         "adtcore:name=\"ZLOCAL_PKG\" adtcore:type=\"DEVC/K\" "
         "adtcore:uri=\"/sap/bc/adt/packages/zlocal_pkg\"/>"}));

    CreateObjectParams params;
    params.object_type = "DEVC/K";
    params.name = "ZLOCAL_PKG";
    params.package_name = "ZPARENT";
    params.description = "Local package";

    auto result = CreateObject(mock, params);
    REQUIRE(result.IsOk());
    CHECK(mock.PostCalls()[0].body.find("pak:name=\"LOCAL\"") != std::string::npos);
    // A local package records nothing; the payload stays as it always was.
    CHECK(mock.PostCalls()[0].body.find("recordChanges") == std::string::npos);
}

// Regression guard, not a bug fix: for a DEVC/K the "package" argument names the PARENT,
// and pak:superPackage must carry it. Pinned because the software-component change edits
// the same payload block.
TEST_CASE("CreateObject: package nests under its parent package", "[adt][object]") {
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {201, {},
         "<pak:package xmlns:adtcore=\"http://www.sap.com/adt/core\" "
         "adtcore:name=\"ZCHILD\" adtcore:type=\"DEVC/K\" "
         "adtcore:uri=\"/sap/bc/adt/packages/zchild\"/>"}));

    CreateObjectParams params;
    params.object_type = "DEVC/K";
    params.name = "ZCHILD";
    params.package_name = "ZPARENT";
    params.description = "Child package";

    auto result = CreateObject(mock, params);
    REQUIRE(result.IsOk());

    auto& body = mock.PostCalls()[0].body;
    const auto super_pos = body.find("pak:superPackage");
    REQUIRE(super_pos != std::string::npos);
    CHECK(body.find("adtcore:name=\"ZPARENT\"", super_pos) != std::string::npos);
}

TEST_CASE("CreateObject: unknown type returns error", "[adt][object]") {
    MockAdtSession mock;

    CreateObjectParams params;
    params.object_type = "UNKNOWN/XX";
    params.name = "ZFOO";
    params.package_name = "ZTEST";
    params.description = "Bad type";

    auto result = CreateObject(mock, params);
    REQUIRE(result.IsErr());
    CHECK(result.Error().message.find("Unknown object type") != std::string::npos);
}

TEST_CASE("CreateObject: HTTP error propagated", "[adt][object]") {
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Err(
        Error{"Post", "", std::nullopt, "timeout", std::nullopt}));

    CreateObjectParams params;
    params.object_type = "CLAS/OC";
    params.name = "ZCL_FAIL";
    params.package_name = "ZTEST";
    params.description = "Fail";

    auto result = CreateObject(mock, params);
    REQUIRE(result.IsErr());
}

TEST_CASE("CreateObject: no transport in URL when not specified", "[adt][object]") {
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {201, {},
         "<program:abapProgram xmlns:adtcore=\"http://www.sap.com/adt/core\" "
         "adtcore:name=\"ZTEST_PROG\" adtcore:type=\"PROG/P\" "
         "adtcore:uri=\"/sap/bc/adt/programs/programs/ztest_prog\"/>"}));

    CreateObjectParams params;
    params.object_type = "PROG/P";
    params.name = "ZTEST_PROG";
    params.package_name = "$TMP";
    params.description = "Test program";

    auto result = CreateObject(mock, params);
    REQUIRE(result.IsOk());

    auto& call = mock.PostCalls()[0];
    CHECK(call.path.find("corrNr") == std::string::npos);
}

// ===========================================================================
// DeleteObject
// ===========================================================================

TEST_CASE("DeleteObject: sends DELETE with lock handle", "[adt][object]") {
    MockAdtSession mock;
    auto uri = ObjectUri::Create("/sap/bc/adt/oo/classes/ZCL_TEST").Value();
    auto handle = LockHandle::Create("my_lock_handle").Value();
    mock.EnqueueDelete(Result<HttpResponse, Error>::Ok({200, {}, ""}));

    auto result = DeleteObject(mock, uri, handle);
    REQUIRE(result.IsOk());

    REQUIRE(mock.DeleteCallCount() == 1);
    auto& call = mock.DeleteCalls()[0];
    CHECK(call.path.find("lockHandle=my_lock_handle") != std::string::npos);
}

TEST_CASE("DeleteObject: includes transport number when provided", "[adt][object]") {
    MockAdtSession mock;
    auto uri = ObjectUri::Create("/sap/bc/adt/oo/classes/ZCL_TEST").Value();
    auto handle = LockHandle::Create("handle123").Value();
    mock.EnqueueDelete(Result<HttpResponse, Error>::Ok({204, {}, ""}));

    auto result = DeleteObject(mock, uri, handle, "NPLK900001");
    REQUIRE(result.IsOk());

    auto& call = mock.DeleteCalls()[0];
    CHECK(call.path.find("corrNr=NPLK900001") != std::string::npos);
}

TEST_CASE("DeleteObject: HTTP error propagated", "[adt][object]") {
    MockAdtSession mock;
    auto uri = ObjectUri::Create("/sap/bc/adt/oo/classes/ZCL_TEST").Value();
    auto handle = LockHandle::Create("h").Value();
    mock.EnqueueDelete(Result<HttpResponse, Error>::Err(
        Error{"Delete", "", std::nullopt, "connection refused", std::nullopt}));

    auto result = DeleteObject(mock, uri, handle);
    REQUIRE(result.IsErr());
}

TEST_CASE("DeleteObject: unexpected status code returns error", "[adt][object]") {
    MockAdtSession mock;
    auto uri = ObjectUri::Create("/sap/bc/adt/oo/classes/ZCL_TEST").Value();
    auto handle = LockHandle::Create("h").Value();
    mock.EnqueueDelete(Result<HttpResponse, Error>::Ok({500, {}, ""}));

    auto result = DeleteObject(mock, uri, handle);
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status.value() == 500);
}

TEST_CASE("CreateObject: 400 Enter a description adds hint for --description flag", "[adt][object]") {
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok(
        {400, {}, "<exc:message>Enter a description</exc:message>"}));

    CreateObjectParams params;
    params.object_type = "CLAS/OC";
    params.name = "ZCL_TEST";
    params.package_name = "$TMP";

    auto result = CreateObject(mock, params);
    REQUIRE(result.IsErr());
    CHECK(result.Error().http_status == 400);
    REQUIRE(result.Error().hint.has_value());
    CHECK(result.Error().hint->find("--description") != std::string::npos);
}

TEST_CASE("CreateObject: the constructed URI encodes a namespaced name", "[adt][object]") {
    // #133: no URI in the answer, so it is built from the name.
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({201, {}, ""}));
    CreateObjectParams params;
    params.object_type = "CLAS/OC";
    params.name = "/ACME/CL_X";
    params.package_name = "$TMP";
    params.description = "x";
    auto result = CreateObject(mock, params);
    REQUIRE(result.IsOk());
    CHECK(result.Value().Value() == "/sap/bc/adt/oo/classes/%2Facme%2Fcl_x");
}

TEST_CASE("CreateObject: a refused format is named", "[adt][object]") {
    // #133: an older release knows another version of the service binding.
    MockAdtSession mock;
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({415, {}, ""}));
    CreateObjectParams params;
    params.object_type = "SRVD/SRV";
    params.name = "ZSD";
    params.package_name = "$TMP";
    params.description = "x";
    auto result = CreateObject(mock, params);
    REQUIRE(result.IsErr());
    CHECK(result.Error().message.find("application/vnd.sap.adt.ddic.srvd.v1+xml") !=
          std::string::npos);
}

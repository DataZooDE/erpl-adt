#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/cli/command_executor.hpp>
#include <erpl_adt/adt/activation.hpp>

#include "../../test/mocks/mock_adt_session.hpp"

#include <fstream>
#include <sstream>
#include <string>

using namespace erpl_adt;
using namespace erpl_adt::testing;

namespace {

// Fixture XML for a successful lock (matches the SAP ABAP XML format used in other tests).
const char* kLockXml = R"(<?xml version="1.0" encoding="UTF-8"?>
<asx:abap xmlns:asx="http://www.sap.com/abapxml">
  <asx:values>
    <DATA>
      <LOCK_HANDLE>lock_handle_abc123</LOCK_HANDLE>
      <CORRNR>NPLK900001</CORRNR>
      <CORRUSER>DEVELOPER</CORRUSER>
      <CORRTEXT>Test transport</CORRTEXT>
      <IS_LOCAL>X</IS_LOCAL>
    </DATA>
  </asx:values>
</asx:abap>)";

// Activation success response, captured from A4H: no messages, and the
// properties say the activation ran.
const char* kActivationXml = R"(<?xml version="1.0" encoding="utf-8"?><chkl:messages xmlns:chkl="http://www.sap.com/abapxml/checklist"><chkl:properties checkExecuted="true" activationExecuted="true" generationExecuted="true"/></chkl:messages>)";

const std::string kSourceUri = "/sap/bc/adt/oo/classes/zcl_test/source/main";
const std::string kObjectUri  = "/sap/bc/adt/oo/classes/zcl_test";
const std::string kOriginal   = "CLASS zcl_test DEFINITION PUBLIC.\nENDCLASS.\n";
const std::string kModified   = "CLASS zcl_test DEFINITION PUBLIC.\n* changed\nENDCLASS.\n";

// An editor fn that does nothing (simulates closing without saving).
SourceEditorFn NoOpEditor() {
    return [](const std::string&) -> int { return 0; };
}

// An editor fn that overwrites the temp file with new content.
SourceEditorFn ReplacingEditor(const std::string& new_content) {
    return [new_content](const std::string& path) -> int {
        std::ofstream out(path);
        out << new_content;
        return 0;
    };
}

// An editor that stores `content`, remembers the file and exits with `code`.
SourceEditorFn RecordingEditor(const std::string& content, std::string* path, int code = 0) {
    return [content, path, code](const std::string& file) -> int {
        *path = file;
        std::ofstream out(file);
        out << content;
        return code;
    };
}

// The text of the file, then deletes it. Empty when there is none.
std::string TakeFile(const std::string& path) {
    std::ostringstream text;
    {
        std::ifstream in(path);
        if (!in) return "";
        text << in.rdbuf();
    }
    std::remove(path.c_str());
    return text.str();
}

} // anonymous namespace

// ===========================================================================
// No-change path
// ===========================================================================

TEST_CASE("RunSourceEdit: no-change exits 0 without writing", "[source][edit]") {
    MockAdtSession mock;
    // Only a GET for ReadSource — no PUT or lock POST.
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, kOriginal}));

    std::ostringstream out, err;
    int rc = RunSourceEdit(mock, kSourceUri, std::nullopt, false, false,
                           NoOpEditor(), out, err);

    CHECK(rc == 0);
    CHECK(mock.GetCallCount() == 1);
    CHECK(mock.PostCallCount() == 0);  // No lock POST.
    CHECK(mock.PutCallCount() == 0);   // No source PUT.
    CHECK(out.str().find("No changes") != std::string::npos);
}

// ===========================================================================
// Changed path
// ===========================================================================

TEST_CASE("RunSourceEdit: changed content triggers write", "[source][edit]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, kOriginal}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, kLockXml}));  // Lock.
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok({200, {}, ""}));         // Write.
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({204, {}, ""}));        // Unlock.

    std::ostringstream out, err;
    int rc = RunSourceEdit(mock, kSourceUri, std::nullopt, false, false,
                           ReplacingEditor(kModified), out, err);

    CHECK(rc == 0);
    CHECK(mock.GetCallCount() == 1);
    CHECK(mock.PutCallCount() == 1);
    // PUT body contains the modified source.
    REQUIRE(mock.PutCalls().size() == 1);
    CHECK(mock.PutCalls()[0].body == kModified);
}

// ===========================================================================
// Write error path
// ===========================================================================

TEST_CASE("RunSourceEdit: write error returns non-zero exit code", "[source][edit]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, kOriginal}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, kLockXml}));  // Lock OK.
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok({409, {}, "Locked by other user"}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({204, {}, ""}));        // Unlock.

    std::ostringstream out, err;
    std::string path;
    int rc = RunSourceEdit(mock, kSourceUri, std::nullopt, false, false,
                           RecordingEditor(kModified, &path), out, err);

    CHECK(rc != 0);
    CHECK(err.str().find("409") != std::string::npos);
    CHECK(mock.PutCallCount() == 1);
    TakeFile(path);  // kept for the user
}

// ===========================================================================
// --no-write flag
// ===========================================================================

TEST_CASE("RunSourceEdit: --no-write skips write even when content changed", "[source][edit]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, kOriginal}));
    // No lock/write enqueued — if write is attempted the mock will return an error.

    std::ostringstream out, err;
    std::string path;
    int rc = RunSourceEdit(mock, kSourceUri, std::nullopt, false,
                           /*no_write=*/true,
                           RecordingEditor(kModified, &path), out, err);

    CHECK(rc == 0);
    CHECK(mock.PutCallCount() == 0);
    CHECK(mock.PostCallCount() == 0);
    TakeFile(path);  // kept for the user
}

// ===========================================================================
// --activate flag
// ===========================================================================

TEST_CASE("RunSourceEdit: --activate calls ActivateObject after write", "[source][edit]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, kOriginal}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, kLockXml}));        // Lock.
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok({200, {}, ""}));               // Write.
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({204, {}, ""}));              // Unlock.
    // ActivateObject fetches a CSRF token, then POSTs.
    mock.EnqueueCsrfToken(Result<std::string, Error>::Ok(std::string("csrf-tok")));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, kActivationXml}));  // Activate.

    std::ostringstream out, err;
    int rc = RunSourceEdit(mock, kSourceUri, std::nullopt, /*activate=*/true, false,
                           ReplacingEditor(kModified), out, err);

    CHECK(rc == 0);
    // POST count: lock + unlock + activate = 3.
    CHECK(mock.PostCallCount() == 3);
    CHECK(out.str().find("Activated") != std::string::npos);
}

// A failed activation is a failure (#75): exit 5 and SAP's messages on err,
// never "Activated". Response captured from A4H for an undeclared variable.
TEST_CASE("RunSourceEdit: --activate reports a failed activation with exit 5",
          "[source][edit]") {
    std::string here = __FILE__;
    here = here.substr(0, here.find_last_of("/\\"));            // test/adt
    const auto test_root = here.substr(0, here.find_last_of("/\\"));  // test
    std::ifstream in(test_root + "/testdata/activation_failed_response.xml");
    REQUIRE(in.good());
    std::stringstream failed_xml;
    failed_xml << in.rdbuf();

    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, kOriginal}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, kLockXml}));        // Lock.
    mock.EnqueuePut(Result<HttpResponse, Error>::Ok({200, {}, ""}));               // Write.
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({204, {}, ""}));              // Unlock.
    mock.EnqueueCsrfToken(Result<std::string, Error>::Ok(std::string("csrf-tok")));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, failed_xml.str()}));  // Activate.

    std::ostringstream out, err;
    int rc = RunSourceEdit(mock, kSourceUri, std::nullopt, /*activate=*/true, false,
                           ReplacingEditor(kModified), out, err);

    CHECK(rc == 5);
    CHECK(out.str().find("Activated") == std::string::npos);
    CHECK(err.str().find("LV_UNDECLARED_X") != std::string::npos);
}

// ===========================================================================
// ReadSource error path
// ===========================================================================

// #133: the temp file was deleted before the write; a lock conflict, a missing
// transport or a timeout lost the user's work.
TEST_CASE("RunSourceEdit: a failed write keeps the edit and names its file", "[source][edit]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, kOriginal}));
    mock.EnqueuePost(Result<HttpResponse, Error>::Ok({403, {}, "User X is currently editing"}));
    std::ostringstream out, err;
    std::string path;
    CHECK(RunSourceEdit(mock, kSourceUri, std::nullopt, false, false,
                        RecordingEditor(kModified, &path), out, err) != 0);
    CHECK(err.str().find(path) != std::string::npos);
    CHECK(TakeFile(path) == kModified);
}

TEST_CASE("RunSourceEdit: an editor that fails keeps a changed file only", "[source][edit]") {
    for (const bool changed : {true, false}) {
        MockAdtSession mock;
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, kOriginal}));
        std::ostringstream out, err;
        std::string path;
        CHECK(RunSourceEdit(mock, kSourceUri, std::nullopt, false, false,
                            RecordingEditor(changed ? kModified : kOriginal, &path, 1), out,
                            err) == 99);
        CHECK((err.str().find(path) != std::string::npos) == changed);
        CHECK(TakeFile(path) == (changed ? kModified : ""));
    }
}

TEST_CASE("RunSourceEdit: --no-write keeps the edit and names its file", "[source][edit]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, kOriginal}));
    std::ostringstream out, err;
    std::string path;
    CHECK(RunSourceEdit(mock, kSourceUri, std::nullopt, false, /*no_write=*/true,
                        RecordingEditor(kModified, &path), out, err) == 0);
    CHECK(out.str().find(path) != std::string::npos);
    CHECK(TakeFile(path) == kModified);
}

// #133: `source edit --json` printed text. Every way out is one JSON document.
TEST_CASE("RunSourceEdit: JSON mode prints one document per outcome", "[source][edit]") {
    struct Case {
        std::string content;
        bool no_write;
        bool activate;
        bool written;
    };
    for (const auto& c : {Case{kOriginal, false, false, false}, Case{kModified, true, false, false},
                          Case{kModified, false, false, true}, Case{kModified, false, true, true}}) {
        CAPTURE(c.no_write, c.activate, c.written);
        MockAdtSession mock;
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, kOriginal}));
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, kLockXml}));
        mock.EnqueuePut(Result<HttpResponse, Error>::Ok({200, {}, ""}));
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok({204, {}, ""}));
        mock.EnqueueCsrfToken(Result<std::string, Error>::Ok(std::string("csrf-tok")));
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, kActivationXml}));
        std::ostringstream out, err;
        std::string path;
        CHECK(RunSourceEdit(mock, kSourceUri, std::nullopt, c.activate, c.no_write,
                            RecordingEditor(c.content, &path), out, err, /*json_mode=*/true) == 0);
        const auto j = nlohmann::json::parse(out.str());
        CHECK(j["success"] == true);
        CHECK(j.contains("message"));
        CHECK(j.contains("written") == c.written);
        CHECK(j.contains("activation") == c.activate);
        CHECK(j.contains("kept") == c.no_write);
        if (c.no_write) CHECK(j["kept"] == path);
        CHECK(err.str().empty());
        TakeFile(path);
    }
}

TEST_CASE("RunSourceEdit: no file is left behind when it is not needed", "[source][edit]") {
    for (const bool changed : {true, false}) {
        MockAdtSession mock;
        mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, kOriginal}));
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok({200, {}, kLockXml}));
        mock.EnqueuePut(Result<HttpResponse, Error>::Ok({200, {}, ""}));
        mock.EnqueuePost(Result<HttpResponse, Error>::Ok({204, {}, ""}));
        std::ostringstream out, err;
        std::string path;
        CHECK(RunSourceEdit(mock, kSourceUri, std::nullopt, false, false,
                            RecordingEditor(changed ? kModified : kOriginal, &path), out,
                            err) == 0);
        CHECK_FALSE(std::ifstream(path).good());
    }
}

TEST_CASE("RunSourceEdit: read error returns non-zero exit code", "[source][edit]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({404, {}, "not found"}));

    std::ostringstream out, err;
    int rc = RunSourceEdit(mock, kSourceUri, std::nullopt, false, false,
                           NoOpEditor(), out, err);

    CHECK(rc != 0);
    CHECK(mock.PostCallCount() == 0);
    CHECK(mock.PutCallCount() == 0);
    CHECK(err.str().find("404") != std::string::npos);
}

// ===========================================================================
// Editor failure paths (4l4)
// ===========================================================================

TEST_CASE("RunSourceEdit: editor non-zero exit returns 99 without writing", "[source][edit]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, kOriginal}));
    // No lock/write expected — editor failure must short-circuit before write.

    SourceEditorFn failing_editor = [](const std::string&) -> int { return 1; };

    std::ostringstream out, err;
    int rc = RunSourceEdit(mock, kSourceUri, std::nullopt, false, false,
                           failing_editor, out, err);

    CHECK(rc != 0);
    CHECK(mock.PostCallCount() == 0);
    CHECK(mock.PutCallCount() == 0);
    CHECK(err.str().find("non-zero") != std::string::npos);
}

TEST_CASE("RunSourceEdit: unreadable temp file returns 99 without writing", "[source][edit]") {
    MockAdtSession mock;
    mock.EnqueueGet(Result<HttpResponse, Error>::Ok({200, {}, kOriginal}));

    // Editor deletes the temp file, simulating a readback failure.
    SourceEditorFn deleting_editor = [](const std::string& path) -> int {
        std::remove(path.c_str());
        return 0;
    };

    std::ostringstream out, err;
    int rc = RunSourceEdit(mock, kSourceUri, std::nullopt, false, false,
                           deleting_editor, out, err);

    CHECK(rc != 0);
    CHECK(mock.PostCallCount() == 0);
    CHECK(mock.PutCallCount() == 0);
    CHECK(err.str().find("Cannot read back") != std::string::npos);
}

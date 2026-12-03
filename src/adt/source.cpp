#include <erpl_adt/core/url.hpp>
#include <erpl_adt/adt/source.hpp>
#include <erpl_adt/adt/object_exists.hpp>
#include "adt_utils.hpp"
#include "atom_parser.hpp"
#include "xml_utils.hpp"

#include <tinyxml2.h>

#include <cstdlib>
#include <optional>
#include <algorithm>
#include <string>
#include <string_view>

namespace erpl_adt {

namespace {

// The position of "/includes/" in a class section URI
// (/sap/bc/adt/oo/classes/<name>/includes/<section>), or npos. Only classes
// have such sections: /programs/includes/<name> and
// /functions/groups/<group>/includes/<name> are objects of their own (#133).
std::size_t ClassSectionPos(std::string_view uri) {
    constexpr std::string_view kClasses = "/oo/classes/";
    constexpr std::string_view kIncludes = "/includes/";
    const auto classes = uri.find(kClasses);
    if (classes == std::string_view::npos) {
        return std::string_view::npos;
    }
    const auto name_end = uri.find('/', classes + kClasses.size());
    if (name_end == std::string_view::npos ||
        uri.substr(name_end, kIncludes.size()) != kIncludes) {
        return std::string_view::npos;
    }
    return name_end;
}

} // anonymous namespace

std::optional<std::string> DeriveObjectUriFromSourceUri(
    std::string_view source_uri) {
    auto pos = source_uri.find("/source/");
    if (pos == std::string_view::npos) {
        pos = ClassSectionPos(source_uri);
    }
    if (pos == std::string_view::npos) {
        return std::nullopt;
    }
    return std::string(source_uri.substr(0, pos));
}

namespace {

// Parse "start=42,5" from a URI fragment like "/path#start=42,5"
void ParsePosition(const std::string& uri, int& line, int& offset) {
    const auto position = adt_utils::ParseUriStartPosition(uri);
    line = position ? position->first : 0;
    offset = position ? position->second : 0;
}

Result<std::vector<SyntaxMessage>, Error> ParseCheckResponse(
    std::string_view xml) {
    tinyxml2::XMLDocument doc;
    if (auto parse_error = adt_utils::ParseXmlOrError(
            doc, xml, "CheckSyntax", "",
            "Failed to parse check response XML")) {
        return Result<std::vector<SyntaxMessage>, Error>::Err(
            std::move(*parse_error));
    }

    std::vector<SyntaxMessage> messages;

    auto* root = doc.RootElement();
    const auto not_checked = [](const std::string& reason) {
        return Result<std::vector<SyntaxMessage>, Error>::Err(Error{
            "CheckSyntax", "", std::nullopt, "The syntax was not checked: " + reason,
            std::nullopt, ErrorCategory::CheckError});
    };
    if (!atom_parser::HasLocalName(root, "checkRunReports")) {
        return not_checked("the answer is not a check report");
    }
    if (!atom_parser::FirstChildByLocalName(root, "checkReport")) {
        return not_checked("SAP reported no check for this object");
    }

    // Navigate: checkRunReports > checkReport > checkMessageList > checkMessage
    for (auto* report = root->FirstChildElement(); report;
         report = report->NextSiblingElement()) {
        // No messages means clean only with status "processed". "notProcessed"
        // is what A4H answers for an include without a main program.
        const auto status = xml_utils::AttrAny(report, "chkrun:status", "status");
        if (!status.empty() && status != "processed") {
            const auto text = xml_utils::AttrAny(report, "chkrun:statusText", "statusText");
            return not_checked(text.empty() ? "status " + status : text);
        }
        for (auto* msg_list = report->FirstChildElement(); msg_list;
             msg_list = msg_list->NextSiblingElement()) {
            for (auto* msg = msg_list->FirstChildElement(); msg;
                 msg = msg->NextSiblingElement()) {
                SyntaxMessage sm;

                auto* type_attr = msg->Attribute("chkrun:type");
                if (!type_attr) type_attr = msg->Attribute("type");
                sm.type = type_attr ? type_attr : "";

                auto* text_attr = msg->Attribute("chkrun:shortText");
                if (!text_attr) text_attr = msg->Attribute("shortText");
                sm.text = text_attr ? text_attr : "";

                auto* uri_attr = msg->Attribute("chkrun:uri");
                if (!uri_attr) uri_attr = msg->Attribute("uri");
                sm.uri = uri_attr ? uri_attr : "";

                ParsePosition(sm.uri, sm.line, sm.offset);

                messages.push_back(std::move(sm));
            }
        }
    }

    return Result<std::vector<SyntaxMessage>, Error>::Ok(std::move(messages));
}

// A class source section is a class include when its URI carries an
// `/includes/<type>` segment (testclasses, definitions, implementations,
// macros). Returns the include type, or nullopt for /source/main sections.
std::optional<std::string> ClassIncludeType(const std::string& source_uri) {
    const auto pos = ClassSectionPos(source_uri);
    if (pos == std::string_view::npos) {
        return std::nullopt;
    }
    auto type = source_uri.substr(pos + std::string_view("/includes/").size());
    // Drop any trailing query/fragment, just in case.
    type = type.substr(0, type.find_first_of("?#/"));
    if (type.empty()) {
        return std::nullopt;
    }
    return type;
}

// CreateClassInclude — POST to materialize a class include so it has an
// inactive version that source can subsequently be written to. ADT requires
// this for includes that do not yet exist; without it SAP rejects the source
// PUT with "<include> does not have any inactive version" (HTTP 500).
//
// Endpoint: POST {classUri}/includes?lockHandle={h}[&corrNr={tr}]
// Body: <class:abapClassInclude .. class:includeType="{type}"/>
Result<void, Error> CreateClassInclude(
    IAdtSession& session,
    const std::string& class_uri,
    const std::string& include_type,
    const LockHandle& lock_handle,
    const std::optional<std::string>& transport_number) {
    auto url = class_uri + "/includes?lockHandle=" + lock_handle.Value();
    if (transport_number) {
        url += "&corrNr=" + UrlEncode(*transport_number);
    }

    const std::string body =
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
        "<class:abapClassInclude"
        " xmlns:class=\"http://www.sap.com/adt/oo/classes\""
        " xmlns:adtcore=\"http://www.sap.com/adt/core\""
        " adtcore:name=\"dummy\" class:includeType=\"" + include_type + "\"/>";

    auto response = session.Post(url, body, "application/*");
    if (response.IsErr()) {
        return Result<void, Error>::Err(std::move(response).Error());
    }
    const auto& http = response.Value();
    if (http.status_code != 200 && http.status_code != 201) {
        return Result<void, Error>::Err(Error::FromHttpStatus(
            "CreateClassInclude", class_uri, http.status_code, http.body));
    }
    return Result<void, Error>::Ok();
}

} // anonymous namespace

// ---------------------------------------------------------------------------
// ReadSource
// ---------------------------------------------------------------------------
Result<std::string, Error> ReadSource(
    IAdtSession& session,
    const std::string& source_uri,
    const std::string& version) {
    auto url = source_uri;
    if (!version.empty()) {
        url += (url.find('?') != std::string::npos ? "&version=" : "?version=") + version;
    }

    HttpHeaders headers;
    headers["Accept"] = "text/plain";

    auto response = session.Get(url, headers);
    if (response.IsErr()) {
        return Result<std::string, Error>::Err(std::move(response).Error());
    }

    const auto& http = response.Value();
    if (http.status_code != 200) {
        return Result<std::string, Error>::Err(
            Error::FromHttpStatus("ReadSource", source_uri, http.status_code, http.body));
    }

    return Result<std::string, Error>::Ok(http.body);
}

// ---------------------------------------------------------------------------
// WriteSource
// ---------------------------------------------------------------------------
Result<void, Error> WriteSource(
    IAdtSession& session,
    const std::string& source_uri,
    const std::string& source,
    const LockHandle& lock_handle,
    const std::optional<std::string>& transport_number) {
    auto url = source_uri + "?lockHandle=" + lock_handle.Value();
    if (transport_number) {
        url += "&corrNr=" + UrlEncode(*transport_number);
    }

    auto response = session.Put(url, source, "text/plain; charset=utf-8");
    if (response.IsErr()) {
        return Result<void, Error>::Err(std::move(response).Error());
    }

    // First-time write to a class include (testclasses, definitions, ...):
    // SAP rejects the PUT with "<include> does not have any inactive version"
    // because the include object does not exist yet. Eclipse ADT POST-creates
    // the include first; mirror that, then retry the write once. Only possible
    // when we hold a lock handle (auto-lock / explicit-handle paths).
    {
        const auto& put = response.Value();
        if (put.status_code == 500 &&
            put.body.find("does not have any inactive version") !=
                std::string::npos) {
            auto include_type = ClassIncludeType(source_uri);
            auto class_uri = DeriveObjectUriFromSourceUri(source_uri);
            if (include_type && class_uri) {
                auto created = CreateClassInclude(
                    session, *class_uri, *include_type, lock_handle,
                    transport_number);
                if (created.IsErr()) {
                    return Result<void, Error>::Err(std::move(created).Error());
                }
                response = session.Put(url, source, "text/plain; charset=utf-8");
                if (response.IsErr()) {
                    return Result<void, Error>::Err(std::move(response).Error());
                }
            }
        }
    }

    const auto& http = response.Value();
    if (http.status_code != 200 && http.status_code != 204) {
        if (http.status_code == 423 &&
            http.body.find("invalid lock handle") != std::string::npos) {
            auto err = Error::FromHttpStatus("WriteSource", source_uri, http.status_code, http.body);
            err.hint =
                "Lock handle is invalid or the session context was lost between requests. "
                "On SAP systems older than 7.51, the server may not maintain stateful sessions. "
                "Install the stateful session enhancement on your SAP system: "
                "https://github.com/marcellourbani/abapfs_extensions";
            return Result<void, Error>::Err(std::move(err));
        }
        return Result<void, Error>::Err(
            Error::FromHttpStatus("WriteSource", source_uri, http.status_code, http.body));
    }

    return Result<void, Error>::Ok();
}

// ---------------------------------------------------------------------------
// WriteSourceOptimistic
// ---------------------------------------------------------------------------
Result<void, Error> WriteSourceOptimistic(
    IAdtSession& session,
    const std::string& source_uri,
    const std::string& source,
    const std::optional<std::string>& transport_number) {
    std::string url = source_uri;
    if (transport_number) {
        url += "?corrNr=" + UrlEncode(*transport_number);
    }

    auto response = session.Put(url, source, "text/plain; charset=utf-8");
    if (response.IsErr()) {
        return Result<void, Error>::Err(std::move(response).Error());
    }

    const auto& http = response.Value();
    if (http.status_code != 200 && http.status_code != 204) {
        return Result<void, Error>::Err(
            Error::FromHttpStatus("WriteSourceOptimistic", source_uri, http.status_code, http.body));
    }

    return Result<void, Error>::Ok();
}

bool SyntaxHasError(const std::vector<SyntaxMessage>& messages) {
    return std::any_of(messages.begin(), messages.end(), [](const SyntaxMessage& m) {
        return m.type == "E" || m.type == "A" || m.type == "X";
    });
}

// ---------------------------------------------------------------------------
// CheckSyntax
// ---------------------------------------------------------------------------
Result<std::vector<SyntaxMessage>, Error> CheckSyntax(
    IAdtSession& session,
    const std::string& source_uri,
    const std::string& version) {
    if (version != "active" && version != "inactive") {
        return Result<std::vector<SyntaxMessage>, Error>::Err(Error{
            "CheckSyntax", source_uri, std::nullopt,
            "Invalid version '" + version + "'. Valid values: active, inactive",
            std::nullopt, ErrorCategory::Validation});
    }
    // A check run against an object that is not there answers with an empty
    // message list, which reads as "no syntax errors". Same trap as the ATC
    // and test runs: establish that the object exists first.
    {
        // The check takes a source URI (".../source/main"); the object it
        // belongs to is its parent.
        auto object_uri = source_uri;
        const auto source_pos = object_uri.rfind("/source/");
        if (source_pos != std::string::npos) {
            object_uri.erase(source_pos);
        }
        if (auto missing = EnsureObjectExists(session, object_uri, "CheckSyntax",
                                              "Object " + object_uri);
            missing.IsErr()) {
            return Result<std::vector<SyntaxMessage>, Error>::Err(
                std::move(missing).Error());
        }
    }

    std::string body =
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<chkrun:checkObjectList xmlns:chkrun=\"http://www.sap.com/adt/checkrun\"\n"
        "  xmlns:adtcore=\"http://www.sap.com/adt/core\">\n"
        "  <chkrun:checkObject adtcore:uri=\"" + adt_utils::XmlEscape(source_uri) + "\" chkrun:version=\"" + version + "\"/>\n"
        "</chkrun:checkObjectList>\n";

    auto response = session.Post(
        "/sap/bc/adt/checkruns?reporters=abapCheckRun",
        body, "application/*");
    if (response.IsErr()) {
        return Result<std::vector<SyntaxMessage>, Error>::Err(
            std::move(response).Error());
    }

    const auto& http = response.Value();
    if (http.status_code != 200) {
        return Result<std::vector<SyntaxMessage>, Error>::Err(
            Error::FromHttpStatus("CheckSyntax", source_uri, http.status_code, http.body));
    }

    return ParseCheckResponse(http.body);
}

} // namespace erpl_adt

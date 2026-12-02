#include <erpl_adt/adt/checks.hpp>
#include "adt_utils.hpp"
#include "atom_parser.hpp"

#include <erpl_adt/adt/object_exists.hpp>
#include <erpl_adt/adt/source.hpp>
#include <erpl_adt/core/url.hpp>
#include <tinyxml2.h>

#include <algorithm>
#include <cstdlib>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>

namespace erpl_adt {

namespace {

// Attribute value by local name, ignoring the namespace prefix.
std::string AttrByLocalName(const tinyxml2::XMLElement* el,
                            std::string_view local_name) {
    for (auto* a = el->FirstAttribute(); a; a = a->Next()) {
        if (atom_parser::LocalName(a->Name()) == local_name) {
            return a->Value();
        }
    }
    return {};
}

// SAP pads some message titles with a trailing blank and newline.
std::string Trim(const std::string& s) {
    const auto first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const auto last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

// A failed step with SAP's reason. What is no connection, authorization or
// not-found problem stays a check error (exit 8).
Error AtcHttpError(const std::string& url, const std::string& what, const HttpResponse& http) {
    auto error = Error::FromHttpStatus("RunAtcCheck", url, http.status_code, http.body);
    error.message = what + ": " + error.message;
    if (error.category == ErrorCategory::Internal) error.category = ErrorCategory::CheckError;
    return error;
}

// One atcinfo:info of an ATC answer, e.g. TOOL_FAILURE "Check not executable,
// due to missing prerequisites" or FINDING_STATS "4,0,1" (priority 1, 2, 3).
struct AtcInfo {
    std::string type;
    std::string description;
};

std::vector<AtcInfo> ParseInfos(const tinyxml2::XMLElement* root) {
    std::vector<AtcInfo> out;
    const auto* infos = atom_parser::FirstChildByLocalName(root, "infos");
    for (auto* info = infos ? infos->FirstChildElement() : nullptr; info;
         info = info->NextSiblingElement()) {
        out.push_back({atom_parser::ChildTextByLocalName(info, "type"),
                       atom_parser::ChildTextByLocalName(info, "description")});
    }
    return out;
}

// Sum of FINDING_STATS, or nullopt when the description is no list of numbers.
std::optional<int> CountedFindings(const std::string& stats) {
    if (stats.empty() || stats.find_first_not_of("0123456789,") != std::string::npos) {
        return std::nullopt;
    }
    int sum = 0;
    std::istringstream in(stats);
    for (std::string part; std::getline(in, part, ',');) sum += std::atoi(part.c_str());
    return sum;
}

void AddOnce(std::vector<std::string>& list, std::string text) {
    if (std::find(list.begin(), list.end(), text) == list.end()) list.push_back(std::move(text));
}

void AddFailures(const std::vector<AtcInfo>& infos, std::vector<std::string>& warnings) {
    for (const auto& info : infos) {
        if (info.type == "TOOL_FAILURE") {
            AddOnce(warnings, "Not every check of the variant ran: " + info.description);
        }
    }
}

Result<std::string, Error> CreateWorklist(
    IAdtSession& session,
    const std::string& check_variant) {
    auto url = "/sap/bc/adt/atc/worklists?checkVariant=" + UrlEncode(check_variant);

    auto response = session.Post(url, "", "application/xml");
    if (response.IsErr()) {
        return Result<std::string, Error>::Err(std::move(response).Error());
    }

    const auto& http = response.Value();
    if (http.status_code != 200 && http.status_code != 201) {
        return Result<std::string, Error>::Err(
            AtcHttpError(url, "Failed to create ATC worklist", http));
    }

    // Response body is the worklist ID.
    auto id = http.body;
    // Trim whitespace.
    while (!id.empty() && (id.back() == '\n' || id.back() == '\r' || id.back() == ' ')) {
        id.pop_back();
    }
    if (id.empty() || id.find('<') != std::string::npos) {
        return Result<std::string, Error>::Err(Error{
            "RunAtcCheck", url, std::nullopt,
            "No worklist ID in the response", std::nullopt,
            ErrorCategory::CheckError});
    }

    return Result<std::string, Error>::Ok(std::move(id));
}

// Starts the run and adds what its answer says about it to `result`; returns
// the number of findings SAP counted, if it says so.
Result<std::optional<int>, Error> CreateRun(
    IAdtSession& session,
    const std::string& worklist_id,
    const std::string& object_uri,
    AtcResult& result) {
    using R = Result<std::optional<int>, Error>;
    auto url = "/sap/bc/adt/atc/runs?worklistId=" + UrlEncode(worklist_id);

    std::string body =
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<atc:run maximumVerdicts=\"100\" xmlns:atc=\"http://www.sap.com/adt/atc\">\n"
        "  <objectSets xmlns:adtcore=\"http://www.sap.com/adt/core\">\n"
        "    <objectSet kind=\"inclusive\">\n"
        "      <adtcore:objectReferences>\n"
        "        <adtcore:objectReference adtcore:uri=\"" + adt_utils::XmlEscape(object_uri) + "\"/>\n"
        "      </adtcore:objectReferences>\n"
        "    </objectSet>\n"
        "  </objectSets>\n"
        "</atc:run>\n";

    auto response = session.Post(url, body, "application/xml");
    if (response.IsErr()) {
        return R::Err(std::move(response).Error());
    }

    const auto& http = response.Value();
    if (http.status_code != 200 && http.status_code != 201) {
        return R::Err(AtcHttpError(url, "Failed to create ATC run", http));
    }

    std::optional<int> counted;
    tinyxml2::XMLDocument doc;
    if (doc.Parse(http.body.data(), http.body.size()) == tinyxml2::XML_SUCCESS) {
        const auto infos = ParseInfos(doc.RootElement());
        AddFailures(infos, result.warnings);
        for (const auto& info : infos) {
            if (info.type == "FINDING_STATS") counted = CountedFindings(info.description);
        }
    }
    return R::Ok(counted);
}

Result<std::vector<AtcFinding>, Error> GetWorklistFindings(
    IAdtSession& session,
    const std::string& worklist_id,
    AtcResult& result) {
    auto url = "/sap/bc/adt/atc/worklists/" + UrlEncode(worklist_id);

    HttpHeaders headers;
    // Another version is read too (406 otherwise); the root element is checked.
    headers["Accept"] = "application/atc.worklist.v1+xml, application/*;q=0.5";

    auto response = session.Get(url, headers);
    if (response.IsErr()) {
        return Result<std::vector<AtcFinding>, Error>::Err(
            std::move(response).Error());
    }

    const auto& http = response.Value();
    if (http.status_code != 200) {
        return Result<std::vector<AtcFinding>, Error>::Err(
            AtcHttpError(url, "Failed to get ATC worklist results", http));
    }

    // Parse findings from worklist XML.
    tinyxml2::XMLDocument doc;
    if (auto parse_error = adt_utils::ParseXmlOrError(
            doc, http.body, "RunAtcCheck", url,
            "Failed to parse ATC worklist XML",
            ErrorCategory::CheckError)) {
        return Result<std::vector<AtcFinding>, Error>::Err(
            std::move(*parse_error));
    }

    std::vector<AtcFinding> findings;

    auto* root = doc.RootElement();
    if (!atom_parser::HasLocalName(root, "worklist")) {
        return Result<std::vector<AtcFinding>, Error>::Err(Error{
            "RunAtcCheck", url, http.status_code,
            "The answer is not an ATC worklist; it is unknown whether there are findings",
            std::nullopt, ErrorCategory::CheckError});
    }
    AddFailures(ParseInfos(root), result.warnings);
    if (AttrByLocalName(root, "objectSetIsComplete") == "false") {
        AddOnce(result.warnings, "SAP reports an incomplete result.");
    }

    // Navigate to objects > object > findings > finding. SAP prefixes every
    // element and attribute (atcworklist:objects, atcobject:object,
    // atcfinding:finding, atcfinding:priority, ...), so match by local name.
    auto* objects = atom_parser::FirstChildByLocalName(root, "objects");
    if (!objects) objects = root; // fallback to root level

    for (auto* obj = objects->FirstChildElement(); obj;
         obj = obj->NextSiblingElement()) {
        if (!atom_parser::HasLocalName(obj, "object")) continue;
        ++result.checked_objects;
        auto* findings_el = atom_parser::FirstChildByLocalName(obj, "findings");
        if (!findings_el) continue;

        for (auto* f = findings_el->FirstChildElement(); f;
             f = f->NextSiblingElement()) {
            if (!atom_parser::HasLocalName(f, "finding")) continue;
            AtcFinding finding;
            // The source position an agent jumps to; the finding's own
            // adtcore:uri only names the worklist item.
            finding.uri = AttrByLocalName(f, "location");
            if (finding.uri.empty()) finding.uri = AttrByLocalName(f, "uri");
            finding.priority = std::atoi(AttrByLocalName(f, "priority").c_str());
            finding.check_title = AttrByLocalName(f, "checkTitle");
            finding.message_title = Trim(AttrByLocalName(f, "messageTitle"));
            // The worklist carries no separate message text; the title is it.
            finding.message = finding.message_title;
            findings.push_back(std::move(finding));
        }
    }

    return Result<std::vector<AtcFinding>, Error>::Ok(std::move(findings));
}

constexpr const char* kCustomizingPath = "/sap/bc/adt/atc/customizing";

// The system check variant from the ATC customizing; DEFAULT when the
// customizing cannot be read or names none (older releases).
std::string ResolveSystemVariant(IAdtSession& session) {
    HttpHeaders headers;
    headers["Accept"] = "application/xml";
    auto response = session.Get(kCustomizingPath, headers);
    if (response.IsErr() || response.Value().status_code != 200) {
        return "DEFAULT";
    }
    tinyxml2::XMLDocument doc;
    if (doc.Parse(response.Value().body.data(), response.Value().body.size()) !=
            tinyxml2::XML_SUCCESS ||
        !doc.RootElement()) {
        return "DEFAULT";
    }
    const auto* props = atom_parser::FirstChildByLocalName(doc.RootElement(), "properties");
    for (auto* p = props ? props->FirstChildElement() : nullptr; p;
         p = p->NextSiblingElement()) {
        if (atom_parser::HasLocalName(p, "property") &&
            AttrByLocalName(p, "name") == "systemCheckVariant") {
            auto value = AttrByLocalName(p, "value");
            if (!value.empty()) return value;
        }
    }
    return "DEFAULT";
}

// A variant SAP does not know answers 404 with T100 SWB_TOOL/025 ("Error while
// importing object X from the database"). A missing route answers 404 with the
// same exception type; that, and any 404 that proves nothing, is a release
// without the resource: the run goes ahead unchecked, as it always did.
std::optional<Error> EnsureVariantExists(IAdtSession& session,
                                         const std::string& variant) {
    const auto path = "/sap/bc/adt/atc/checkvariants/" + UrlEncode(variant);
    auto response = session.Get(path, HttpHeaders{});
    if (response.IsErr()) {
        return std::move(response).Error();
    }
    const auto& http = response.Value();
    if (http.status_code == 404) {
        auto error = Error::NotFound("RunAtcCheck", path,
                                     "ATC check variant " + variant + " does not exist. "
                                     "Omit --variant to run the system check variant.",
                                     http.body);
        if (error.not_found == NotFoundKind::ObjectMissing) return error;
    }
    return std::nullopt;
}

} // anonymous namespace

// ---------------------------------------------------------------------------
// RunAtcCheck
// ---------------------------------------------------------------------------
Result<AtcResult, Error> RunAtcCheck(
    IAdtSession& session,
    const std::string& given_uri,
    const std::string& check_variant) {
    // SAP runs on objects; a source URI (".../source/main") is answered with 406.
    const auto uri = DeriveObjectUriFromSourceUri(given_uri).value_or(given_uri);
    // An ATC run against a URI that does not exist answers with an empty
    // finding list, which reads exactly like "the object is clean" — the worst
    // possible answer for an agent checking its own edit. Establish that the
    // object is there first.
    if (auto missing = EnsureObjectExists(session, uri, "RunAtcCheck", "Object " + uri);
        missing.IsErr()) {
        return Result<AtcResult, Error>::Err(std::move(missing).Error());
    }

    const auto variant = check_variant.empty() ? ResolveSystemVariant(session)
                                               : check_variant;
    if (auto unknown = EnsureVariantExists(session, variant)) {
        return Result<AtcResult, Error>::Err(std::move(*unknown));
    }

    // Step 1: Create worklist.
    auto worklist_result = CreateWorklist(session, variant);
    if (worklist_result.IsErr()) {
        return Result<AtcResult, Error>::Err(std::move(worklist_result).Error());
    }
    auto worklist_id = std::move(worklist_result).Value();

    AtcResult result;
    result.worklist_id = worklist_id;
    result.variant = variant;

    // Step 2: Create run.
    auto run_result = CreateRun(session, worklist_id, uri, result);
    if (run_result.IsErr()) {
        return Result<AtcResult, Error>::Err(std::move(run_result).Error());
    }

    // Step 3: Get findings.
    auto findings_result = GetWorklistFindings(session, worklist_id, result);
    if (findings_result.IsErr()) {
        return Result<AtcResult, Error>::Err(std::move(findings_result).Error());
    }

    result.findings = std::move(findings_result).Value();
    const auto found = static_cast<int>(result.findings.size());
    if (const auto counted = run_result.Value(); counted && *counted > found) {
        result.warnings.push_back("The worklist holds only " + std::to_string(found) + " of " +
                                  std::to_string(*counted) + " findings SAP counted.");
    }
    if (result.checked_objects == 0) {
        result.warnings.push_back(
            "ATC checked no object: the variant " + variant +
            " has no check for it, or SAP excludes it from checks. This is not a clean result.");
    }
    return Result<AtcResult, Error>::Ok(std::move(result));
}

} // namespace erpl_adt

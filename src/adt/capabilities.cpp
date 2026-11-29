#include <erpl_adt/adt/capabilities.hpp>
#include <tinyxml2.h>
#include <array>

namespace erpl_adt {
namespace {
constexpr std::string_view kApp = "http://www.w3.org/2007/app";

bool ElementIs(const tinyxml2::XMLElement* element, std::string_view local,
               std::string_view ns) {
    if (!element) return false;
    const std::string_view name(element->Name());
    const auto colon = name.find(':');
    if (name.substr(colon == std::string_view::npos ? 0 : colon + 1) != local) return false;
    const auto attribute = colon == std::string_view::npos ? "xmlns" :
                           "xmlns:" + std::string(name.substr(0, colon));
    for (auto* node = element; node; node = node->Parent() ? node->Parent()->ToElement() : nullptr) {
        if (const auto* value = node->Attribute(attribute.c_str())) return value == ns;
    }
    return false;
}

bool HasCollection(const tinyxml2::XMLElement* root) {
    if (!ElementIs(root, "service", kApp)) return false;
    for (auto* workspace = root->FirstChildElement(); workspace; workspace = workspace->NextSiblingElement()) {
        if (!ElementIs(workspace, "workspace", kApp)) continue;
        for (auto* collection = workspace->FirstChildElement(); collection; collection = collection->NextSiblingElement()) {
            const auto* href = collection->Attribute("href");
            if (ElementIs(collection, "collection", kApp) && href && *href) return true;
        }
    }
    return false;
}

// Compare paths only to recognize advertisement, never to choose a destination.
std::string_view PathPart(std::string_view uri) {
    if (uri.substr(0, 7) == "http://" || uri.substr(0, 8) == "https://") {
        const auto path = uri.find('/', uri.find("://") + 3);
        if (path == std::string_view::npos) return {};
        uri.remove_prefix(path);
    }
    return uri.substr(0, uri.find_first_of("?#"));
}

bool Advertised(const tinyxml2::XMLElement* root, std::string_view path) {
    if (!ElementIs(root, "service", kApp)) return false;
    for (auto* workspace = root->FirstChildElement(); workspace; workspace = workspace->NextSiblingElement()) {
        if (!ElementIs(workspace, "workspace", kApp)) continue;
        for (auto* collection = workspace->FirstChildElement(); collection; collection = collection->NextSiblingElement()) {
            const auto* href = collection->Attribute("href");
            if (ElementIs(collection, "collection", kApp) && href && PathPart(href) == path) return true;
        }
    }
    return false;
}

struct Probe {
    const char* id;
    const char* path;
    const char* request;
    const char* accept;
    const char* root;
    const char* ns;
};

bool ValidBody(const Probe& probe, const std::string& body) {
    tinyxml2::XMLDocument document;
    if (document.Parse(body.data(), body.size()) != tinyxml2::XML_SUCCESS) return false;
    if (!ElementIs(document.RootElement(), probe.root, probe.ns)) return false;
    return std::string_view(probe.id) != "bw_discovery" || HasCollection(document.RootElement());
}

CapabilityStatus Classify(int status) {
    if (status == 403) return CapabilityStatus::Forbidden;
    if (status == 405 || status == 501) return CapabilityStatus::Unsupported;
    if (status == 404 || status == 410 || status == 429 || status >= 500) return CapabilityStatus::Unavailable;
    return CapabilityStatus::Unknown;
}

const char* Detail(CapabilityStatus status) {
    switch (status) {
    case CapabilityStatus::Usable: return "The read returned the expected document; this does not establish write permission.";
    case CapabilityStatus::Forbidden: return "The read returned HTTP 403; authorization or service activation requires administrator investigation.";
    case CapabilityStatus::Unavailable: return "This endpoint was unavailable for this request; this does not prove the feature is absent on every release.";
    case CapabilityStatus::Unsupported: return "The server reported this read operation as unsupported.";
    case CapabilityStatus::Unknown: return "The read did not establish usable access; check authentication, transport and endpoint response.";
    }
    return "";
}
}  // namespace

std::vector<CapabilityEvidence> ProbeCapabilities(IAdtSession& session, std::string_view discovery_xml) {
    const std::array<Probe, 3> probes{{
        {"adt_search", "/sap/bc/adt/repository/informationsystem/search",
         "/sap/bc/adt/repository/informationsystem/search?operation=quickSearch&query=CL_ABAP%2A&maxResults=1",
         "application/vnd.sap.adt.repository.informationsystem.search.v1+xml, application/xml",
         "objectReferences", "http://www.sap.com/adt/core"},
        {"bw_discovery", "/sap/bw/modeling/discovery", "/sap/bw/modeling/discovery",
         "application/atomsvc+xml", "service", "http://www.w3.org/2007/app"},
        {"abapgit", "/sap/bc/adt/abapgit/repos", "/sap/bc/adt/abapgit/repos",
         "application/abapgit.adt.repos.v2+xml", "repositories", "http://www.sap.com/adt/abapgit/repositories"}
    }};
    tinyxml2::XMLDocument discovery;
    const bool valid = discovery.Parse(discovery_xml.data(), discovery_xml.size()) == tinyxml2::XML_SUCCESS;
    std::vector<CapabilityEvidence> results;
    bool session_failed = false;
    for (const auto& probe : probes) {
        CapabilityEvidence evidence;
        evidence.id = probe.id;
        evidence.advertised = valid && Advertised(discovery.RootElement(), probe.path);
        if (session_failed) {
            evidence.detail = "The session failed before this read; no probe was sent.";
            results.push_back(std::move(evidence));
            continue;
        }
        const auto response = session.Get(probe.request, {{"Accept", probe.accept}});
        if (response.IsErr()) {
            session_failed = response.Error().IsSessionFailure();
            evidence.http_status = response.Error().http_status;
            if (evidence.http_status) evidence.status = Classify(*evidence.http_status);
        } else {
            evidence.http_status = response.Value().status_code;
            evidence.status = *evidence.http_status == 200 && ValidBody(probe, response.Value().body)
                ? CapabilityStatus::Usable : Classify(*evidence.http_status);
            if (*evidence.http_status == 400 || *evidence.http_status == 429) {
                session_failed = Error::FromHttpStatus("ProbeCapabilities", probe.request,
                    *evidence.http_status, response.Value().body).IsSessionFailure();
            }
        }
        evidence.detail = Detail(evidence.status);
        if (evidence.id == "abapgit" && !evidence.advertised && evidence.http_status == 404) {
            evidence.detail = "The optional abapGit ADT backend is not advertised and its repository endpoint returned 404; it may not be installed or exposed on this system.";
        }
        results.push_back(std::move(evidence));
    }
    return results;
}

const char* CapabilityStatusName(CapabilityStatus status) {
    switch (status) {
    case CapabilityStatus::Usable: return "usable";
    case CapabilityStatus::Unavailable: return "unavailable";
    case CapabilityStatus::Forbidden: return "forbidden";
    case CapabilityStatus::Unsupported: return "unsupported";
    case CapabilityStatus::Unknown: return "unknown";
    }
    return "unknown";
}
}  // namespace erpl_adt

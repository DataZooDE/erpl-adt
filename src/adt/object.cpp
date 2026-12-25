#include <erpl_adt/adt/object.hpp>

#include "adt_utils.hpp"
#include "xml_utils.hpp"
#include <erpl_adt/core/url.hpp>
#include <tinyxml2.h>

namespace erpl_adt {

namespace {

Result<ObjectStructure, Error> ParseObjectStructure(
    std::string_view xml, const std::string& uri) {
    tinyxml2::XMLDocument doc;
    if (auto parse_error = adt_utils::ParseXmlOrError(
            doc, xml, "GetObjectStructure", uri,
            "Failed to parse object metadata XML")) {
        return Result<ObjectStructure, Error>::Err(std::move(*parse_error));
    }

    auto* root = doc.RootElement();
    if (!root) {
        return Result<ObjectStructure, Error>::Err(Error{
            "GetObjectStructure", uri, std::nullopt,
            "Empty object metadata response", std::nullopt});
    }

    ObjectStructure structure;
    auto& info = structure.info;

    info.name = xml_utils::AttrAny(root, "adtcore:name", "name");
    info.type = xml_utils::AttrAny(root, "adtcore:type", "type");
    info.uri = uri;
    info.description = xml_utils::AttrAny(root, "adtcore:description", "description");
    info.source_uri = xml_utils::AttrAny(root, "abapsource:sourceUri", "sourceUri");
    info.version = xml_utils::AttrAny(root, "adtcore:version", "version");
    info.language = xml_utils::AttrAny(root, "adtcore:language", "language");
    info.responsible = xml_utils::AttrAny(root, "adtcore:responsible", "responsible");
    info.changed_by = xml_utils::AttrAny(root, "adtcore:changedBy", "changedBy");
    info.changed_at = xml_utils::AttrAny(root, "adtcore:changedAt", "changedAt");
    info.created_at = xml_utils::AttrAny(root, "adtcore:createdAt", "createdAt");

    // Parse includes (e.g. class:include elements).
    for (auto* el = root->FirstChildElement(); el; el = el->NextSiblingElement()) {
        // Match elements that are includes (various namespace prefixes).
        std::string el_name = el->Name() ? el->Name() : "";
        if (el_name.find("include") == std::string::npos &&
            el_name.find("Include") == std::string::npos) {
            continue;
        }

        ObjectInclude inc;
        inc.name = xml_utils::AttrAny(el, "adtcore:name", "name");
        inc.type = xml_utils::AttrAny(el, "adtcore:type", "type");
        inc.include_type = xml_utils::AttrAny(el, "class:includeType", "includeType");
        inc.source_uri = xml_utils::AttrAny(el, "abapsource:sourceUri", "sourceUri");

        // Class includes (<class:include>) carry their identity in
        // class:includeType (e.g. "definitions", "implementations", "macros",
        // "main") and leave adtcore:name empty. Program/FUGR includes use
        // adtcore:name. Keep the element if either is set.
        if (!inc.name.empty() || !inc.include_type.empty()) {
            structure.includes.push_back(std::move(inc));
        }
    }

    return Result<ObjectStructure, Error>::Ok(std::move(structure));
}

// -- Object type → creation path mapping ------------------------------------

struct ObjectTypeInfo {
    const char* type_id;
    const char* creation_path;
    const char* root_element;
    const char* xml_namespace;
    const char* ns_prefix;
    const char* content_type = "application/*";
};

// Table from protocol spec §10.3.
const ObjectTypeInfo kObjectTypes[] = {
    {"BDEF/BDO", "bo/behaviordefinitions", "blue:blueSource", "http://www.sap.com/wbobj/blue", "blue", "application/vnd.sap.adt.blues.v1+xml"},
    {"SRVD/SRV", "ddic/srvd/sources", "srvd:srvdSource", "http://www.sap.com/adt/ddic/srvdsources", "srvd", "application/vnd.sap.adt.ddic.srvd.v1+xml"},
    {"SRVB/SVB", "businessservices/bindings", "srvb:serviceBinding", "http://www.sap.com/adt/ddic/ServiceBindings", "srvb", "application/vnd.sap.adt.businessservices.servicebinding.v2+xml"},
    {"PROG/P",   "programs/programs",     "program:abapProgram",        "http://www.sap.com/adt/programs/programs",     "program"},
    {"CLAS/OC",  "oo/classes",            "class:abapClass",            "http://www.sap.com/adt/oo/classes",            "class"},
    {"INTF/OI",  "oo/interfaces",         "intf:abapInterface",         "http://www.sap.com/adt/oo/interfaces",         "intf"},
    {"PROG/I",   "programs/includes",     "include:abapInclude",        "http://www.sap.com/adt/programs/includes",     "include"},
    {"FUGR/F",   "functions/groups",      "group:abapFunctionGroup",    "http://www.sap.com/adt/functions/groups",      "group"},
    {"DEVC/K",   "packages",             "pak:package",                "http://www.sap.com/adt/packages",              "pak"},
    {"DDLS/DF",  "ddic/ddl/sources",      "ddl:ddlSource",              "http://www.sap.com/adt/ddic/ddlsources",       "ddl"},
    {"TABL/DT",  "ddic/tables",          "blue:blueSource",            "http://www.sap.com/wbobj/blue",                "blue"},
    {"TABL/DS",  "ddic/structures",      "blue:blueSource",            "http://www.sap.com/wbobj/blue",                "blue", "application/vnd.sap.adt.structures.v2+xml"},
    {"DTEL/DE",  "ddic/dataelements",    "blue:wbobj",                 "http://www.sap.com/adt/ddic/dataelements",     "blue"},
    {"MSAG/N",   "messageclass",         "mc:messageClass",            "http://www.sap.com/adt/messageclass",          "mc"},
};

const ObjectTypeInfo* FindObjectType(const std::string& type_id) {
    for (const auto& t : kObjectTypes) {
        if (t.type_id == type_id) return &t;
    }
    return nullptr;
}

std::string BuildCreateXml(const CreateObjectParams& params,
                           const ObjectTypeInfo& type_info) {
    tinyxml2::XMLDocument doc;
    doc.InsertEndChild(doc.NewDeclaration());

    auto* root = doc.NewElement(type_info.root_element);
    root->SetAttribute(
        (std::string("xmlns:") + type_info.ns_prefix).c_str(),
        type_info.xml_namespace);
    root->SetAttribute("xmlns:adtcore", "http://www.sap.com/adt/core");
    root->SetAttribute("adtcore:description", params.description.c_str());
    root->SetAttribute("adtcore:name", params.name.c_str());
    root->SetAttribute("adtcore:type", params.object_type.c_str());
    if (params.object_type == "SRVD/SRV") {
        root->SetAttribute("srvd:srvdSourceType", "S");
    }
    if (params.responsible) {
        root->SetAttribute("adtcore:responsible", params.responsible->c_str());
    }

    auto* pkg_ref = doc.NewElement("adtcore:packageRef");
    pkg_ref->SetAttribute("adtcore:name", params.package_name.c_str());
    root->InsertEndChild(pkg_ref);

    if (params.object_type == "SRVB/SVB") {
        if (params.service_definition) {
            auto* services = doc.NewElement("srvb:services");
            services->SetAttribute("srvb:name", params.name.c_str());
            auto* content = doc.NewElement("srvb:content");
            content->SetAttribute("srvb:version", "0001");
            auto* definition = doc.NewElement("srvb:serviceDefinition");
            definition->SetAttribute("adtcore:name", params.service_definition->c_str());
            definition->SetAttribute("adtcore:type", "SRVD/SRV");
            content->InsertEndChild(definition);
            services->InsertEndChild(content);
            root->InsertEndChild(services);
        }
        auto* binding = doc.NewElement("srvb:binding");
        binding->SetAttribute("srvb:type", params.binding_type->c_str());
        binding->SetAttribute("srvb:version", params.binding_version->c_str());
        binding->SetAttribute("srvb:category", params.binding_category->c_str());
        root->InsertEndChild(binding);
    }

    if (params.object_type == "DEVC/K") {
        auto* attrs = doc.NewElement("pak:attributes");
        attrs->SetAttribute("pak:packageType", "development");
        // A transportable package (any component but LOCAL) records its
        // objects' changes on requests; without the flag SAP refuses it:
        // "Change recording must be activated for package ...".
        if (!params.software_component.empty() && params.software_component != "LOCAL") {
            attrs->SetAttribute("pak:recordChanges", "true");
        }
        root->InsertEndChild(attrs);

        auto* super_pkg = doc.NewElement("pak:superPackage");
        super_pkg->SetAttribute("adtcore:name", params.package_name.c_str());
        root->InsertEndChild(super_pkg);

        root->InsertEndChild(doc.NewElement("pak:applicationComponent"));

        auto* transport = doc.NewElement("pak:transport");
        auto* sw_component = doc.NewElement("pak:softwareComponent");
        // LOCAL keeps the historical behaviour - a local, non-transportable package -
        // but it cannot be combined with a transport, so the caller has to be able to
        // name the real component.
        const std::string software_component =
            params.software_component.empty() ? std::string("LOCAL") : params.software_component;
        sw_component->SetAttribute("pak:name", software_component.c_str());
        transport->InsertEndChild(sw_component);
        auto* transport_layer = doc.NewElement("pak:transportLayer");
        transport_layer->SetAttribute("pak:name", "");
        transport->InsertEndChild(transport_layer);
        root->InsertEndChild(transport);

        root->InsertEndChild(doc.NewElement("pak:translation"));
        root->InsertEndChild(doc.NewElement("pak:useAccesses"));
        root->InsertEndChild(doc.NewElement("pak:packageInterfaces"));
        root->InsertEndChild(doc.NewElement("pak:subPackages"));
    }

    doc.InsertEndChild(root);

    tinyxml2::XMLPrinter printer;
    doc.Print(&printer);
    return printer.CStr();
}

} // anonymous namespace

std::string NormalizeCreateObjectType(const std::string& object_type) {
    if (object_type.find('/') != std::string::npos) return object_type;
    // `search --type` takes CLAS: so does create, when one subtype can be meant.
    // PROG, FUGR and TABL name several; PROG and FUGR mean the main object.
    std::string found;
    int hits = 0;
    for (const auto& t : kObjectTypes) {
        const std::string id = t.type_id;
        if (id == "PROG/P" && object_type == "PROG") return id;
        if (id == "FUGR/F" && object_type == "FUGR") return id;
        if (id.rfind(object_type + "/", 0) == 0) {
            found = id;
            ++hits;
        }
    }
    return hits == 1 ? found : object_type;
}

Result<ObjectStructure, Error> GetObjectStructure(
    IAdtSession& session,
    const ObjectUri& uri) {
    auto response = session.Get(uri.Value());
    if (response.IsErr()) {
        return Result<ObjectStructure, Error>::Err(std::move(response).Error());
    }

    const auto& http = response.Value();
    if (http.status_code != 200) {
        return Result<ObjectStructure, Error>::Err(
            Error::FromHttpStatus("GetObjectStructure", uri.Value(), http.status_code, http.body));
    }

    return ParseObjectStructure(http.body, uri.Value());
}

// ---------------------------------------------------------------------------
// CreateObject
// ---------------------------------------------------------------------------
Result<ObjectUri, Error> CreateObject(
    IAdtSession& session,
    const CreateObjectParams& requested) {
    CreateObjectParams params = requested;
    params.object_type = NormalizeCreateObjectType(params.object_type);
    const auto* type_info = FindObjectType(params.object_type);
    if (!type_info) {
        Error error{"CreateObject", "", std::nullopt,
                    "Unknown object type: " + params.object_type, std::nullopt,
                    ErrorCategory::Validation};
        error.hint = "Use a type with its subtype, e.g. CLAS/OC, PROG/P, INTF/OI, DEVC/K.";
        return Result<ObjectUri, Error>::Err(std::move(error));
    }

    if (params.object_type == "SRVB/SVB") {
        if (!params.binding_type || params.binding_type->empty() ||
            !params.binding_version || params.binding_version->empty() ||
            !params.binding_category || params.binding_category->empty() ||
            !params.service_definition || params.service_definition->empty()) {
            return Result<ObjectUri, Error>::Err(Error{
                "CreateObject", "", std::nullopt,
                "SRVB/SVB requires binding_type, binding_version, binding_category and service_definition "
                "(CLI: --binding-type, --binding-version, --binding-category, --service-definition)", std::nullopt});
        }
    } else if (params.binding_type || params.binding_version ||
               params.binding_category || params.service_definition) {
        return Result<ObjectUri, Error>::Err(Error{
            "CreateObject", "", std::nullopt,
            "Binding metadata is only supported for SRVB/SVB", std::nullopt});
    }

    // adt-pattern-ok: a constant path of the object type table
    std::string url = "/sap/bc/adt/" + std::string(type_info->creation_path);
    if (params.transport_number) {
        url += "?corrNr=" + UrlEncode(*params.transport_number);
    }

    auto body = BuildCreateXml(params, *type_info);

    HttpHeaders headers;
    if (params.object_type == "BDEF/BDO" || params.object_type == "SRVD/SRV" ||
        params.object_type == "SRVB/SVB") {
        headers["Accept"] = type_info->content_type;
    }
    auto response = session.Post(url, body, type_info->content_type, headers);
    if (response.IsErr()) {
        return Result<ObjectUri, Error>::Err(std::move(response).Error());
    }

    const auto& http = response.Value();
    if (http.status_code != 200 && http.status_code != 201) {
        if (http.status_code == 400 &&
            http.body.find("Enter a description") != std::string::npos) {
            auto err = Error::FromHttpStatus("CreateObject", url, http.status_code, http.body);
            err.hint = "Add a description with --description 'text'.";
            return Result<ObjectUri, Error>::Err(std::move(err));
        }
        auto error = adt_utils::WriteError("CreateObject", url, http, type_info->content_type);
        if (http.body.find("ExceptionResourceAlreadyExists") != std::string::npos ||
            http.body.find("does already exist") != std::string::npos) {
            error.category = ErrorCategory::Validation;
            error.hint = "The object is there: write its source, or choose another name.";
        }
        return Result<ObjectUri, Error>::Err(std::move(error));
    }

    // Parse response to extract the created object's URI.
    tinyxml2::XMLDocument doc;
    if (doc.Parse(http.body.data(), http.body.size()) == tinyxml2::XML_SUCCESS) {
        auto* root = doc.RootElement();
        if (root) {
            auto uri_str = xml_utils::AttrAny(root, "adtcore:uri", "uri");
            if (!uri_str.empty()) {
                auto uri = ObjectUri::Create(uri_str);
                if (uri.IsOk()) {
                    return Result<ObjectUri, Error>::Ok(std::move(uri).Value());
                }
            }
        }
    }

    // Fallback: construct URI from type creation path + lowercase name.
    std::string name_lower = params.name;
    for (auto& c : name_lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    // adt-pattern-ok: the constant path of the type table; the name is encoded
    auto fallback_uri = "/sap/bc/adt/" + std::string(type_info->creation_path) + "/" + UrlEncode(name_lower);
    auto uri = ObjectUri::Create(fallback_uri);
    if (uri.IsErr()) {
        return Result<ObjectUri, Error>::Err(Error{
            "CreateObject", url, std::nullopt,
            "Failed to construct object URI from response", std::nullopt});
    }
    return Result<ObjectUri, Error>::Ok(std::move(uri).Value());
}

// ---------------------------------------------------------------------------
// DeleteObject
// ---------------------------------------------------------------------------
Result<void, Error> DeleteObject(
    IAdtSession& session,
    const ObjectUri& uri,
    const LockHandle& lock_handle,
    const std::optional<std::string>& transport_number) {
    std::string url = uri.Value() + "?lockHandle=" + lock_handle.Value();
    if (transport_number) {
        url += "&corrNr=" + *transport_number;
    }

    auto response = session.Delete(url);
    if (response.IsErr()) {
        return Result<void, Error>::Err(std::move(response).Error());
    }

    const auto& http = response.Value();
    if (http.status_code != 200 && http.status_code != 204) {
        return Result<void, Error>::Err(
            Error::FromHttpStatus("DeleteObject", uri.Value(), http.status_code, http.body));
    }

    return Result<void, Error>::Ok();
}

} // namespace erpl_adt

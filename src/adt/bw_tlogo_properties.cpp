#include <erpl_adt/adt/bw_tlogo_properties.hpp>

#include "bw_typed.hpp"

namespace erpl_adt {

namespace {

using bw_typed::Field;
using T = BwTlogoProperties;
using R = BwAdtRef;

const Field<T> kProperties[] = {
    {"@responsible", "responsible", &T::responsible},
    {"@masterLanguage", "master_language", &T::master_language},
    {"@masterSystem", "master_system", &T::master_system},
    {"@abapLanguageVersion", "abap_language_version", &T::abap_language_version},
    {"@name", "name", &T::name},
    {"@description", "description", &T::description},
    {"@language", "language", &T::language},
    {"@version", "version", &T::version},
    {"@createdAt", "created_at", &T::created_at},
    {"@createdBy", "created_by", &T::created_by},
    {"@changedAt", "changed_at", &T::changed_at},
    {"@changedBy", "changed_by", &T::changed_by},
    {"@descriptionTextLimit", "description_text_limit", &T::description_text_limit},
    {"infoArea", "info_area", &T::info_area},
    {"applicationComponent", "application_component", &T::application_component},
    {"objectVersion", "object_version", &T::object_version},
    {"objectStatus", "object_status", &T::object_status},
    {"contentState", "content_state", &T::content_state},
};

const Field<R> kRef[] = {
    {"@uri", "uri", &R::uri},
    {"@name", "name", &R::name},
    {"@parentUri", "parent_uri", &R::parent_uri},
    {"@packageName", "package_name", &R::package_name},
    {"@description", "description", &R::description},
};

std::optional<R> Ref(const tinyxml2::XMLElement* parent, const char* name,
                     bw_typed::Extra& extra) {
    const auto* element = atom_parser::FirstChildByLocalName(parent, name);
    if (element == nullptr) return std::nullopt;
    R ref;
    bw_typed::Read(element, ref, kRef, extra, std::string("tlogoProperties.") + name);
    return ref;
}

nlohmann::json RefToJson(const R& ref) {
    auto j = nlohmann::json::object();
    bw_typed::Write(ref, j, kRef);
    return j;
}

}  // namespace

std::optional<BwTlogoProperties> ReadBwTlogoProperties(
    const tinyxml2::XMLElement* root, std::map<std::string, std::string>& extra) {
    const auto* element = atom_parser::FirstChildByLocalName(root, "tlogoProperties");
    if (element == nullptr) return std::nullopt;
    T p;
    bw_typed::Read(element, p, kProperties, extra, "tlogoProperties");
    // A generated object is stamped with the time of the request and no user.
    // Kept, it would differ on every read and count as a change.
    if (p.created_by.empty() && p.changed_by.empty()) {
        p.created_at.clear();
        p.changed_at.clear();
    }
    p.container_ref = Ref(element, "containerRef", extra);
    p.package_ref = Ref(element, "packageRef", extra);
    for (const auto* child : bw_typed::Children(element, "link")) {
        BwAtomLink link;
        link.href = xml_utils::Attr(child, "href");
        link.rel = xml_utils::Attr(child, "rel");
        link.hreflang = xml_utils::Attr(child, "hreflang");
        link.title = xml_utils::Attr(child, "title");
        link.length = xml_utils::Attr(child, "length");
        p.links.push_back(std::move(link));
    }
    if (const auto* tmpl = atom_parser::FirstChildByLocalName(element, "adtTemplate")) {
        BwAdtTemplate t;
        t.name = bw_typed::AttrOf(tmpl, "name");
        for (const auto* child : bw_typed::Children(tmpl, "adtProperty")) {
            t.properties.push_back({bw_typed::AttrOf(child, "key"),
                                    child->GetText() != nullptr ? child->GetText() : ""});
        }
        p.adt_template = std::move(t);
    }
    return p;
}

nlohmann::json BwTlogoPropertiesToJson(const BwTlogoProperties& p) {
    auto j = nlohmann::json::object();
    bw_typed::Write(p, j, kProperties);
    if (p.container_ref) j["container_ref"] = RefToJson(*p.container_ref);
    if (p.package_ref) j["package_ref"] = RefToJson(*p.package_ref);
    for (const auto& l : p.links) {
        auto link = nlohmann::json::object();
        const auto put = [&link](const char* key, const std::string& value) {
            if (!value.empty()) link[key] = value;
        };
        put("href", l.href);
        put("rel", l.rel);
        put("hreflang", l.hreflang);
        put("title", l.title);
        put("length", l.length);
        j["link"].push_back(std::move(link));
    }
    if (p.adt_template) {
        auto t = nlohmann::json::object();
        if (!p.adt_template->name.empty()) t["name"] = p.adt_template->name;
        for (const auto& property : p.adt_template->properties) {
            auto entry = nlohmann::json::object();
            if (!property.key.empty()) entry["key"] = property.key;
            if (!property.value.empty()) entry["value"] = property.value;
            t["adt_property"].push_back(std::move(entry));
        }
        j["adt_template"] = std::move(t);
    }
    return j;
}

}  // namespace erpl_adt

#include <erpl_adt/adt/catalog_export.hpp>

#include <erpl_adt/adt/catalog_bw.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <map>
#include <sstream>

namespace erpl_adt {

namespace {

nlohmann::json EntityToJson(const CatalogEntity& e) {
    nlohmann::json ej;
    ej["id"] = e.id.Value();
    ej["system_sid"] = e.system_sid;
    ej["domain"] = ToString(e.domain);
    ej["object_type"] = e.object_type;
    if (e.object_subtype.has_value()) ej["object_subtype"] = *e.object_subtype;
    ej["technical_name"] = e.technical_name;
    ej["display_name"] = e.display_name;
    if (e.package_or_infoarea.has_value()) ej["package_or_infoarea"] = *e.package_or_infoarea;
    if (e.abap_package.has_value()) ej["abap_package"] = *e.abap_package;
    if (e.created_by.has_value()) ej["created_by"] = *e.created_by;
    if (e.changed_by.has_value()) ej["changed_by"] = *e.changed_by;
    if (e.changed_at.has_value()) ej["changed_at"] = *e.changed_at;
    if (e.biz_definition.has_value()) ej["biz_definition"] = *e.biz_definition;
    if (e.biz_owner.has_value()) ej["biz_owner"] = *e.biz_owner;
    if (e.biz_lob.has_value()) ej["biz_lob"] = *e.biz_lob;
    if (e.biz_confidentiality.has_value()) ej["biz_confidentiality"] = *e.biz_confidentiality;
    if (e.biz_curated_by.has_value()) ej["biz_curated_by"] = *e.biz_curated_by;
    if (e.biz_curated_at.has_value()) ej["biz_curated_at"] = *e.biz_curated_at;
    ej["extracted_at"] = e.extracted_at;
    if (e.source_table.has_value()) ej["source_table"] = *e.source_table;
    if (e.scope_reason.has_value()) ej["scope_reason"] = *e.scope_reason;
    if (!e.raw_json.empty()) ej["raw_source"] = e.raw_json;
    if (e.bw.has_value()) {
        auto bw = CatalogBwToJson(e.bw->rows);
        bw.erase("raw");  // that is raw_source
        if (!bw.empty()) ej["bw"] = std::move(bw);
    }
    return ej;
}

nlohmann::json FieldToJson(const CatalogField& f) {
    nlohmann::json fj;
    fj["id"] = f.id;
    fj["entity_id"] = f.entity_id.Value();
    fj["name"] = f.name;
    if (f.ordinal.has_value()) fj["ordinal"] = *f.ordinal;
    if (f.role.has_value()) fj["role"] = *f.role;
    if (f.description.has_value()) fj["description"] = *f.description;
    if (f.data_type.has_value()) fj["data_type"] = *f.data_type;
    if (f.length.has_value()) fj["length"] = *f.length;
    if (f.decimals.has_value()) fj["decimals"] = *f.decimals;
    if (f.aggregation.has_value()) fj["aggregation"] = *f.aggregation;
    if (f.unit.has_value()) fj["unit"] = *f.unit;
    if (f.formula.has_value()) fj["formula"] = *f.formula;
    if (f.is_key) fj["is_key"] = true;
    if (f.check_table.has_value()) fj["check_table"] = *f.check_table;
    if (f.fixed_values_json.has_value()) {
        fj["fixed_values"] = nlohmann::json::parse(*f.fixed_values_json, nullptr, false);
    }
    if (f.source_expression.has_value()) fj["source_expression"] = *f.source_expression;
    if (f.annotations_json.has_value()) {
        fj["annotations"] = nlohmann::json::parse(*f.annotations_json, nullptr, false);
    }
    return fj;
}

nlohmann::json EdgeToJson(const CatalogEdge& e) {
    nlohmann::json edj;
    edj["id"] = e.id;
    edj["from_id"] = e.from_id.Value();
    edj["to_id"] = e.to_id.Value();
    edj["kind"] = e.kind;
    edj["resolution"] = e.resolution;
    if (!e.field_mapping_json.empty()) {
        edj["field_mapping"] = nlohmann::json::parse(e.field_mapping_json, nullptr, false);
    }
    if (e.detail_json.has_value()) {
        edj["detail"] = nlohmann::json::parse(*e.detail_json, nullptr, false);
    }
    edj["extracted_at"] = e.extracted_at;
    return edj;
}

} // anonymous namespace

std::string RenderCatalogFeedJson(const CatalogFeed& feed) {
    // Written item by item, keys in alphabetical order as nlohmann writes an
    // object: a document tree of a whole catalog takes many times its text.
    std::string out;
    const auto value = [&out](const char* key, const nlohmann::json& j) {
        out += out.empty() ? "{\"" : ",\"";
        out += key;
        out += "\":";
        out += j.dump();
    };
    const auto array = [&out](const char* key, const auto& items, const auto& to_json) {
        out += out.empty() ? "{\"" : ",\"";
        out += key;
        out += "\":[";
        bool first = true;
        for (const auto& item : items) {
            if (!first) out += ',';
            first = false;
            out += to_json(item).dump();
        }
        out += ']';
    };
    value("built_at", feed.built_at);
    value("contract", feed.contract);
    array("edges", feed.edges, EdgeToJson);
    array("entities", feed.entities, EntityToJson);
    if (feed.external_edges.has_value()) {
        array("external_edges", *feed.external_edges, EdgeToJson);
    }
    array("fields", feed.fields, FieldToJson);
    value("schema_version", feed.schema_version);
    if (!feed.scope_counts.empty()) value("scope_counts", feed.scope_counts);
    value("system_sid", feed.system_sid);
    value("warnings", feed.warnings);
    out += '}';
    return out;
}

std::string RenderCatalogFeedOpenMetadataJson(const CatalogFeed& feed,
                                               const std::string& service_name,
                                               const std::string& system_id) {
    std::map<std::string, std::vector<const CatalogField*>> fields_by_entity;
    for (const auto& f : feed.fields) {
        fields_by_entity[f.entity_id.Value()].push_back(&f);
    }

    nlohmann::json root;
    root["serviceType"] = "ErplAdtCatalog";
    root["serviceName"] = service_name;
    auto systems = feed.systems;
    if (systems.empty()) {
        for (const auto& e : feed.entities) {
            if (!e.system_sid.empty()) ++systems[e.system_sid];
        }
    }
    // One FQN per object: with several systems each uses its own.
    const bool several = systems.size() > 1;
    root["systemId"] = several ? std::string() : system_id;
    // An object, not a list: the web page appends the lists of its pages.
    if (several) root["systems"] = systems;
    root["builtAt"] = feed.built_at;

    nlohmann::json tables = nlohmann::json::array();
    for (const auto& e : feed.entities) {
        if (e.domain != CatalogDomain::Ddic && e.domain != CatalogDomain::Cds) continue;

        auto fqn = [&](const std::string& name) {
            std::string s = service_name;
            const auto& sid = several ? e.system_sid : system_id;
            if (!sid.empty()) s += "." + sid;
            if (e.package_or_infoarea.has_value() && !e.package_or_infoarea->empty()) {
                s += "." + *e.package_or_infoarea;
            }
            s += "." + name;
            return s;
        };

        nlohmann::json t;
        t["name"] = e.technical_name;
        t["fullyQualifiedName"] = fqn(e.technical_name);
        t["tableType"] = e.domain == CatalogDomain::Cds ? "View" : "Regular";
        if (!e.display_name.empty()) t["description"] = e.display_name;
        if (e.biz_definition.has_value()) {
            t["description"] = *e.biz_definition;
            if (!e.display_name.empty()) t["displayName"] = e.display_name;
        }
        if (e.biz_owner.has_value()) {
            t["owners"] = nlohmann::json::array({{{"type", "user"}, {"name", *e.biz_owner}}});
        }
        nlohmann::json tags = nlohmann::json::array();
        if (e.biz_confidentiality.has_value()) {
            tags.push_back({{"tagFQN", "Confidentiality." + *e.biz_confidentiality}});
        }
        if (e.biz_lob.has_value()) tags.push_back({{"tagFQN", "LineOfBusiness." + *e.biz_lob}});
        if (!tags.empty()) t["tags"] = std::move(tags);

        nlohmann::json cols = nlohmann::json::array();
        auto it = fields_by_entity.find(e.id.Value());
        if (it != fields_by_entity.end()) {
            for (const auto* f : it->second) {
                nlohmann::json c;
                c["name"] = f->name;
                c["dataType"] = f->data_type.value_or("VARCHAR");
                if (f->description.has_value()) c["description"] = *f->description;
                cols.push_back(std::move(c));
            }
        }
        t["columns"] = std::move(cols);
        tables.push_back(std::move(t));
    }
    root["tables"] = std::move(tables);
    // Not part of the OpenMetadata profile, and present only when the tables or
    // their columns are not complete.
    if (!feed.warnings.empty()) root["warnings"] = feed.warnings;

    return root.dump();
}

std::string RenderCatalogFeedMermaid(const CatalogFeed& feed) {
    std::ostringstream out;
    out << "graph LR\n";
    for (auto warning : feed.warnings) {
        std::replace_if(warning.begin(), warning.end(),
                        [](char c) { return c == '\n' || c == '\r'; }, ' ');
        out << "%% warning: " << warning << "\n";
    }

    std::map<std::string, std::string> node_alias;
    int counter = 0;
    auto alias_for = [&](const CatalogEntity& e) -> std::string {
        auto it = node_alias.find(e.id.Value());
        if (it != node_alias.end()) return it->second;
        std::string alias = "n" + std::to_string(counter++);
        node_alias[e.id.Value()] = alias;
        out << "  " << alias << "[\"" << e.technical_name << "\"]\n";
        return alias;
    };

    for (const auto& e : feed.entities) alias_for(e);

    std::map<std::string, const CatalogEntity*> by_id;
    for (const auto& e : feed.entities) by_id[e.id.Value()] = &e;

    for (const auto& edge : feed.edges) {
        auto from_it = by_id.find(edge.from_id.Value());
        auto to_it = by_id.find(edge.to_id.Value());
        if (from_it == by_id.end() || to_it == by_id.end()) continue;
        out << "  " << node_alias[edge.from_id.Value()] << " -->|" << edge.kind << "| "
            << node_alias[edge.to_id.Value()] << "\n";
    }

    return out.str();
}

} // namespace erpl_adt

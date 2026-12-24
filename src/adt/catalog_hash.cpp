#include <erpl_adt/adt/catalog_hash.hpp>

#include "sha256.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <map>

namespace erpl_adt {

namespace {

// Raise it when the input of the hash changes: every object is then written once.
constexpr const char* kFormat = "h1";

nlohmann::json Text(const std::optional<std::string>& value) {
    return value.has_value() ? nlohmann::json(*value) : nlohmann::json();
}

nlohmann::json Number(const std::optional<int>& value) {
    return value.has_value() ? nlohmann::json(*value) : nlohmann::json();
}

// The store keeps a timestamp as TIMESTAMP and gives it back without T and Z.
nlohmann::json Timestamp(const std::optional<std::string>& value) {
    if (!value.has_value()) return nlohmann::json();
    std::string text = *value;
    if (text.size() > 10 && text[10] == 'T') text[10] = ' ';
    if (!text.empty() && text.back() == 'Z') text.pop_back();
    return text;
}

std::string Dump(const nlohmann::json& value) {
    return value.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
}

std::string Digest(const nlohmann::json& input) {
    return Sha256Hex(Dump(nlohmann::json::array({kFormat, input})));
}

nlohmann::json EntityInput(const CatalogEntity& e) {
    return {{"system_sid", e.system_sid},
            {"domain", ToString(e.domain)},
            {"object_type", e.object_type},
            {"object_subtype", Text(e.object_subtype)},
            {"technical_name", e.technical_name},
            {"display_name", e.display_name},
            {"package_or_infoarea", Text(e.package_or_infoarea)},
            {"abap_package", Text(e.abap_package)},
            {"created_by", Text(e.created_by)},
            {"changed_by", Text(e.changed_by)},
            {"changed_at", Timestamp(e.changed_at)},
            {"source_table", Text(e.source_table)},
            {"raw_json", e.raw_json}};
}

nlohmann::json FieldInput(const CatalogField& f) {
    return {{"name", f.name},
            {"role", Text(f.role)},
            {"description", Text(f.description)},
            {"data_type", Text(f.data_type)},
            {"length", Number(f.length)},
            {"decimals", Number(f.decimals)},
            {"aggregation", Text(f.aggregation)},
            {"unit", Text(f.unit)},
            {"formula", Text(f.formula)},
            {"is_key", f.is_key},
            {"check_table", Text(f.check_table)},
            {"fixed_values", Text(f.fixed_values_json)},
            {"source_expression", Text(f.source_expression)},
            {"annotations", Text(f.annotations_json)}};
}

// By id; of two fields with one id the store keeps the first.
nlohmann::json FieldsInput(const std::vector<CatalogField>& fields) {
    std::map<std::string, const CatalogField*> by_id;
    for (const auto& field : fields) by_id.emplace(field.id, &field);
    auto input = nlohmann::json::array();
    for (const auto& [id, field] : by_id) {
        auto values = FieldInput(*field);
        values["id"] = id;
        input.push_back(std::move(values));
    }
    return input;
}

// Sorted by table and content; the content holds the ordinal.
nlohmann::json BwInput(const CatalogBwDetail& detail) {
    std::vector<std::string> rows;
    for (const auto& row : detail.rows) {
        if (row.table == "bw_raw") continue;
        auto values = nlohmann::json::object();
        for (const auto& item : row.values.items()) {
            if (!item.value().is_null()) values[item.key()] = item.value();
        }
        rows.push_back(row.table + " " + Dump(values));
    }
    std::sort(rows.begin(), rows.end());
    return rows;
}

std::string BwPart(const std::string& hash) {
    const auto colon = hash.rfind(':');
    const bool has_parts = hash.rfind(std::string(kFormat) + ":", 0) == 0 && colon > 2;
    return has_parts ? hash.substr(colon + 1) : std::string();
}

std::string Value(const nlohmann::json& values, const char* key) {
    const auto it = values.find(key);
    return it != values.end() && it->is_string() ? it->get<std::string>() : std::string();
}

bool IsRoutineWithoutSource(const CatalogBwRow& row) {
    return row.table == "bw_trfn_routines" && !row.values.contains("abap_source");
}

} // anonymous namespace

bool LacksRoutineSource(const CatalogBwDetail& detail) {
    return std::any_of(detail.rows.begin(), detail.rows.end(), IsRoutineWithoutSource);
}

void KeepStoredRoutineSource(CatalogBwDetail& detail, const std::vector<CatalogBwRow>& stored) {
    for (auto& row : detail.rows) {
        if (!IsRoutineWithoutSource(row)) continue;
        for (const auto& old : stored) {
            if (old.table != row.table || !old.values.contains("abap_source")) continue;
            const auto same = [&](const char* key) {
                return Value(old.values, key) == Value(row.values, key);
            };
            if (!same("kind") || !same("method") || !same("field") || !same("rule_id") ||
                !same("class_name")) {
                continue;
            }
            row.values["abap_source"] = old.values.at("abap_source");
            row.values["source_uri"] = Value(old.values, "source_uri");
            if (old.values.contains("extracted")) {
                row.values["extracted"] = old.values.at("extracted");
            }
            const auto definition = row.values.find("definition");
            if (definition != row.values.end() && definition->is_object()) {
                (*definition)["source"] = row.values["abap_source"];
            }
            break;
        }
    }
}

std::string CatalogContentHash(const CatalogEntity& entity,
                               const std::vector<CatalogField>& fields,
                               const std::string& stored_hash) {
    const auto content = Digest({EntityInput(entity), FieldsInput(fields)});
    const auto bw = entity.bw.has_value() ? Digest(BwInput(*entity.bw)) : BwPart(stored_hash);
    return std::string(kFormat) + ":" + content + ":" + bw;
}

} // namespace erpl_adt

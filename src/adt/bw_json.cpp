#include <erpl_adt/adt/bw_json.hpp>
#include <tuple>

#include "bw_rsds_tables.hpp"

#include "bw_tree.hpp"

#include "bw_adso_options.hpp"
#include "bw_iobj_options.hpp"

#include <cctype>
#include <cstdlib>
#include <type_traits>

namespace erpl_adt {

namespace {

nlohmann::json TlogoToJson(const BwTlogoProperties& t);

using nlohmann::json;

// Set `key` unless the value says nothing or the key is taken.
void Put(json& j, const char* key, const std::string& value) {
    if (!value.empty() && !j.contains(key)) j[key] = value;
}
void Put(json& j, const char* key, int value) {
    if (value != 0 && !j.contains(key)) j[key] = value;
}
void Put(json& j, const char* key, bool value) {
    if (value && !j.contains(key)) j[key] = value;
}

std::string Join(const std::vector<std::string>& parts) {
    std::string joined;
    for (const auto& part : parts) joined += (joined.empty() ? "" : ", ") + part;
    return joined;
}

void AddLine(BwLines& lines, const std::string& label, const std::string& value) {
    if (!value.empty()) lines.emplace_back(label, value);
}

// What says that a definition is not completely understood. `extra` holds what
// the unknown parts are.
void PutUnknownParts(json& j, const BwUnknownParts& unknown,
                     const std::map<std::string, std::string>& extra) {
    if (unknown.count == 0) return;
    j["schema_complete"] = false;
    j["unknown_parts"] = unknown.paths;
    j["unknown_parts_total"] = unknown.count;
    if (!extra.empty() && !j.contains("extra")) j["extra"] = extra;
}

void AddUnknownParts(BwLines& lines, const BwUnknownParts& unknown) {
    std::string text = Join(unknown.paths);
    if (unknown.count > static_cast<int>(unknown.paths.size())) {
        text += ", ... (" + std::to_string(unknown.count) + " in all)";
    }
    if (unknown.count != 0) lines.emplace_back("Unknown parts (update erpl-adt)", text);
}

json MasterDataToJson(const BwMasterDataProperties& master) {
    json j = {{"enabled", master.enabled}};
    if (!master.tables.empty()) j["tables"] = master.tables;
    return j;
}

json TextPropertiesToJson(const BwTextProperties& text) {
    return {{"enabled", text.enabled},
            {"language_dependent", text.language_dependent},
            {"time_dependent", text.time_dependent},
            {"short_text", text.short_text},
            {"medium_text", text.medium_text},
            {"long_text", text.long_text}};
}

json MemberToJson(const BwQueryMember& m) {
    json j = {{"name", m.name}, {"kind", m.kind}};
    Put(j, "id", m.id);
    Put(j, "description", m.description);
    Put(j, "key_figure", m.key_figure);
    if (!m.restrictions.empty()) j["restrictions"] = BwRestrictionsToJson(m.restrictions);
    Put(j, "formula", m.formula);
    if (m.exception_aggregation) {
        j["exception_aggregation"] = BwExceptionAggregationToJson(*m.exception_aggregation);
    }
    if (!m.calculation.empty()) j["calculation"] = m.calculation;
    if (!m.conversions.empty()) j["conversions"] = m.conversions;
    return j;
}

std::string Describe(const BwExceptionAggregation& aggregation) {
    auto text = aggregation.type;
    if (!aggregation.ref_characteristics.empty()) {
        text += " by " + Join(aggregation.ref_characteristics);
    } else if (!aggregation.ref_characteristic.empty()) {
        text += " by " + aggregation.ref_characteristic;
    }
    return text;
}

json ExceptionsToJson(const std::vector<BwQueryException>& exceptions) {
    json list = json::array();
    for (const auto& e : exceptions) {
        json cells = json::array();
        for (const auto& c : e.key_figures) {
            json cell = {{"id", c.id}, {"name", c.name}};
            Put(cell, "key_figure", c.key_figure);
            cells.push_back(std::move(cell));
        }
        json levels = json::array();
        for (const auto& a : e.levels) {
            json level = {{"level", a.level}, {"operator", a.op}};
            Put(level, "severity", a.severity);
            if (a.rank != 0) {
                level["grade"] = a.grade;
                level["rank"] = a.rank;
            }
            Put(level, "color", a.color);
            Put(level, "low", a.low);
            Put(level, "high", a.high);
            levels.push_back(std::move(level));
        }
        json exception = {{"id", e.id},
                          {"description", e.description},
                          {"active", e.active},
                          {"key_figures", std::move(cells)},
                          {"levels", std::move(levels)},
                          {"affects_data_cells", e.affects_data_cells},
                          {"affects_characteristic_cells", e.affects_characteristic_cells}};
        Put(exception, "other_characteristics", e.other_characteristics);
        list.push_back(std::move(exception));
    }
    return list;
}

}  // namespace

json BwHierarchiesToJson(const BwHierarchyProperties& hierarchies) {
    json j = {{"enabled", hierarchies.enabled},
              {"version_dependent", hierarchies.version_dependent},
              {"intervals", hierarchies.intervals},
              {"reverse_sign", hierarchies.reverse_sign}};
    Put(j, "time_dependency", hierarchies.time_dependency);
    return j;
}

json BwRestrictionsToJson(const std::vector<BwQueryRestriction>& restrictions) {
    json j = json::array();
    for (const auto& r : restrictions) {
        json selections = json::array();
        for (const auto& s : r.selections) {
            json selection = {{"operator", s.op}, {"low", s.low}, {"exclude", s.exclude}};
            Put(selection, "high", s.high);
            Put(selection, "variable", s.variable);
            Put(selection, "low_text", s.low_text);
            Put(selection, "high_text", s.high_text);
            if (!s.low_shift.empty()) selection["low_shift"] = std::atoi(s.low_shift.c_str());
            if (!s.high_shift.empty()) selection["high_shift"] = std::atoi(s.high_shift.c_str());
            selections.push_back(std::move(selection));
        }
        j.push_back({{"characteristic", r.characteristic},
                     {"selections", std::move(selections)}});
    }
    return j;
}

json BwStockCoverageToJson(const BwStockCoverage& stock) {
    json coverage = {{"periods", stock.periods}};
    Put(coverage, "calculation_type", stock.calculation_type);
    Put(coverage, "stock_keyfigure", stock.stock_keyfigure);
    Put(coverage, "demand_keyfigure", stock.demand_keyfigure);
    Put(coverage, "time_granularity", stock.time_granularity);
    return coverage;
}

json BwExceptionAggregationToJson(const BwExceptionAggregation& aggregation) {
    json j = {{"type", aggregation.type}};
    Put(j, "ref_characteristic", aggregation.ref_characteristic);
    if (aggregation.ref_characteristics.size() > 1) {
        j["ref_characteristics"] = aggregation.ref_characteristics;
    }
    Put(j, "exclude", aggregation.exclude);
    return j;
}

void BwAddQueryJson(const BwQueryComponentDetail& d, json& j) {
    Put(j, "media_type", d.media_type);
    Put(j, "schema_version", d.schema_version);
    if (!d.main_component.is_null()) j["main_component"] = d.main_component;
    if (!d.sub_components.is_null()) j["sub_components"] = d.sub_components;
    if (d.definition) {
        j["definition"] = MemberToJson(*d.definition);
        if (d.definition->exception_aggregation) {
            j["exception_aggregation"] =
                BwExceptionAggregationToJson(*d.definition->exception_aggregation);
        }
    }
    if (!d.members.empty()) {
        json members = json::array();
        for (const auto& m : d.members) members.push_back(MemberToJson(m));
        j["members"] = std::move(members);
    }
    if (!d.exceptions.empty()) j["exceptions"] = ExceptionsToJson(d.exceptions);
    json components = json::array();
    for (const auto& r : d.references) {
        if (r.key_figure.empty() && r.restrictions.empty() && !r.exception_aggregation) {
            continue;
        }
        json component = {{"name", r.name}, {"type", r.type}};
        Put(component, "key_figure", r.key_figure);
        if (!r.restrictions.empty()) {
            component["restrictions"] = BwRestrictionsToJson(r.restrictions);
        }
        const auto formula = r.attributes.find("formula");
        if (formula != r.attributes.end()) component["formula"] = formula->second;
        if (r.exception_aggregation) {
            component["exception_aggregation"] =
                BwExceptionAggregationToJson(*r.exception_aggregation);
        }
        components.push_back(std::move(component));
    }
    if (!components.empty()) j["components"] = std::move(components);
    PutUnknownParts(j, d.unknown_parts, d.extra);
}

json BwQueryComponentToJson(const BwQueryComponentDetail& d) {
    json j = {{"name", d.name},
              {"component_type", d.component_type},
              {"description", d.description},
              {"info_provider", d.info_provider},
              {"info_provider_type", d.info_provider_type},
              {"attributes", d.attributes}};
    json refs = json::array();
    for (const auto& r : d.references) {
        refs.push_back(
            {{"name", r.name}, {"type", r.type}, {"role", r.role}, {"attributes", r.attributes}});
        if (r.exception_aggregation) {
            refs.back()["exception_aggregation"] =
                BwExceptionAggregationToJson(*r.exception_aggregation);
        }
    }
    j["references"] = std::move(refs);
    BwAddQueryJson(d, j);
    return j;
}

namespace {

// The text at `key` of a typed element, empty if it holds none.
std::string TextAt(const json& element, const char* key) {
    if (!element.is_object()) return "";
    const auto it = element.find(key);
    if (it == element.end()) return "";
    return it->is_string() ? it->get<std::string>() : it->dump();
}

// The child element at `key` of a typed element, null if there is none.
const json& At(const json& element, const char* key) {
    static const json none;
    if (!element.is_object()) return none;
    const auto it = element.find(key);
    return it == element.end() ? none : *it;
}

// The technical names of a list of elements, such as the dimensions of an axis.
std::string Names(const json& elements) {
    std::vector<std::string> names;
    if (elements.is_array()) {
        for (const auto& element : elements) {
            auto name = TextAt(element, "info_object_name");
            if (name.empty()) name = TextAt(element, "technical_name");
            if (!name.empty()) names.push_back(std::move(name));
        }
    }
    return Join(names);
}

// Conditions and exceptions by their texts, saying which are switched off.
std::string Rules(const json& elements) {
    std::vector<std::string> names;
    if (elements.is_array()) {
        for (const auto& element : elements) {
            auto name = TextAt(At(element, "description"), "value");
            if (name.empty()) name = TextAt(element, "technical_name");
            if (name.empty()) name = TextAt(element, "id");
            if (At(element, "active") == false) name += " (inactive)";
            names.push_back(std::move(name));
        }
    }
    return Join(names);
}

// "ZVAR (Manual, Optional)" for every variable among the subcomponents.
std::string Variables(const json& components) {
    std::vector<std::string> variables;
    if (components.is_array()) {
        for (const auto& c : components) {
            if (TextAt(c, "kind").rfind("Variable", 0) != 0) continue;
            std::vector<std::string> how;
            for (const char* key : {"proc_type", "input_type"}) {
                auto value = TextAt(c, key);
                if (!value.empty()) how.push_back(std::move(value));
            }
            variables.push_back(TextAt(c, "technical_name") +
                                (how.empty() ? "" : " (" + Join(how) + ")"));
        }
    }
    return Join(variables);
}

// What a variable is defined as; only a variable holds these.
void AddVariableLines(BwLines& lines, const json& main) {
    if (TextAt(main, "kind").rfind("Variable", 0) != 0) return;
    AddLine(lines, "Characteristic", TextAt(main, "info_object"));
    AddLine(lines, "Processing Type", TextAt(main, "proc_type"));
    AddLine(lines, "Input Type", TextAt(main, "input_type"));
    AddLine(lines, "Represents", TextAt(main, "represents"));
    AddLine(lines, "BRFplus Function", TextAt(At(main, "brf_plus_function"), "name"));
}

// The characteristics a filter restricts.
std::string Characteristics(const json& selections) {
    std::vector<std::string> names;
    if (selections.is_array()) {
        for (const auto& selection : selections) {
            auto name = TextAt(selection, "info_object");
            if (!name.empty()) names.push_back(std::move(name));
        }
    }
    return Join(names);
}

// What of the main component is worth a line of its own.
void AddComponentLines(BwLines& lines, const json& main) {
    if (!main.is_object()) return;
    AddLine(lines, "Rows", Names(At(main, "rows")));
    AddLine(lines, "Columns", Names(At(main, "columns")));
    AddLine(lines, "Free Characteristics", Names(At(main, "free")));
    // A filter component holds its selections itself, a query in <filter>.
    const auto& filter = main.contains("filter") ? At(main, "filter") : main;
    AddLine(lines, "Filter Characteristics", Characteristics(At(filter, "selections")));
    AddLine(lines, "Conditions", Rules(At(main, "conditions")));
    AddLine(lines, "Exceptions", Rules(At(main, "exceptions")));
    AddLine(lines, "Zero Suppression", TextAt(At(main, "zero_suppression"), "mode"));
}

}  // namespace

BwLines BwQueryLines(const BwQueryComponentDetail& d) {
    BwLines lines;
    if (d.definition) {
        AddLine(lines, "Definition", d.definition->formula);
        if (d.definition->exception_aggregation) {
            AddLine(lines, "Exception Aggregation",
                    Describe(*d.definition->exception_aggregation));
        }
    }
    for (const auto& m : d.members) {
        AddLine(lines, "Member " + (m.description.empty() ? m.name : m.description),
                m.formula);
    }
    for (const auto& r : d.references) {
        if (r.key_figure.empty() && !r.exception_aggregation) continue;
        const auto formula = r.attributes.find("formula");
        if (formula != r.attributes.end()) {
            AddLine(lines, "Component " + r.name, formula->second);
        }
    }
    AddComponentLines(lines, d.main_component);
    AddVariableLines(lines, d.main_component);
    AddLine(lines, "Variables", Variables(d.sub_components));
    AddUnknownParts(lines, d.unknown_parts);
    AddLine(lines, "Media Type", d.media_type);
    return lines;
}

namespace {

void PutFlag(json& j, const char* key, const std::optional<bool>& value) {
    if (value) j[key] = *value;
}

void PutNumber(json& j, const char* key, const std::optional<int>& value) {
    if (value) j[key] = *value;
}

json InlineTypeToJson(const BwInlineType& t) {
    json j = json::object();
    Put(j, "name", t.name);
    Put(j, "data_element_name", t.data_element_name);
    Put(j, "primitive_type", t.primitive_type);
    Put(j, "global_element_name", t.global_element_name);
    Put(j, "semantic_type", t.semantic_type);
    PutNumber(j, "length", t.length);
    PutNumber(j, "precision", t.precision);
    PutNumber(j, "scale", t.scale);
    return j;
}

void PutText(json& j, const char* key, const std::optional<BwLocalizedText>& text) {
    if (!text) return;
    json t = json::object();
    Put(t, "text_type", text->text_type);
    Put(t, "label", text->label);
    Put(t, "quick_info", text->quick_info);
    j[key] = std::move(t);
}

json LocalPropertiesToJson(const BwLocalProperties& p) {
    json j = json::object();
    Put(j, "kind", p.kind);
    PutText(j, "descriptions", p.descriptions);
    PutText(j, "end_user_texts", p.end_user_texts);
    if (p.inline_type) j["inline_type"] = InlineTypeToJson(*p.inline_type);
    Put(j, "document_property", p.document_property);
    Put(j, "display", p.display);
    Put(j, "selection", p.selection);
    Put(j, "filter_value_selection_mode", p.filter_value_selection_mode);
    Put(j, "authorization_relevant", p.authorization_relevant);
    PutFlag(j, "referential_integrity", p.referential_integrity);
    PutNumber(j, "digits_to_display", p.digits_to_display);
    PutNumber(j, "decimal_places", p.decimal_places);
    return j;
}

json NavigationAttributeToJson(const BwNavigationAttribute& a) {
    json j = {{"info_object", a.info_object}};
    Put(j, "alias", a.alias);
    Put(j, "display", a.display);
    Put(j, "description", a.description);
    Put(j, "info_object_type", a.info_object_type);
    Put(j, "filter_value_selection", a.filter_value_selection);
    Put(j, "compounding_parent", a.compounding_parent);
    PutText(j, "descriptions", a.descriptions);
    PutText(j, "end_user_texts", a.end_user_texts);
    if (a.local_properties) j["local_properties"] = LocalPropertiesToJson(*a.local_properties);
    return j;
}

json ParameterToJson(const BwElementParameter& p) {
    json j = json::object();
    PutFlag(j, "mandatory", p.mandatory);
    PutFlag(j, "multiple_selections", p.multiple_selections);
    if (p.default_value) {
        json v = json::object();
        Put(v, "value", p.default_value->value);
        Put(v, "value_int", p.default_value->value_int);
        j["default_value"] = std::move(v);
    }
    if (p.default_expression) {
        json x = json::object();
        PutFlag(x, "nil", p.default_expression->nil);
        Put(x, "language", p.default_expression->language);
        Put(x, "formula", p.default_expression->formula);
        j["default_expression"] = std::move(x);
    }
    return j;
}

json RestrictionToJson(const BwElementRestriction& r) {
    json j = json::object();
    Put(j, "element", r.element);
    if (!r.value_filters.empty()) {
        json filters = json::array();
        for (const auto& f : r.value_filters) {
            json filter = json::object();
            Put(filter, "value", f.value);
            Put(filter, "value_int", f.value_int);
            filters.push_back(std::move(filter));
        }
        j["value_filter"] = std::move(filters);
    }
    return j;
}

json ConsumptionViewToJson(const BwConsumptionViewProperties& v) {
    json j = json::object();
    Put(j, "value", v.value);
    Put(j, "object_type", v.object_type);
    Put(j, "meta_object", v.meta_object);
    Put(j, "field_name", v.field_name);
    Put(j, "sid_conversion_type", v.sid_conversion_type);
    PutFlag(j, "ods_only", v.ods_only);
    PutFlag(j, "non_cumulative", v.non_cumulative);
    PutFlag(j, "high_cardinality", v.high_cardinality);
    return j;
}

json FieldPropertiesToJson(const BwElementFieldProperties& p) {
    json j = json::object();
    Put(j, "conversion_exit_source", p.conversion_exit_source);
    Put(j, "selection_direct", p.selection_direct);
    Put(j, "selection_options", p.selection_options);
    Put(j, "selection_type", p.selection_type);
    PutNumber(j, "output_length", p.output_length);
    PutNumber(j, "position", p.position);
    PutFlag(j, "transfer", p.transfer);
    PutFlag(j, "transfer_not_allowed", p.transfer_not_allowed);
    return j;
}

json LinkToJson(const BwAtomLink& link) {
    json j = json::object();
    Put(j, "href", link.href);
    Put(j, "rel", link.rel);
    Put(j, "hreflang", link.hreflang);
    Put(j, "title", link.title);
    Put(j, "length", link.length);
    return j;
}

// The options of an element that have no place in the generic field.
void AddElementOptionsJson(const BwElementDetail& e, json& field) {
    if (e.inline_type) field["inline_type"] = InlineTypeToJson(*e.inline_type);
    PutText(field, "description_text", e.description_text);
    PutText(field, "descriptions", e.descriptions);
    PutText(field, "end_user_texts", e.end_user_texts);
    if (e.local_properties) {
        field["local_properties"] = LocalPropertiesToJson(*e.local_properties);
    }
    if (e.parameter) field["parameter"] = ParameterToJson(*e.parameter);
    if (e.restriction) field["restriction"] = RestrictionToJson(*e.restriction);
    if (e.consumption_view_properties) {
        field["consumption_view_properties"] =
            ConsumptionViewToJson(*e.consumption_view_properties);
    }
    if (e.field_properties) {
        field["field_properties"] = FieldPropertiesToJson(*e.field_properties);
    }
    if (!e.links.empty()) {
        json links = json::array();
        for (const auto& l : e.links) links.push_back(LinkToJson(l));
        field["link"] = std::move(links);
    }
    Put(field, "conversion_type", e.conversion_type);
    Put(field, "sid_determination_mode", e.sid_determination_mode);
    Put(field, "sid_keyfigure", e.sid_keyfigure);
    Put(field, "uuid", e.uuid);
    Put(field, "association_last_changed", e.association_last_changed);
    Put(field, "association_type", e.association_type);
    PutFlag(field, "association_valid", e.association_valid);
    Put(field, "semantic_description_type", e.semantic_description_type);
    Put(field, "semantics", e.semantics);
    Put(field, "short_description", e.short_description);
    Put(field, "temporal_join_field", e.temporal_join_field);
    Put(field, "fixed_unit_int_value", e.fixed_unit_int_value);
    PutFlag(field, "hidden", e.hidden);
    PutFlag(field, "lower_case", e.lower_case);
    PutFlag(field, "navigational_attribute", e.navigational_attribute);
    PutFlag(field, "forced_group_by", e.forced_group_by);
    PutFlag(field, "staging_only_field", e.staging_only_field);
    PutFlag(field, "use_short_description", e.use_short_description);
    PutNumber(field, "output_length", e.output_length);
    PutFlag(field, "aggregation_can_be_overwritten", e.aggregation_can_be_overwritten);
    PutFlag(field, "grouped_extraction", e.grouped_extraction);
    PutFlag(field, "perform_master_data_check", e.perform_master_data_check);
    Put(field, "aggregation_type", e.aggregation_type);
    Put(field, "default_aggregation_type", e.default_aggregation_type);
    Put(field, "int_type", e.int_type);
    Put(field, "master_data_check_object_name", e.master_data_check_object_name);
    Put(field, "master_data_check_object_type", e.master_data_check_object_type);
    Put(field, "transfer_routine", e.transfer_routine);
    PutNumber(field, "posit", e.posit);
}

}  // namespace

namespace {

// What an element says beyond the columns of the field table, on one line.
std::string ElementOptions(const BwElementDetail& e) {
    std::vector<std::string> parts;
    const auto add = [&parts](const char* label, const std::string& value) {
        if (!value.empty()) parts.push_back(std::string(label) + "=" + value);
    };
    const auto flag = [&parts](const char* label, const std::optional<bool>& value) {
        if (value.value_or(false)) parts.push_back(label);
    };
    if (e.inline_type) {
        add("data element", e.inline_type->data_element_name);
        add("semantic type", e.inline_type->semantic_type);
    }
    flag("lower case", e.lower_case);
    flag("hidden", e.hidden);
    flag("forced group by", e.forced_group_by);
    flag("staging only", e.staging_only_field);
    add("semantics", e.semantics);
    if (e.local_properties) {
        const auto& p = *e.local_properties;
        add("display", p.display);
        add("selection", p.selection);
        add("filter value selection", p.filter_value_selection_mode);
        flag("referential integrity", p.referential_integrity);
        add("authorization relevant", p.authorization_relevant);
    }
    if (e.parameter) {
        const auto& p = *e.parameter;
        parts.push_back(p.mandatory.value_or(false) ? "parameter=mandatory" : "parameter=optional");
        if (p.default_value) add("default", p.default_value->value);
        if (p.default_expression) add("default formula", p.default_expression->formula);
    }
    if (e.restriction) {
        std::string values;
        for (const auto& f : e.restriction->value_filters) {
            values += (values.empty() ? "" : "|") + f.value;
        }
        add("restriction", values);
    }
    if (e.field_properties) {
        const auto& p = *e.field_properties;
        add("conversion exit", p.conversion_exit_source);
        add("selection type", p.selection_type);
        add("selection options", p.selection_options);
        flag("transfer not allowed", p.transfer_not_allowed);
    }
    add("temporal join field", e.temporal_join_field);
    add("transfer routine", e.transfer_routine);
    add("master data check", e.master_data_check_object_name);
    return Join(parts);
}

void AddElementLines(BwLines& lines, const std::string& name, const BwElementDetail& e) {
    AddLine(lines, name + " options", ElementOptions(e));
}

}  // namespace

void BwAddElementJson(const BwElementDetail& e, json& field) {
    Put(field, "info_object", e.info_object);
    Put(field, "description", e.description);
    Put(field, "role", e.role);
    Put(field, "aggregation", e.aggregation);
    Put(field, "unit_element", e.unit_element);
    Put(field, "fixed_unit", e.fixed_unit);
    Put(field, "fixed_currency", e.fixed_currency);
    if (!e.compounding.empty()) field["compounding"] = e.compounding;
    if (!e.nav_attributes.empty()) {
        json attributes = json::array();
        for (const auto& a : e.nav_attributes) {
            attributes.push_back(NavigationAttributeToJson(a));
        }
        field["nav_attributes"] = std::move(attributes);
    }
    Put(field, "base_iobj", e.base_iobj);
    Put(field, "time_dependent", e.time_dependent);
    Put(field, "conversion_routine", e.conversion_routine);
    Put(field, "data_type", e.data_type);
    Put(field, "precision", e.precision);
    Put(field, "scale", e.scale);
    if (e.decimals.has_value()) field["decimal_places"] = *e.decimals;
    Put(field, "dimension", e.dimension);
    Put(field, "non_cumulative", e.non_cumulative);
    AddElementOptionsJson(e, field);
    if (!e.extra.empty()) field["extra"] = e.extra;
}

json BwInfoObjectToJson(const BwInfoObjectDetail& d) {
    json j = {{"name", d.name}, {"iobj_type", d.iobj_type}};
    Put(j, "subtype", d.subtype);
    Put(j, "description", d.description);
    Put(j, "short_description", d.short_description);
    Put(j, "data_type", d.data_type);
    Put(j, "length", d.length);
    Put(j, "precision", d.precision);
    Put(j, "scale", d.scale);
    Put(j, "output_length", d.output_length);
    Put(j, "conversion_routine", d.conversion_routine);
    Put(j, "field_name", d.field_name);
    Put(j, "data_element", d.data_element);
    if (!d.texts.empty()) {
        json texts = json::array();
        for (const auto& t : d.texts) {
            texts.push_back({{"language", t.language},
                             {"short", t.short_text},
                             {"long", t.long_text}});
        }
        j["texts"] = std::move(texts);
    }
    Put(j, "info_area", d.info_area);
    Put(j, "created_by", d.created_by);
    Put(j, "created_at", d.created_at);
    Put(j, "changed_by", d.changed_by);
    Put(j, "changed_at", d.changed_at);

    Put(j, "keyfigure_type", d.keyfigure_type);
    Put(j, "aggregation", d.aggregation);
    if (!d.exception_aggregation.type.empty() ||
        !d.exception_aggregation.ref_characteristic.empty()) {
        j["exception_aggregation"] = BwExceptionAggregationToJson(d.exception_aggregation);
    }
    Put(j, "unit_iobj", d.unit_iobj);
    Put(j, "fixed_unit", d.fixed_unit);
    Put(j, "fixed_currency", d.fixed_currency);
    if (d.decimals.has_value()) j["decimals"] = *d.decimals;
    Put(j, "inventory_type", d.inventory_type);
    Put(j, "inventory", d.inventory);
    Put(j, "inflow", d.inflow);
    Put(j, "outflow", d.outflow);
    Put(j, "value_change", d.value_change);
    if (d.stock_coverage.has_value()) {
        j["stock_coverage"] = BwStockCoverageToJson(*d.stock_coverage);
    }
    // A key figure has these only if its document does.
    const bool characteristic = d.iobj_type != "KYF";
    if (characteristic || d.options.master_data) {
        j["master_data"] = MasterDataToJson(d.master_data);
    }
    if (characteristic || d.options.text_properties) {
        j["text_properties"] = TextPropertiesToJson(d.text_properties);
    }
    if (characteristic || d.options.hierarchy_properties) {
        j["hierarchies"] = BwHierarchiesToJson(d.hierarchies);
    }
    Put(j, "master_data_access", d.master_data_access);
    Put(j, "master_data_read_class", d.master_data_read_class);
    if (!d.compounding.empty()) j["compounding"] = d.compounding;
    Put(j, "reference_iobj", d.reference_iobj);
    if (!d.attributes.empty()) {
        json attributes = json::array();
        for (const auto& a : d.attributes) {
            json attribute = {{"name", a.name},
                              {"type", a.type},
                              {"time_dependent", a.time_dependent}};
            Put(attribute, "nav_name", a.nav_name);
            Put(attribute, "order", a.order);
            if (!a.extra.empty()) attribute["extra"] = a.extra;
            attributes.push_back(std::move(attribute));
        }
        j["attributes"] = std::move(attributes);
    }
    bw_iobj::AddOptionsJson(d, j);
    if (d.options.tlogo_properties) {
        j["tlogo_properties"] = TlogoToJson(*d.options.tlogo_properties);
    }
    if (!d.extra.empty()) j["extra"] = d.extra;
    Put(j, "media_type", d.media_type);
    j["warnings"] = d.warnings;
    PutUnknownParts(j, d.unknown_parts, d.extra);
    return j;
}

BwLines BwInfoObjectLines(const BwInfoObjectDetail& d) {
    BwLines lines;
    AddLine(lines, "Type", d.iobj_type);
    std::string type = d.data_type;
    if (d.precision > 0) {
        type += "(" + std::to_string(d.precision) + "," + std::to_string(d.scale) + ")";
    } else if (d.length > 0) {
        type += "(" + std::to_string(d.length) + ")";
    }
    AddLine(lines, "Data Type", type);
    AddLine(lines, "Conversion Routine", d.conversion_routine);
    AddLine(lines, "Aggregation", d.aggregation);
    auto exception = d.exception_aggregation.type;
    if (!exception.empty() && !d.exception_aggregation.ref_characteristic.empty()) {
        exception += " by " + d.exception_aggregation.ref_characteristic;
    }
    AddLine(lines, "Exception Aggregation", exception);
    AddLine(lines, "Unit", d.unit_iobj);
    AddLine(lines, "Fixed Unit", d.fixed_unit);
    AddLine(lines, "Fixed Currency", d.fixed_currency);
    if (d.decimals.has_value()) AddLine(lines, "Decimals", std::to_string(*d.decimals));
    if (d.inventory_type == "2") {
        AddLine(lines, "Non-cumulative", "inflow " + d.inflow + ", outflow " + d.outflow);
    } else if (d.inventory_type == "1") {
        AddLine(lines, "Non-cumulative", d.value_change.empty()
                                             ? std::string("value change")
                                             : "value change " + d.value_change);
    }
    if (d.stock_coverage.has_value()) {
        auto coverage = "stock " + d.stock_coverage->stock_keyfigure + ", demand " +
                        d.stock_coverage->demand_keyfigure;
        if (!d.stock_coverage->time_granularity.empty()) {
            coverage += ", per " + d.stock_coverage->time_granularity;
        }
        AddLine(lines, "Stock Coverage", coverage);
    }
    AddLine(lines, "Compounding", Join(d.compounding));
    AddLine(lines, "Reference InfoObject", d.reference_iobj);
    std::vector<std::string> attributes;
    for (const auto& a : d.attributes) attributes.push_back(a.name + " (" + a.type + ")");
    AddLine(lines, "Attributes", Join(attributes));
    if (d.iobj_type != "KYF") {
        AddLine(lines, "Master Data", d.master_data.enabled ? "yes" : "no");
        AddLine(lines, "Texts", d.text_properties.enabled ? "yes" : "no");
        AddLine(lines, "Hierarchies", d.hierarchies.enabled ? "yes" : "no");
        AddLine(lines, "Read Class", d.master_data_read_class);
    }
    bw_iobj::AddOptionsLines(d, lines);
    AddUnknownParts(lines, d.unknown_parts);
    AddLine(lines, "Media Type", d.media_type);
    return lines;
}

json BwAdsoDetailToJson(const BwAdsoDetail& detail) {
    json j;
    j["name"] = detail.name;
    j["description"] = detail.description;
    j["package"] = detail.package_name;
    json fields = json::array();
    for (const auto& f : detail.fields) {
        json field = {{"name", f.name},
                      {"description", f.description},
                      {"info_object", f.info_object},
                      {"data_type", f.data_type},
                      {"length", f.length},
                      {"decimals", f.decimals},
                      {"key", f.key}};
        BwAddElementJson(f.element, field);
        fields.push_back(std::move(field));
    }
    j["fields"] = std::move(fields);
    j["settings"] = detail.settings;
    Put(j, "model_type", detail.model_type);
    bw_adso::AddOptionsJson(detail, j);
    if (detail.options.tlogo_properties) {
        j["tlogo_properties"] = TlogoToJson(*detail.options.tlogo_properties);
    }
    Put(j, "media_type", detail.media_type);
    j["warnings"] = detail.warnings;
    PutUnknownParts(j, detail.unknown_parts, detail.extra);
    return j;
}

BwTextTable BwAdsoFieldTable(const BwAdsoDetail& detail) {
    BwTextTable table;
    table.headers = {"Field", "Type", "Length", "Key", "InfoObject", "Role", "Aggr", "Unit"};
    for (const auto& f : detail.fields) {
        const auto& e = f.element;
        const auto unit = !e.unit_element.empty() ? e.unit_element
                          : !e.fixed_unit.empty() ? e.fixed_unit
                                                  : e.fixed_currency;
        table.rows.push_back({f.name, f.data_type,
                              f.length > 0 ? std::to_string(f.length) : "", f.key ? "X" : "",
                              f.info_object, e.role,
                              e.aggregation == "NONE" ? "" : e.aggregation, unit});
    }
    return table;
}

BwLines BwAdsoLines(const BwAdsoDetail& detail) {
    BwLines lines;
    AddLine(lines, "Model Type", detail.model_type);
    for (const auto& [name, value] : detail.settings) AddLine(lines, name, value);
    for (const auto& f : detail.fields) {
        AddLine(lines, f.name + " compounded to", Join(f.element.compounding));
        std::vector<std::string> attributes;
        for (const auto& a : f.element.nav_attributes) attributes.push_back(a.alias);
        AddLine(lines, f.name + " navigation", Join(attributes));
        AddElementLines(lines, f.name, f.element);
    }
    bw_adso::AddOptionsLines(detail, lines);
    AddUnknownParts(lines, detail.unknown_parts);
    AddLine(lines, "Media Type", detail.media_type);
    return lines;
}

namespace {

json ObjectRefToJson(const BwAdtObjectRef& ref) {
    json j = json::object();
    Put(j, "uri", ref.uri);
    Put(j, "type", ref.type);
    Put(j, "name", ref.name);
    Put(j, "parent_uri", ref.parent_uri);
    Put(j, "package_name", ref.package_name);
    Put(j, "description", ref.description);
    return j;
}

json TlogoToJson(const BwTlogoProperties& t) {
    json j = json::object();
    Put(j, "responsible", t.responsible);
    Put(j, "master_language", t.master_language);
    Put(j, "master_system", t.master_system);
    Put(j, "abap_language_version", t.abap_language_version);
    Put(j, "name", t.name);
    Put(j, "changed_at", t.changed_at);
    Put(j, "version", t.version);
    Put(j, "created_at", t.created_at);
    Put(j, "changed_by", t.changed_by);
    Put(j, "created_by", t.created_by);
    Put(j, "description", t.description);
    Put(j, "description_text_limit", t.description_text_limit);
    Put(j, "language", t.language);
    Put(j, "info_area", t.info_area);
    Put(j, "application_component", t.application_component);
    Put(j, "object_version", t.object_version);
    Put(j, "object_status", t.object_status);
    Put(j, "content_state", t.content_state);
    if (t.container_ref) j["container_ref"] = ObjectRefToJson(*t.container_ref);
    if (t.package_ref) j["package_ref"] = ObjectRefToJson(*t.package_ref);
    if (!t.links.empty()) {
        json links = json::array();
        for (const auto& link : t.links) links.push_back(LinkToJson(link));
        j["link"] = std::move(links);
    }
    if (t.adt_template) {
        json tmpl = json::object();
        Put(tmpl, "name", t.adt_template->name);
        json properties = json::array();
        for (const auto& p : t.adt_template->properties) {
            json property = json::object();
            Put(property, "key", p.key);
            Put(property, "value", p.value);
            properties.push_back(std::move(property));
        }
        if (!properties.empty()) tmpl["adt_property"] = std::move(properties);
        j["adt_template"] = std::move(tmpl);
    }
    return j;
}

json DimensionsToJson(const std::vector<BwHcprDimension>& dimensions) {
    json out = json::array();
    for (const auto& d : dimensions) {
        json j = {{"name", d.name}};
        PutText(j, "descriptions", d.descriptions);
        PutText(j, "end_user_texts", d.end_user_texts);
        if (!d.child.empty()) j["child"] = d.child;
        out.push_back(std::move(j));
    }
    return out;
}

json RequiredEntityToJson(const BwHcprRequiredEntity& r) {
    json j = json::object();
    Put(j, "schema_version", r.schema_version);
    Put(j, "name", r.name);
    Put(j, "physical_schema_name", r.physical_schema_name);
    PutFlag(j, "read_only", r.read_only);
    PutFlag(j, "with_hana_model", r.with_hana_model);
    PutFlag(j, "with_column_view", r.with_column_view);
    PutFlag(j, "planning_enabled", r.planning_enabled);
    Put(j, "field_name_prefix", r.field_name_prefix);
    Put(j, "virtual_navigation_attributes", r.virtual_navigation_attributes);
    Put(j, "setable_runtime_properties", r.setable_runtime_properties);
    PutText(j, "end_user_texts", r.end_user_texts);
    if (!r.key_element.empty()) j["key_element"] = r.key_element;
    if (!r.dimensions.empty()) j["dimensions"] = DimensionsToJson(r.dimensions);
    if (!r.elements.empty()) j["elements"] = BwElementsToJson(r.elements);
    if (r.tlogo_properties) j["tlogo_properties"] = TlogoToJson(*r.tlogo_properties);
    return j;
}

json RuntimeToJson(const BwHcprRuntimeProperties& p) {
    json j = json::object();
    Put(j, "cache_delay", p.cache_delay);
    Put(j, "cache_mode", p.cache_mode);
    Put(j, "cache_usage_mode", p.cache_usage_mode);
    PutFlag(j, "calculate_with_high_precision", p.calculate_with_high_precision);
    Put(j, "data_integrity", p.data_integrity);
    Put(j, "delta_cache_class_name", p.delta_cache_class_name);
    PutFlag(j, "force_cache_usage", p.force_cache_usage);
    Put(j, "hana_optimizations", p.hana_optimizations);
    Put(j, "info_provider_grouping", p.info_provider_grouping);
    PutFlag(j, "materialize_intermediate_query_result", p.materialize_intermediate_query_result);
    Put(j, "materialize_intermediate_query_result_enum_field",
        p.materialize_intermediate_query_result_enum_field);
    PutFlag(j, "force_db_push_down", p.force_db_push_down);
    Put(j, "nls_usage", p.nls_usage);
    PutFlag(j, "no_parallel_processing", p.no_parallel_processing);
    Put(j, "read_mode", p.read_mode);
    PutFlag(j, "update_cache_by_delta_process", p.update_cache_by_delta_process);
    PutFlag(j, "use_selection_of_structure_elements", p.use_selection_of_structure_elements);
    Put(j, "profile", p.profile);
    PutFlag(j, "most_recent_master_data", p.most_recent_master_data);
    return j;
}

json TemporalFieldObjectsToJson(const std::vector<BwHcprTemporalFieldObject>& objects) {
    json out = json::array();
    for (const auto& o : objects) {
        json j = json::object();
        Put(j, "name", o.name);
        Put(j, "field", o.field);
        Put(j, "input", o.input);
        Put(j, "reference_object", o.reference_object);
        Put(j, "reference_alias", o.reference_alias);
        Put(j, "additional_field", o.additional_field);
        out.push_back(std::move(j));
    }
    return out;
}

json TemporalJoinProvidersToJson(const std::vector<BwHcprTemporalJoinProvider>& providers) {
    json out = json::array();
    for (const auto& p : providers) {
        json j = json::object();
        Put(j, "input", p.input);
        Put(j, "base_name", p.base_name);
        out.push_back(std::move(j));
    }
    return out;
}

json TemporalOperandsToJson(const std::vector<BwHcprTemporalOperand>& operands) {
    json out = json::array();
    for (const auto& o : operands) {
        json j = json::object();
        Put(j, "input", o.input);
        Put(j, "temporal_argument", o.temporal_argument);
        Put(j, "compounded_temporal_argument", o.compounded_temporal_argument);
        Put(j, "key_date_derivation_type", o.key_date_derivation_type);
        if (o.shift) {
            json shift = json::object();
            Put(shift, "day", o.shift->day);
            Put(shift, "to_special", o.shift->to_special);
            j["shift"] = std::move(shift);
        }
        out.push_back(std::move(j));
    }
    return out;
}

json HcprInputToJson(const BwHcprInput& input) {
    json j = {{"name", input.name}, {"provider", input.provider}};
    Put(j, "alias", input.alias);
    Put(j, "provider_type", input.provider_type);
    json mappings = json::array();
    for (const auto& m : input.mappings) {
        json mapping = {{"target", m.target}};
        Put(mapping, "source", m.source);
        if (m.constant.has_value()) mapping["constant"] = *m.constant;
        if (m.is_null) mapping["null"] = true;
        Put(mapping, "int_value", m.int_value);
        Put(mapping, "type", m.type);
        if (!m.extra.empty()) mapping["extra"] = m.extra;
        mappings.push_back(std::move(mapping));
    }
    j["mappings"] = std::move(mappings);
    if (!input.extra.empty()) j["extra"] = input.extra;
    PutFlag(j, "select_all", input.select_all);
    Put(j, "last_modified", input.last_modified);
    PutFlag(j, "hidden_temporal_fields", input.hidden_temporal_fields);
    if (input.runtime_properties) {
        j["runtime_properties"] = RuntimeToJson(*input.runtime_properties);
    }
    if (!input.temporal_elements.empty()) {
        j["temporal_elements"] = BwElementsToJson(input.temporal_elements);
    }
    if (!input.technical_elements.empty()) {
        j["technical_elements"] = BwElementsToJson(input.technical_elements);
    }
    return j;
}

std::string UnitOf(const BwElementDetail& e) {
    if (!e.unit_element.empty()) return e.unit_element;
    return !e.fixed_unit.empty() ? e.fixed_unit : e.fixed_currency;
}

}  // namespace

json BwElementsToJson(const std::vector<BwElementDetail>& elements) {
    json fields = json::array();
    for (const auto& e : elements) {
        json field = {{"name", e.name}, {"key", e.is_key}};
        BwAddElementJson(e, field);
        Put(field, "length", e.length);
        fields.push_back(std::move(field));
    }
    return fields;
}

json BwHcprToJson(const BwHcprDetail& d) {
    json j = {{"name", d.name}, {"description", d.description}, {"package", d.package_name}};
    Put(j, "info_area", d.info_area);
    json settings = json::object();
    for (const auto& [name, value] : d.settings) settings[name] = value;
    j["settings"] = std::move(settings);
    Put(j, "default_node", d.default_node);
    Put(j, "fields_node", d.fields_node);
    json nodes = json::array();
    for (const auto& n : d.nodes) {
        json node = {{"name", n.name}, {"type", n.type}};
        if (!n.properties.empty()) node["properties"] = n.properties;
        if (!n.joins.empty()) {
            json joins = json::array();
            for (const auto& join : n.joins) {
                json j_join = {{"properties", join.properties},
                               {"left_fields", join.left_fields},
                               {"right_fields", join.right_fields}};
                Put(j_join, "join_type", join.join_type);
                Put(j_join, "cardinality", join.cardinality);
                Put(j_join, "left_input", join.left_input);
                Put(j_join, "right_input", join.right_input);
                joins.push_back(std::move(j_join));
            }
            node["joins"] = std::move(joins);
        }
        node["elements"] = BwElementsToJson(n.elements);
        json inputs = json::array();
        for (const auto& input : n.inputs) inputs.push_back(HcprInputToJson(input));
        node["inputs"] = std::move(inputs);
        nodes.push_back(std::move(node));
    }
    j["nodes"] = std::move(nodes);
    j["fields"] = BwElementsToJson(d.fields);
    if (!d.temporal_field_objects.empty()) {
        j["temporal_field_objects"] = TemporalFieldObjectsToJson(d.temporal_field_objects);
    }
    if (!d.temporal_join_providers.empty()) {
        j["temporal_join_providers"] = TemporalJoinProvidersToJson(d.temporal_join_providers);
    }
    if (!d.temporal_operands.empty()) {
        j["temporal_operands"] = TemporalOperandsToJson(d.temporal_operands);
    }
    if (!d.dimensions.empty()) j["dimensions"] = DimensionsToJson(d.dimensions);
    Put(j, "schema_version", d.schema_version);
    Put(j, "name_qualifier", d.name_qualifier);
    Put(j, "object_type", d.object_type);
    Put(j, "data_category", d.data_category);
    Put(j, "deployment_schema_name", d.deployment_schema_name);
    Put(j, "physical_schema_name", d.physical_schema_name);
    Put(j, "field_name_prefix", d.field_name_prefix);
    PutFlag(j, "read_only", d.read_only);
    PutFlag(j, "with_hana_model", d.with_hana_model);
    PutFlag(j, "client_dependent", d.client_dependent);
    PutFlag(j, "stackable", d.stackable);
    PutFlag(j, "temporal_join", d.temporal_join);
    PutFlag(j, "left_outer_on_condition", d.left_outer_on_condition);
    PutFlag(j, "additional_grouping_before_join", d.additional_grouping_before_join);
    PutFlag(j, "visible_audit_characteristics", d.visible_audit_characteristics);
    PutFlag(j, "mpro_compatibility_mode", d.mpro_compatibility_mode);
    PutText(j, "descriptions", d.descriptions);
    PutText(j, "end_user_texts", d.end_user_texts);
    if (d.runtime_properties) j["runtime_properties"] = RuntimeToJson(*d.runtime_properties);
    if (d.tlogo_properties) j["tlogo_properties"] = TlogoToJson(*d.tlogo_properties);
    if (d.required_entity) j["required_entity"] = RequiredEntityToJson(*d.required_entity);
    if (!d.global_temporal_elements.empty()) {
        j["global_temporal_elements"] = BwElementsToJson(d.global_temporal_elements);
    }
    if (!d.extra.empty()) j["extra"] = d.extra;
    Put(j, "media_type", d.media_type);
    j["warnings"] = d.warnings;
    PutUnknownParts(j, d.unknown_parts, d.extra);
    return j;
}

namespace {

std::vector<std::string> ElementNamesOf(const std::vector<BwElementDetail>& elements) {
    std::vector<std::string> names;
    for (const auto& e : elements) names.push_back(e.name);
    return names;
}

}  // namespace

BwLines BwHcprLines(const BwHcprDetail& d) {
    BwLines lines;
    for (const auto& [name, value] : d.settings) AddLine(lines, name, value);
    for (const auto& o : d.temporal_field_objects) {
        AddLine(lines, "Temporal field", o.name + " " + o.input + "." + o.field);
    }
    for (const auto& p : d.temporal_join_providers) {
        AddLine(lines, "Temporal join provider", p.input);
    }
    for (const auto& o : d.temporal_operands) {
        AddLine(lines, "Temporal operand", o.input + " " + o.key_date_derivation_type);
    }
    for (const auto& dimension : d.dimensions) {
        AddLine(lines, "Dimension " + dimension.name, Join(dimension.child));
    }
    if (d.tlogo_properties) {
        AddLine(lines, "Responsible", d.tlogo_properties->responsible);
        AddLine(lines, "Changed by", d.tlogo_properties->changed_by);
        AddLine(lines, "Changed at", d.tlogo_properties->changed_at);
    }
    if (d.runtime_properties) {
        AddLine(lines, "Read mode", d.runtime_properties->read_mode);
        AddLine(lines, "Cache mode", d.runtime_properties->cache_mode);
    }
    if (d.required_entity) {
        AddLine(lines, "Required fields", Join(ElementNamesOf(d.required_entity->elements)));
    }
    for (const auto& n : d.nodes) {
        const auto node = n.name + " (" + n.type + ")";
        for (const auto& input : n.inputs) {
            const auto count = std::to_string(input.mappings.size()) + " mappings";
            AddLine(lines, node + " input " + input.provider,
                    input.provider_type.empty() ? count : input.provider_type + ", " + count);
        }
        for (const auto& join : n.joins) {
            std::string condition;
            for (const auto& [name, value] : join.properties) {
                condition += name + "=" + value + " ";
            }
            condition += "on " + Join(join.left_fields) + " = " + Join(join.right_fields);
            AddLine(lines, node + " join", condition);
        }
    }
    for (const auto& f : d.fields) {
        AddLine(lines, f.name + " compounded to", Join(f.compounding));
        std::vector<std::string> attributes;
        for (const auto& a : f.nav_attributes) attributes.push_back(a.alias);
        AddLine(lines, f.name + " navigation", Join(attributes));
    }
    for (const auto& f : d.fields) AddElementLines(lines, f.name, f);
    AddUnknownParts(lines, d.unknown_parts);
    AddLine(lines, "Media Type", d.media_type);
    return lines;
}

BwTextTable BwHcprMappingTable(const BwHcprDetail& d) {
    BwTextTable table;
    table.headers = {"Node", "Input", "Source", "Target"};
    for (const auto& n : d.nodes) {
        for (const auto& input : n.inputs) {
            for (const auto& m : input.mappings) {
                table.rows.push_back({n.name, input.provider,
                                      m.constant ? "'" + *m.constant + "'"
                                      : m.is_null ? std::string("null")
                                                  : m.source,
                                      m.target});
            }
        }
    }
    return table;
}

BwTextTable BwHcprFieldTable(const BwHcprDetail& d) {
    BwTextTable table;
    table.headers = {"Field", "Type", "InfoObject", "Role", "Aggr", "Unit", "Description"};
    for (const auto& e : d.fields) {
        table.rows.push_back({e.name, e.data_type, e.info_object, e.role,
                              e.aggregation == "NONE" ? "" : e.aggregation, UnitOf(e),
                              e.description});
    }
    return table;
}

namespace {

json TrfnFieldsToJson(const std::vector<BwTransformationField>& fields) {
    json out = json::array();
    for (const auto& f : fields) {
        json field = {{"name", f.name}, {"type", f.type},
                      {"aggregation", f.aggregation}, {"key", f.key}};
        Put(field, "posit", f.posit);
        Put(field, "default_aggregation", f.default_aggregation);
        BwAddElementJson(f.element, field);
        out.push_back(std::move(field));
    }
    return out;
}

json StepToJson(const BwTransformationStep& step) {
    json j = {{"kind", step.kind}, {"type", step.type}};
    Put(j, "formula", step.formula);
    Put(j, "constant", step.constant);
    Put(j, "lookup_object", step.lookup_object);
    Put(j, "lookup_type", step.lookup_type);
    Put(j, "error_handling", step.error_handling);
    Put(j, "time_dependency", step.time_dependency);
    Put(j, "routine_class", step.routine_class);
    Put(j, "routine_method", step.routine_method);
    Put(j, "conversion_tlogo", step.conversion_tlogo);
    Put(j, "conversion_type", step.conversion_type);
    Put(j, "id", step.id);
    Put(j, "rank", step.rank);
    Put(j, "step_type", step.step_type);
    Put(j, "time_dependency_value", step.time_dependency_value);
    PutFlag(j, "hana_runtime", step.hana_runtime);
    for (const auto& [key, reference, parameters] :
         {std::tuple<const char*, const char*, const std::vector<BwTransformationParameter>&>{
              "inputs", "output", step.inputs},
          {"outputs", "input", step.outputs}}) {
        json out = json::array();
        for (const auto& p : parameters) {
            json parameter = json::object();
            Put(parameter, "id", p.id);
            Put(parameter, reference, p.reference);
            out.push_back(std::move(parameter));
        }
        if (!out.empty()) j[key] = std::move(out);
    }
    if (!step.input_elements.empty()) {
        j["input_elements"] = BwElementsToJson(step.input_elements);
    }
    if (!step.output_elements.empty()) {
        j["output_elements"] = BwElementsToJson(step.output_elements);
    }
    return j;
}

json RuleEndsToJson(const std::vector<BwTransformationRuleEnd>& ends, const char* reference) {
    json out = json::array();
    for (const auto& e : ends) {
        json end = json::object();
        Put(end, "id", e.id);
        Put(end, reference, e.reference);
        Put(end, "element_ref", e.element_ref);
        PutFlag(end, "execute_transfer_routine", e.execute_transfer_routine);
        Put(end, "perform_conversion_exit", e.perform_conversion_exit);
        out.push_back(std::move(end));
    }
    return out;
}

json StructureToJson(const BwTransformationStructure& s) {
    json out = json::object();
    Put(out, "name", s.name);
    Put(out, "type", s.type);
    Put(out, "description", s.description);
    Put(out, "id", s.id);
    Put(out, "object_status", s.object_status);
    Put(out, "sub_type", s.sub_type);
    json segments = json::array();
    for (const auto& segment : s.segments) {
        json j = json::object();
        Put(j, "id", segment.id);
        Put(j, "name", segment.name);
        json dimensions = json::array();
        for (const auto& d : segment.dimensions) {
            json dimension = json::object();
            Put(dimension, "name", d.name);
            if (!d.child.empty()) dimension["child"] = d.child;
            dimensions.push_back(std::move(dimension));
        }
        if (!dimensions.empty()) j["dimensions"] = std::move(dimensions);
        segments.push_back(std::move(j));
    }
    if (!segments.empty()) out["segments"] = std::move(segments);
    return out;
}

std::string StepText(const BwTransformationStep& step) {
    std::string text = step.kind;
    const auto add = [&text](const std::string& label, const std::string& value) {
        if (!value.empty()) text += " " + label + value;
    };
    add("= ", step.formula);
    add("= ", step.constant);
    add("from ", step.lookup_object);
    add("(", step.lookup_type.empty() ? "" : step.lookup_type + ")");
    add("", step.routine_class.empty() ? step.routine_method
                                       : step.routine_class + "=>" + step.routine_method);
    add("", step.conversion_type);
    return text;
}

std::string Pairs(const std::map<std::string, std::string>& values) {
    std::vector<std::string> parts;
    for (const auto& [name, value] : values) parts.push_back(name + "=" + value);
    return Join(parts);
}

}  // namespace

json BwTransformationToJson(const BwTransformationDetail& d) {
    json j = {{"name", d.name},
              {"description", d.description},
              {"start_routine", d.start_routine},
              {"end_routine", d.end_routine},
              {"expert_routine", d.expert_routine},
              {"hana_runtime", d.hana_runtime},
              {"source_name", d.source_name},
              {"source_type", d.source_type},
              {"target_name", d.target_name},
              {"target_type", d.target_type}};
    Put(j, "abap_program", d.abap_program);
    Put(j, "class_name_a", d.class_name_a);
    Put(j, "class_name_m", d.class_name_m);
    json settings = json::object();
    for (const auto& [name, value] : d.settings) settings[name] = value;
    j["settings"] = std::move(settings);
    if (d.source) j["source"] = StructureToJson(*d.source);
    if (d.target) j["target"] = StructureToJson(*d.target);
    if (d.tlogo_properties) j["tlogo_properties"] = TlogoToJson(*d.tlogo_properties);
    PutFlag(j, "abap_endroutine_disabled", d.abap_endroutine_disabled);
    PutFlag(j, "allow_currency_and_unit_conversion", d.allow_currency_and_unit_conversion);
    PutFlag(j, "check_units_for_consistency", d.check_units_for_consistency);
    PutFlag(j, "enable_currency_and_unit_conversion", d.enable_currency_and_unit_conversion);
    PutFlag(j, "enable_error_handling_in_routines", d.enable_error_handling_in_routines);
    PutFlag(j, "enable_inverse_routines", d.enable_inverse_routines);
    PutFlag(j, "initialize_null_values", d.initialize_null_values);
    PutFlag(j, "unsupported_transformation", d.unsupported_transformation);
    Put(j, "hap_program", d.hap_program);
    Put(j, "sap_hana_execution_possible", d.sap_hana_execution_possible);
    j["source_fields"] = TrfnFieldsToJson(d.source_fields);
    j["target_fields"] = TrfnFieldsToJson(d.target_fields);

    json rules = json::array();
    for (const auto& r : d.rules) {
        json rule = {{"source_field", r.source_field},
                     {"target_field", r.target_field},
                     {"source_fields", r.source_fields},
                     {"target_fields", r.target_fields},
                     {"group_id", r.group_id},
                     {"group_description", r.group_description},
                     {"group_type", r.group_type},
                     {"rule_type", r.rule_type},
                     {"formula", r.formula},
                     {"constant", r.constant},
                     {"step_attributes", r.step_attributes}};
        Put(rule, "id", r.id);
        if (!r.step.type.empty()) rule["step"] = StepToJson(r.step);
        if (!r.further_steps.empty()) {
            json further = json::array();
            for (const auto& step : r.further_steps) further.push_back(StepToJson(step));
            rule["further_steps"] = std::move(further);
        }
        if (!r.extra.empty()) rule["extra"] = r.extra;
        Put(rule, "description", r.description);
        Put(rule, "conversion_type", r.conversion_type);
        Put(rule, "routine_type", r.routine_type);
        PutFlag(rule, "read_only", r.read_only);
        Put(rule, "ref_rule", r.ref_rule);
        if (!r.sources.empty()) rule["sources"] = RuleEndsToJson(r.sources, "input");
        if (!r.targets.empty()) rule["targets"] = RuleEndsToJson(r.targets, "output");
        rules.push_back(std::move(rule));
    }
    j["rules"] = std::move(rules);
    json groups = json::array();
    for (const auto& g : d.groups) {
        json group = json::object();
        Put(group, "id", g.id);
        Put(group, "description", g.description);
        Put(group, "type", g.type);
        Put(group, "source_segment", g.source_segment);
        Put(group, "target_segment", g.target_segment);
        groups.push_back(std::move(group));
    }
    if (!groups.empty()) j["groups"] = std::move(groups);

    json routines = json::array();
    for (const auto& r : d.routines) {
        json routine = {{"kind", r.kind}, {"class", r.class_name}, {"method", r.method}};
        Put(routine, "field", r.field);
        Put(routine, "rule_id", r.rule_id);
        if (!r.source.empty()) {
            routine["source"] = r.source;
            routine["extracted"] = r.extracted;
        }
        Put(routine, "source_uri", r.source_uri);
        Put(routine, "language", r.language);
        routines.push_back(std::move(routine));
    }
    j["routines"] = std::move(routines);
    Put(j, "media_type", d.media_type);
    j["warnings"] = d.warnings;
    PutUnknownParts(j, d.unknown_parts, d.extra);
    return j;
}

BwLines BwTransformationLines(const BwTransformationDetail& d) {
    BwLines lines;
    for (const auto& [name, value] : d.settings) {
        if (name != "description") AddLine(lines, name, value);
    }
    for (const auto* structure : {&d.source, &d.target}) {
        if (!*structure) continue;
        for (const auto& segment : (*structure)->segments) {
            AddLine(lines, (*structure)->name + " segment " + segment.id, segment.name);
        }
    }
    if (d.tlogo_properties) {
        AddLine(lines, "Object status", d.tlogo_properties->object_status);
        AddLine(lines, "Content state", d.tlogo_properties->content_state);
    }
    for (const auto& g : d.groups) {
        AddLine(lines, "Group " + g.id + " segments",
                g.source_segment.empty() && g.target_segment.empty()
                    ? std::string()
                    : g.source_segment + " -> " + g.target_segment);
    }
    for (std::size_t i = 0; i < d.rules.size(); ++i) {
        const auto& r = d.rules[i];
        std::string text = Join(r.source_fields) + " -> " + Join(r.target_fields) + ": " +
                           StepText(r.step);
        for (const auto& step : r.further_steps) text += "; " + StepText(step);
        if (!r.conversion_type.empty()) text += " [" + r.conversion_type + "]";
        AddLine(lines, "Rule " + (r.id.empty() ? std::to_string(i + 1) : r.id), text);
    }
    for (const auto& r : d.routines) {
        AddLine(lines, r.kind + " routine" + (r.field.empty() ? "" : " " + r.field),
                (r.class_name.empty() ? std::string() : r.class_name + "=>") + r.method);
        AddLine(lines, r.kind + " source", r.source.empty() ? "" : "\n" + r.source);
    }
    for (const auto& f : d.source_fields) AddElementLines(lines, "source " + f.name, f.element);
    for (const auto& f : d.target_fields) AddElementLines(lines, "target " + f.name, f.element);
    AddUnknownParts(lines, d.unknown_parts);
    AddLine(lines, "Media Type", d.media_type);
    return lines;
}

namespace {

// The typed blocks of the document beside the members that were there before:
// what a key already holds stays, the rest of the block is added.
void AddDtpBlocks(const json& document, json& j) {
    if (!document.is_object()) return;
    for (const char* key :
         {"general_information", "request_selection", "extraction_settings", "execution",
          "runtime_properties", "semantic_group", "error_handling", "usage_in_process_chains",
          "admissible_attributes", "dtp_execution", "source", "target", "overview", "filter"}) {
        const auto block = document.find(key);
        if (block == document.end()) continue;
        const json& typed = *block;
        if (j.contains(key)) {
            bw_tree::AddMissing(j[key], typed);
        } else {
            j[key] = typed;
        }
    }
    // The nodes of the program flow are the entries that were there before.
    const auto flow = document.find("program_flow");
    if (flow != document.end() && flow->is_object() && flow->contains("node")) {
        bw_tree::AddMissing(j["program_flow"], flow->at("node"));
    }
    const auto name = document.find("name");
    if (name != document.end()) j["document_name"] = *name;
}

}  // namespace

namespace {

// The adapters of the DataSource sources the overview describes.
std::string SourceAdapters(const json& document) {
    if (!document.is_object() || !document.contains("overview")) return "";
    const auto& overview = document.at("overview");
    if (!overview.is_object() || !overview.contains("object")) return "";
    const auto& found = overview.at("object");
    std::vector<std::string> names;
    for (const auto& object : found.is_array() ? found : json::array({found})) {
        if (!object.is_object() || !object.contains("data_source")) continue;
        const auto& source = object.at("data_source");
        if (!source.is_object() || !source.contains("adapter")) continue;
        const auto& adapter = source.at("adapter");
        for (const auto& a : adapter.is_array() ? adapter : json::array({adapter})) {
            if (a.is_object() && a.contains("name") && a.at("name").is_string()) {
                names.push_back(a.at("name").get<std::string>());
            }
        }
    }
    return Join(names);
}

}  // namespace

namespace {

std::string StringAt(const json& element, const char* key) {
    if (!element.is_object() || !element.contains(key) || !element.at(key).is_string()) return "";
    return element.at(key).get<std::string>();
}

// What generates and buffers the program flow, and where filter routines live.
void AddProgramFlowLines(BwLines& lines, const json& document) {
    if (!document.is_object()) return;
    const json none = json::object();
    const auto at = [&none](const json& element, const char* key) -> const json& {
        return element.is_object() && element.contains(key) ? element.at(key) : none;
    };
    const auto each = [](const json& found) {
        return found.is_array() ? found : json::array({found});
    };
    std::vector<std::string> programs;
    for (const auto& [label, key] : {std::pair{"error", "error_program"},
                                     std::pair{"filter", "filter_program"},
                                     std::pair{"HANA analysis", "hap_program"}}) {
        const auto name = StringAt(at(document, "general_information"), key);
        if (!name.empty()) programs.push_back(std::string(label) + " " + name);
    }
    AddLine(lines, "Programs", Join(programs));
    std::vector<std::string> storage;
    for (const auto& step : each(at(at(at(document, "runtime_properties"), "temporary_storage"),
                                    "storage"))) {
        if (at(step, "selected") == true) storage.push_back(StringAt(step, "description"));
    }
    AddLine(lines, "Temporary Storage", Join(storage));
    std::vector<std::string> methods;
    for (const auto& field : each(at(at(document, "filter"), "fields"))) {
        const auto class_name = StringAt(field, "class_name_m");
        if (class_name.empty()) continue;
        methods.push_back(StringAt(field, "name") + ": " + class_name + "=>" +
                          StringAt(field, "method_name_m"));
    }
    AddLine(lines, "Filter Routine Methods", Join(methods));
}

}  // namespace

json BwDtpToJson(const BwDtpDetail& d) {
    json j = {{"name", d.name},
              {"description", d.description},
              {"type", d.type},
              {"source_name", d.source_name},
              {"source_type", d.source_type},
              {"target_name", d.target_name},
              {"target_type", d.target_type},
              {"source_system", d.source_system},
              {"request_selection_mode", d.request_selection_mode},
              {"extraction_settings", d.extraction_settings},
              {"execution_settings", d.execution_settings},
              {"runtime_properties", d.runtime_properties},
              {"error_handling", d.error_handling},
              {"dtp_execution", d.dtp_execution},
              {"semantic_group_fields", d.semantic_group_fields},
              {"request_selection", d.request_selection},
              {"settings", d.settings}};
    json filter = json::array();
    for (const auto& f : d.filter_fields) {
        json selections = json::array();
        for (const auto& s : f.selections) {
            selections.push_back({{"low", s.low},
                                  {"high", s.high},
                                  {"op", s.op},
                                  {"excluding", s.excluding}});
        }
        json field = {{"name", f.name},
                      {"field", f.field},
                      {"selected", f.selected},
                      {"filter_selection", f.filter_selection},
                      {"selection_type", f.selection_type},
                      {"selections", std::move(selections)}};
        Put(field, "routine", f.routine);
        if (!f.extra.empty()) field["extra"] = f.extra;
        filter.push_back(std::move(field));
    }
    j["filter_fields"] = std::move(filter);
    if (!d.filter_attributes.empty()) j["filter_attributes"] = d.filter_attributes;
    Put(j, "filter_routine", d.filter_routine);
    json flow = json::array();
    for (const auto& p : d.program_flow) {
        flow.push_back({{"id", p.id}, {"type", p.type}, {"name", p.name}, {"next", p.next}});
    }
    j["program_flow"] = std::move(flow);
    AddDtpBlocks(d.document, j);
    Put(j, "media_type", d.media_type);
    j["warnings"] = d.warnings;
    PutUnknownParts(j, d.unknown_parts, d.extra);
    return j;
}

BwLines BwDtpLines(const BwDtpDetail& d) {
    BwLines lines;
    AddLine(lines, "Type", d.type);
    AddLine(lines, "Request selection", Pairs(d.request_selection));
    AddLine(lines, "Extraction", Pairs(d.extraction_settings));
    AddLine(lines, "Execution", Pairs(d.execution_settings));
    AddLine(lines, "Runtime", Pairs(d.runtime_properties));
    AddLine(lines, "Error handling", Pairs(d.error_handling));
    AddLine(lines, "DTP execution", Pairs(d.dtp_execution));
    AddLine(lines, "Semantic group", Join(d.semantic_group_fields));
    AddLine(lines, "Source Adapter", SourceAdapters(d.document));
    for (const auto& f : d.filter_fields) {
        std::vector<std::string> parts;
        for (const auto& s : f.selections) {
            parts.push_back(std::string(s.excluding ? "not " : "") + s.op + " " + s.low +
                            (s.high.empty() ? "" : ".." + s.high));
        }
        if (!f.routine.empty()) parts.push_back("routine: " + f.routine);
        AddLine(lines, "Filter " + (f.field.empty() ? f.name : f.field), Join(parts));
    }
    AddLine(lines, "Filter routine", d.filter_routine);
    AddProgramFlowLines(lines, d.document);
    AddUnknownParts(lines, d.unknown_parts);
    AddLine(lines, "Media Type", d.media_type);
    return lines;
}

namespace {

json LinksToJson(const std::vector<BwAtomLink>& links) {
    json out = json::array();
    for (const auto& link : links) out.push_back(LinkToJson(link));
    return out;
}

json GenericPropertiesToJson(const std::vector<BwRsdsGenericProperty>& properties) {
    json out = json::array();
    for (const auto& p : properties) {
        json j = json::object();
        Put(j, "attribute", p.attribute);
        Put(j, "value", p.value);
        out.push_back(std::move(j));
    }
    return out;
}

json AdapterToJson(const BwRsdsAdapter& adapter) {
    json out = json::object();
    Put(out, "kind", adapter.kind);
    for (const auto& a : bw_rsds::kAdapterTexts) Put(out, a.key, adapter.*(a.member));
    for (const auto& a : bw_rsds::kAdapterFlags) PutFlag(out, a.key, adapter.*(a.member));
    if (!adapter.admissible_attributes.empty()) {
        out["admissible_attributes"] = adapter.admissible_attributes;
    }
    if (!adapter.generic_property.empty()) {
        out["generic_property"] = GenericPropertiesToJson(adapter.generic_property);
    }
    json mappings = json::array();
    for (const auto& m : adapter.segment_mapping) {
        json mapping = json::object();
        Put(mapping, "id", m.id);
        Put(mapping, "external_id", m.external_id);
        json fields = json::array();
        for (const auto& f : m.field_mapping) {
            json field = json::object();
            for (const auto& a : bw_rsds::kFieldMappingTexts) Put(field, a.key, f.*(a.member));
            for (const auto& a : bw_rsds::kFieldMappingInts) PutNumber(field, a.key, f.*(a.member));
            for (const auto& a : bw_rsds::kFieldMappingFlags) PutFlag(field, a.key, f.*(a.member));
            if (!f.generic_property.empty()) {
                field["generic_property"] = GenericPropertiesToJson(f.generic_property);
            }
            fields.push_back(std::move(field));
        }
        if (!fields.empty()) mapping["field_mapping"] = std::move(fields);
        if (m.artefact_hana) {
            json hana = json::object();
            Put(hana, "semantics", m.artefact_hana->semantics);
            Put(hana, "category", m.artefact_hana->category);
            Put(hana, "name", m.artefact_hana->name);
            Put(hana, "status", m.artefact_hana->status);
            mapping["artefact_hana"] = std::move(hana);
        }
        if (!m.generic_property.empty()) {
            mapping["generic_property"] = GenericPropertiesToJson(m.generic_property);
        }
        mappings.push_back(std::move(mapping));
    }
    if (!mappings.empty()) out["segment_mapping"] = std::move(mappings);
    return out;
}

// The blocks below the root of a DataSource, apart from segments and adapter.
void AddRsdsRootJson(const BwRsdsDetail& d, json& j) {
    Put(j, "document_source_system", d.document_source_system);
    Put(j, "data_reconciliation", d.data_reconciliation);
    Put(j, "duplicate_records", d.duplicate_records);
    Put(j, "hybrid_access", d.hybrid_access);
    Put(j, "direct_access", d.direct_access);
    Put(j, "opening_balance", d.opening_balance);
    PutFlag(j, "extended_table", d.extended_table);
    PutFlag(j, "psa_in_char_format", d.psa_in_char_format);
    PutText(j, "description_text", d.description_text);
    if (d.delta_properties) {
        const auto& p = *d.delta_properties;
        json out = json::object();
        Put(out, "delta", p.delta);
        PutFlag(out, "zero_downtime", p.zero_downtime);
        PutFlag(out, "init_without_data", p.init_without_data);
        PutFlag(out, "real_time", p.real_time);
        j["delta_properties"] = std::move(out);
    }
    if (d.generic_delta_properties) {
        const auto& p = *d.generic_delta_properties;
        json out = json::object();
        Put(out, "gen_delta_field", p.gen_delta_field);
        Put(out, "gen_delta_type", p.gen_delta_type);
        Put(out, "time_zone", p.time_zone);
        Put(out, "upper_bound", p.upper_bound);
        Put(out, "lower_bound", p.lower_bound);
        j["generic_delta_properties"] = std::move(out);
    }
    if (d.conversion_properties) {
        const auto& p = *d.conversion_properties;
        json out = json::object();
        Put(out, "thousand_separator", p.thousand_separator);
        Put(out, "decimal_character", p.decimal_character);
        Put(out, "conversion_language", p.conversion_language);
        j["conversion_properties"] = std::move(out);
    }
    if (d.content_info) {
        json out = json::object();
        Put(out, "content_version", d.content_info->content_version);
        Put(out, "content_type", d.content_info->content_type);
        j["content_info"] = std::move(out);
    }
    if (d.technical_header_info) {
        const auto& p = *d.technical_header_info;
        json out = json::object();
        Put(out, "size_category_psa", p.size_category_psa);
        Put(out, "data_class_psa", p.data_class_psa);
        Put(out, "application_structure", p.application_structure);
        Put(out, "character_structure", p.character_structure);
        Put(out, "generated_program", p.generated_program);
        Put(out, "primary_segment_id", p.primary_segment_id);
        if (!p.adt_link.empty()) out["adt_link"] = LinksToJson(p.adt_link);
        j["technical_header_info"] = std::move(out);
    }
    if (!d.generic_property.empty()) {
        j["generic_property"] = GenericPropertiesToJson(d.generic_property);
    }
    if (d.tlogo_properties) j["tlogo_properties"] = TlogoToJson(*d.tlogo_properties);
}

json TechnicalSegmentToJson(const BwRsdsTechnicalSegmentInfo& t) {
    json out = json::object();
    Put(out, "psa_version", t.psa_version);
    Put(out, "psa_name", t.psa_name);
    Put(out, "psa_technical_name", t.psa_technical_name);
    Put(out, "character_structure", t.character_structure);
    Put(out, "application_structure", t.application_structure);
    if (!t.adt_link.empty()) out["adt_link"] = LinksToJson(t.adt_link);
    return out;
}

}  // namespace

json BwRsdsToJson(const BwRsdsDetail& d) {
    json j = {{"name", d.name},
              {"source_system", d.source_system},
              {"description", d.description},
              {"package", d.package_name}};
    Put(j, "source_system_name", d.source_system_name);
    Put(j, "type", d.type);
    Put(j, "application_component", d.application_component);
    Put(j, "delta_process", d.delta_process);
    json settings = json::object();
    for (const auto& [name, value] : d.settings) settings[name] = value;
    j["settings"] = std::move(settings);
    AddRsdsRootJson(d, j);
    if (d.adapter) j["adapter"] = AdapterToJson(*d.adapter);
    json segments = json::array();
    for (const auto& s : d.segments) {
        json segment = {{"id", s.id}};
        Put(segment, "description", s.description);
        Put(segment, "language_field", s.language_field);
        Put(segment, "date_from_field", s.date_from_field);
        Put(segment, "date_to_field", s.date_to_field);
        PutText(segment, "description_text", s.description_text);
        if (s.technical_segment_info) {
            segment["technical_segment_info"] = TechnicalSegmentToJson(*s.technical_segment_info);
        }
        segments.push_back(std::move(segment));
    }
    j["segments"] = std::move(segments);
    json fields = json::array();
    for (const auto& f : d.fields) {
        json field = {{"segment_id", f.segment_id}, {"name", f.name},
                      {"description", f.description}, {"data_type", f.data_type},
                      {"length", f.length}, {"decimals", f.decimals}, {"key", f.key}};
        Put(field, "position", f.position);
        Put(field, "output_length", f.output_length);
        if (f.transfer.has_value()) field["transfer"] = *f.transfer;
        Put(field, "conversion_routine", f.conversion_routine);
        if (!f.properties.empty()) field["properties"] = f.properties;
        BwAddElementJson(f.element, field);
        fields.push_back(std::move(field));
    }
    j["fields"] = std::move(fields);
    Put(j, "media_type", d.media_type);
    j["warnings"] = d.warnings;
    PutUnknownParts(j, d.unknown_parts, d.extra);
    return j;
}

BwLines BwRsdsLines(const BwRsdsDetail& d) {
    BwLines lines;
    AddLine(lines, "Type", d.type);
    AddLine(lines, "Delta process", d.delta_process);
    AddLine(lines, "Application component", d.application_component);
    if (d.generic_delta_properties) {
        AddLine(lines, "Generic delta", d.generic_delta_properties->gen_delta_type + " " +
                                            d.generic_delta_properties->gen_delta_field);
    }
    if (d.conversion_properties) {
        AddLine(lines, "Decimal character", d.conversion_properties->decimal_character);
    }
    if (d.tlogo_properties) {
        AddLine(lines, "Changed by", d.tlogo_properties->changed_by);
        AddLine(lines, "Changed at", d.tlogo_properties->changed_at);
    }
    if (d.adapter) {
        AddLine(lines, "Adapter", d.adapter->name + " " + d.adapter->kind);
        std::vector<std::string> properties;
        for (const auto& p : d.adapter->generic_property) {
            properties.push_back(p.attribute + "=" + p.value);
        }
        AddLine(lines, "Adapter properties", Join(properties));
        for (const auto& m : d.adapter->segment_mapping) {
            AddLine(lines, "Segment mapping " + m.id,
                    std::to_string(m.field_mapping.size()) + " fields");
        }
    }
    for (const auto& s : d.segments) {
        AddLine(lines, "Segment " + s.id, s.description);
        if (s.technical_segment_info) {
            AddLine(lines, "Segment " + s.id + " PSA", s.technical_segment_info->psa_name);
        }
        AddLine(lines, "Segment " + s.id + " language field", s.language_field);
        AddLine(lines, "Segment " + s.id + " date from", s.date_from_field);
        AddLine(lines, "Segment " + s.id + " date to", s.date_to_field);
    }
    for (const auto& f : d.fields) AddElementLines(lines, f.name, f.element);
    AddUnknownParts(lines, d.unknown_parts);
    AddLine(lines, "Media Type", d.media_type);
    return lines;
}

BwTextTable BwRsdsFieldTable(const BwRsdsDetail& d) {
    BwTextTable table;
    table.headers = {"Segment", "Pos", "Field", "Type", "Length", "Key", "Transfer",
                     "Conversion", "Description"};
    for (const auto& f : d.fields) {
        table.rows.push_back(
            {f.segment_id, f.position != 0 ? std::to_string(f.position) : "", f.name,
             f.data_type, std::to_string(f.length), f.key ? "X" : "",
             f.transfer.has_value() ? (*f.transfer ? "yes" : "no") : "",
             f.conversion_routine, f.description});
    }
    return table;
}

BwStructuredDefinition BwReadStructuredDefinition(IAdtSession& session,
                                                  const BwObjectMetadata& metadata,
                                                  const BwStructuredOptions& options) {
    BwStructuredDefinition out;
    auto type = options.object_type.empty() ? metadata.type : options.object_type;
    for (auto& c : type) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));

    // Takes the parsed definition, or says why there is none.
    const auto parsed = [&](auto result, const char* key, const char* title) {
        using Detail = std::decay_t<decltype(result.Value())>;
        if (result.IsErr()) {
            out.warnings.push_back(type + " " + metadata.name +
                                   ": the definition is not shown: " + result.Error().message);
            return std::optional<Detail>{};
        }
        out.key = key;
        out.title = title;
        std::optional<Detail> detail = std::move(result).Value();
        detail->media_type = metadata.media_type;
        return detail;
    };
    const auto show = [&](const auto& detail, auto to_json, auto to_lines) {
        out.json = to_json(detail);
        out.lines = to_lines(detail);
        out.warnings = detail.warnings;
    };

    const auto& xml = metadata.raw_xml;
    const auto& name = metadata.name;
    const auto& version = metadata.version;
    if (type == "IOBJ") {
        if (auto d = parsed(ParseBwInfoObject(xml, name, version), "infoobject", "InfoObject")) {
            show(*d, BwInfoObjectToJson, BwInfoObjectLines);
        }
    } else if (type == "HCPR") {
        if (auto d = parsed(ParseBwCompositeProvider(xml, name, version), "hcpr",
                            "CompositeProvider")) {
            show(*d, BwHcprToJson, BwHcprLines);
            out.hcpr = std::move(d);
        }
    } else if (type == "TRFN") {
        if (auto d = parsed(ParseBwTransformation(xml, name, version), "trfn",
                            "Transformation")) {
            if (options.routine_source) BwReadTrfnRoutineSources(session, *d);
            show(*d, BwTransformationToJson, BwTransformationLines);
        }
    } else if (type == "DTPA") {
        if (auto d = parsed(ParseBwDtp(xml, name, version), "dtp", "Data Transfer Process")) {
            show(*d, BwDtpToJson, BwDtpLines);
        }
    } else if (type == "RSDS") {
        if (auto d = parsed(ParseBwRsds(xml, name, options.source_system, version), "rsds",
                            "DataSource")) {
            show(*d, BwRsdsToJson, BwRsdsLines);
            out.rsds = std::move(d);
        }
    }
    return out;
}

}  // namespace erpl_adt

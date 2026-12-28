#include <erpl_adt/adt/catalog_bw.hpp>

#include "bw_field_pairs.hpp"
#include "catalog_bw_map.hpp"

#include <erpl_adt/adt/bw_json.hpp>
#include <erpl_adt/adt/catalog_ids.hpp>

#include <algorithm>
#include <cctype>
#include <set>

namespace erpl_adt {

nlohmann::json CatalogBwToJson(const std::vector<CatalogBwRow>& rows) {
    static const std::map<std::string, std::string> kSingle = {
        {"bw_infoobjects", "infoobject"}, {"bw_adso_settings", "adso_settings"},
        {"bw_hcpr_settings", "hcpr_settings"}, {"bw_trfn_settings", "trfn_settings"},
        {"bw_dtp_settings", "dtp_settings"}, {"bw_rsds_settings", "rsds_settings"},
        {"bw_chain_settings", "chain_settings"},
        {"bw_raw", "raw"}, {"bw_availability", "details_unavailable"}};
    nlohmann::json j = nlohmann::json::object();
    for (const auto& row : rows) {
        if (row.table == "bw_unknown_parts") {
            j["schema_complete"] = false;
            j["unknown_parts"].push_back(row.values.value("path", std::string()));
            j["unknown_parts_total"] = row.values.value("total", 0);
            continue;
        }
        const auto single = kSingle.find(row.table);
        if (single != kSingle.end()) {
            j[single->second] = row.values;
        } else {
            const auto key = row.table.rfind("bw_", 0) == 0 ? row.table.substr(3) : row.table;
            j[key].push_back(row.values);
        }
    }
    return j;
}

namespace catalog_bw {

namespace {

using nlohmann::json;

void Put(json& j, const char* key, const std::string& value) {
    if (!value.empty()) j[key] = value;
}
void Put(json& j, const char* key, int value) {
    if (value != 0) j[key] = value;
}
void Put(json& j, const char* key, const std::map<std::string, std::string>& value) {
    if (!value.empty()) j[key] = value;
}
void Put(json& j, const char* key, const std::vector<std::string>& value) {
    if (!value.empty()) j[key] = value;
}

std::string Upper(std::string value) {
    for (auto& c : value) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return value;
}

std::optional<std::string> Opt(const std::string& value) {
    if (value.empty()) return std::nullopt;
    return value;
}

// Null unless its definition was read: an answer that does not say what kind of
// InfoObject it is counts like a failed read.
const BwInfoObjectDetail* Iobj(const Context& context, const std::string& name) {
    const auto it = context.exported.iobjects.find(name);
    if (it == context.exported.iobjects.end() || !BwInfoObjectRecognised(it->second)) {
        return nullptr;
    }
    return &it->second;
}

bool NonCumulative(const BwInfoObjectDetail& d) {
    return d.inventory_type == "1" || d.inventory_type == "2";
}

std::string IobjUnit(const BwInfoObjectDetail& d) {
    if (!d.unit_iobj.empty()) return d.unit_iobj;
    if (!d.fixed_unit.empty()) return "fixed:" + d.fixed_unit;
    if (!d.fixed_currency.empty()) return "fixed:" + d.fixed_currency;
    return "";
}

// The role of a field that stands for an InfoObject of this type.
std::string RoleOfType(const std::string& iobj_type) {
    if (iobj_type == "KYF") return "key_figure";
    if (iobj_type == "TIM") return "time_characteristic";
    if (iobj_type == "UNI") return "unit";
    if (iobj_type == "DPA") return "technical";
    return "characteristic";
}

CatalogBwRow MakeRow(const char* table, json values) {
    CatalogBwRow row;
    row.table = table;
    row.values = std::move(values);
    return row;
}

// The entity, fields, edges and rows of one object.
class Mapper {
public:
    Mapper(const Context& context, CatalogEntity& entity, CatalogFeed& feed)
        : context_(context), entity_(entity), feed_(feed) {}

    void Add(const char* table, json values) {
        rows_.push_back(MakeRow(table, std::move(values)));
    }

    void AddField(CatalogField field) {
        if (field_names_.insert(field.name).second) feed_.fields.push_back(std::move(field));
    }

    CatalogField NewField(const std::string& name) const {
        CatalogField field(entity_.id);
        field.id = entity_.id.Value() + "#" + name;
        field.name = name;
        return field;
    }

    // An object another one refers to: a reference until something reads it.
    EntityId Target(const std::string& type, const std::string& name) {
        const auto id = DeriveEntityId(context_.system_sid, CatalogDomain::Bw, type, name);
        if (referenced_.insert(id.Value()).second && id.Value() != entity_.id.Value()) {
            CatalogEntity target(id);
            target.system_sid = context_.system_sid;
            target.domain = CatalogDomain::Bw;
            target.object_type = type;
            target.technical_name = name;
            target.display_name = name;
            target.extracted_at = context_.extracted_at;
            target.detail = CatalogDetail::Reference;
            feed_.entities.push_back(std::move(target));
        }
        return id;
    }

    void Edge(const EntityId& from, const EntityId& to, const std::string& kind,
              const std::string& suffix, const json& detail,
              const std::string& field_mapping = "") {
        CatalogEdge edge(from, to);
        edge.id = from.Value() + "->" + to.Value() + "#" + kind +
                  (suffix.empty() ? "" : "#" + suffix);
        if (!edges_.insert(edge.id).second) return;
        edge.kind = kind;
        if (!detail.empty()) edge.detail_json = detail.dump();
        edge.field_mapping_json = field_mapping;
        edge.extracted_at = context_.extracted_at;
        edge.owner_id = DefinitionOwnerId(entity_.id);
        feed_.edges.push_back(std::move(edge));
    }

    // Data flows from `from` to `to`. The id carries no kind, so that the same
    // edge of a DTP's lineage graph (catalog_lineage.cpp) is the same edge.
    void DataFlow(const EntityId& from, const EntityId& to, const std::string& field_mapping = "") {
        CatalogEdge edge(from, to);
        edge.id = from.Value() + "->" + to.Value();
        if (!edges_.insert(edge.id).second) return;
        edge.kind = "lineage";
        edge.field_mapping_json = field_mapping;
        edge.extracted_at = context_.extracted_at;
        edge.owner_id = DefinitionOwnerId(entity_.id);
        feed_.edges.push_back(std::move(edge));
    }

    void UsesIobj(const std::string& name) {
        if (name.empty()) return;
        const auto split = name.find("__");
        if (split != std::string::npos) {  // X__Y uses both
            UsesIobj(name.substr(0, split));
            UsesIobj(name.substr(split + 2));
            return;
        }
        Edge(entity_.id, Target("IOBJ", name), "uses_iobj", "", json::object());
    }

    // What of a definition is not understood, so that it does not look complete.
    void Unknown(const BwUnknownParts& unknown) {
        for (const auto& path : unknown.paths) {
            Add("bw_unknown_parts",
                {{"ordinal", unknown_rows_++}, {"path", path}, {"total", unknown.count}});
        }
    }

    // The raw document, if asked for.
    void Raw(const std::string& media_type, const std::string& xml) {
        if (!context_.include_raw_source || xml.empty()) return;
        entity_.raw_json = json{{"media_type", media_type}, {"xml", xml}}.dump(
            -1, ' ', false, json::error_handler_t::replace);
        Add("bw_raw", {{"media_type", media_type}, {"xml", xml}});
    }

    void Header(const BwObjectHeader& header) {
        if (!header.created_by.empty()) entity_.created_by = header.created_by;
        if (!header.changed_by.empty()) entity_.changed_by = header.changed_by;
        // The column is a timestamp: anything else would fail the whole write.
        const auto& at = header.changed_at;
        if (at.size() >= 10 && at.compare(0, 2, "19") >= 0 && at.compare(0, 2, "99") <= 0 &&
            at[4] == '-' && at[7] == '-' && std::isdigit(static_cast<unsigned char>(at[0]))) {
            entity_.changed_at = at;
        }
    }

    void Finish() {
        if (rows_.empty()) return;
        CatalogBwDetail detail;
        detail.rows = std::move(rows_);
        entity_.bw = std::move(detail);
    }

    const Context& context() const { return context_; }
    const CatalogEntity& entity() const { return entity_; }

private:
    const Context& context_;
    CatalogEntity& entity_;
    CatalogFeed& feed_;
    std::vector<CatalogBwRow> rows_;
    std::size_t unknown_rows_ = 0;
    std::set<std::string> field_names_;
    std::set<std::string> referenced_;
    std::set<std::string> edges_;
};

// --- InfoObjects -----------------------------------------------------------

void MapIobj(Mapper& m, const BwInfoObjectDetail& d) {
    const auto& context = m.context();
    const auto self = m.entity().id;
    m.Header({d.created_by, d.created_at, d.changed_by, d.changed_at});
    m.Unknown(d.unknown_parts);

    json row = {{"iobj_type", d.iobj_type}};
    Put(row, "subtype", d.subtype);
    Put(row, "data_type", d.data_type);
    Put(row, "length", d.length);
    Put(row, "precision", d.precision);
    Put(row, "scale", d.scale);
    Put(row, "output_length", d.output_length);
    Put(row, "conversion_routine", d.conversion_routine);
    Put(row, "field_name", d.field_name);
    Put(row, "data_element", d.data_element);
    Put(row, "reference_iobj", d.reference_iobj);
    Put(row, "keyfigure_type", d.keyfigure_type);
    Put(row, "aggregation", d.aggregation);
    Put(row, "exception_aggregation", d.exception_aggregation.type);
    Put(row, "exception_ref_iobj", d.exception_aggregation.ref_characteristic);
    Put(row, "unit_iobj", d.unit_iobj);
    Put(row, "fixed_unit", d.fixed_unit);
    Put(row, "fixed_currency", d.fixed_currency);
    if (d.decimals) row["decimals"] = *d.decimals;
    Put(row, "inventory_type", d.inventory_type);
    Put(row, "inventory", d.inventory);
    Put(row, "inflow_iobj", d.inflow);
    Put(row, "outflow_iobj", d.outflow);
    if (d.stock_coverage && d.iobj_type == "KYF") {
        row["stock_coverage"] = BwStockCoverageToJson(*d.stock_coverage);
    }
    if (d.iobj_type != "KYF") {
        row["has_master_data"] = d.master_data.enabled;
        Put(row, "master_data_tables", d.master_data.tables);
        row["has_texts"] = d.text_properties.enabled;
        row["texts_language_dependent"] = d.text_properties.language_dependent;
        row["texts_time_dependent"] = d.text_properties.time_dependent;
        row["text_lengths"] = {{"short", d.text_properties.short_text},
                               {"medium", d.text_properties.medium_text},
                               {"long", d.text_properties.long_text}};
        row["has_hierarchies"] = d.hierarchies.enabled;
        if (d.hierarchies.enabled) {
            auto props = BwHierarchiesToJson(d.hierarchies);
            props.erase("enabled");  // has_hierarchies says that
            props["time_dependency"] = d.hierarchies.time_dependency;
            row["hierarchy_props"] = std::move(props);
        }
    }
    Put(row, "master_data_access", d.master_data_access);
    Put(row, "master_data_read_class", d.master_data_read_class);
    Put(row, "info_area", d.info_area);
    Put(row, "media_type", d.media_type);
    Put(row, "extra", d.extra);
    Put(row, "value_change_iobj", d.value_change);
    const auto full = BwInfoObjectToJson(d);
    row["definition"] = full;
    m.Add("bw_infoobjects", std::move(row));

    for (std::size_t i = 0; i < d.texts.size(); ++i) {
        const auto& text = d.texts[i];
        m.Add("bw_texts", {{"language", text.language},
                           {"short_text", text.short_text},
                           {"long_text", text.long_text},
                           {"definition", full.at("texts").at(i)}});
    }

    for (std::size_t i = 0; i < d.compounding.size(); ++i) {
        m.Add("bw_iobj_compounding", {{"ordinal", i},
                                      {"compound_iobj", d.compounding[i]},
                                      {"definition", {{"name", d.compounding[i]}}}});
        m.Edge(self, m.Target("IOBJ", d.compounding[i]), "compounding", "", {{"ordinal", i}});
    }

    for (std::size_t i = 0; i < d.attributes.size(); ++i) {
        const auto& a = d.attributes[i];
        json attribute = {{"ordinal", i},
                          {"attribute_iobj", a.name},
                          {"attr_type", a.type},
                          {"time_dependent", a.time_dependent}};
        Put(attribute, "nav_name", a.nav_name);
        Put(attribute, "f4_order", a.order);
        Put(attribute, "extra", a.extra);
        attribute["definition"] = full.at("attributes").at(i);
        m.Add("bw_iobj_attributes", std::move(attribute));
        m.Edge(self, m.Target("IOBJ", a.name), "attribute", "",
               {{"type", a.type}, {"time_dependent", a.time_dependent}});

        auto field = m.NewField(a.name);
        const auto* target = Iobj(context, a.name);
        if (a.type == "NAV") {
            field.role = "navigation_attribute";
        } else {
            field.role = target != nullptr ? RoleOfType(target->iobj_type) : "characteristic";
        }
        field.inherited_unknown = target == nullptr;
        field.role_guessed = target == nullptr && a.type != "NAV";
        json notes = {{"info_object", a.name}, {"attribute_type", a.type}};
        if (a.time_dependent) notes["time_dependent"] = true;
        Put(notes, "nav_name", a.nav_name);
        if (a.type == "NAV") notes["nav_attribute_of"] = d.name;
        if (target != nullptr) {
            field.description = Opt(target->description);
            field.data_type = Opt(target->data_type);
            if (target->length != 0) field.length = target->length;
        }
        field.annotations_json = notes.dump();
        m.AddField(std::move(field));
    }

    if (d.iobj_type == "KYF") {
        auto field = m.NewField(d.name);
        field.role = "key_figure";
        field.description = Opt(d.description);
        field.data_type = Opt(d.data_type);
        if (d.length != 0) field.length = d.length;
        if (d.decimals) field.decimals = *d.decimals;
        field.aggregation = Opt(d.aggregation);
        field.unit = Opt(IobjUnit(d));
        json notes = {{"info_object", d.name}};
        if (!d.exception_aggregation.type.empty()) {
            notes["exception_aggregation"] =
                BwExceptionAggregationToJson(d.exception_aggregation);
        }
        if (NonCumulative(d)) notes["non_cumulative"] = true;
        Put(notes, "precision", d.precision);
        Put(notes, "scale", d.scale);
        Put(notes, "media_type", d.media_type);
        field.annotations_json = notes.dump();
        m.AddField(std::move(field));
    }

    if (!d.unit_iobj.empty()) {
        m.Edge(self, m.Target("IOBJ", d.unit_iobj), "unit_of", "", json::object());
    }
    if (!d.inflow.empty()) {
        m.Edge(self, m.Target("IOBJ", d.inflow), "noncumulative_flow", "inflow",
               {{"flow", "inflow"}});
    }
    if (!d.outflow.empty()) {
        m.Edge(self, m.Target("IOBJ", d.outflow), "noncumulative_flow", "outflow",
               {{"flow", "outflow"}});
    }
    if (!d.value_change.empty()) {
        m.Edge(self, m.Target("IOBJ", d.value_change), "noncumulative_flow", "value_change",
               {{"flow", "value_change"}});
    }
    if (!d.reference_iobj.empty()) {
        m.Edge(self, m.Target("IOBJ", d.reference_iobj), "reference", "", json::object());
    }
    if (!d.exception_aggregation.ref_characteristic.empty()) {
        m.Edge(self, m.Target("IOBJ", d.exception_aggregation.ref_characteristic),
               "exception_ref", "", {{"aggregation", d.exception_aggregation.type}});
    }
    if (d.stock_coverage) {
        const auto& s = *d.stock_coverage;
        for (const auto& [role, name] :
             {std::pair<std::string, std::string>{"stock", s.stock_keyfigure},
              std::pair<std::string, std::string>{"demand", s.demand_keyfigure},
              std::pair<std::string, std::string>{"time_granularity", s.time_granularity}}) {
            if (name.empty()) continue;
            m.Edge(self, m.Target("IOBJ", name), "stock_coverage", role, {{"role", role}});
        }
    }
    m.Raw(d.media_type, d.raw_xml);
}

// --- InfoProvider fields ---------------------------------------------------

// The typed JSON of a provider field: the whole element, where there is one.
json FieldDefinition(const BwExportedField& field) {
    json definition =
        field.element ? BwElementsToJson({*field.element}).at(0) : json::object();
    definition["name"] = field.name;
    definition["key"] = field.key || (field.element && field.element->is_key);
    Put(definition, "info_object", field.info_object);
    Put(definition, "description", field.description);
    Put(definition, "data_type", field.data_type);
    Put(definition, "length", field.length);
    return definition;
}

// One field of a provider as a generic field and a bw_provider_fields row.
// SAP ends the generated dimension names of a provider with a section sign.
std::string DimensionName(const std::string& name) {
    static const std::string kSign = "\xC2\xA7";
    const bool signed_name = name.size() > kSign.size() &&
                             name.compare(name.size() - kSign.size(), kSign.size(), kSign) == 0;
    return signed_name ? name.substr(0, name.size() - kSign.size()) : name;
}

void MapProviderField(Mapper& m, const BwExportedField& bf, std::size_t ordinal,
                      const std::map<std::string, std::string>& info_object_by_field,
                      const std::string& media_type) {
    const auto& context = m.context();
    static const BwElementDetail kNone;
    const auto& e = bf.element ? *bf.element : kNone;
    const auto* iobj = Iobj(context, bf.info_object);

    auto field = m.NewField(bf.name);
    field.description = Opt(bf.description);
    field.data_type = Opt(bf.data_type);
    if (bf.length != 0) field.length = bf.length;
    if (bf.decimals != 0) field.decimals = bf.decimals;

    // "X__Y" is SAP's name for the navigation attribute Y of X.
    const auto split = bf.info_object.find("__");
    auto role = split != std::string::npos ? std::string("navigation_attribute") : e.role;
    if (role.empty() && !bf.info_object.empty()) {
        role = iobj != nullptr ? RoleOfType(iobj->iobj_type) : "characteristic";
    }
    field.role = Opt(role);
    field.is_key = bf.key || e.is_key;
    // X__Y is read through X and Y, nothing is inherited under its own name.
    field.inherited_unknown =
        split == std::string::npos && !bf.info_object.empty() && iobj == nullptr;
    field.role_guessed = field.inherited_unknown && e.role.empty();

    if (role == "key_figure") {
        field.aggregation = Opt(!e.aggregation.empty() ? e.aggregation
                                : iobj != nullptr      ? iobj->aggregation
                                                       : "");
    } else if (e.aggregation != "NONE") {
        field.aggregation = Opt(e.aggregation);
    }

    if (!e.unit_element.empty()) {
        const auto unit = info_object_by_field.find(e.unit_element);
        field.unit = unit != info_object_by_field.end() ? unit->second : e.unit_element;
    } else if (!e.fixed_unit.empty()) {
        field.unit = "fixed:" + e.fixed_unit;
    } else if (!e.fixed_currency.empty()) {
        field.unit = "fixed:" + e.fixed_currency;
    } else if (iobj != nullptr && role == "key_figure") {
        field.unit = Opt(IobjUnit(*iobj));
    }

    const auto compounding =
        !e.compounding.empty() || iobj == nullptr ? e.compounding : iobj->compounding;
    const auto conversion = !e.conversion_routine.empty() || iobj == nullptr
                                ? e.conversion_routine
                                : iobj->conversion_routine;
    const bool non_cumulative =
        e.non_cumulative || (iobj != nullptr && NonCumulative(*iobj));
    std::string nav_of;
    const auto name_split = bf.name.find("__");
    if (role == "navigation_attribute" && name_split != std::string::npos) {
        nav_of = bf.name.substr(0, name_split);
    }

    json notes = json::object();
    Put(notes, "info_object", bf.info_object);
    if (iobj != nullptr && !iobj->exception_aggregation.type.empty()) {
        notes["exception_aggregation"] =
            BwExceptionAggregationToJson(iobj->exception_aggregation);
    }
    if (non_cumulative) notes["non_cumulative"] = true;
    Put(notes, "compounded_with", compounding);
    Put(notes, "nav_attribute_of", nav_of);
    Put(notes, "conversion_routine", conversion);
    Put(notes, "dimension", DimensionName(e.dimension));
    if (e.time_dependent) notes["time_dependent"] = true;
    Put(notes, "precision", e.precision);
    Put(notes, "scale", e.scale);
    Put(notes, "media_type", media_type);
    if (!notes.empty()) field.annotations_json = notes.dump();

    json row = {{"ordinal", ordinal}, {"name", bf.name}, {"is_key", field.is_key}};
    Put(row, "info_object", bf.info_object);
    Put(row, "description", bf.description);
    // The row is the element's own definition: what it takes from its InfoObject
    // is in bw_infoobjects (join on info_object), and in the generic field.
    Put(row, "role", split != std::string::npos ? role : e.role);
    if (e.role == "key_figure" || e.aggregation != "NONE") {
        Put(row, "aggregation", e.aggregation);
    }
    Put(row, "unit_element", e.unit_element);
    Put(row, "fixed_unit", e.fixed_unit);
    Put(row, "fixed_currency", e.fixed_currency);
    Put(row, "data_type", bf.data_type);
    Put(row, "length", bf.length);
    Put(row, "precision", e.precision);
    Put(row, "scale", e.scale);
    if (e.decimals) row["decimals"] = *e.decimals;
    Put(row, "dimension", DimensionName(e.dimension));
    Put(row, "conversion_routine", e.conversion_routine);
    Put(row, "base_iobj", e.base_iobj);
    if (e.time_dependent) row["time_dependent"] = true;
    if (e.non_cumulative) row["non_cumulative"] = true;
    Put(row, "nav_attribute_of", nav_of);
    Put(row, "compounding", e.compounding);
    Put(row, "extra", e.extra);
    row["definition"] = FieldDefinition(bf);
    m.Add("bw_provider_fields", std::move(row));
    m.AddField(std::move(field));
    m.UsesIobj(bf.info_object);
    for (const auto& parent : e.compounding) m.UsesIobj(parent);
}

void MapProviderFields(Mapper& m, const std::vector<BwExportedField>& fields,
                       const std::string& media_type) {
    std::map<std::string, std::string> info_object_by_field;
    std::set<std::string> names;
    for (const auto& f : fields) {
        names.insert(f.name);
        if (!f.info_object.empty()) info_object_by_field[f.name] = f.info_object;
    }
    std::size_t ordinal = 0;
    for (const auto& f : fields) {
        MapProviderField(m, f, ordinal++, info_object_by_field, media_type);
    }
    // Navigation attributes a provider offers that are no elements of their own.
    for (const auto& f : fields) {
        if (!f.element) continue;
        for (std::size_t i = 0; i < f.element->nav_attributes.size(); ++i) {
            const auto& a = f.element->nav_attributes[i];
            const auto& name = a.alias;
            if (!names.insert(name).second) continue;
            auto field = m.NewField(name);
            field.role = "navigation_attribute";
            field.description = Opt(a.description);
            json notes = {{"nav_attribute_of", f.name}};
            Put(notes, "info_object", a.info_object);
            field.annotations_json = notes.dump();
            json row = {{"ordinal", ordinal++},
                        {"name", name},
                        {"role", "navigation_attribute"},
                        {"is_key", false},
                        {"nav_attribute_of", f.name}};
            Put(row, "info_object", a.info_object);
            Put(row, "alias", a.alias);
            Put(row, "description", a.description);
            // As the element holds it, with the names the row goes by.
            json definition = BwElementsToJson({*f.element}).at(0).at("nav_attributes").at(i);
            definition["name"] = name;
            definition["nav_attribute_of"] = f.name;
            row["definition"] = std::move(definition);
            m.Add("bw_provider_fields", std::move(row));
            m.AddField(std::move(field));
            m.UsesIobj(a.info_object);
        }
    }
}

void MapAdso(Mapper& m, const BwAdsoDetail& d) {
    m.Header(d.header);
    m.Unknown(d.unknown_parts);
    json row = {{"settings", d.settings}};
    Put(row, "model_type", d.model_type);
    Put(row, "media_type", d.media_type);
    for (const auto& [attribute, column] :
         {std::pair<const char*, const char*>{"activateData", "activate_data"},
          {"writeChangelog", "write_changelog"},
          {"uniqueDataRecords", "unique_records"},
          {"directUpdate", "direct_update"},
          {"planningMode", "planning_mode"},
          {"isNcum", "is_ncum"},
          {"snapShotScenario", "snapshot"},
          {"cubeDeltaOnly", "cube_delta_only"}}) {
        const auto it = d.settings.find(attribute);
        if (it == d.settings.end()) continue;
        if (it->second == "true" || it->second == "false") row[column] = it->second == "true";
    }
    const auto ncum = d.settings.find("ncumtim");
    if (ncum != d.settings.end()) row["ncum_time"] = ncum->second;
    row["definition"] = BwAdsoDetailToJson(d);
    m.Add("bw_adso_settings", std::move(row));
    m.Raw(d.media_type, d.raw_xml);
}

json ElementNames(const std::vector<BwElementDetail>& elements) {
    json names = json::array();
    for (const auto& e : elements) names.push_back(e.name);
    return names;
}

void MapHcpr(Mapper& m, const BwHcprDetail& d) {
    m.Header(d.header);
    m.Unknown(d.unknown_parts);
    const auto self = m.entity().id;

    const auto full = BwHcprToJson(d);
    json view = json::object();
    for (const auto& [name, value] : d.settings) view[name] = value;
    for (const char* key :
         {"temporal_field_objects", "temporal_join_providers", "temporal_operands",
          "dimensions"}) {
        if (full.contains(key)) view[key] = full.at(key);
    }
    if (!d.global_temporal_elements.empty()) {
        view["global_temporal_elements"] = BwElementsToJson(d.global_temporal_elements);
    }
    Put(view, "extra", d.extra);
    json settings = {{"settings", view}};
    Put(settings, "default_node", d.default_node);
    Put(settings, "fields_node", d.fields_node);
    Put(settings, "media_type", d.media_type);
    settings["definition"] = full;
    m.Add("bw_hcpr_settings", std::move(settings));

    for (std::size_t n = 0; n < d.nodes.size(); ++n) {
        const auto& node = d.nodes[n];
        json joins = json::array();
        for (const auto& join : node.joins) {
            json j = json::object();
            for (const auto& [name, value] : join.properties) j[name] = value;
            j["left_fields"] = join.left_fields;
            j["right_fields"] = join.right_fields;
            Put(j, "join_type", join.join_type);
            Put(j, "cardinality", join.cardinality);
            joins.push_back(std::move(j));
        }
        const bool is_default = node.name == d.fields_node;
        json row = {{"ordinal", n},
                    {"node", node.name},
                    {"node_type", node.type},
                    {"is_default", is_default},
                    // The fields of the default node are in bw_provider_fields; the
                    // other nodes have no place but this one.
                    {"elements", is_default ? ElementNames(node.elements)
                                            : BwElementsToJson(node.elements)}};
        if (!joins.empty()) row["joins"] = joins;
        Put(row, "properties", node.properties);
        const auto& node_definition = full.at("nodes").at(n);
        row["definition"] = node_definition;
        m.Add("bw_hcpr_nodes", std::move(row));

        for (std::size_t i = 0; i < node.inputs.size(); ++i) {
            const auto& input = node.inputs[i];
            json input_row = {{"node", node.name}, {"ordinal", i}, {"input", input.name}};
            Put(input_row, "alias", input.alias);
            Put(input_row, "provider", input.provider);
            Put(input_row, "provider_type", input.provider_type);
            if (node_definition.at("inputs").at(i).contains("runtime_properties")) {
                input_row["runtime_properties"] =
                    node_definition.at("inputs").at(i).at("runtime_properties");
            }
            if (!input.temporal_elements.empty()) {
                input_row["temporal_elements"] = BwElementsToJson(input.temporal_elements);
            }
            auto extra = json(input.extra);
            if (!input.technical_elements.empty()) {
                extra["technical_elements"] = BwElementsToJson(input.technical_elements);
            }
            if (!extra.empty()) input_row["extra"] = extra;
            const auto& input_definition = node_definition.at("inputs").at(i);
            input_row["definition"] = input_definition;
            m.Add("bw_hcpr_inputs", std::move(input_row));

            json mapping = json::array();
            for (std::size_t k = 0; k < input.mappings.size(); ++k) {
                const auto& map = input.mappings[k];
                json map_row = {{"node", node.name},
                                {"input", input.name},
                                {"ordinal", k},
                                {"target_field", map.target},
                                {"is_null", map.is_null}};
                Put(map_row, "source_field", map.source);
                if (map.constant) map_row["constant"] = *map.constant;
                Put(map_row, "mapping_type", map.type);
                Put(map_row, "extra", map.extra);
                map_row["definition"] = input_definition.at("mappings").at(k);
                m.Add("bw_hcpr_mappings", std::move(map_row));

                json entry = {{"to_field", map.target}};
                Put(entry, "from_field", map.source);
                if (map.constant) entry["constant"] = *map.constant;
                mapping.push_back(std::move(entry));
            }

            // A node of the view is no part provider.
            if (input.provider_type == "NODE" || input.provider.empty()) continue;
            const auto known = m.context().name_to_type.find(input.provider);
            const auto type = known != m.context().name_to_type.end() ? known->second
                              : input.provider_type.empty()           ? "unknown"
                                                                      : input.provider_type;
            json detail = {{"node", node.name}, {"node_type", node.type}};
            Put(detail, "alias", input.alias);
            if (!joins.empty()) detail["join"] = joins;
            m.Edge(m.Target(type, input.provider), self, "hcpr_input",
                   node.name + "#" + (input.alias.empty() ? input.name : input.alias), detail,
                   mapping.empty() ? std::string() : mapping.dump());
        }
    }
    m.Raw(d.media_type, d.raw_xml);
}

// --- Queries ---------------------------------------------------------------

json MemberRow(const BwQueryMember& member, const std::string& role, std::size_t ordinal) {
    json row = {{"ordinal", ordinal},
                {"name", member.description.empty() ? member.name : member.description},
                {"component_type", member.kind},
                {"role", role}};
    Put(row, "key_figure", member.key_figure);
    Put(row, "formula", member.formula);
    if (member.exception_aggregation) {
        row["exception_aggregation"] = member.exception_aggregation->type;
        Put(row, "exception_ref_iobj", member.exception_aggregation->ref_characteristic);
    }
    if (!member.restrictions.empty()) row["restrictions"] = BwRestrictionsToJson(member.restrictions);
    Put(row, "calculation", member.calculation);
    Put(row, "conversions", member.conversions);
    return row;
}

void MapQuery(Mapper& m, const BwQueryComponentDetail& d) {
    m.Header(d.header);
    m.Unknown(d.unknown_parts);
    const auto full = BwQueryComponentToJson(d);
    std::size_t ordinal = 0;
    if (d.definition) {
        auto row = MemberRow(*d.definition, "definition", ordinal++);
        row["definition"] = full.at("definition");
        m.Add("bw_query_components", std::move(row));
    }
    for (std::size_t i = 0; i < d.members.size(); ++i) {
        auto row = MemberRow(d.members[i], "member", ordinal++);
        row["definition"] = full.at("members").at(i);
        m.Add("bw_query_components", std::move(row));
    }
    for (std::size_t i = 0; i < d.references.size(); ++i) {
        const auto& ref = d.references[i];
        json row = {{"ordinal", ordinal++},
                    {"name", ref.name},
                    {"component_type", ref.type},
                    {"role", ref.role}};
        if (ref.role == "rows" || ref.role == "columns" || ref.role == "free") {
            row["axis"] = ref.role;
        }
        Put(row, "key_figure", ref.key_figure);
        const auto formula = ref.attributes.find("formula");
        if (formula != ref.attributes.end()) row["formula"] = formula->second;
        if (ref.exception_aggregation) {
            row["exception_aggregation"] = ref.exception_aggregation->type;
            Put(row, "exception_ref_iobj", ref.exception_aggregation->ref_characteristic);
        }
        if (!ref.restrictions.empty()) row["restrictions"] = BwRestrictionsToJson(ref.restrictions);
        Put(row, "calculation", ref.calculation);
        Put(row, "conversions", ref.conversions);
        Put(row, "attributes", ref.attributes);
        // What the reference says, and what the component it names is made of.
        auto definition = full.at("references").at(i);
        for (const char* key : {"key_figure", "restrictions", "calculation", "conversions"}) {
            if (row.contains(key)) definition[key] = row.at(key);
        }
        row["definition"] = std::move(definition);
        m.Add("bw_query_components", std::move(row));
    }
    // The component itself, after what it is made of.
    m.Add("bw_query_components", {{"ordinal", ordinal},
                                  {"name", d.name},
                                  {"component_type", d.component_type},
                                  {"role", "component"},
                                  {"definition", full}});
    m.Raw(d.media_type, d.raw_xml);
}

// A calculated or restricted key figure is defined by its own formula, which no
// reference to another object carries.
void MapOwnFormula(Mapper& m, const BwExportedObject& obj) {
    if (!obj.detail.query || !obj.detail.query->definition) return;
    const auto& own = *obj.detail.query->definition;
    if (own.formula.empty()) return;
    for (const auto& ref : obj.iobj_refs) {
        if (ref.name == obj.name) return;  // field ids are by name
    }
    auto field = m.NewField(obj.name);
    field.role = own.kind == "formula" ? "calculated_key_figure" : "restricted_key_figure";
    field.description = Opt(own.description);
    field.formula = own.formula;
    if (own.exception_aggregation) {
        field.annotations_json =
            json{{"exception_aggregation",
                  BwExceptionAggregationToJson(*own.exception_aggregation)}}
                .dump();
    }
    m.AddField(std::move(field));
}

// A query has no field list: what it is built from stands in for one.
// A query reads its fields from its InfoProvider under their InfoObject names.
void MapQuerySource(Mapper& m, const BwExportedObject& obj) {
    if (!obj.detail.query || obj.detail.query->info_provider.empty()) return;
    const auto& q = *obj.detail.query;
    json mapping = json::array();
    std::set<std::string> seen;
    for (const auto& ref : obj.iobj_refs) {
        static const std::set<std::string> kRead = {"row", "column", "free", "filter",
                                                    "variable", "key_figure"};
        if (kRead.count(ref.role) == 0 || ref.name.rfind('1', 0) == 0) continue;
        if (!seen.insert(ref.name).second) continue;
        mapping.push_back({{"from_field", ref.name}, {"to_field", ref.name}, {"role", ref.role}});
    }
    const auto known = m.context().name_to_type.find(q.info_provider);
    const auto type = known != m.context().name_to_type.end() ? known->second
                      : !q.info_provider_type.empty()           ? Upper(q.info_provider_type)
                                                                : "unknown";
    m.DataFlow(m.Target(type, q.info_provider), m.entity().id,
               mapping.empty() ? std::string() : mapping.dump());
}

void MapQueryFields(Mapper& m, const BwExportedObject& obj) {
    MapOwnFormula(m, obj);
    MapQuerySource(m, obj);
    for (const auto& ref : obj.iobj_refs) {
        auto field = m.NewField(ref.name);
        field.role = Opt(ref.role);
        json notes = json::object();
        if (ref.formula && !ref.formula->empty()) {
            // A variable's settings and a filter's values are not formulas.
            if (ref.role == "variable") {
                notes["variable"] = *ref.formula;
            } else if (ref.role == "filter") {
                notes["selection"] = *ref.formula;
            } else {
                field.formula = *ref.formula;
            }
        }
        if (ref.exception_aggregation) {
            notes["exception_aggregation"] =
                BwExceptionAggregationToJson(*ref.exception_aggregation);
        }
        if (!notes.empty()) field.annotations_json = notes.dump();
        m.AddField(std::move(field));
        if (ref.role == "row" || ref.role == "column" || ref.role == "free" ||
            ref.role == "filter" || ref.role == "key_figure") {
            // 1KYFNM and its like are no InfoObjects anyone defined.
            if (ref.name.rfind('1', 0) != 0) m.UsesIobj(ref.name);
        }
        if (ref.exception_aggregation) {
            m.UsesIobj(ref.exception_aggregation->ref_characteristic);
        }
    }
}

// --- Transformations, DTPs, DataSources -------------------------------------

json StepJson(const BwTransformationStep& step) {
    json j = {{"kind", step.kind}, {"type", step.type}};
    Put(j, "attributes", step.attributes);
    return j;
}

// The object a transformation reads or writes. A DataSource's name may be
// followed by its source system; a type SAP leaves out is looked up.
std::optional<EntityId> TrfnEnd(Mapper& m, const std::string& type, const std::string& name) {
    const auto plain = name.substr(0, name.find(' '));
    if (plain.empty()) return std::nullopt;
    const auto known = m.context().name_to_type.find(plain);
    return m.Target(!type.empty() ? Upper(type)
                    : known != m.context().name_to_type.end() ? known->second
                                                              : "unknown",
                    plain);
}

// The source or target structure of a transformation.
void MapTrfnStructure(Mapper& m, const char* side,
                      const std::vector<BwTransformationField>& fields, const json& definitions) {
    for (std::size_t i = 0; i < fields.size(); ++i) {
        const auto& f = fields[i];
        json row = {{"side", side},
                    {"ordinal", i},
                    {"name", f.name},
                    {"is_key", f.key},
                    {"definition", definitions.at(i)}};
        Put(row, "data_type", f.type);
        Put(row, "aggregation", f.aggregation);
        Put(row, "extra", f.extra);
        m.Add("bw_trfn_fields", std::move(row));
    }
}

// Which fields of one side of a transformation hold amounts, and which their
// units: from the side itself, the provider and the InfoObjects of the export.
BwFieldRoles RolesOf(const Context& context, const std::string& type, const std::string& name,
                     const std::vector<BwTransformationField>& fields) {
    BwFieldRoles roles;
    std::map<std::string, std::string> infoobjects;  // field -> its InfoObject
    for (const auto& f : fields) {
        roles.Learn(f.name, f.element);
        infoobjects[f.name] = !f.element.info_object.empty() ? f.element.info_object : f.name;
    }
    const auto providers = context.objects.find(Upper(type) + " " + Upper(name));
    for (const auto* object : providers != context.objects.end()
                                  ? providers->second
                                  : std::vector<const BwExportedObject*>{}) {
        for (const auto& f : object->fields) {
            if (f.element) roles.Learn(f.name, *f.element);
            BwElementDetail plain;
            plain.data_type = f.data_type;
            roles.Learn(f.name, plain);
            if (!f.info_object.empty()) infoobjects[f.name] = f.info_object;
        }
    }
    for (const auto& [field, iobj] : infoobjects) {
        if (iobj == "0CURRENCY" || iobj == "0UNIT") roles.units.insert(field);
        const auto it = context.infoobjects.find(iobj);
        if (it == context.infoobjects.end()) continue;
        if (it->second->iobj_type == "UNI") roles.units.insert(field);
        if (it->second->iobj_type == "KYF") roles.measures.insert(field);
        // The unit of a key figure is a field of its own, under the InfoObject's name.
        if (!it->second->unit_iobj.empty()) roles.units.insert(it->second->unit_iobj);
    }
    return roles;
}

void MapTrfn(Mapper& m, const BwTransformationDetail& d) {
    m.Header(d.header);
    m.Unknown(d.unknown_parts);
    auto full = BwTransformationToJson(d);
    // A run without the routine source keeps what an earlier one stored. That
    // only works with one home for it: the columns of bw_trfn_routines.
    for (auto& routine : full.at("routines")) {
        for (const auto* key : {"source", "source_uri", "extracted", "language"}) routine.erase(key);
    }
    json settings = {{"settings", full.at("settings")}, {"definition", full}};
    Put(settings, "source_name", d.source_name);
    Put(settings, "source_type", d.source_type);
    Put(settings, "target_name", d.target_name);
    Put(settings, "target_type", d.target_type);
    Put(settings, "media_type", d.media_type);
    m.Add("bw_trfn_settings", std::move(settings));
    // Field by field: a source field enters the transformation under its own
    // name, and each rule takes it to the target fields.
    json into = json::array();
    json out = json::array();
    std::set<std::string> entered;
    const auto source_roles = RolesOf(m.context(), d.source_type, d.source_name, d.source_fields);
    const auto target_roles = RolesOf(m.context(), d.target_type, d.target_name, d.target_fields);
    for (const auto& rule : d.rules) {
        const auto sources = !rule.source_fields.empty() || rule.source_field.empty()
                                 ? rule.source_fields
                                 : std::vector<std::string>{rule.source_field};
        for (const auto& s : sources) {
            if (entered.insert(s).second) into.push_back({{"from_field", s}, {"to_field", s}});
        }
        for (const auto& pair : PairRuleFields(rule, source_roles, target_roles)) {
            json e = {{"to_field", pair.to}};
            Put(e, "from_field", pair.from);
            if (pair.unit) e["role"] = "unit";
            Put(e, "rule", rule.id);
            Put(e, "rule_type", rule.rule_type);
            Put(e, "kind", rule.step.kind);
            Put(e, "formula", rule.step.formula.empty() ? rule.formula : rule.step.formula);
            Put(e, "constant", rule.step.constant.empty() ? rule.constant : rule.step.constant);
            Put(e, "lookup_object", rule.step.lookup_object);
            out.push_back(std::move(e));
        }
    }
    if (const auto source = TrfnEnd(m, d.source_type, d.source_name)) {
        m.DataFlow(*source, m.entity().id, into.empty() ? std::string() : into.dump());
    }
    if (const auto target = TrfnEnd(m, d.target_type, d.target_name)) {
        m.DataFlow(m.entity().id, *target, out.empty() ? std::string() : out.dump());
    }
    MapTrfnStructure(m, "source", d.source_fields, full.at("source_fields"));
    MapTrfnStructure(m, "target", d.target_fields, full.at("target_fields"));

    std::size_t ordinal = 0;
    for (std::size_t r = 0; r < d.rules.size(); ++r) {
        const auto& rule = d.rules[r];
        const auto& step = rule.step;
        const auto sources = !rule.source_fields.empty() || rule.source_field.empty()
                                 ? rule.source_fields
                                 : std::vector<std::string>{rule.source_field};
        const auto targets = !rule.target_fields.empty() || rule.target_field.empty()
                                 ? rule.target_fields
                                 : std::vector<std::string>{rule.target_field};
        json row = {{"ordinal", ordinal++},
                    {"source_fields", sources},
                    {"target_fields", targets}};
        Put(row, "group_id", rule.group_id);
        Put(row, "rule_id", rule.id);
        Put(row, "rule_type", rule.rule_type);
        Put(row, "kind", step.kind);
        Put(row, "formula", step.formula.empty() ? rule.formula : step.formula);
        Put(row, "constant", step.constant.empty() ? rule.constant : step.constant);
        Put(row, "lookup_object", step.lookup_object);
        Put(row, "lookup_type", step.lookup_type);
        Put(row, "routine_class", step.routine_class);
        Put(row, "routine_method", step.routine_method);
        Put(row, "attributes", step.attributes);
        if (!rule.further_steps.empty()) {
            json steps = json::array();
            for (const auto& further : rule.further_steps) steps.push_back(StepJson(further));
            row["steps"] = steps;
        }
        row["definition"] = full.at("rules").at(r);
        m.Add("bw_trfn_rules", std::move(row));

        std::vector<const BwTransformationStep*> steps{&step};
        for (const auto& further : rule.further_steps) steps.push_back(&further);
        for (const auto* s : steps) {
            if (s->lookup_object.empty()) continue;
            const auto known = m.context().name_to_type.find(s->lookup_object);
            const auto type = !s->lookup_type.empty() ? Upper(s->lookup_type)
                              : known != m.context().name_to_type.end() ? known->second
                                                                        : "unknown";
            m.Edge(m.entity().id, m.Target(type, s->lookup_object), "trfn_lookup", rule.id,
                   {{"rule", rule.id}, {"source_fields", sources}, {"target_fields", targets}});
        }
    }
    for (std::size_t i = 0; i < d.routines.size(); ++i) {
        const auto& routine = d.routines[i];
        json row = {{"ordinal", i},
                    {"kind", routine.kind},
                    {"definition", full.at("routines").at(i)}};
        Put(row, "class_name", routine.class_name);
        Put(row, "method", routine.method);
        Put(row, "field", routine.field);
        Put(row, "rule_id", routine.rule_id);
        Put(row, "source_uri", routine.source_uri);
        Put(row, "language", routine.language);
        if (!routine.source.empty()) {
            row["abap_source"] = routine.source;
            row["extracted"] = routine.extracted;
        }
        m.Add("bw_trfn_routines", std::move(row));
    }
    m.Raw(d.media_type, d.raw_xml);
}

void MapDtp(Mapper& m, const BwDtpDetail& d) {
    m.Header(d.header);
    m.Unknown(d.unknown_parts);
    json row = json::object();
    Put(row, "dtp_type", d.type);
    Put(row, "source_name", d.source_name);
    Put(row, "source_type", d.source_type);
    Put(row, "target_name", d.target_name);
    Put(row, "target_type", d.target_type);
    Put(row, "source_system", d.source_system);
    Put(row, "request_selection_mode", d.request_selection_mode);
    Put(row, "request_selection", d.request_selection);
    Put(row, "extraction", d.extraction_settings);
    Put(row, "execution", d.execution_settings);
    Put(row, "runtime", d.runtime_properties);
    Put(row, "error_handling", d.error_handling);
    Put(row, "dtp_execution", d.dtp_execution);
    Put(row, "semantic_groups", d.semantic_group_fields);
    Put(row, "filter_routine", d.filter_routine);
    Put(row, "settings", d.settings);
    Put(row, "media_type", d.media_type);
    const auto full = BwDtpToJson(d);
    row["definition"] = full;
    m.Add("bw_dtp_settings", std::move(row));

    std::size_t ordinal = 0;
    for (std::size_t i = 0; i < d.filter_fields.size(); ++i) {
        const auto& f = d.filter_fields[i];
        const auto base = [&]() {
            json j = {{"ordinal", ordinal++},
                      {"selected", f.selected},
                      {"definition", full.at("filter_fields").at(i)}};
            Put(j, "field", f.field);
            Put(j, "name", f.name);
            Put(j, "selection_type", f.selection_type);
            Put(j, "routine", f.routine);
            Put(j, "extra", f.extra);
            return j;
        };
        for (const auto& s : f.selections) {
            auto j = base();
            j["low"] = s.low;
            Put(j, "high", s.high);
            Put(j, "op", s.op);
            j["excluding"] = s.excluding;
            m.Add("bw_dtp_filters", std::move(j));
        }
        if (f.selections.empty()) m.Add("bw_dtp_filters", base());
    }
    m.Raw(d.media_type, d.raw_xml);
}

void MapRsds(Mapper& m, const BwRsdsDetail& d) {
    m.Header(d.header);
    m.Unknown(d.unknown_parts);
    const auto as_json = BwRsdsToJson(d);
    for (std::size_t i = 0; i < d.fields.size(); ++i) {
        const auto& f = d.fields[i];
        json row = {{"ordinal", i},
                    {"name", f.name},
                    {"is_key", f.key},
                    {"definition", as_json.at("fields").at(i)}};
        Put(row, "segment", f.segment_id);
        Put(row, "description", f.description);
        Put(row, "position", f.position);
        if (f.transfer) row["transfer"] = *f.transfer;
        Put(row, "data_type", f.data_type);
        Put(row, "length", f.length);
        Put(row, "decimals", f.decimals);
        Put(row, "output_length", f.output_length);
        Put(row, "conversion_routine", f.conversion_routine);
        auto properties = f.properties;
        properties.insert(f.extra.begin(), f.extra.end());
        Put(row, "properties", properties);
        m.Add("bw_rsds_fields", std::move(row));
    }
    json row = {{"segments", as_json.at("segments")},
                {"settings", as_json.at("settings")},
                {"definition", as_json}};
    Put(row, "source_system",
        d.source_system.empty() ? d.source_system_name : d.source_system);
    Put(row, "rsds_type", d.type);
    Put(row, "delta_process", d.delta_process);
    Put(row, "application_component", d.application_component);
    json delta = json::object();
    for (const auto& [key, part] :
         {std::pair<const char*, const char*>{"delta_properties", "properties"},
          {"generic_delta_properties", "generic_delta"},
          {"conversion_properties", "conversion"}}) {
        if (as_json.contains(key)) delta[part] = as_json.at(key);
    }
    if (!delta.empty()) row["delta"] = delta;
    if (as_json.contains("adapter")) row["adapter"] = as_json.at("adapter");
    Put(row, "media_type", d.media_type);
    m.Add("bw_rsds_settings", std::move(row));
    m.Raw(d.media_type, d.raw_xml);
}

void MapChain(Mapper& m, const BwProcessChain& d) {
    m.Header(d.header);
    json row = {{"settings", d.settings}, {"step_count", d.steps.size()}};
    Put(row, "start_type", d.start_type);
    Put(row, "start_event", d.start_event);
    Put(row, "start_date", d.start_date);
    Put(row, "start_time", d.start_time);
    Put(row, "repeats_every", d.repeats_every);
    Put(row, "media_type", d.media_type);
    m.Add("bw_chain_settings", std::move(row));

    const auto refs = [](const std::vector<BwChainStepRef>& steps) {
        json out = json::array();
        for (const auto& s : steps) {
            out.push_back({{"type", s.type}, {"variant", s.variant}, {"number", s.number}});
        }
        return out;
    };
    for (std::size_t i = 0; i < d.steps.size(); ++i) {
        const auto& step = d.steps[i];
        json s = {{"ordinal", i},
                  {"position", step.position},
                  {"step_type", step.type},
                  {"variant", step.variant},
                  {"number", step.number}};
        if (!step.after_success.empty()) s["after_success"] = refs(step.after_success);
        if (!step.after_failure.empty()) s["after_failure"] = refs(step.after_failure);
        json objects = json::array();
        for (const auto& object : step.objects) {
            objects.push_back({{"type", object.type}, {"name", object.name}});
            if (object.type != "DTPA" && object.type != "RSPC") continue;
            m.Edge(m.entity().id, m.Target(object.type, object.name), "runs", "",
                   {{"position", step.position}});
        }
        if (!objects.empty()) s["objects"] = std::move(objects);
        Put(s, "load_source", step.load_source);
        Put(s, "load_source_type", step.load_source_type);
        Put(s, "load_target", step.load_target);
        Put(s, "load_target_type", step.load_target_type);
        json parameters = json::array();
        for (const auto& p : step.parameters) {
            if (p.low.empty() && p.high.empty()) continue;
            json parameter = {{"name", p.name}, {"low", p.low}};
            Put(parameter, "high", p.high);
            if (p.option != "EQ") Put(parameter, "option", p.option);
            if (p.sign != "I") Put(parameter, "sign", p.sign);
            parameters.push_back(std::move(parameter));
        }
        if (!parameters.empty()) s["parameters"] = std::move(parameters);
        m.Add("bw_chain_steps", std::move(s));
    }
}

}  // namespace

void AddIndexes(Context& context) {
    for (const auto& [name, detail] : context.exported.iobjects) {
        context.infoobjects[name] = &detail;
    }
    for (const auto& object : context.exported.objects) {
        if (object.detail.iobj) context.infoobjects[object.name] = &*object.detail.iobj;
        context.objects[Upper(object.type) + " " + Upper(object.name)].push_back(&object);
    }
}

void MapObject(const Context& context, const BwExportedObject& obj, CatalogEntity& entity,
               CatalogFeed& feed) {
    Mapper m(context, entity, feed);
    const auto& d = obj.detail;

    std::string media_type;
    if (d.adso) media_type = d.adso->media_type;
    if (d.provider) media_type = d.provider->media_type;
    if (d.hcpr) media_type = d.hcpr->media_type;
    MapProviderFields(m, obj.fields, media_type);
    MapQueryFields(m, obj);

    if (d.iobj) MapIobj(m, *d.iobj);
    if (d.adso) MapAdso(m, *d.adso);
    if (d.hcpr) MapHcpr(m, *d.hcpr);
    if (d.provider) {
        m.Header(d.provider->header);
        m.Raw(d.provider->media_type, d.provider->raw_xml);
    }
    if (d.query) MapQuery(m, *d.query);
    if (d.trfn) MapTrfn(m, *d.trfn);
    if (d.dtp) MapDtp(m, *d.dtp);
    if (d.rsds) MapRsds(m, *d.rsds);
    if (d.chain) MapChain(m, *d.chain);
    if (!obj.details_unavailable.empty()) {
        m.Add("bw_availability", {{"reason", obj.details_unavailable},
                                  {"http_status", obj.details_unavailable_status}});
    }
    m.Finish();
}

void MapReferencedInfoObject(const Context& context, const BwInfoObjectDetail& iobj,
                             CatalogEntity& entity, CatalogFeed& feed) {
    Mapper m(context, entity, feed);
    MapIobj(m, iobj);
    m.Finish();
}

}  // namespace catalog_bw
}  // namespace erpl_adt

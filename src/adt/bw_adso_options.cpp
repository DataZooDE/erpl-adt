#include "bw_adso_options.hpp"

#include "bw_typed.hpp"

namespace erpl_adt::bw_adso {

namespace {

using Element = tinyxml2::XMLElement;
using atom_parser::FirstChildByLocalName;
using bw_typed::Children;
using bw_typed::Field;
using nlohmann::json;

using P = BwAdsoProperties;
const Field<P> kProperties[] = {
    {"@name", "document_name", &P::document_name},
    {"@version", "version",
     &P::version},
    {"@coldConnectionName", "cold_connection_name",
     &P::cold_connection_name},
    {"@dapOrigin", "dap_origin",
     &P::dap_origin},
    {"@dynamicPartitionGranularity", "dynamic_partition_granularity",
     &P::dynamic_partition_granularity},
    {"@mergeMode", "merge_mode",
     &P::merge_mode},
    {"@ncumtim", "ncum_time",
     &P::ncum_time},
    {"@temperatureSchema", "temperature_schema",
     &P::temperature_schema},
    {"@type", "type",
     &P::type},
    {"@uomObject", "uom_object",
     &P::uom_object},
    {"@schemaVersion", "schema_version",
     &P::schema_version},
    {"@nameQualifier", "name_qualifier",
     &P::name_qualifier},
    {"@objectType", "object_type",
     &P::object_type},
    {"@dataCategory", "data_category",
     &P::data_category},
    {"@deploymentSchemaName", "deployment_schema_name",
     &P::deployment_schema_name},
    {"@physicalSchemaName", "physical_schema_name",
     &P::physical_schema_name},
    {"@fieldNamePrefix", "field_name_prefix",
     &P::field_name_prefix},
    {"@planningEnabled", "planning_enabled",
     &P::planning_enabled},
    {"@setableRuntimeProperties", "setable_runtime_properties",
     &P::setable_runtime_properties},
    {"@virtualNavigationAttributes", "virtual_navigation_attributes",
     &P::virtual_navigation_attributes},
    {"@withColumnView", "with_column_view",
     &P::with_column_view},
    {"@withHanaModel", "with_hana_model",
     &P::with_hana_model},
    {"@activateData", "activate_data",
     &P::activate_data},
    {"@autorefresh", "autorefresh",
     &P::autorefresh},
    {"@checkDeltaConsistency", "check_delta_consistency",
     &P::check_delta_consistency},
    {"@compatibilityViews", "compatibility_views",
     &P::compatibility_views},
    {"@conversionNecessary", "conversion_necessary",
     &P::conversion_necessary},
    {"@cubeDeltaOnly", "cube_delta_only",
     &P::cube_delta_only},
    {"@directUpdate", "direct_update",
     &P::direct_update},
    {"@dynamicPartitions", "dynamic_partitions",
     &P::dynamic_partitions},
    {"@dynamicTieringPerPartition", "dynamic_tiering_per_partition",
     &P::dynamic_tiering_per_partition},
    {"@exceptionalUpdate", "exceptional_update",
     &P::exceptional_update},
    {"@extendedAqTable", "extended_aq_table",
     &P::extended_aq_table},
    {"@forceNoConcat", "force_no_concat",
     &P::force_no_concat},
    {"@invertedIndividuals", "inverted_individuals",
     &P::inverted_individuals},
    {"@isNcum", "is_ncum",
     &P::is_ncum},
    {"@isReportingObject", "is_reporting_object",
     &P::is_reporting_object},
    {"@logRalOutput", "log_ral_output",
     &P::log_ral_output},
    {"@noAqDeletion", "no_aq_deletion",
     &P::no_aq_deletion},
    {"@oDataGen", "odata_gen",
     &P::odata_gen},
    {"@planningMode", "planning_mode",
     &P::planning_mode},
    {"@pushMode", "push_mode",
     &P::push_mode},
    {"@snapShotScenario", "snap_shot_scenario",
     &P::snap_shot_scenario},
    {"@uniqueDataRecords", "unique_data_records",
     &P::unique_data_records},
    {"@writeChangelog", "write_changelog",
     &P::write_changelog},
    {"@readOnly", "read_only",
     &P::read_only},
    {"@expectedRowCount", "expected_row_count",
     &P::expected_row_count},
    {"@nextRemodelingVersion", "next_remodeling_version",
     &P::next_remodeling_version},
};

using Lt = BwLocalizedText;
const Field<Lt> kText[] = {
    {"@textType", "text_type", &Lt::text_type},
    {"@label", "label", &Lt::label},
    {"@quickInfo", "quick_info", &Lt::quick_info},
};

std::optional<BwLocalizedText> Text(const Element* parent, const char* name,
                                    bw_typed::Extra& extra) {
    const auto* element = FirstChildByLocalName(parent, name);
    if (element == nullptr) return std::nullopt;
    BwLocalizedText text;
    bw_typed::Read(element, text, kText, extra, name);
    return text;
}

template <typename T, typename Fields>
json OneToJson(const T& block, const Fields& fields) {
    json j = json::object();
    bw_typed::Write(block, j, fields);
    return j;
}

using Tb = BwAdsoTable;
const Field<Tb> kTable[] = {
    {"@tableName", "table_name", &Tb::table_name},
    {"@tableType", "table_type", &Tb::table_type},
    {"@ddicStatus", "ddic_status", &Tb::ddic_status},
};

using Di = BwAdsoDataStoreIndex;
const Field<Di> kDataStoreIndex[] = {
    {"@tableType", "table_type", &Di::table_type},
};

using Ix = BwAdsoIndex;
const Field<Ix> kIndex[] = {
    {"@name", "name", &Ix::name},
    {"@order", "order", &Ix::order},
    {"@unique", "unique", &Ix::unique},
    {"@tableType", "table_type", &Ix::table_type},
};

using Pt = BwAdsoPartition;
const Field<Pt> kPartition[] = {
    {"@field", "field", &Pt::field},
    {"@rangeLow", "range_low", &Pt::range_low},
    {"@rangeHigh", "range_high", &Pt::range_high},
    {"@intLowValue", "int_low_value", &Pt::int_low_value},
    {"@intHighValue", "int_high_value", &Pt::int_high_value},
    {"@temperature", "temperature", &Pt::temperature},
    {"@partitionNumber", "partition_number", &Pt::partition_number},
};

std::vector<std::string> Texts(const Element* parent, const char* name) {
    std::vector<std::string> texts;
    for (const auto* child : Children(parent, name)) {
        texts.push_back(child->GetText() != nullptr ? child->GetText() : "");
    }
    return texts;
}

// Every <name> below `parent`, read into its struct.
template <typename T, typename Fields>
std::vector<T> Many(const Element* parent, const char* name, const Fields& fields,
                    bw_typed::Extra& extra) {
    std::vector<T> many;
    for (const auto* child : Children(parent, name)) {
        T one;
        bw_typed::Read(child, one, fields, extra, name);
        many.push_back(std::move(one));
    }
    return many;
}

template <typename T, typename Fields>
void PutMany(json& j, const char* key, const std::vector<T>& many, const Fields& fields) {
    for (const auto& one : many) j[key].push_back(OneToJson(one, fields));
}

using Sg = BwAdsoSemanticGroup;
const Field<Sg> kSemanticGroup[] = {
    {"@groupName", "group_name", &Sg::group_name},
    {"@groupField", "group_field", &Sg::group_field},
};

using Sr = BwAdsoSemanticGroupRef;
const Field<Sr> kSemanticGroupRef[] = {{"@name", "name", &Sr::name}};

using Tp = BwAdsoTemplate;
const Field<Tp> kTemplate[] = {
    {"@objectName", "object_name", &Tp::object_name},
    {"@tlogo", "tlogo", &Tp::tlogo},
};

using Ei = BwAdsoElementInitialization;
const Field<Ei> kInitialization[] = {
    {"@elementName", "element_name", &Ei::element_name},
    {"@sourceElement", "source_element", &Ei::source_element},
    {"@mode", "mode", &Ei::mode},
    {"@value", "value", &Ei::value},
    {"@intValue", "int_value", &Ei::int_value},
    {"@json", "json", &Ei::json},
    {"@elementIsInfoObject", "element_is_info_object", &Ei::element_is_info_object},
    {"@srcElementIsInfoObject", "src_element_is_info_object", &Ei::src_element_is_info_object},
    {"@remodelingVersion", "remodeling_version", &Ei::remodeling_version},
};

using Cc = BwAdsoChaConst;
const Field<Cc> kChaConst[] = {
    {"@field", "field", &Cc::field},
    {"@options", "options", &Cc::options},
    {"@rangeLow", "range_low", &Cc::range_low},
    {"@rangeHigh", "range_high", &Cc::range_high},
    {"@intLowValue", "int_low_value", &Cc::int_low_value},
    {"@intHighValue", "int_high_value", &Cc::int_high_value},
};

using Pu = BwAdsoPushUri;
const Field<Pu> kPushUri[] = {
    {"@URI", "uri", &Pu::uri},
    {"@description", "description", &Pu::description},
    {"@method", "method", &Pu::method},
    {"@relation", "relation", &Pu::relation},
};

using An = BwAnonymizationRule;
const Field<An> kAnonymization[] = {
    {"@name", "name", &An::name},
    {"@nameType", "name_type", &An::name_type},
    {"@ruleContentType", "rule_content_type", &An::rule_content_type},
    {"@ruleDef", "rule_def", &An::rule_def},
    {"@ruleSubType", "rule_sub_type", &An::rule_sub_type},
    {"@ruleType", "rule_type", &An::rule_type},
};

// TABLES

}  // namespace

void ReadOptions(const Element* root, BwAdsoDetail& d) {
    auto& o = d.options;
    bw_typed::Read(root, o.properties, kProperties, d.extra, "");
    o.descriptions = Text(root, "descriptions", d.extra);
    o.end_user_texts = Text(root, "endUserTexts", d.extra);
    o.tlogo_properties = ReadBwTlogoProperties(root, d.extra);
    o.tables = Many<BwAdsoTable>(root, "tables", kTable, d.extra);
    for (const auto* element : Children(root, "dimension")) {
        BwAdsoDimension dimension;
        dimension.name = xml_utils::Attr(element, "name");
        dimension.descriptions = Text(element, "descriptions", d.extra);
        dimension.end_user_texts = Text(element, "endUserTexts", d.extra);
        dimension.child = Texts(element, "child");
        o.dimension.push_back(std::move(dimension));
    }
    o.data_store_index =
        Many<BwAdsoDataStoreIndex>(root, "dataStoreIndex", kDataStoreIndex, d.extra);
    for (const auto* element : Children(root, "index")) {
        BwAdsoIndex index;
        bw_typed::Read(element, index, kIndex, d.extra, "index");
        index.element = Texts(element, "element");
        o.index.push_back(std::move(index));
    }
    o.partitioning_criteria =
        Many<BwAdsoPartition>(root, "partitioningCriteria", kPartition, d.extra);
    o.validity_elements = Texts(root, "validityElements");
    o.hash_elements = Texts(root, "hashElements");
    o.semantic_group = Many<BwAdsoSemanticGroup>(root, "semanticGroup", kSemanticGroup, d.extra);
    o.referenced_semantic_group = Many<BwAdsoSemanticGroupRef>(
        root, "referencedSemanticGroup", kSemanticGroupRef, d.extra);
    if (const auto* element = FirstChildByLocalName(root, "template")) {
        BwAdsoTemplate t;
        bw_typed::Read(element, t, kTemplate, d.extra, "template");
        o.template_object = std::move(t);
    }
    o.element_initialization = Many<BwAdsoElementInitialization>(
        root, "elementInitialization", kInitialization, d.extra);
    o.cha_const = Many<BwAdsoChaConst>(root, "chaConst", kChaConst, d.extra);
    o.push_uri = Many<BwAdsoPushUri>(root, "pushURI", kPushUri, d.extra);
    o.anonymization_rule =
        Many<BwAnonymizationRule>(root, "anonymizationRule", kAnonymization, d.extra);
    // READ
}

void AddOptionsJson(const BwAdsoDetail& d, json& j) {
    const auto& o = d.options;
    bw_typed::Write(o.properties, j, kProperties);
    if (o.descriptions) j["descriptions"] = OneToJson(*o.descriptions, kText);
    if (o.end_user_texts) j["end_user_texts"] = OneToJson(*o.end_user_texts, kText);
    if (o.tlogo_properties) {
        j["tlogo_properties"] = BwTlogoPropertiesToJson(*o.tlogo_properties);
    }
    PutMany(j, "tables", o.tables, kTable);
    for (const auto& dimension : o.dimension) {
        json entry = json::object();
        if (!dimension.name.empty()) entry["name"] = dimension.name;
        if (dimension.descriptions) {
            entry["descriptions"] = OneToJson(*dimension.descriptions, kText);
        }
        if (dimension.end_user_texts) {
            entry["end_user_texts"] = OneToJson(*dimension.end_user_texts, kText);
        }
        if (!dimension.child.empty()) entry["child"] = dimension.child;
        j["dimension"].push_back(std::move(entry));
    }
    PutMany(j, "data_store_index", o.data_store_index, kDataStoreIndex);
    for (const auto& index : o.index) {
        auto entry = OneToJson(index, kIndex);
        if (!index.element.empty()) entry["element"] = index.element;
        j["index"].push_back(std::move(entry));
    }
    PutMany(j, "partitioning_criteria", o.partitioning_criteria, kPartition);
    if (!o.validity_elements.empty()) j["validity_elements"] = o.validity_elements;
    if (!o.hash_elements.empty()) j["hash_elements"] = o.hash_elements;
    PutMany(j, "semantic_group", o.semantic_group, kSemanticGroup);
    PutMany(j, "referenced_semantic_group", o.referenced_semantic_group, kSemanticGroupRef);
    if (o.template_object) j["template"] = OneToJson(*o.template_object, kTemplate);
    PutMany(j, "element_initialization", o.element_initialization, kInitialization);
    PutMany(j, "cha_const", o.cha_const, kChaConst);
    PutMany(j, "push_uri", o.push_uri, kPushUri);
    PutMany(j, "anonymization_rule", o.anonymization_rule, kAnonymization);
    // JSON
}

void AddOptionsLines(const BwAdsoDetail& d, BwLines& lines) {
    const auto& o = d.options;
    const auto add = [&lines](const char* label, const std::string& value) {
        if (!value.empty()) lines.emplace_back(label, value);
    };
    if (o.tlogo_properties) {
        add("InfoArea", o.tlogo_properties->info_area);
        add("Changed By", o.tlogo_properties->changed_by);
    }
    std::string tables;
    for (const auto& t : o.tables) {
        tables += (tables.empty() ? "" : ", ") + t.table_name + " (" + t.table_type + ")";
    }
    add("Tables", tables);
    std::string partitions;
    for (const auto& p : o.partitioning_criteria) {
        partitions += (partitions.empty() ? "" : ", ") + p.field + " " + p.range_low + ".." +
                      p.range_high;
    }
    add("Partitions", partitions);
    std::string dimensions;
    for (const auto& dimension : o.dimension) {
        dimensions += (dimensions.empty() ? "" : ", ") + dimension.name;
    }
    add("Dimensions", dimensions);
    std::string groups;
    for (const auto& g : o.semantic_group) {
        groups += (groups.empty() ? "" : ", ") + g.group_name + " (" + g.group_field + ")";
    }
    add("Semantic Groups", groups);
    if (o.template_object) add("Template", o.template_object->object_name);
    // LINES
}

}  // namespace erpl_adt::bw_adso

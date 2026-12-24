#include "bw_iobj_options.hpp"

#include "bw_element.hpp"
#include "bw_typed.hpp"

namespace erpl_adt::bw_iobj {

namespace {

using Element = tinyxml2::XMLElement;
using atom_parser::FirstChildByLocalName;
using bw_typed::Children;
using bw_typed::Field;
using nlohmann::json;

using Root = BwIobjRootOptions;
const Field<Root> kRoot[] = {
    {"@name", "document_name", &Root::document_name},
    {"@version", "version", &Root::version},
    {"@applicationComponent", "application_component", &Root::application_component},
    {"@authorizationField", "authorization_field", &Root::authorization_field},
    {"@enhancedMasterDataUpdate", "enhanced_master_data_update",
     &Root::enhanced_master_data_update},
    {"@fixedUnitOfMeasure", "fixed_unit_of_measure", &Root::fixed_unit_of_measure},
    {"@systemAliasForOBN", "system_alias_for_obn", &Root::system_alias_for_obn},
    {"@transferRoutineClassNameM", "transfer_routine_class_name_m",
     &Root::transfer_routine_class_name_m},
    {"@transferRoutineCodeId", "transfer_routine_code_id", &Root::transfer_routine_code_id},
    {"@objectSpecificDataType", "object_specific_data_type", &Root::object_specific_data_type},
    {"@keyFigureSemantic", "keyfigure_semantic", &Root::keyfigure_semantic},
    {"@unitType", "unit_type", &Root::unit_type},
    {"@mimeType", "mime_type", &Root::mime_type},
    {"@uuid", "uuid", &Root::uuid},
    {"@metaObject", "meta_object", &Root::meta_object},
    {"@sidConversionType", "sid_conversion_type", &Root::sid_conversion_type},
    {"@technicalInfoObject", "technical_info_object", &Root::technical_info_object},
    {"@attributeOnly", "attribute_only", &Root::attribute_only},
    {"@readAccessLoggingEnabled", "read_access_logging_enabled",
     &Root::read_access_logging_enabled},
    {"@shortDescriptionSet", "short_description_set", &Root::short_description_set},
    {"@dataPrivacyPersonalData", "data_privacy_personal_data",
     &Root::data_privacy_personal_data},
    {"@exportDataSource", "export_data_source", &Root::export_data_source},
    {"@includeInitialValueinSortingSequence", "include_initial_value_in_sorting_sequence",
     &Root::include_initial_value_in_sorting_sequence},
    {"@infoProvider", "info_provider", &Root::info_provider},
    {"@infoSourceWithDirectUpdate", "info_source_with_direct_update",
     &Root::info_source_with_direct_update},
    {"@inputable", "inputable", &Root::inputable},
    {"@masterDataMaintenanceWithAuthorityCheck", "master_data_maintenance_with_authority_check",
     &Root::master_data_maintenance_with_authority_check},
    {"@oDataGen", "odata_gen", &Root::odata_gen},
    {"@pushIObj", "push_iobj", &Root::push_iobj},
    {"@ralOutputLoggingEnabled", "ral_output_logging_enabled", &Root::ral_output_logging_enabled},
    {"@realTimeDataAquisitionProcessPermitted", "real_time_data_acquisition_process_permitted",
     &Root::real_time_data_acquisition_process_permitted},
    {"@withLowerCaseLetters", "with_lower_case_letters", &Root::with_lower_case_letters},
    {"@withTransferRoutine", "with_transfer_routine", &Root::with_transfer_routine},
    {"constant", "constant", &Root::constant},
    {"authorizationRelevant", "authorization_relevant", &Root::authorization_relevant},
    {"documentProperty", "document_property", &Root::document_property},
    {"highCardinality", "high_cardinality", &Root::high_cardinality},
};

using Ref = BwIobjRef;
const Field<Ref> kRef[] = {
    {"@name", "name", &Ref::name},
    {"@description", "description", &Ref::description},
    {"@shortDescription", "short_description", &Ref::short_description},
    {"@infoObjectType", "info_object_type", &Ref::info_object_type},
    {"@ref", "ref", &Ref::ref},
    {"@type", "type", &Ref::type},
    {"@dataType", "data_type", &Ref::data_type},
    {"@mimeType", "mime_type", &Ref::mime_type},
    {"@inventoryType", "inventory_type", &Ref::inventory_type},
    {"@constant", "constant", &Ref::constant},
    {"@derivedPath", "derived_path", &Ref::derived_path},
    {"@navigationAttributeName", "navigation_attribute_name", &Ref::navigation_attribute_name},
    {"@navigationAttributeDescription", "navigation_attribute_description",
     &Ref::navigation_attribute_description},
    {"@navigationAttributeShortDescription", "navigation_attribute_short_description",
     &Ref::navigation_attribute_short_description},
    {"@length", "length", &Ref::length},
    {"@f4HelpOrder", "f4_help_order", &Ref::f4_help_order},
    {"@authorizationRelevant", "authorization_relevant", &Ref::authorization_relevant},
    {"@calculationScenarioNavigationAttribute", "calculation_scenario_navigation_attribute",
     &Ref::calculation_scenario_navigation_attribute},
    {"@displayInQuery", "display_in_query", &Ref::display_in_query},
    {"@hasAttributes", "has_attributes", &Ref::has_attributes},
    {"@hasNavigationAttributes", "has_navigation_attributes", &Ref::has_navigation_attributes},
    {"@partOfIndex", "part_of_index", &Ref::part_of_index},
    {"@shortDescriptionSet", "short_description_set", &Ref::short_description_set},
    {"@sidKeyFigure", "sid_key_figure", &Ref::sid_key_figure},
    {"@timeDependent", "time_dependent", &Ref::time_dependent},
    {"@useTextOfOriginalCharacteristic", "use_text_of_original_characteristic",
     &Ref::use_text_of_original_characteristic},
};

BwIobjRef ReadRef(const Element* element, bw_typed::Extra& extra, const std::string& prefix) {
    BwIobjRef ref;
    ref.kind = bw_element::XsiType(element);
    bw_typed::Read(element, ref, kRef, extra, prefix);
    for (const auto& [name, list] :
         {std::pair{"compoundParent", &ref.compound_parent},
          std::pair{"navigationParent", &ref.navigation_parent},
          std::pair{"referencedCharacteristic", &ref.referenced_characteristic}}) {
        for (const auto* child : Children(element, name)) {
            list->push_back(ReadRef(child, extra, prefix + "." + name));
        }
    }
    return ref;
}

json RefToJson(const BwIobjRef& ref) {
    json j = json::object();
    if (!ref.kind.empty()) j["kind"] = ref.kind;
    bw_typed::Write(ref, j, kRef);
    for (const auto& [name, list] :
         {std::pair{"compound_parent", &ref.compound_parent},
          std::pair{"navigation_parent", &ref.navigation_parent},
          std::pair{"referenced_characteristic", &ref.referenced_characteristic}}) {
        for (const auto& child : *list) j[name].push_back(RefToJson(child));
    }
    return j;
}

std::optional<BwIobjRef> OptionalRef(const Element* parent, const char* name,
                                     bw_typed::Extra& extra) {
    const auto* element = FirstChildByLocalName(parent, name);
    if (element == nullptr) return std::nullopt;
    return ReadRef(element, extra, name);
}

void PutRef(json& j, const char* key, const std::optional<BwIobjRef>& ref) {
    if (ref) j[key] = RefToJson(*ref);
}

template <typename T>
struct TableField {
    const char* xml;
    const char* json;
    std::optional<BwDdicRef> T::*member;
};

using Md = BwIobjMasterDataOptions;
const Field<Md> kMasterData[] = {
    {"withXXLAttributes", "with_xxl_attributes", &Md::with_xxl_attributes},
};
const TableField<Md> kMasterDataTables[] = {
    {"attributeSIDTable", "attribute_sid_table", &Md::attribute_sid_table},
    {"timeDependentAttributeSIDTable", "time_dependent_attribute_sid_table",
     &Md::time_dependent_attribute_sid_table},
    {"xxlAttributeTable", "xxl_attribute_table", &Md::xxl_attribute_table},
    {"masterDataView", "master_data_view", &Md::master_data_view},
    {"masterDataTable", "master_data_table", &Md::master_data_table},
    {"timeDependentMasterDataTable", "time_dependent_master_data_table",
     &Md::time_dependent_master_data_table},
    {"masterDataInboundTable", "master_data_inbound_table", &Md::master_data_inbound_table},
    {"masterDataOutboundTable", "master_data_outbound_table", &Md::master_data_outbound_table},
};

using Tx = BwIobjTextOptions;
const Field<Tx> kText[] = {
    {"@inputable", "inputable", &Tx::inputable},
    {"@longTextXLAvailable", "long_text_xl", &Tx::long_text_xl},
};
const TableField<Tx> kTextTables[] = {
    {"textTable", "text_table", &Tx::text_table},
    {"textInboundTable", "text_inbound_table", &Tx::text_inbound_table},
    {"textOutboundTable", "text_outbound_table", &Tx::text_outbound_table},
};

std::optional<BwDdicRef> Ddic(const Element* parent, const char* name) {
    const auto* element = FirstChildByLocalName(parent, name);
    if (element == nullptr) return std::nullopt;
    return BwDdicRef{xml_utils::Attr(element, "name"), xml_utils::Attr(element, "status"),
                     xml_utils::Attr(element, "uri")};
}

void PutDdic(json& j, const char* key, const std::optional<BwDdicRef>& table) {
    if (!table) return;
    json entry = json::object();
    if (!table->name.empty()) entry["name"] = table->name;
    if (!table->status.empty()) entry["status"] = table->status;
    if (!table->uri.empty()) entry["uri"] = table->uri;
    j[key] = std::move(entry);
}

// The options of one element of the document, if it is there.
template <typename T, typename Fields, typename Tables>
std::optional<T> ReadBlock(const Element* root, const char* name, const Fields& fields,
                           const Tables& tables, bw_typed::Extra& extra) {
    const auto* element = FirstChildByLocalName(root, name);
    if (element == nullptr) return std::nullopt;
    T block;
    bw_typed::Read(element, block, fields, extra, name);
    for (const auto& table : tables) block.*table.member = Ddic(element, table.xml);
    return block;
}

template <typename T, typename Fields, typename Tables>
void WriteBlock(json& j, const char* key, const std::optional<T>& block, const Fields& fields,
                const Tables& tables) {
    if (!block) return;
    auto& target = j[key];
    if (target.is_null()) target = json::object();
    bw_typed::Write(*block, target, fields);
    for (const auto& table : tables) PutDdic(target, table.json, (*block).*table.member);
}

using Hi = BwIobjHierarchyOptions;
const Field<Hi> kHierarchy[] = {
    {"@biaStatus", "bia_status", &Hi::bia_status},
    {"@hierarchyClass", "hierarchy_class", &Hi::hierarchy_class},
    {"@type", "type", &Hi::type},
    {"@temporalHierarchyJoin", "temporal_hierarchy_join", &Hi::temporal_hierarchy_join},
};
const TableField<Hi> kHierarchyTables[] = {
    {"hierarchyTable", "hierarchy_table", &Hi::hierarchy_table},
    {"hierarchySidTable", "hierarchy_sid_table", &Hi::hierarchy_sid_table},
    {"sidHierarchyStructureTable", "sid_hierarchy_structure_table",
     &Hi::sid_hierarchy_structure_table},
    {"hierarchyIntervalTable", "hierarchy_interval_table", &Hi::hierarchy_interval_table},
};

using Ac = BwIobjAccessOptions;
const Field<Ac> kAccess[] = {
    {"@sapHanaView", "sap_hana_view", &Ac::sap_hana_view},
    {"@sapHanaPackage", "sap_hana_package", &Ac::sap_hana_package},
};

using Ro = BwIobjMasterDataRoutine;
const Field<Ro> kRoutine[] = {
    {"@href", "href", &Ro::href},
    {"@id", "id", &Ro::id},
    {"@programName", "program_name", &Ro::program_name},
};

std::vector<BwNameValue> NameValues(const Element* parent, const char* name) {
    std::vector<BwNameValue> values;
    for (const auto* child : Children(parent, name)) {
        values.push_back({xml_utils::Attr(child, "name"), xml_utils::Attr(child, "value")});
    }
    return values;
}

void PutNameValues(json& j, const char* key, const std::vector<BwNameValue>& values) {
    for (const auto& v : values) {
        json entry = json::object();
        if (!v.name.empty()) entry["name"] = v.name;
        if (!v.value.empty()) entry["value"] = v.value;
        j[key].push_back(std::move(entry));
    }
}

std::vector<BwIobjRef> Refs(const Element* parent, const char* name, bw_typed::Extra& extra) {
    std::vector<BwIobjRef> refs;
    for (const auto* child : Children(parent, name)) refs.push_back(ReadRef(child, extra, name));
    return refs;
}

void PutRefs(json& j, const char* key, const std::vector<BwIobjRef>& refs) {
    for (const auto& ref : refs) j[key].push_back(RefToJson(ref));
}

using Rt = BwIobjRuntimeProperties;
const Field<Rt> kRuntime[] = {
    {"@cacheMode", "cache_mode",
     &Rt::cache_mode},
    {"@cacheUsageMode", "cache_usage_mode",
     &Rt::cache_usage_mode},
    {"@dataIntegrity", "data_integrity",
     &Rt::data_integrity},
    {"@deltaCacheClassName", "delta_cache_class_name",
     &Rt::delta_cache_class_name},
    {"@documentApplicationID", "document_application_id",
     &Rt::document_application_id},
    {"@forceDBPushDown", "force_db_push_down",
     &Rt::force_db_push_down},
    {"@hanaOptimizations", "hana_optimizations",
     &Rt::hana_optimizations},
    {"@infoProviderGrouping", "info_provider_grouping",
     &Rt::info_provider_grouping},
    {"@materializeIntermediateQueryResultEnumField", "materialize_intermediate_query_result_enum_field",
     &Rt::materialize_intermediate_query_result_enum_field},
    {"@nlsUsage", "nls_usage",
     &Rt::nls_usage},
    {"@optimizationMode", "optimization_mode",
     &Rt::optimization_mode},
    {"@profile", "profile",
     &Rt::profile},
    {"@propertiesVersion", "properties_version",
     &Rt::properties_version},
    {"@readMode", "read_mode",
     &Rt::read_mode},
    {"@statisticDetails", "statistic_details",
     &Rt::statistic_details},
    {"@calculateWithHighPrecision", "calculate_with_high_precision",
     &Rt::calculate_with_high_precision},
    {"@documentSupport", "document_support",
     &Rt::document_support},
    {"@forceCacheUsage", "force_cache_usage",
     &Rt::force_cache_usage},
    {"@formulaCalcAfterAggregation", "formula_calc_after_aggregation",
     &Rt::formula_calc_after_aggregation},
    {"@generationLog", "generation_log",
     &Rt::generation_log},
    {"@infoProviderSupport", "info_provider_support",
     &Rt::info_provider_support},
    {"@materializeIntermediateQueryResult", "materialize_intermediate_query_result",
     &Rt::materialize_intermediate_query_result},
    {"@mostRecentMasterData", "most_recent_master_data",
     &Rt::most_recent_master_data},
    {"@noParallelProcessing", "no_parallel_processing",
     &Rt::no_parallel_processing},
    {"@readChildMembers", "read_child_members",
     &Rt::read_child_members},
    {"@updateCacheByDeltaProcess", "update_cache_by_delta_process",
     &Rt::update_cache_by_delta_process},
    {"@useSelectionOfStructureElements", "use_selection_of_structure_elements",
     &Rt::use_selection_of_structure_elements},
    {"@cacheDelay", "cache_delay",
     &Rt::cache_delay},
    {"@olapEffort", "olap_effort",
     &Rt::olap_effort},
    {"@optimizationPeriods", "optimization_periods",
     &Rt::optimization_periods},
};

using Qf = BwIobjQueryFilterValue;
const Field<Qf> kQueryFilterValue[] = {
    {"@duringQueryExecution", "during_query_execution", &Qf::during_query_execution},
    {"@forQueryDefinition", "for_query_definition", &Qf::for_query_definition},
    {"@forQueryExecution", "for_query_execution", &Qf::for_query_execution},
};

using Bx = BwIobjBexMap;
const Field<Bx> kBexMap[] = {
    {"@geographicalType", "geographical_type", &Bx::geographical_type},
};

using Hm = BwIobjHanaAttributeMapping;
const Field<Hm> kHanaMapping[] = {
    {"@type", "type", &Hm::type},
    {"targetField", "target_field", &Hm::target_field},
};

using Pn = BwIobjProviderNavigation;
const Field<Pn> kProviderNavigation[] = {
    {"@navigationAttributeName", "navigation_attribute_name", &Pn::navigation_attribute_name},
};

using Hv = BwHanaView;
const Field<Hv> kHanaView[] = {
    {"@enabled", "enabled", &Hv::enabled},
    {"@id", "id", &Hv::id},
    {"@type", "type", &Hv::type},
};

// The element `name` of the document read into its struct, if it is there.
template <typename T, typename Fields>
std::optional<T> ReadOne(const Element* parent, const char* name, const Fields& fields,
                         bw_typed::Extra& extra) {
    const auto* element = FirstChildByLocalName(parent, name);
    if (element == nullptr) return std::nullopt;
    T block;
    bw_typed::Read(element, block, fields, extra, name);
    return block;
}

template <typename T, typename Fields>
json OneToJson(const T& block, const Fields& fields) {
    json j = json::object();
    bw_typed::Write(block, j, fields);
    return j;
}

using Vo = BwIobjValueOptions;
const Field<Vo> kValue[] = {
    {"semantics", "semantics", &Vo::semantics},
    {"unitCurrencyInfoObject", "unit_currency_info_object", &Vo::unit_currency_info_object},
    {"highPrecision", "high_precision", &Vo::high_precision},
};

using Um = BwIobjUnitsOfMeasure;
const Field<Um> kUnitsOfMeasure[] = {
    {"@name", "name", &Um::name},
    {"@description", "description", &Um::description},
    {"@infoArea", "info_area", &Um::info_area},
    {"@status", "status", &Um::status},
    {"@generated", "generated", &Um::generated},
};

using Nr = BwIobjNumberRangeObject;
const Field<Nr> kNumberRange[] = {
    {"@id", "id", &Nr::id},
    {"@type", "type", &Nr::type},
    {"@shortDescription", "short_description", &Nr::short_description},
    {"@longDescription", "long_description", &Nr::long_description},
};

using Dp = BwIobjDisplayProperties;
const Field<Dp> kDisplay[] = {
    {"bexDescription", "bex_description", &Dp::bex_description},
    {"display", "display", &Dp::display},
    {"displayType", "display_type", &Dp::display_type},
    {"textType", "text_type", &Dp::text_type},
    {"selection", "selection", &Dp::selection},
    {"filterValueSelectionMode", "filter_value_selection_mode", &Dp::filter_value_selection_mode},
    {"digitsToDisplay", "digits_to_display", &Dp::digits_to_display},
    {"decimalPlaces", "decimal_places", &Dp::decimal_places},
};

using Ic = BwIobjInventoryContext;
const Field<Ic> kInventory[] = {
    {"inFlow", "in_flow", &Ic::in_flow},
    {"outFlow", "out_flow", &Ic::out_flow},
};

using Sc = BwIobjStockCoverageProperties;
const Field<Sc> kStockCoverage[] = {
    {"@calculationType", "calculation_type", &Sc::calculation_type},
    {"@periods", "periods", &Sc::periods},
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

void ReadOptions(const Element* root, BwInfoObjectDetail& d) {
    auto& o = d.options;
    bw_typed::Read(root, o.root, kRoot, d.extra, "");
    const auto* data_element = FirstChildByLocalName(root, "dataElement");
    o.data_element_status = xml_utils::Attr(data_element, "status");
    o.data_element_uri = xml_utils::Attr(data_element, "uri");
    o.referenced_info_object = OptionalRef(root, "referencedInfoObject", d.extra);
    if (const auto* ral = FirstChildByLocalName(root, "ralDomainBusinessArea")) {
        o.ral_domain_business_area = BwRalDomainBusinessArea{
            xml_utils::Attr(ral, "domain"), xml_utils::Attr(ral, "businessArea")};
    }
    o.tlogo_properties = ReadBwTlogoProperties(root, d.extra);
    o.master_data = ReadBlock<BwIobjMasterDataOptions>(root, "masterDataProperties",
                                                       kMasterData, kMasterDataTables, d.extra);
    o.text_properties = ReadBlock<BwIobjTextOptions>(root, "textProperties", kText, kTextTables,
                                                     d.extra);
    o.sid_table = Ddic(root, "sidTable");
    o.hierarchy_properties = ReadBlock<BwIobjHierarchyOptions>(
        root, "hierarchyProperties", kHierarchy, kHierarchyTables, d.extra);
    if (o.hierarchy_properties) {
        const auto* element = FirstChildByLocalName(root, "hierarchyProperties");
        o.hierarchy_properties->hierarchy_characteristic =
            Refs(element, "hierarchyCharacteristic", d.extra);
        o.hierarchy_properties->hierarchy_class_parameter =
            NameValues(element, "hierarchyClassParameter");
    }
    if (const auto* access = FirstChildByLocalName(root, "masterDataAccess")) {
        BwIobjAccessOptions options;
        bw_typed::Read(access, options, kAccess, d.extra, "masterDataAccess");
        options.read_class_parameter = NameValues(access, "readClassParameter");
        o.master_data_access = std::move(options);
    }
    if (const auto* routine = FirstChildByLocalName(root, "masterDataRoutine")) {
        BwIobjMasterDataRoutine r;
        bw_typed::Read(routine, r, kRoutine, d.extra, "masterDataRoutine");
        o.master_data_routine = std::move(r);
    }
    o.compound_parent = Refs(root, "compoundParent", d.extra);
    o.navigation_parent = Refs(root, "navigationParent", d.extra);
    const auto attributes = Children(root, "attributeN");
    for (std::size_t i = 0; i < d.attributes.size() && i < attributes.size(); ++i) {
        d.attributes[i].reference = ReadRef(attributes[i], d.extra, "attributeN");
    }
    o.runtime_properties =
        ReadOne<BwIobjRuntimeProperties>(root, "runtimeProperties", kRuntime, d.extra);
    o.query_filter_value = ReadOne<BwIobjQueryFilterValue>(root, "queryFilterValue",
                                                           kQueryFilterValue, d.extra);
    if ((o.bex_map = ReadOne<BwIobjBexMap>(root, "bexMap", kBexMap, d.extra))) {
        const auto* element = FirstChildByLocalName(root, "bexMap");
        o.bex_map->geographical_attribute = Refs(element, "geographicalAttribute", d.extra);
        o.bex_map->geo_table = Ddic(element, "geoTable");
    }
    for (const auto* element : Children(root, "hanaAttributeMapping")) {
        BwIobjHanaAttributeMapping mapping;
        bw_typed::Read(element, mapping, kHanaMapping, d.extra, "hanaAttributeMapping");
        mapping.source_field = Refs(element, "sourceField", d.extra);
        o.hana_attribute_mapping.push_back(std::move(mapping));
    }
    if (const auto* element = FirstChildByLocalName(root, "elimination")) {
        BwIobjElimination elimination;
        elimination.elimination_mode = xml_utils::Attr(element, "eliminationMode");
        for (const auto* child : Children(element, "eliminationEntry")) {
            elimination.elimination_entry.push_back(
                {OptionalRef(child, "eliminationCharacteristic", d.extra),
                 OptionalRef(child, "sameReferenceCharacteristic", d.extra)});
        }
        o.elimination = std::move(elimination);
    }
    if ((o.info_provider_navigation_attribute = ReadOne<BwIobjProviderNavigation>(
             root, "infoProviderNavigationAttribute", kProviderNavigation, d.extra))) {
        const auto* element = FirstChildByLocalName(root, "infoProviderNavigationAttribute");
        o.info_provider_navigation_attribute->characteristic =
            Refs(element, "characteristic", d.extra);
        o.info_provider_navigation_attribute->attribute = Refs(element, "attribute", d.extra);
    }
    if (const auto* element = FirstChildByLocalName(root, "externalSAPHANAView")) {
        BwIobjExternalHanaView view;
        view.package = xml_utils::Attr(element, "package");
        view.master_data_view =
            ReadOne<BwHanaView>(element, "masterDataView", kHanaView, d.extra);
        view.info_provider_view =
            ReadOne<BwHanaView>(element, "infoProviderView", kHanaView, d.extra);
        o.external_sap_hana_view = std::move(view);
    }
    bw_typed::Read(root, o.value, kValue, d.extra, "");
    o.unit_currency_info_object_ref = OptionalRef(root, "unitCurrencyInfoObjectRef", d.extra);
    o.currency_attribute = OptionalRef(root, "currencyAttribute", d.extra);
    o.base_unit_of_measure = OptionalRef(root, "baseUnitOfMeasure", d.extra);
    o.data_store_object_for_authority_check =
        OptionalRef(root, "dataStoreObjectForAuthorityCheck", d.extra);
    o.exception_referenced_characteristic = Refs(
        FirstChildByLocalName(root, "exceptionAggregation"), "referencedCharacteristic", d.extra);
    o.xxl_attribute = Refs(root, "xxlAttribute", d.extra);
    for (const auto* child : Children(root, "anonymizationRule")) {
        BwAnonymizationRule rule;
        bw_typed::Read(child, rule, kAnonymization, d.extra, "anonymizationRule");
        o.anonymization_rule.push_back(std::move(rule));
    }
    o.units_of_measure_for_characteristic = ReadOne<BwIobjUnitsOfMeasure>(
        root, "unitsOfMeasureForCharacteristic", kUnitsOfMeasure, d.extra);
    for (const auto* element : Children(root, "numberRangeObject")) {
        BwIobjNumberRangeObject range;
        bw_typed::Read(element, range, kNumberRange, d.extra, "numberRangeObject");
        o.number_range_object.push_back(std::move(range));
    }
    o.display_properties =
        ReadOne<BwIobjDisplayProperties>(root, "displayProperties", kDisplay, d.extra);
    if ((o.inventory_context = ReadOne<BwIobjInventoryContext>(root, "inventoryContext",
                                                               kInventory, d.extra))) {
        const auto* element = FirstChildByLocalName(root, "inventoryContext");
        o.inventory_context->in_flow_ref = OptionalRef(element, "inFlowRef", d.extra);
        o.inventory_context->out_flow_ref = OptionalRef(element, "outFlowRef", d.extra);
        o.inventory_context->non_cumulative_value_change =
            OptionalRef(element, "nonCumulativeValueChange", d.extra);
    }
    if ((o.stock_coverage_properties = ReadOne<BwIobjStockCoverageProperties>(
             root, "stockCoverageProperties", kStockCoverage, d.extra))) {
        const auto* element = FirstChildByLocalName(root, "stockCoverageProperties");
        auto& stock = *o.stock_coverage_properties;
        stock.referenced_stock_keyfigure =
            OptionalRef(element, "referencedStockKeyfigure", d.extra);
        stock.referenced_demand_keyfigure =
            OptionalRef(element, "referencedDemandKeyfigure", d.extra);
        stock.time_granularity_of_stock_coverage =
            OptionalRef(element, "timeGranularityOfStockCoverage", d.extra);
    }
    // READ
}

void AddOptionsJson(const BwInfoObjectDetail& d, json& j) {
    const auto& o = d.options;
    bw_typed::Write(o.root, j, kRoot);
    if (!o.data_element_status.empty()) j["data_element_status"] = o.data_element_status;
    if (!o.data_element_uri.empty()) j["data_element_uri"] = o.data_element_uri;
    PutRef(j, "referenced_info_object", o.referenced_info_object);
    if (o.ral_domain_business_area) {
        j["ral_domain_business_area"] = {{"domain", o.ral_domain_business_area->domain},
                                         {"business_area",
                                          o.ral_domain_business_area->business_area}};
    }
    if (o.tlogo_properties) {
        j["tlogo_properties"] = BwTlogoPropertiesToJson(*o.tlogo_properties);
    }
    WriteBlock(j, "master_data", o.master_data, kMasterData, kMasterDataTables);
    WriteBlock(j, "text_properties", o.text_properties, kText, kTextTables);
    PutDdic(j, "sid_table", o.sid_table);
    WriteBlock(j, "hierarchies", o.hierarchy_properties, kHierarchy, kHierarchyTables);
    if (o.hierarchy_properties) {
        auto& hierarchies = j["hierarchies"];
        PutRefs(hierarchies, "hierarchy_characteristic",
                o.hierarchy_properties->hierarchy_characteristic);
        PutNameValues(hierarchies, "hierarchy_class_parameter",
                      o.hierarchy_properties->hierarchy_class_parameter);
    }
    if (o.master_data_access) {
        json access = json::object();
        bw_typed::Write(*o.master_data_access, access, kAccess);
        PutNameValues(access, "read_class_parameter",
                      o.master_data_access->read_class_parameter);
        if (!access.empty()) j["master_data_access_properties"] = std::move(access);
    }
    if (o.master_data_routine) {
        json routine = json::object();
        bw_typed::Write(*o.master_data_routine, routine, kRoutine);
        j["master_data_routine"] = std::move(routine);
    }
    PutRefs(j, "compound_parent", o.compound_parent);
    PutRefs(j, "navigation_parent", o.navigation_parent);
    for (std::size_t i = 0; i < d.attributes.size() && j.contains("attributes"); ++i) {
        auto reference = RefToJson(d.attributes[i].reference);
        // Said by the attribute's own members.
        for (const char* key : {"name", "type", "time_dependent", "navigation_attribute_name",
                                "f4_help_order"}) {
            reference.erase(key);
        }
        auto& attribute = j["attributes"][i];
        for (const auto& [key, value] : reference.items()) {
            if (!attribute.contains(key)) attribute[key] = value;
        }
    }
    if (o.runtime_properties) {
        j["runtime_properties"] = OneToJson(*o.runtime_properties, kRuntime);
    }
    if (o.query_filter_value) {
        j["query_filter_value"] = OneToJson(*o.query_filter_value, kQueryFilterValue);
    }
    if (o.bex_map) {
        auto map = OneToJson(*o.bex_map, kBexMap);
        PutRefs(map, "geographical_attribute", o.bex_map->geographical_attribute);
        PutDdic(map, "geo_table", o.bex_map->geo_table);
        j["bex_map"] = std::move(map);
    }
    for (const auto& m : o.hana_attribute_mapping) {
        auto mapping = OneToJson(m, kHanaMapping);
        PutRefs(mapping, "source_field", m.source_field);
        j["hana_attribute_mapping"].push_back(std::move(mapping));
    }
    if (o.elimination) {
        json elimination = json::object();
        if (!o.elimination->elimination_mode.empty()) {
            elimination["elimination_mode"] = o.elimination->elimination_mode;
        }
        for (const auto& entry : o.elimination->elimination_entry) {
            json e = json::object();
            PutRef(e, "elimination_characteristic", entry.elimination_characteristic);
            PutRef(e, "same_reference_characteristic", entry.same_reference_characteristic);
            elimination["elimination_entry"].push_back(std::move(e));
        }
        j["elimination"] = std::move(elimination);
    }
    if (o.info_provider_navigation_attribute) {
        const auto& n = *o.info_provider_navigation_attribute;
        auto navigation = OneToJson(n, kProviderNavigation);
        PutRefs(navigation, "characteristic", n.characteristic);
        PutRefs(navigation, "attribute", n.attribute);
        j["info_provider_navigation_attribute"] = std::move(navigation);
    }
    if (o.external_sap_hana_view) {
        const auto& v = *o.external_sap_hana_view;
        json view = json::object();
        if (!v.package.empty()) view["package"] = v.package;
        if (v.master_data_view) {
            view["master_data_view"] = OneToJson(*v.master_data_view, kHanaView);
        }
        if (v.info_provider_view) {
            view["info_provider_view"] = OneToJson(*v.info_provider_view, kHanaView);
        }
        j["external_sap_hana_view"] = std::move(view);
    }
    bw_typed::Write(o.value, j, kValue);
    PutRef(j, "unit_currency_info_object_ref", o.unit_currency_info_object_ref);
    PutRef(j, "currency_attribute", o.currency_attribute);
    PutRef(j, "base_unit_of_measure", o.base_unit_of_measure);
    PutRef(j, "data_store_object_for_authority_check", o.data_store_object_for_authority_check);
    if (!o.exception_referenced_characteristic.empty()) {
        PutRefs(j["exception_aggregation"], "referenced_characteristic",
                o.exception_referenced_characteristic);
    }
    PutRefs(j, "xxl_attribute", o.xxl_attribute);
    for (const auto& rule : o.anonymization_rule) {
        j["anonymization_rule"].push_back(OneToJson(rule, kAnonymization));
    }
    if (o.units_of_measure_for_characteristic) {
        j["units_of_measure_for_characteristic"] =
            OneToJson(*o.units_of_measure_for_characteristic, kUnitsOfMeasure);
    }
    for (const auto& range : o.number_range_object) {
        j["number_range_object"].push_back(OneToJson(range, kNumberRange));
    }
    if (o.display_properties) {
        j["display_properties"] = OneToJson(*o.display_properties, kDisplay);
    }
    if (o.inventory_context) {
        const auto& c = *o.inventory_context;
        auto context = OneToJson(c, kInventory);
        PutRef(context, "in_flow_ref", c.in_flow_ref);
        PutRef(context, "out_flow_ref", c.out_flow_ref);
        PutRef(context, "non_cumulative_value_change", c.non_cumulative_value_change);
        j["inventory_context"] = std::move(context);
    }
    if (o.stock_coverage_properties) {
        const auto& s = *o.stock_coverage_properties;
        auto stock = OneToJson(s, kStockCoverage);
        PutRef(stock, "referenced_stock_keyfigure", s.referenced_stock_keyfigure);
        PutRef(stock, "referenced_demand_keyfigure", s.referenced_demand_keyfigure);
        PutRef(stock, "time_granularity_of_stock_coverage", s.time_granularity_of_stock_coverage);
        j["stock_coverage_properties"] = std::move(stock);
    }
    // JSON
}

void AddOptionsLines(const BwInfoObjectDetail& d, BwLines& lines) {
    const auto& o = d.options;
    const auto add = [&lines](const char* label, const std::string& value) {
        if (!value.empty()) lines.emplace_back(label, value);
    };
    const auto yes = [&add](const char* label, const std::optional<bool>& value) {
        if (value.value_or(false)) add(label, "yes");
    };
    add("Application Component", o.root.application_component);
    yes("Lower Case Letters", o.root.with_lower_case_letters);
    yes("Authorization Relevant", o.root.authorization_relevant);
    if (o.root.with_transfer_routine.value_or(false)) {
        add("Transfer Routine", o.root.transfer_routine_code_id.empty()
                                    ? std::string("yes")
                                    : o.root.transfer_routine_code_id);
    }
    if (o.tlogo_properties) add("Changed By", o.tlogo_properties->changed_by);
    if (o.master_data && o.master_data->master_data_table) {
        add("Master Data Table", o.master_data->master_data_table->name);
    }
    if (o.text_properties && o.text_properties->text_table) {
        add("Text Table", o.text_properties->text_table->name);
    }
    if (o.sid_table) add("SID Table", o.sid_table->name);
    if (o.hierarchy_properties) {
        add("Hierarchy Class", o.hierarchy_properties->hierarchy_class);
    }
    if (o.master_data_routine) add("Master Data Routine", o.master_data_routine->program_name);
    if (o.runtime_properties) {
        add("Query Read Mode", o.runtime_properties->read_mode);
        add("Cache Mode", o.runtime_properties->cache_mode);
    }
    if (o.elimination) add("Elimination", o.elimination->elimination_mode);
    if (o.external_sap_hana_view) add("HANA View Package", o.external_sap_hana_view->package);
    if (o.bex_map) add("Geographical Type", o.bex_map->geographical_type);
    if (o.display_properties) add("Display Type", o.display_properties->display_type);
    add("Semantics", o.value.semantics);
    std::string xxl;
    for (const auto& a : o.xxl_attribute) xxl += (xxl.empty() ? "" : ", ") + a.name;
    add("XXL Attributes", xxl);
    std::string rules;
    for (const auto& r : o.anonymization_rule) {
        rules += (rules.empty() ? "" : ", ") + r.name + " (" + r.rule_type + ")";
    }
    add("Anonymization", rules);
    // LINES
}

}  // namespace erpl_adt::bw_iobj

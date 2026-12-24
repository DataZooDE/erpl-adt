#include <erpl_adt/adt/bw_hcpr.hpp>

#include "adt_utils.hpp"
#include "atom_parser.hpp"
#include "bw_element.hpp"
#include "bw_read.hpp"
#include "xml_utils.hpp"
#include <erpl_adt/adt/bw_media_types.hpp>
#include <erpl_adt/adt/bw_object_path.hpp>
#include <tinyxml2.h>

#include <cctype>
#include <initializer_list>
#include <string_view>

namespace erpl_adt {

namespace {

using Element = tinyxml2::XMLElement;
using Names = std::initializer_list<std::string_view>;
using atom_parser::FirstChildByLocalName;
using atom_parser::HasLocalName;
using xml_utils::Attr;

// "Union" -> union, "JoinNode" -> join.
std::string NodeType(const Element* node) {
    auto type = adt_utils::Lower(bw_element::XsiType(node));
    if (type.size() > 4 && type.compare(type.size() - 4, 4, "node") == 0) {
        type.erase(type.size() - 4);
    }
    return type;
}

// "U1.ADSO.1" -> ADSO
std::string TypeFromAlias(const std::string& alias) {
    const auto last = alias.rfind('.');
    if (last == std::string::npos || last == 0) return "";
    const auto first = alias.rfind('.', last - 1);
    if (first == std::string::npos) return "";
    return alias.substr(first + 1, last - first - 1);
}

BwHcprMapping ParseMapping(const Element* element) {
    BwHcprMapping mapping;
    mapping.target = Attr(element, "targetName");
    mapping.source = Attr(element, "sourceName");
    mapping.type = bw_element::XsiType(element);
    for (const char* name : {"value", "constantValue"}) {
        if (const auto* value = element->Attribute(name)) {
            mapping.constant = value;
        } else if (const auto* child = FirstChildByLocalName(element, name)) {
            mapping.constant = child->GetText() != nullptr ? child->GetText() : "";
        }
        if (mapping.constant.has_value()) break;
    }
    bw_element::KeepUnknownAttributes(
        element, Names{"targetName", "sourceName", "value", "constantValue", "null", "intValue"},
        mapping.extra);
    mapping.is_null = Attr(element, "null") == "true";
    mapping.int_value = Attr(element, "intValue");
    return mapping;
}

BwHcprRuntimeProperties ParseRuntimeProperties(const Element* element,
                                               std::map<std::string, std::string>& extra) {
    const auto text = [element](const char* name) { return Attr(element, name); };
    const auto flag = [&](const char* name) {
        return bw_element::OptBool(Attr(element, name), std::string("runtimeProperties@") + name,
                                   extra);
    };
    BwHcprRuntimeProperties p;
    p.cache_delay = text("cacheDelay");
    p.cache_mode = text("cacheMode");
    p.cache_usage_mode = text("cacheUsageMode");
    p.calculate_with_high_precision = flag("calculateWithHighPrecision");
    p.data_integrity = text("dataIntegrity");
    p.delta_cache_class_name = text("deltaCacheClassName");
    p.force_cache_usage = flag("forceCacheUsage");
    p.hana_optimizations = text("hanaOptimizations");
    p.info_provider_grouping = text("infoProviderGrouping");
    p.materialize_intermediate_query_result = flag("materializeIntermediateQueryResult");
    p.materialize_intermediate_query_result_enum_field =
        text("materializeIntermediateQueryResultEnumField");
    p.force_db_push_down = flag("forceDBPushDown");
    p.nls_usage = text("nlsUsage");
    p.no_parallel_processing = flag("noParallelProcessing");
    p.read_mode = text("readMode");
    p.update_cache_by_delta_process = flag("updateCacheByDeltaProcess");
    p.use_selection_of_structure_elements = flag("useSelectionOfStructureElements");
    p.profile = text("profile");
    p.most_recent_master_data = flag("mostRecentMasterData");
    return p;
}

BwHcprTemporalFieldObject ParseTemporalFieldObject(const Element* element) {
    BwHcprTemporalFieldObject o;
    o.name = Attr(element, "name");
    o.field = Attr(element, "field");
    o.input = Attr(element, "input");
    o.reference_object = Attr(element, "referenceObject");
    o.reference_alias = Attr(element, "referenceAlias");
    o.additional_field = Attr(element, "additionalField");
    return o;
}

BwHcprTemporalJoinProvider ParseTemporalJoinProvider(const Element* element) {
    BwHcprTemporalJoinProvider p;
    p.input = Attr(element, "input");
    p.base_name = Attr(element, "baseName");
    return p;
}

BwHcprTemporalOperand ParseTemporalOperand(const Element* element) {
    BwHcprTemporalOperand o;
    o.input = Attr(element, "input");
    o.temporal_argument = Attr(element, "temporalArgument");
    if (o.temporal_argument.empty()) {
        o.temporal_argument = atom_parser::ChildTextByLocalName(element, "temporalArgument");
    }
    o.compounded_temporal_argument = Attr(element, "compoundedTemporalArgument");
    o.key_date_derivation_type = Attr(element, "keyDateDerivationType");
    if (const auto* shift = FirstChildByLocalName(element, "shift")) {
        BwHcprShift s;
        s.day = atom_parser::ChildTextByLocalName(shift, "day");
        s.to_special = Attr(shift, "toSpecial");
        o.shift = std::move(s);
    }
    return o;
}

BwHcprInput ParseInput(const Element* element, const Element* root, const std::string& node,
                       std::vector<std::string>& warnings) {
    BwHcprInput input;
    input.name = Attr(element, "name");
    input.alias = Attr(element, "alias");
    bw_element::KeepUnknownAttributes(
        element, Names{"name", "alias", "selectAll", "lastModified", "hiddenTemporalFields"},
        input.extra);
    input.select_all = bw_element::OptBool(Attr(element, "selectAll"), "selectAll", input.extra);
    input.last_modified = Attr(element, "lastModified");
    input.hidden_temporal_fields = bw_element::OptBool(Attr(element, "hiddenTemporalFields"),
                                                       "hiddenTemporalFields", input.extra);

    // <entity>ZSDR01.composite#//</entity> for a part provider; another node of
    // this document is <viewNode>#///J1</viewNode> (RSO_COMPOSITE_VIEW_ST113).
    auto entity = atom_parser::ChildTextByLocalName(element, "viewNode");
    if (entity.empty()) entity = atom_parser::ChildTextByLocalName(element, "entity");
    if (!entity.empty() && entity[0] == '#') {
        input.provider = bw_element::NameFromReference(entity);
        input.provider_type = "NODE";
    } else {
        const auto end = entity.find(".composite");
        input.provider = entity.substr(0, end != std::string::npos ? end : entity.find('#'));
        for (auto& c : input.provider) {
            if (c == '$') c = '/';
        }
        input.provider_type = TypeFromAlias(input.alias);
    }
    if (input.provider.empty()) input.provider = input.name;

    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (HasLocalName(child, "partProviderRuntimeProperties")) {
            input.runtime_properties = ParseRuntimeProperties(child, input.extra);
        } else if (HasLocalName(child, "temporalElement")) {
            input.temporal_elements.push_back(bw_element::ParseBwElement(child, root));
        } else if (HasLocalName(child, "technicalElement")) {
            input.technical_elements.push_back(bw_element::ParseBwElement(child, root));
        } else if (!HasLocalName(child, "mapping") && !HasLocalName(child, "entity") &&
                   !HasLocalName(child, "viewNode")) {
            bw_element::Flatten(child, std::string(atom_parser::LocalName(child->Name())),
                                input.extra);
        }
        if (!HasLocalName(child, "mapping")) continue;
        auto mapping = ParseMapping(child);
        if (mapping.target.empty() ||
            (mapping.source.empty() && !mapping.constant && !mapping.is_null)) {
            warnings.push_back("node " + node + ", input " + input.name + ": mapping " +
                               mapping.type + " to '" + mapping.target + "' not understood");
        }
        input.mappings.push_back(std::move(mapping));
    }
    return input;
}

BwHcprJoin ParseJoin(const Element* element) {
    BwHcprJoin join;
    bw_element::KeepUnknownAttributes(element, Names{}, join.properties);
    join.join_type = Attr(element, "joinType");
    join.cardinality = Attr(element, "cardinality");
    join.left_input = Attr(element, "leftInput");
    join.right_input = Attr(element, "rightInput");
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        const std::string text = child->GetText() != nullptr ? child->GetText() : "";
        if (HasLocalName(child, "leftElementName")) {
            join.left_fields.push_back(bw_element::NameFromReference(text));
        } else if (HasLocalName(child, "rightElementName")) {
            join.right_fields.push_back(bw_element::NameFromReference(text));
        } else {
            join.properties[std::string(atom_parser::LocalName(child->Name()))] = text;
        }
    }
    return join;
}

std::vector<std::string> Texts(const Element* element, std::string_view tag) {
    std::vector<std::string> texts;
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (HasLocalName(child, tag) && child->GetText() != nullptr) {
            texts.push_back(bw_element::NameFromReference(child->GetText()));
        }
    }
    return texts;
}

BwHcprDimension ParseDimension(const Element* element) {
    BwHcprDimension dimension;
    dimension.name = Attr(element, "name");
    dimension.descriptions = bw_element::LocalizedText(element, "descriptions");
    dimension.end_user_texts = bw_element::LocalizedText(element, "endUserTexts");
    dimension.child = Texts(element, "child");
    return dimension;
}

BwHcprRequiredEntity ParseRequiredEntity(const Element* element,
                                         std::map<std::string, std::string>& extra) {
    const auto text = [element](const char* name) { return Attr(element, name); };
    const auto flag = [&](const char* name) {
        return bw_element::OptBool(Attr(element, name), std::string("requiredEntity@") + name,
                                   extra);
    };
    BwHcprRequiredEntity r;
    r.schema_version = text("schemaVersion");
    r.name = text("name");
    r.physical_schema_name = text("physicalSchemaName");
    r.read_only = flag("readOnly");
    r.with_hana_model = flag("withHanaModel");
    r.with_column_view = flag("withColumnView");
    r.planning_enabled = flag("planningEnabled");
    r.field_name_prefix = text("fieldNamePrefix");
    r.virtual_navigation_attributes = text("virtualNavigationAttributes");
    r.setable_runtime_properties = text("setableRuntimeProperties");
    r.end_user_texts = bw_element::LocalizedText(element, "endUserTexts");
    r.key_element = Texts(element, "keyElement");
    r.tlogo_properties = bw_element::ParseTlogo(element);
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (HasLocalName(child, "element")) {
            r.elements.push_back(bw_element::ParseBwElement(child, element));
        } else if (HasLocalName(child, "dimension")) {
            r.dimensions.push_back(ParseDimension(child));
        }
    }
    return r;
}

// The root attributes as members.
void ReadRootAttributes(const Element* root, BwHcprDetail& d) {
    const auto text = [root](const char* name) { return Attr(root, name); };
    const auto flag = [&](const char* name) {
        return bw_element::OptBool(Attr(root, name), name, d.extra);
    };
    d.schema_version = text("schemaVersion");
    d.name_qualifier = text("nameQualifier");
    d.object_type = text("objectType");
    d.data_category = text("dataCategory");
    d.deployment_schema_name = text("deploymentSchemaName");
    d.physical_schema_name = text("physicalSchemaName");
    d.field_name_prefix = text("fieldNamePrefix");
    d.read_only = flag("readOnly");
    d.with_hana_model = flag("withHanaModel");
    d.client_dependent = flag("clientDependent");
    d.stackable = flag("stackable");
    d.temporal_join = flag("temporalJoin");
    d.left_outer_on_condition = flag("leftOuterOnCondition");
    d.additional_grouping_before_join = flag("additionalGroupingBeforeJoin");
    d.visible_audit_characteristics = flag("visibleAuditCharacteristics");
    d.mpro_compatibility_mode = flag("mproCompatibilityMode");
    d.descriptions = bw_element::LocalizedText(root, "descriptions");
    d.end_user_texts = bw_element::LocalizedText(root, "endUserTexts");
    d.tlogo_properties = bw_element::ParseTlogo(root);
}

BwHcprNode ParseNode(const Element* element, const Element* root,
                     std::vector<std::string>& warnings) {
    BwHcprNode node;
    node.name = Attr(element, "name");
    node.type = NodeType(element);
    bw_element::KeepUnknownAttributes(element, Names{"name"}, node.properties);
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (HasLocalName(child, "element")) {
            node.elements.push_back(bw_element::ParseBwElement(child, root));
        } else if (HasLocalName(child, "input")) {
            node.inputs.push_back(ParseInput(child, root, node.name, warnings));
        } else if (HasLocalName(child, "join")) {
            node.joins.push_back(ParseJoin(child));
        } else if (!HasLocalName(child, "endUserTexts") &&
                   !HasLocalName(child, "description")) {
            warnings.push_back("node " + node.name + ": <" + child->Name() +
                               "> not understood");
        }
    }
    if (node.type == "join" && node.joins.empty()) {
        warnings.push_back("node " + node.name + ": no join condition recognised");
    }
    return node;
}

}  // namespace

Result<BwHcprDetail, Error> ParseBwCompositeProvider(const std::string& xml,
                                                     const std::string& name,
                                                     const std::string& version) {
    tinyxml2::XMLDocument doc;
    if (auto parse_error = adt_utils::ParseXmlOrError(
            doc, xml, "BwReadCompositeProviderDetail", "", "Failed to parse HCPR XML")) {
        return Result<BwHcprDetail, Error>::Err(std::move(*parse_error));
    }
    const auto* root = doc.RootElement();
    if (root == nullptr || !HasLocalName(root, "compositeView")) {
        return Result<BwHcprDetail, Error>::Err(Error{
            "BwReadCompositeProviderDetail", "", std::nullopt,
            "SAP's answer for " + name + " is not a <compositeView> document", std::nullopt,
            ErrorCategory::Internal});
    }

    BwHcprDetail d;
    d.name = name;
    d.description = bw_element::Label(root, "endUserTexts");
    d.package_name = bw_element::PackageName(root);
    const auto* properties = FirstChildByLocalName(root, "tlogoProperties");
    d.info_area = atom_parser::ChildTextByLocalName(properties, "infoArea");
    if (d.description.empty()) {
        d.description = atom_parser::AttrByLocalName(properties, "description");
    }
    for (const auto* attr = root->FirstAttribute(); attr != nullptr; attr = attr->Next()) {
        const std::string_view key = attr->Name();
        if (key.find(':') != std::string_view::npos || key == "xmlns" || key == "name") continue;
        d.settings.emplace_back(std::string(key), attr->Value());
    }
    d.default_node = bw_element::NameFromReference(Attr(root, "defaultNode"));
    ReadRootAttributes(root, d);

    for (auto* child = root->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (HasLocalName(child, "viewNode")) {
            d.nodes.push_back(ParseNode(child, root, d.warnings));
        } else if (HasLocalName(child, "temporalFieldObject")) {
            d.temporal_field_objects.push_back(ParseTemporalFieldObject(child));
        } else if (HasLocalName(child, "temporalJoinProvider")) {
            d.temporal_join_providers.push_back(ParseTemporalJoinProvider(child));
        } else if (HasLocalName(child, "temporalOperand")) {
            d.temporal_operands.push_back(ParseTemporalOperand(child));
        } else if (HasLocalName(child, "dimension")) {
            d.dimensions.push_back(ParseDimension(child));
        } else if (HasLocalName(child, "runtimeProperties")) {
            d.runtime_properties = ParseRuntimeProperties(child, d.extra);
        } else if (HasLocalName(child, "globalTemporalElement")) {
            d.global_temporal_elements.push_back(bw_element::ParseBwElement(child, root));
        } else if (HasLocalName(child, "requiredEntity")) {
            d.required_entity = ParseRequiredEntity(child, d.extra);
        } else if (!HasLocalName(child, "endUserTexts") &&
                   !HasLocalName(child, "descriptions") &&
                   !HasLocalName(child, "tlogoProperties")) {
            bw_element::Flatten(child, std::string(atom_parser::LocalName(child->Name())),
                                d.extra);
        }
    }
    d.header = bw_element::ReadHeader(root);
    bw_element::FindUnknownParts(root, bw_element::BwDocument::CompositeProvider, d.unknown_parts,
                                 d.extra);

    const BwHcprNode* top = nullptr;
    for (const auto& node : d.nodes) {
        if (node.name == d.default_node) top = &node;
    }
    if (top == nullptr && !d.nodes.empty()) {
        top = &d.nodes.back();
        if (!d.default_node.empty()) {
            d.warnings.push_back("HCPR " + name + ": default node " + d.default_node +
                                 " not found; fields are those of " + top->name);
        }
    }
    if (top != nullptr) {
        d.fields_node = top->name;
        d.fields = top->elements;
    }

    if (bw_element::IsActiveVersion(version) && d.nodes.empty()) {
        d.warnings.push_back("HCPR " + name + ": no view node recognised in SAP's answer");
    }
    return Result<BwHcprDetail, Error>::Ok(std::move(d));
}

Result<BwHcprDetail, Error> BwReadCompositeProviderDetail(IAdtSession& session,
                                                          const std::string& name,
                                                          const std::string& version,
                                                          const std::string& content_type) {
    std::string media_type;
    auto xml = bw_read::GetXml(
        session, BwObjectPath("HCPR", name, version),
        bw_read::Accepts(session, "HCPR", content_type, {BwDefaultMediaType("HCPR")}),
        "BwReadCompositeProviderDetail", "BW object", "HCPR " + name, &media_type);
    if (xml.IsErr()) {
        return Result<BwHcprDetail, Error>::Err(std::move(xml).Error());
    }
    auto detail = ParseBwCompositeProvider(xml.Value(), name, version);
    if (detail.IsErr()) return detail;
    auto value = std::move(detail).Value();
    value.media_type = media_type;
    value.raw_xml = xml.Value();
    return Result<BwHcprDetail, Error>::Ok(std::move(value));
}

}  // namespace erpl_adt

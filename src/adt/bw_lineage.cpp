#include <erpl_adt/adt/bw_lineage.hpp>
#include <erpl_adt/adt/bw_flow_tables.hpp>

#include "bw_tables.hpp"
#include "adt_utils.hpp"
#include "atom_parser.hpp"
#include "bw_adso_options.hpp"
#include "bw_element.hpp"
#include "bw_tree.hpp"
#include "bw_read.hpp"
#include "xml_utils.hpp"
#include <erpl_adt/adt/bw_media_types.hpp>
#include <erpl_adt/adt/bw_object_path.hpp>
#include <tinyxml2.h>

#include <algorithm>
#include <cctype>
#include <initializer_list>
#include <string>
#include <string_view>

namespace erpl_adt {

namespace {

using bw_element::DataAttributes;

std::string ToLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return s;
}

// Fetch object XML via GET.
Result<std::string, Error> FetchObjectXml(
    IAdtSession& session,
    const std::string& type,
    const std::string& name,
    const std::string& version,
    const char* operation,
    const std::string& content_type_override = "",
    std::string* served = nullptr) {
    return bw_read::GetXml(
        session, BwObjectPath(type, name, version),
        bw_read::Accepts(session, type, content_type_override, {BwDefaultMediaType(type)}),
        operation, "BW object", type + " " + name, served);
}

// Of the 404 of the BW Modeling resource and the error of the BW tables: which one
// says why there is no definition. Not found in either: the first. And if SAP said
// that the object does not exist, tables it does not let be read change nothing.
bool TablesAnswer(const Error& resource, const Error& tables) {
    if (tables.http_status == 404) return false;
    return !(resource.not_found == NotFoundKind::ObjectMissing && bw_tables::IsRefused(tables));
}

bool IsTruthy(const std::string& value) {
    if (value.empty()) return false;
    std::string lower = ToLower(value);
    return lower == "x" || lower == "true" || lower == "1";
}

std::string AttrAny(const tinyxml2::XMLElement* element,
                    const char* a,
                    const char* b,
                    const char* c = nullptr,
                    const char* d = nullptr) {
    auto value = xml_utils::Attr(element, a);
    if (!value.empty()) return value;
    value = xml_utils::Attr(element, b);
    if (!value.empty()) return value;
    if (c != nullptr) {
        value = xml_utils::Attr(element, c);
        if (!value.empty()) return value;
    }
    if (d != nullptr) {
        value = xml_utils::Attr(element, d);
        if (!value.empty()) return value;
    }
    return "";
}

// An answer that is not the requested document (a login page, another object
// type) must not read as an object without fields.
std::optional<Error> CheckRoot(const tinyxml2::XMLElement* root, const char* expected,
                               const char* operation, const std::string& name) {
    if (atom_parser::HasLocalName(root, expected)) return std::nullopt;
    return Error{operation, "", std::nullopt,
                 "SAP's answer for " + name + " is not a <" + expected +
                     "> document but <" + root->Name() + ">",
                 std::nullopt, ErrorCategory::Internal};
}

std::string ExtractFieldRef(const tinyxml2::XMLElement* element) {
    auto field = AttrAny(element, "field", "name", "sourceField", "targetField");
    if (field.empty() && element->GetText() != nullptr) field = element->GetText();
    return bw_element::NameFromReference(std::move(field));
}

// The attribute, else the text of the child of that name.
std::string AttrOrChild(const tinyxml2::XMLElement* element, const char* name) {
    auto value = xml_utils::Attr(element, name);
    return value.empty() ? atom_parser::ChildTextByLocalName(element, name) : value;
}

BwTransformationStep ParseStep(const tinyxml2::XMLElement* element) {
    BwTransformationStep step;
    // The step class is the EMF type: xsi:type="trfn:StepDirect".
    step.type = bw_element::XsiType(element);
    if (step.type.empty()) step.type = xml_utils::Attr(element, "type");
    step.kind = ToLower(step.type);
    if (step.kind.rfind("step", 0) == 0) step.kind.erase(0, 4);
    for (auto* attr = element->FirstAttribute(); attr != nullptr; attr = attr->Next()) {
        step.attributes[attr->Name()] = attr->Value();
    }
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (child->GetText() != nullptr) {
            step.attributes.emplace(std::string(atom_parser::LocalName(child->Name())),
                                    child->GetText());
        }
    }
    step.id = xml_utils::Attr(element, "id");
    step.rank = xml_utils::Attr(element, "rank");
    step.step_type = xml_utils::Attr(element, "type");
    step.time_dependency_value = AttrOrChild(element, "timeDependencyValue");
    if (const auto value = AttrOrChild(element, "hanaRuntime"); !value.empty()) {
        std::map<std::string, std::string> invalid;
        step.hana_runtime = bw_element::OptBool(value, "hanaRuntime", invalid);
    }
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        const bool input = atom_parser::HasLocalName(child, "input");
        if (!input && !atom_parser::HasLocalName(child, "output")) continue;
        auto& parameters = input ? step.inputs : step.outputs;
        parameters.push_back({xml_utils::Attr(child, "id"),
                              atom_parser::ChildTextByLocalName(child, input ? "output"
                                                                             : "input")});
        auto& elements = input ? step.input_elements : step.output_elements;
        for (auto* el = child->FirstChildElement(); el != nullptr; el = el->NextSiblingElement()) {
            if (atom_parser::HasLocalName(el, "element")) {
                elements.push_back(bw_element::ParseBwElement(el, child));
            }
        }
    }
    step.formula = AttrOrChild(element, "formula");
    step.constant = AttrOrChild(element, "constant");
    if (step.kind == "read") {
        step.lookup_object = AttrOrChild(element, "objectName");
        step.lookup_type = AttrOrChild(element, "objectType");
    }
    step.error_handling = AttrOrChild(element, "errorHandling");
    step.time_dependency = AttrOrChild(element, "timeDependencyType");
    step.routine_class = AttrOrChild(element, "classNameM");
    step.routine_method = AttrOrChild(element, "methodNameM");
    step.conversion_tlogo = AttrOrChild(element, "conversionTlogo");
    step.conversion_type = AttrOrChild(element, "conversionType");
    return step;
}

// startRoutine and friends name a routine, only flag that there is one, or hold
// the code itself.
void AddRootRoutine(BwTransformationDetail& d, const char* kind, const std::string& value,
                    const char* default_method) {
    if (value.empty() || value == "false") return;
    BwTrfnRoutine routine;
    routine.kind = kind;
    routine.class_name = !d.class_name_m.empty() ? d.class_name_m : d.class_name_a;
    const bool code = value.find_first_of(" \t\r\n.") != std::string::npos;
    routine.method = code || value == "true" || value == "X" ? default_method : value;
    if (code) {
        routine.source = value;
        routine.extracted = true;
        routine.language = BwRoutineLanguage(value);
    }
    d.routines.push_back(std::move(routine));
}

void CollectRoutines(BwTransformationDetail& d) {
    AddRootRoutine(d, "start", d.start_routine, "START_ROUTINE");
    AddRootRoutine(d, "end", d.end_routine, "END_ROUTINE");
    AddRootRoutine(d, "expert", d.expert_routine, "EXPERT_ROUTINE");
    for (const auto& rule : d.rules) {
        std::vector<const BwTransformationStep*> steps{&rule.step};
        for (const auto& step : rule.further_steps) steps.push_back(&step);
        for (const auto* step : steps) {
            if (step->kind != "routine") continue;
            BwTrfnRoutine routine;
            routine.kind = "field";
            routine.class_name = !step->routine_class.empty() ? step->routine_class
                                 : !d.class_name_m.empty()    ? d.class_name_m
                                                              : d.class_name_a;
            routine.method = step->routine_method;
            routine.field = rule.target_field;
            routine.rule_id = rule.id;
            if (routine.method.empty() && !routine.field.empty()) {
                routine.method = "COMPUTE_" + routine.field;
            }
            d.routines.push_back(std::move(routine));
        }
    }
}

// <source|target name=".." type=".."><segment><element name=".." .../>
std::vector<BwTransformationField> ParseStructureFields(
    const tinyxml2::XMLElement* structure) {
    std::vector<BwTransformationField> fields;
    if (structure == nullptr) return fields;
    for (auto* segment = structure->FirstChildElement(); segment != nullptr;
         segment = segment->NextSiblingElement()) {
        if (!atom_parser::HasLocalName(segment, "segment")) continue;
        for (auto* el = segment->FirstChildElement(); el != nullptr;
             el = el->NextSiblingElement()) {
            if (!atom_parser::HasLocalName(el, "element")) continue;
            BwTransformationField field;
            field.name = xml_utils::Attr(el, "name");
            field.type = xml_utils::Attr(el, "intType");
            field.aggregation = xml_utils::Attr(el, "aggregationType");
            field.key = IsTruthy(xml_utils::Attr(el, "key"));
            field.posit = xml_utils::AttrIntOr(el, "posit", 0);
            field.default_aggregation = xml_utils::Attr(el, "defaultAggregationType");
            field.element = bw_element::ParseBwElement(el, segment);
            field.element.is_key = field.key;
            field.extra = field.element.extra;
            // Kept without a name too: a list that may be incomplete must not look complete.
            fields.push_back(std::move(field));
        }
    }
    return fields;
}

std::optional<BwTransformationStructure> ParseStructure(const tinyxml2::XMLElement* element) {
    if (element == nullptr) return std::nullopt;
    BwTransformationStructure structure;
    structure.name = xml_utils::Attr(element, "name");
    structure.type = xml_utils::Attr(element, "type");
    structure.description = xml_utils::Attr(element, "description");
    structure.id = xml_utils::Attr(element, "id");
    structure.object_status = xml_utils::Attr(element, "objectStatus");
    structure.sub_type = xml_utils::Attr(element, "subType");
    for (auto* segment = element->FirstChildElement(); segment != nullptr;
         segment = segment->NextSiblingElement()) {
        if (!atom_parser::HasLocalName(segment, "segment")) continue;
        BwTransformationSegment parsed;
        parsed.id = xml_utils::Attr(segment, "id");
        parsed.name = xml_utils::Attr(segment, "name");
        for (auto* child = segment->FirstChildElement(); child != nullptr;
             child = child->NextSiblingElement()) {
            if (!atom_parser::HasLocalName(child, "dimension")) continue;
            BwTransformationDimension dimension;
            dimension.name = xml_utils::Attr(child, "name");
            for (auto* field = child->FirstChildElement(); field != nullptr;
                 field = field->NextSiblingElement()) {
                if (atom_parser::HasLocalName(field, "child") && field->GetText() != nullptr) {
                    dimension.child.push_back(bw_element::NameFromReference(field->GetText()));
                }
            }
            parsed.dimensions.push_back(std::move(dimension));
        }
        structure.segments.push_back(std::move(parsed));
    }
    return structure;
}

void ReadRootFlags(const tinyxml2::XMLElement* root, BwTransformationDetail& d) {
    const auto flag = [&](const char* name) {
        return bw_element::OptBool(xml_utils::Attr(root, name), name, d.extra);
    };
    d.abap_endroutine_disabled = flag("ABAPEndroutineDisabled");
    d.allow_currency_and_unit_conversion = flag("allowCurrencyAndUnitConversion");
    d.check_units_for_consistency = flag("checkUnitsForConsistency");
    d.enable_currency_and_unit_conversion = flag("enableCurrencyAndUnitConversion");
    d.enable_error_handling_in_routines = flag("enableErrorHandlingInRoutines");
    d.enable_inverse_routines = flag("enableInverseRoutines");
    d.initialize_null_values = flag("initializeNullValues");
    d.unsupported_transformation = flag("unsupportedTransformation");
    d.hap_program = xml_utils::Attr(root, "hapProgram");
    d.sap_hana_execution_possible = xml_utils::Attr(root, "sapHANAExecutionPossible");
}

BwTransformationRuleEnd ParseRuleEnd(const tinyxml2::XMLElement* element, const char* reference,
                                     std::map<std::string, std::string>& extra) {
    BwTransformationRuleEnd end;
    end.id = xml_utils::Attr(element, "id");
    end.reference = atom_parser::ChildTextByLocalName(element, reference);
    end.element_ref = atom_parser::ChildTextByLocalName(element, "elementRef");
    end.execute_transfer_routine = bw_element::OptBool(
        xml_utils::Attr(element, "executeTransferRoutine"), "executeTransferRoutine", extra);
    end.perform_conversion_exit = xml_utils::Attr(element, "performConversionExit");
    return end;
}

BwTransformationRule ParseTrfnRule(const tinyxml2::XMLElement* rule_el,
                                   const tinyxml2::XMLElement* group_el) {
    BwTransformationRule rule;
    rule.id = xml_utils::Attr(rule_el, "id");
    rule.group_id = xml_utils::Attr(group_el, "id");
    rule.group_description = xml_utils::Attr(group_el, "description");
    rule.group_type = xml_utils::Attr(group_el, "type");

    for (auto* child = rule_el->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (atom_parser::HasLocalName(child, "source")) {
            auto field = ExtractFieldRef(child);
            if (!field.empty()) rule.source_fields.push_back(std::move(field));
            rule.sources.push_back(ParseRuleEnd(child, "input", rule.extra));
        } else if (atom_parser::HasLocalName(child, "target")) {
            auto field = ExtractFieldRef(child);
            if (!field.empty()) rule.target_fields.push_back(std::move(field));
            rule.targets.push_back(ParseRuleEnd(child, "output", rule.extra));
        } else if (atom_parser::HasLocalName(child, "step")) {
            auto step = ParseStep(child);
            if (rule.step.type.empty()) {
                rule.rule_type = step.type;
                rule.formula = step.formula;
                rule.constant = step.constant;
                rule.step_attributes = step.attributes;
                rule.step = std::move(step);
            } else {
                rule.further_steps.push_back(std::move(step));
            }
        }
    }
    rule.description = xml_utils::Attr(rule_el, "description");
    rule.conversion_type = xml_utils::Attr(rule_el, "conversiontype");
    rule.routine_type = xml_utils::Attr(rule_el, "routinetype");
    rule.read_only = bw_element::OptBool(xml_utils::Attr(rule_el, "readOnly"), "readOnly",
                                         rule.extra);
    rule.ref_rule = atom_parser::ChildTextByLocalName(rule_el, "refRule");
    for (auto& [key, value] : DataAttributes(
             rule_el, {"id", "description", "conversiontype", "routinetype", "readOnly"})) {
        rule.extra.emplace(key, value);
    }

    if (!rule.source_fields.empty()) rule.source_field = rule.source_fields.front();
    if (!rule.target_fields.empty()) rule.target_field = rule.target_fields.front();
    return rule;
}

// <source><dataSource name=".." .../></source>: the element names the type.
// An unknown one keeps its element name, which is at least visible.
void ReadDtpEndpoint(const tinyxml2::XMLElement* root, const char* tag,
                     std::string& name, std::string& type, std::string* source_system) {
    const auto* endpoint = atom_parser::FirstChildByLocalName(root, tag);
    const auto* object = endpoint != nullptr ? endpoint->FirstChildElement() : nullptr;
    if (object == nullptr) {
        // The client model names the object on <source> and <target> itself.
        name = xml_utils::Attr(endpoint, "name");
        type = AttrAny(endpoint, "tlogo", "type");
        return;
    }
    static const std::map<std::string, std::string> kTypes = {
        {"dataSource", "RSDS"},           {"compositeProvider", "HCPR"},
        {"dataStoreObject", "ADSO"},      {"hanaAnalysisProcess", "HAAP"},
        {"infoObjectMasterData", "IOBJ"}, {"infoObjectHierarchies", "IOBJ"},
        {"openHubDestination", "DEST"}};
    const std::string element_name(atom_parser::LocalName(object->Name()));
    const auto it = kTypes.find(element_name);
    name = xml_utils::Attr(object, "name");
    type = it != kTypes.end() ? it->second : element_name;
    if (source_system != nullptr) {
        *source_system = AttrAny(object, "sourceSystem", "sourceSystemName");
    }
}

std::map<std::string, std::string> ParseElementAttributes(
    const tinyxml2::XMLElement* element) {
    std::map<std::string, std::string> attributes;
    if (!element) return attributes;
    for (auto* attr = element->FirstAttribute(); attr != nullptr; attr = attr->Next()) {
        if (attr->Name() == nullptr || attr->Value() == nullptr) continue;
        attributes[attr->Name()] = attr->Value();
    }
    return attributes;
}

// The kind of DataStore object, from its root flags. Only the unambiguous
// combinations get a name: direct update; cube delta only (data mart); no
// activation (staging); activation with change log (standard).
std::string ModelType(const std::map<std::string, std::string>& settings) {
    const auto flag = [&settings](const char* name) {
        const auto it = settings.find(name);
        return it != settings.end() ? it->second : std::string();
    };
    if (flag("directUpdate") == "true") return "direct_update";
    if (flag("cubeDeltaOnly") == "true") return "data_mart";
    if (flag("activateData") == "false") return "staging";
    if (flag("activateData") == "true" && flag("writeChangelog") == "true") return "standard";
    return "";
}

} // anonymous namespace

// ---------------------------------------------------------------------------
// BwReadTransformation
// ---------------------------------------------------------------------------
Result<BwTransformationDetail, Error> ParseBwTransformation(const std::string& xml,
                                                            const std::string& name,
                                                            const std::string& version) {
    tinyxml2::XMLDocument doc;
    if (auto parse_error = adt_utils::ParseXmlOrError(
            doc, xml, "BwReadTransformation", "",
            "Failed to parse TRFN XML")) {
        return Result<BwTransformationDetail, Error>::Err(
            std::move(*parse_error));
    }

    auto* root = doc.RootElement();
    if (!root) {
        return Result<BwTransformationDetail, Error>::Err(Error{
            "BwReadTransformation", "", std::nullopt,
            "Empty TRFN response", std::nullopt, ErrorCategory::NotFound});
    }

    if (auto error = CheckRoot(root, "transformation", "BwReadTransformation", name)) {
        return Result<BwTransformationDetail, Error>::Err(std::move(*error));
    }

    // Shape: docs/bw-protocol-spec.md 21.4 (from the Eclipse client's model).
    // Not measured: NetWeaver based BW (SAP_BW 7.5x) has no TRFN resource.
    BwTransformationDetail detail;
    detail.name = name;
    for (const auto* attr = root->FirstAttribute(); attr != nullptr; attr = attr->Next()) {
        const std::string_view key = attr->Name();
        if (key.find(':') != std::string_view::npos || key == "xmlns" || key == "name") continue;
        detail.settings.emplace_back(std::string(key), attr->Value());
    }
    detail.abap_program = xml_utils::Attr(root, "abapProgram");
    detail.class_name_a = xml_utils::Attr(root, "classNameA");
    detail.class_name_m = xml_utils::Attr(root, "classNameM");
    detail.description = xml_utils::Attr(root, "description");
    detail.start_routine = xml_utils::Attr(root, "startRoutine");
    detail.end_routine = xml_utils::Attr(root, "endRoutine");
    detail.expert_routine = xml_utils::Attr(root, "expertRoutine");
    detail.hana_runtime = IsTruthy(xml_utils::Attr(root, "HANARuntime"));
    ReadRootFlags(root, detail);
    detail.tlogo_properties = bw_element::ParseTlogo(root);

    const auto* source_el = atom_parser::FirstChildByLocalName(root, "source");
    detail.source_name = xml_utils::Attr(source_el, "name");
    detail.source_type = xml_utils::Attr(source_el, "type");
    detail.source_fields = ParseStructureFields(source_el);
    detail.source = ParseStructure(source_el);
    const auto* target_el = atom_parser::FirstChildByLocalName(root, "target");
    detail.target_name = xml_utils::Attr(target_el, "name");
    detail.target_type = xml_utils::Attr(target_el, "type");
    detail.target_fields = ParseStructureFields(target_el);
    detail.target = ParseStructure(target_el);

    for (auto* group = root->FirstChildElement(); group != nullptr;
         group = group->NextSiblingElement()) {
        if (!atom_parser::HasLocalName(group, "group")) continue;
        detail.groups.push_back({xml_utils::Attr(group, "id"),
                                 xml_utils::Attr(group, "description"),
                                 xml_utils::Attr(group, "type"),
                                 xml_utils::Attr(group, "sourceSegment"),
                                 xml_utils::Attr(group, "targetSegment")});
        for (auto* rule = group->FirstChildElement(); rule != nullptr;
             rule = rule->NextSiblingElement()) {
            if (!atom_parser::HasLocalName(rule, "rule")) continue;
            detail.rules.push_back(ParseTrfnRule(rule, group));
        }
    }

    if (bw_element::IsActiveVersion(version)) {
        if (detail.source_name.empty() || detail.target_name.empty()) {
            detail.warnings.push_back("TRFN " + name +
                ": no source or target recognised in SAP's answer");
        }
        if (detail.source_fields.empty() || detail.target_fields.empty() ||
            detail.rules.empty()) {
            detail.warnings.push_back("TRFN " + name +
                ": no fields or rules recognised in SAP's answer, although an active "
                "transformation has some; the field mapping is incomplete");
        }
    }

    CollectRoutines(detail);
    detail.header = bw_element::ReadHeader(root);
    bw_element::FindUnknownParts(root, bw_element::BwDocument::Transformation, detail.unknown_parts,
                                 detail.extra);
    return Result<BwTransformationDetail, Error>::Ok(std::move(detail));
}

Result<BwTransformationDetail, Error> BwReadTransformation(
    IAdtSession& session,
    const std::string& name,
    const std::string& version,
    const std::string& content_type) {
    std::string media_type;
    auto xml = FetchObjectXml(session, "TRFN", name, version,
                              "BwReadTransformation", content_type, &media_type);
    if (xml.IsErr()) {
        // NetWeaver based BW has no TRFN resource: the definition is in its tables.
        if (xml.Error().http_status == 404) {
            auto from_tables = BwReadTransformationFromTables(session, name, version);
            if (from_tables.IsOk() || TablesAnswer(xml.Error(), from_tables.Error())) {
                return from_tables;
            }
        }
        return Result<BwTransformationDetail, Error>::Err(std::move(xml).Error());
    }
    auto detail = ParseBwTransformation(xml.Value(), name, version);
    if (detail.IsErr()) return detail;
    auto value = std::move(detail).Value();
    value.media_type = media_type;
    value.raw_xml = xml.Value();
    return Result<BwTransformationDetail, Error>::Ok(std::move(value));
}

// ---------------------------------------------------------------------------
// BwReadAdsoDetail
// ---------------------------------------------------------------------------
Result<BwAdsoDetail, Error> BwReadAdsoDetail(
    IAdtSession& session,
    const std::string& name,
    const std::string& version,
    const std::string& content_type) {
    std::string media_type;
    auto xml_result = FetchObjectXml(session, "ADSO", name, version,
                                      "BwReadAdsoDetail", content_type, &media_type);
    if (xml_result.IsErr()) {
        return Result<BwAdsoDetail, Error>::Err(std::move(xml_result).Error());
    }

    const auto& xml = xml_result.Value();
    tinyxml2::XMLDocument doc;
    if (auto parse_error = adt_utils::ParseXmlOrError(
            doc, xml, "BwReadAdsoDetail", "",
            "Failed to parse ADSO XML")) {
        return Result<BwAdsoDetail, Error>::Err(std::move(*parse_error));
    }

    auto* root = doc.RootElement();
    if (!root) {
        return Result<BwAdsoDetail, Error>::Err(Error{
            "BwReadAdsoDetail", "", std::nullopt,
            "Empty ADSO response", std::nullopt, ErrorCategory::NotFound});
    }

    if (auto error = CheckRoot(root, "dataStore", "BwReadAdsoDetail", name)) {
        return Result<BwAdsoDetail, Error>::Err(std::move(*error));
    }

    BwAdsoDetail detail;
    detail.media_type = media_type;
    detail.name = name;
    detail.description = bw_element::Label(root, "endUserTexts");
    detail.package_name = bw_element::PackageName(root);
    detail.header = bw_element::ReadHeader(root);
    detail.raw_xml = xml;

    detail.settings = ParseElementAttributes(root);
    bw_element::EraseXmlAttributes(detail.settings);
    detail.settings.erase("name");
    detail.model_type = ModelType(detail.settings);

    for (auto* el = root->FirstChildElement(); el != nullptr;
         el = el->NextSiblingElement()) {
        if (!atom_parser::HasLocalName(el, "element")) continue;
        BwAdsoField field;
        field.name = xml_utils::Attr(el, "name");
        if (field.name.empty()) continue;
        field.info_object = xml_utils::Attr(el, "infoObjectName");
        field.description = bw_element::Description(el);
        bw_element::ReadInlineType(el, field);
        field.element = bw_element::ParseBwElement(el, root);
        field.key = field.element.is_key;
        detail.fields.push_back(std::move(field));
    }

    bw_adso::ReadOptions(root, detail);

    bw_element::FindUnknownParts(root, bw_element::BwDocument::Adso, detail.unknown_parts,
                                 detail.extra);

    if (detail.fields.empty() && bw_element::IsActiveVersion(version)) {
        detail.warnings.push_back("ADSO " + name +
            ": no fields recognised in SAP's answer, although an active DataStore "
            "object has some");
    }

    return Result<BwAdsoDetail, Error>::Ok(std::move(detail));
}

// ---------------------------------------------------------------------------
// BwReadInfoProviderDetail
// ---------------------------------------------------------------------------
Result<BwInfoProviderDetail, Error> BwReadInfoProviderDetail(
    IAdtSession& session,
    const std::string& name,
    const std::string& version) {
    std::string media_type;
    auto xml_result = FetchObjectXml(session, "INFOPROV", name, version,
                                     "BwReadInfoProviderDetail", "", &media_type);
    if (xml_result.IsErr()) {
        return Result<BwInfoProviderDetail, Error>::Err(std::move(xml_result).Error());
    }

    const auto& xml = xml_result.Value();
    tinyxml2::XMLDocument doc;
    if (auto parse_error = adt_utils::ParseXmlOrError(
            doc, xml, "BwReadInfoProviderDetail", "",
            "Failed to parse InfoProvider XML")) {
        return Result<BwInfoProviderDetail, Error>::Err(std::move(*parse_error));
    }

    auto* root = doc.RootElement();
    if (!root) {
        return Result<BwInfoProviderDetail, Error>::Err(Error{
            "BwReadInfoProviderDetail", "", std::nullopt,
            "Empty InfoProvider response", std::nullopt, ErrorCategory::NotFound});
    }

    // For a name that does not exist SAP answers 200 with an empty definition.
    if (xml_utils::Attr(root, "name").empty()) {
        return Result<BwInfoProviderDetail, Error>::Err(Error{
            "BwReadInfoProviderDetail", "", std::nullopt,
            "BW object not found: InfoProvider " + name,
            std::nullopt, ErrorCategory::NotFound});
    }

    BwInfoProviderDetail detail;
    detail.media_type = media_type;
    detail.header = bw_element::ReadHeader(root);
    detail.raw_xml = xml;
    detail.type = xml_utils::Attr(
        atom_parser::FirstChildByLocalName(root, "tlogoProperties"), "adtcore:type");
    detail.description = bw_element::Label(root, "endUserTexts");
    detail.properties = ParseElementAttributes(root);
    bw_element::EraseXmlAttributes(detail.properties);

    for (auto* el = root->FirstChildElement(); el != nullptr; el = el->NextSiblingElement()) {
        if (!atom_parser::HasLocalName(el, "element")) continue;
        BwInfoProviderField field;
        field.name = xml_utils::Attr(el, "name");
        if (field.name.empty()) continue;
        field.info_object = xml_utils::Attr(el, "infoObjectName");
        field.description = xml_utils::Attr(el, "shortDescription");
        if (field.description.empty()) {
            field.description = bw_element::Label(el, "endUserTexts");
        }
        bw_element::ReadInlineType(el, field);
        field.element = bw_element::ParseBwElement(el, root);
        field.precision = field.element.precision;
        field.key = field.element.is_key;
        detail.fields.push_back(std::move(field));
    }

    return Result<BwInfoProviderDetail, Error>::Ok(std::move(detail));
}

// ---------------------------------------------------------------------------
// BwReadDtpDetail
// ---------------------------------------------------------------------------
Result<BwDtpDetail, Error> ParseBwDtp(const std::string& xml,
                                      const std::string& name,
                                      const std::string& version) {
    tinyxml2::XMLDocument doc;
    if (auto parse_error = adt_utils::ParseXmlOrError(
            doc, xml, "BwReadDtpDetail", "",
            "Failed to parse DTP XML")) {
        return Result<BwDtpDetail, Error>::Err(std::move(*parse_error));
    }

    auto* root = doc.RootElement();
    if (!root) {
        return Result<BwDtpDetail, Error>::Err(Error{
            "BwReadDtpDetail", "", std::nullopt,
            "Empty DTP response", std::nullopt, ErrorCategory::NotFound});
    }

    if (auto error = CheckRoot(root, "dataTransferProcess", "BwReadDtpDetail", name)) {
        return Result<BwDtpDetail, Error>::Err(std::move(*error));
    }

    // Shape: docs/bw-protocol-spec.md 21.5 (from the Eclipse client's model).
    // Not measured: NetWeaver based BW (SAP_BW 7.5x) has no DTPA resource.
    BwDtpDetail detail;
    detail.name = name;
    detail.description = xml_utils::Attr(root, "description");
    detail.type = xml_utils::Attr(root, "type");
    detail.settings = DataAttributes(root, {"name", "description", "type"});

    ReadDtpEndpoint(root, "source", detail.source_name, detail.source_type,
                    &detail.source_system);
    ReadDtpEndpoint(root, "target", detail.target_name, detail.target_type, nullptr);
    if (bw_element::IsActiveVersion(version) &&
        (detail.source_name.empty() || detail.target_name.empty())) {
        detail.warnings.push_back("DTP " + name +
            ": no source or target recognised in SAP's answer; the lineage is incomplete");
    }

    const auto child = [root](const char* tag) {
        return atom_parser::FirstChildByLocalName(root, tag);
    };
    detail.request_selection = DataAttributes(child("requestSelection"));
    detail.request_selection_mode =
        xml_utils::Attr(child("requestSelection"), "mode");

    detail.extraction_settings = DataAttributes(child("extractionSettings"));
    detail.execution_settings = DataAttributes(child("execution"));
    detail.runtime_properties = DataAttributes(child("runtimeProperties"));
    detail.error_handling = DataAttributes(child("errorHandling"));
    detail.dtp_execution = DataAttributes(child("dtpExecution"));

    const auto each = [](const tinyxml2::XMLElement* parent, const char* tag,
                         const auto& visit) {
        if (parent == nullptr) return;
        for (auto* el = parent->FirstChildElement(); el != nullptr;
             el = el->NextSiblingElement()) {
            if (atom_parser::HasLocalName(el, tag)) visit(el);
        }
    };

    each(child("semanticGroup"), "field", [&detail](const tinyxml2::XMLElement* el) {
        auto field_name = xml_utils::Attr(el, "name");
        if (!field_name.empty()) {
            detail.semantic_group_fields.push_back(std::move(field_name));
        }
    });

    const auto* filter = child("filter");
    detail.filter_attributes = DataAttributes(filter);
    detail.filter_routine = atom_parser::ChildTextByLocalName(filter, "routine");
    if (detail.filter_routine.empty()) {
        detail.filter_routine = atom_parser::ChildTextByLocalName(filter, "globalRoutineCode");
    }
    each(filter, "fields", [&detail, &each](const tinyxml2::XMLElement* el) {
        BwDtpDetail::FilterField field;
        field.name = xml_utils::Attr(el, "name");
        field.field = xml_utils::Attr(el, "field");
        field.selected = IsTruthy(xml_utils::Attr(el, "selected"));
        field.filter_selection = xml_utils::Attr(el, "filterSelection");
        field.selection_type = xml_utils::Attr(el, "selectionType");
        field.routine = AttrOrChild(el, "routine");
        if (field.routine.empty()) {
            field.routine = atom_parser::ChildTextByLocalName(
                atom_parser::FirstChildByLocalName(el, "routine"), "code");
        }
        field.extra = DataAttributes(el, {"name", "field", "selected", "filterSelection",
                                          "selectionType", "routine"});
        each(el, "selection", [&field](const tinyxml2::XMLElement* sel) {
            BwDtpDetail::FilterSelection selection;
            selection.low = xml_utils::Attr(sel, "low");
            selection.high = xml_utils::Attr(sel, "high");
            selection.op = AttrAny(sel, "operator", "op");
            selection.excluding = IsTruthy(xml_utils::Attr(sel, "excluding"));
            field.selections.push_back(std::move(selection));
        });
        detail.filter_fields.push_back(std::move(field));
    });

    each(child("programFlow"), "node", [&detail](const tinyxml2::XMLElement* el) {
        BwDtpDetail::ProgramFlowNode node;
        node.id = xml_utils::Attr(el, "id");
        node.type = xml_utils::Attr(el, "type");
        node.name = xml_utils::Attr(el, "name");
        node.next = xml_utils::Attr(el, "next");
        detail.program_flow.push_back(std::move(node));
    });

    detail.header = bw_element::ReadHeader(root);
    detail.document = bw_tree::ElementToJson(root);
    bw_element::FindUnknownParts(root, bw_element::BwDocument::Dtp, detail.unknown_parts,
                                 detail.extra);
    return Result<BwDtpDetail, Error>::Ok(std::move(detail));
}

Result<BwDtpDetail, Error> BwReadDtpDetail(
    IAdtSession& session,
    const std::string& name,
    const std::string& version,
    const std::string& content_type) {
    std::string media_type;
    auto xml = FetchObjectXml(session, "DTPA", name, version,
                              "BwReadDtpDetail", content_type, &media_type);
    if (xml.IsErr()) {
        // NetWeaver based BW has no DTPA resource: the definition is in its tables.
        if (xml.Error().http_status == 404) {
            auto from_tables = BwReadDtpFromTables(session, name, version);
            if (from_tables.IsOk() || TablesAnswer(xml.Error(), from_tables.Error())) {
                return from_tables;
            }
        }
        return Result<BwDtpDetail, Error>::Err(std::move(xml).Error());
    }
    auto detail = ParseBwDtp(xml.Value(), name, version);
    if (detail.IsErr()) return detail;
    auto value = std::move(detail).Value();
    value.media_type = media_type;
    value.raw_xml = xml.Value();
    return Result<BwDtpDetail, Error>::Ok(std::move(value));
}

} // namespace erpl_adt

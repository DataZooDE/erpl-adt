#include <erpl_adt/adt/bw_lineage.hpp>

#include "adt_utils.hpp"
#include "atom_parser.hpp"
#include "bw_element.hpp"
#include "xml_utils.hpp"
#include <erpl_adt/adt/bw_hints.hpp>
#include <erpl_adt/adt/bw_media_types.hpp>
#include <tinyxml2.h>

#include <algorithm>
#include <cctype>
#include <string>

namespace erpl_adt {

namespace {

const char* kBwModelingBase = "/sap/bw/modeling/";

std::string ToLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return s;
}

std::string BuildObjectPath(const std::string& type, const std::string& name,
                            const std::string& version) {
    return std::string(kBwModelingBase) + ToLower(type) + "/" + ToLower(name) + "/" + version;
}

// Shared with bw_object.cpp — one media-type catalog, not two.
std::string GetDefaultAcceptType(const std::string& tlogo) {
    return BwDefaultMediaType(tlogo);
}

// Fetch object XML via GET.
Result<std::string, Error> FetchObjectXml(
    IAdtSession& session,
    const std::string& type,
    const std::string& name,
    const std::string& version,
    const char* operation,
    const std::string& content_type_override = "") {
    auto path = BuildObjectPath(type, name, version);
    HttpHeaders headers;
    headers["Accept"] = content_type_override.empty()
        ? GetDefaultAcceptType(type) : content_type_override;

    auto response = session.Get(path, headers);
    if (response.IsErr()) {
        auto error = std::move(response).Error();
        AddBwHint(error);
        return Result<std::string, Error>::Err(std::move(error));
    }

    const auto& http = response.Value();
    if (http.status_code == 404) {
        return Result<std::string, Error>::Err(Error{
            operation, path, 404,
            std::string("BW object not found: ") + type + " " + name,
            std::nullopt, ErrorCategory::NotFound});
    }
    if (http.status_code != 200) {
        auto error = Error::FromHttpStatus(operation, path, http.status_code, http.body);
        AddBwHint(error);
        return Result<std::string, Error>::Err(std::move(error));
    }

    return Result<std::string, Error>::Ok(http.body);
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

// References between parts of one BW document are fragments such as
// "#///0CALDAY", with '/' inside the name written as '$'.
std::string NameFromReference(std::string value) {
    if (value.empty() || value[0] != '#') return value;
    value.erase(0, value.rfind('/') + 1);
    std::replace(value.begin(), value.end(), '$', '/');
    return value;
}

std::string ExtractFieldRef(const tinyxml2::XMLElement* element) {
    auto field = AttrAny(element, "field", "name", "sourceField", "targetField");
    if (field.empty() && element->GetText() != nullptr) field = element->GetText();
    return NameFromReference(std::move(field));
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
            if (!field.name.empty()) fields.push_back(std::move(field));
        }
    }
    return fields;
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
        } else if (atom_parser::HasLocalName(child, "target")) {
            auto field = ExtractFieldRef(child);
            if (!field.empty()) rule.target_fields.push_back(std::move(field));
        } else if (atom_parser::HasLocalName(child, "step")) {
            // The step class is the EMF type: xsi:type="trfn:StepDirect".
            rule.rule_type = std::string(
                atom_parser::LocalName(xml_utils::AttrAny(child, "xsi:type", "type")));
            rule.formula = xml_utils::Attr(child, "formula");
            rule.constant = xml_utils::Attr(child, "constant");
            for (auto* attr = child->FirstAttribute(); attr != nullptr; attr = attr->Next()) {
                rule.step_attributes[attr->Name()] = attr->Value();
            }
        }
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
    if (object == nullptr) return;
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

} // anonymous namespace

// ---------------------------------------------------------------------------
// BwReadTransformation
// ---------------------------------------------------------------------------
Result<BwTransformationDetail, Error> BwReadTransformation(
    IAdtSession& session,
    const std::string& name,
    const std::string& version,
    const std::string& content_type) {
    auto xml_result = FetchObjectXml(session, "TRFN", name, version,
                                      "BwReadTransformation", content_type);
    if (xml_result.IsErr()) {
        return Result<BwTransformationDetail, Error>::Err(
            std::move(xml_result).Error());
    }

    const auto& xml = xml_result.Value();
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
    detail.description = xml_utils::Attr(root, "description");
    detail.start_routine = xml_utils::Attr(root, "startRoutine");
    detail.end_routine = xml_utils::Attr(root, "endRoutine");
    detail.expert_routine = xml_utils::Attr(root, "expertRoutine");
    detail.hana_runtime = IsTruthy(xml_utils::Attr(root, "HANARuntime"));

    const auto* source_el = atom_parser::FirstChildByLocalName(root, "source");
    detail.source_name = xml_utils::Attr(source_el, "name");
    detail.source_type = xml_utils::Attr(source_el, "type");
    detail.source_fields = ParseStructureFields(source_el);
    const auto* target_el = atom_parser::FirstChildByLocalName(root, "target");
    detail.target_name = xml_utils::Attr(target_el, "name");
    detail.target_type = xml_utils::Attr(target_el, "type");
    detail.target_fields = ParseStructureFields(target_el);

    for (auto* group = root->FirstChildElement(); group != nullptr;
         group = group->NextSiblingElement()) {
        if (!atom_parser::HasLocalName(group, "group")) continue;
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

    return Result<BwTransformationDetail, Error>::Ok(std::move(detail));
}

// ---------------------------------------------------------------------------
// BwReadAdsoDetail
// ---------------------------------------------------------------------------
Result<BwAdsoDetail, Error> BwReadAdsoDetail(
    IAdtSession& session,
    const std::string& name,
    const std::string& version,
    const std::string& content_type) {
    auto xml_result = FetchObjectXml(session, "ADSO", name, version,
                                      "BwReadAdsoDetail", content_type);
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
    detail.name = name;
    detail.description = bw_element::Label(root, "endUserTexts");
    detail.package_name = bw_element::PackageName(root);

    for (auto* el = root->FirstChildElement(); el != nullptr;
         el = el->NextSiblingElement()) {
        if (!atom_parser::HasLocalName(el, "element")) continue;
        BwAdsoField field;
        field.name = xml_utils::Attr(el, "name");
        if (field.name.empty()) continue;
        field.info_object = xml_utils::Attr(el, "infoObjectName");
        field.description = bw_element::Description(el);
        bw_element::ReadInlineType(el, field);
        field.key = bw_element::IsReferenced(root, "keyElement", field.name);
        detail.fields.push_back(std::move(field));
    }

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
    // Not GetDefaultAcceptType("INFOPROV")'s generic guess — this endpoint's
    // real vendor content type doesn't follow the "adso"/"trfn"/"dtpa"
    // pattern (confirmed by probing the live system: the server's own 415
    // error names the exact type it wants).
    auto xml_result = FetchObjectXml(session, "INFOPROV", name, version,
                                     "BwReadInfoProviderDetail",
                                     "application/vnd.sap.bw.modeling.iprov-v1_13_0+xml");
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
    detail.type = xml_utils::Attr(
        atom_parser::FirstChildByLocalName(root, "tlogoProperties"), "adtcore:type");
    if (auto* texts = root->FirstChildElement("endUserTexts")) {
        detail.description = xml_utils::Attr(texts, "label");
    }

    for (auto* el = root->FirstChildElement("element"); el;
         el = el->NextSiblingElement("element")) {
        BwInfoProviderField field;
        field.name = xml_utils::Attr(el, "name");
        field.info_object = xml_utils::Attr(el, "infoObjectName");
        field.description = xml_utils::Attr(el, "shortDescription");
        if (field.description.empty()) {
            if (auto* texts = el->FirstChildElement("endUserTexts")) {
                field.description = xml_utils::Attr(texts, "label");
            }
        }
        if (auto* type_el = el->FirstChildElement("inlineType")) {
            field.data_type = xml_utils::Attr(type_el, "name");
            field.length = xml_utils::AttrIntOr(type_el, "length", 0);
        }
        if (!field.name.empty()) {
            detail.fields.push_back(std::move(field));
        }
    }

    return Result<BwInfoProviderDetail, Error>::Ok(std::move(detail));
}

// ---------------------------------------------------------------------------
// BwReadDtpDetail
// ---------------------------------------------------------------------------
Result<BwDtpDetail, Error> BwReadDtpDetail(
    IAdtSession& session,
    const std::string& name,
    const std::string& version,
    const std::string& content_type) {
    auto xml_result = FetchObjectXml(session, "DTPA", name, version,
                                      "BwReadDtpDetail", content_type);
    if (xml_result.IsErr()) {
        return Result<BwDtpDetail, Error>::Err(std::move(xml_result).Error());
    }

    const auto& xml = xml_result.Value();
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

    ReadDtpEndpoint(root, "source", detail.source_name, detail.source_type,
                    &detail.source_system);
    ReadDtpEndpoint(root, "target", detail.target_name, detail.target_type, nullptr);
    if (bw_element::IsActiveVersion(version) &&
        (detail.source_name.empty() || detail.target_name.empty())) {
        detail.warnings.push_back("DTP " + name +
            ": no source or target recognised in SAP's answer; the lineage is incomplete");
    }

    auto* request_selection_el = root->FirstChildElement("requestSelection");
    if (request_selection_el) {
        detail.request_selection_mode = xml_utils::Attr(request_selection_el, "mode");
    }

    detail.extraction_settings =
        ParseElementAttributes(root->FirstChildElement("extractionSettings"));
    detail.execution_settings = ParseElementAttributes(root->FirstChildElement("execution"));
    detail.runtime_properties =
        ParseElementAttributes(root->FirstChildElement("runtimeProperties"));
    detail.error_handling = ParseElementAttributes(root->FirstChildElement("errorHandling"));
    detail.dtp_execution = ParseElementAttributes(root->FirstChildElement("dtpExecution"));

    auto* semantic_group_el = root->FirstChildElement("semanticGroup");
    if (semantic_group_el) {
        for (auto* field_el = semantic_group_el->FirstChildElement("field");
             field_el != nullptr; field_el = field_el->NextSiblingElement("field")) {
            auto field_name = xml_utils::Attr(field_el, "name");
            if (!field_name.empty()) {
                detail.semantic_group_fields.push_back(std::move(field_name));
            }
        }
    }

    auto* filter_el = root->FirstChildElement("filter");
    if (filter_el) {
        for (auto* field_el = filter_el->FirstChildElement("fields");
             field_el != nullptr; field_el = field_el->NextSiblingElement("fields")) {
            BwDtpDetail::FilterField field;
            field.name = xml_utils::Attr(field_el, "name");
            field.field = xml_utils::Attr(field_el, "field");
            field.selected = IsTruthy(xml_utils::Attr(field_el, "selected"));
            field.filter_selection = xml_utils::Attr(field_el, "filterSelection");
            field.selection_type = xml_utils::Attr(field_el, "selectionType");

            for (auto* sel_el = field_el->FirstChildElement("selection");
                 sel_el != nullptr; sel_el = sel_el->NextSiblingElement("selection")) {
                BwDtpDetail::FilterSelection selection;
                selection.low = xml_utils::Attr(sel_el, "low");
                selection.high = xml_utils::Attr(sel_el, "high");
                selection.op = AttrAny(sel_el, "operator", "op");
                selection.excluding = IsTruthy(xml_utils::Attr(sel_el, "excluding"));
                field.selections.push_back(std::move(selection));
            }
            detail.filter_fields.push_back(std::move(field));
        }
    }

    auto* program_flow_el = root->FirstChildElement("programFlow");
    if (program_flow_el) {
        for (auto* node_el = program_flow_el->FirstChildElement("node");
             node_el != nullptr; node_el = node_el->NextSiblingElement("node")) {
            BwDtpDetail::ProgramFlowNode node;
            node.id = xml_utils::Attr(node_el, "id");
            node.type = xml_utils::Attr(node_el, "type");
            node.name = xml_utils::Attr(node_el, "name");
            node.next = xml_utils::Attr(node_el, "next");
            detail.program_flow.push_back(std::move(node));
        }
    }

    return Result<BwDtpDetail, Error>::Ok(std::move(detail));
}

} // namespace erpl_adt

#include <erpl_adt/adt/bw_iobj.hpp>

#include "adt_utils.hpp"
#include "atom_parser.hpp"
#include "bw_element.hpp"
#include "bw_iobj_options.hpp"
#include "bw_read.hpp"
#include "xml_utils.hpp"
#include <erpl_adt/adt/bw_media_types.hpp>
#include <erpl_adt/adt/bw_object_path.hpp>
#include <tinyxml2.h>

#include <initializer_list>
#include <string_view>

namespace erpl_adt {

namespace {

using Element = tinyxml2::XMLElement;
using Names = std::initializer_list<std::string_view>;
using atom_parser::ChildTextByLocalName;
using atom_parser::FirstChildByLocalName;
using atom_parser::HasLocalName;
using xml_utils::Attr;

bool Flag(const Element* element, const char* name) {
    return Attr(element, name) == "true";
}

std::string ChildName(const Element* parent, std::string_view child) {
    return Attr(FirstChildByLocalName(parent, child), "name");
}

int ChildInt(const Element* parent, std::string_view child) {
    return xml_utils::TextIntOr(FirstChildByLocalName(parent, child), 0);
}

std::string IobjType(const Element* root, const std::string& subtype) {
    auto type = ChildTextByLocalName(root, "infoObjectType");
    if (!type.empty()) return type;
    if (subtype == "Keyfigure") return "KYF";
    if (subtype == "Characteristic") return "CHA";
    if (subtype == "TimeCharacteristic") return "TIM";
    if (subtype == "UnitOfMeasure" || subtype == "Unit") return "UNI";
    return "";
}

std::string Inventory(const std::string& type) {
    if (type == "0") return "cumulative";
    if (type == "1") return "noncumulative_value_change";
    if (type == "2") return "noncumulative_inflow_outflow";
    return "";
}

// Text content or a name attribute: how references to InfoObjects are written.
void AddReferences(const Element* element, std::vector<std::string>& names) {
    auto name = Attr(element, "name");
    if (name.empty() && element->GetText() != nullptr) {
        name = bw_element::NameFromReference(element->GetText());
    }
    if (!name.empty()) {
        names.push_back(std::move(name));
        return;
    }
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        AddReferences(child, names);
    }
}

BwIobjAttribute ParseAttribute(const Element* element) {
    BwIobjAttribute attribute;
    attribute.name = Attr(element, "name");
    attribute.type = Attr(element, "type");
    attribute.time_dependent = Flag(element, "timeDependent");
    attribute.nav_name = Attr(element, "navigationAttributeName");
    attribute.order = xml_utils::AttrIntOr(element, "f4HelpOrder", 0);
    bw_element::KeepUnknownAttributes(
        element,
        Names{"name", "type", "timeDependent", "navigationAttributeName", "f4HelpOrder",
              "description", "shortDescription", "infoObjectType", "ref", "dataType", "length",
              "authorizationRelevant", "calculationScenarioNavigationAttribute", "derivedPath",
              "displayInQuery", "hasAttributes", "hasNavigationAttributes",
              "navigationAttributeDescription", "navigationAttributeShortDescription",
              "partOfIndex", "shortDescriptionSet", "sidKeyFigure",
              "useTextOfOriginalCharacteristic"},
        attribute.extra);
    return attribute;
}

void ParseKeyFigure(const Element* root, BwInfoObjectDetail& d) {
    d.keyfigure_type = Attr(root, "keyfigureType");
    d.aggregation = ChildTextByLocalName(root, "aggregationType");
    const auto* exception = FirstChildByLocalName(root, "exceptionAggregation");
    d.exception_aggregation.type = ChildTextByLocalName(exception, "aggregationType");
    d.exception_aggregation.ref_characteristic =
        ChildName(exception, "referencedCharacteristic");
    d.unit_iobj = ChildName(root, "unitCurrencyInfoObjectRef");
    d.fixed_unit = ChildTextByLocalName(root, "fixedUnit");
    d.fixed_currency = ChildTextByLocalName(root, "fixedCurrency");
    const auto* display = FirstChildByLocalName(root, "displayProperties");
    if (const auto* places = FirstChildByLocalName(display, "decimalPlaces")) {
        d.decimals = xml_utils::TextIntOr(places, 0);
    }
    d.inventory_type = Attr(root, "inventoryType");
    d.inventory = Inventory(d.inventory_type);
    const auto* context = FirstChildByLocalName(root, "inventoryContext");
    d.inflow = ChildName(context, "inFlowRef");
    d.outflow = ChildName(context, "outFlowRef");
    d.value_change = ChildName(context, "nonCumulativeValueChange");
    if (const auto* coverage = FirstChildByLocalName(root, "stockCoverageProperties")) {
        BwStockCoverage stock;
        stock.calculation_type = Attr(coverage, "calculationType");
        stock.periods = xml_utils::AttrIntOr(coverage, "periods", 0);
        stock.stock_keyfigure = ChildName(coverage, "referencedStockKeyfigure");
        stock.demand_keyfigure = ChildName(coverage, "referencedDemandKeyfigure");
        stock.time_granularity = ChildName(coverage, "timeGranularityOfStockCoverage");
        d.stock_coverage = std::move(stock);
    }
}

void ParseCharacteristic(const Element* root, BwInfoObjectDetail& d) {
    d.reference_iobj = Attr(root, "baseInfoObjectName");

    const auto* master = FirstChildByLocalName(root, "masterDataProperties");
    d.master_data.enabled = Flag(master, "withMasterData");
    if (master != nullptr) {
        for (auto* table = master->FirstChildElement(); table != nullptr;
             table = table->NextSiblingElement()) {
            const auto name = Attr(table, "name");
            if (!name.empty()) {
                d.master_data.tables[std::string(atom_parser::LocalName(table->Name()))] = name;
            }
        }
    }
    bw_element::KeepUnknownAttributes(master, Names{"withMasterData"}, d.extra,
                                      "masterDataProperties@");

    const auto* text = FirstChildByLocalName(root, "textProperties");
    d.text_properties.enabled = Flag(text, "withTexts");
    d.text_properties.language_dependent = Flag(text, "languageDependentTextAvailable");
    d.text_properties.time_dependent = Flag(text, "timeDependentTextAvailable");
    d.text_properties.short_text = Flag(text, "shortTextAvailable");
    d.text_properties.medium_text = Flag(text, "mediumTextAvailable");
    d.text_properties.long_text = Flag(text, "longTextAvailable");
    bw_element::KeepUnknownAttributes(
        text,
        Names{"withTexts", "languageDependentTextAvailable", "timeDependentTextAvailable",
              "shortTextAvailable", "mediumTextAvailable", "longTextAvailable"},
        d.extra, "textProperties@");

    const auto* hierarchy = FirstChildByLocalName(root, "hierarchyProperties");
    d.hierarchies.enabled = Flag(hierarchy, "withHierarchies");
    d.hierarchies.version_dependent = Flag(hierarchy, "versionDependent");
    d.hierarchies.time_dependency = Attr(hierarchy, "timeDependency");
    // SAP's spelling.
    d.hierarchies.intervals = Flag(hierarchy, "invervalsPermitted") ||
                              Flag(hierarchy, "intervalsPermitted");
    d.hierarchies.reverse_sign = Flag(hierarchy, "reverseSignForNodes");
    bw_element::KeepUnknownAttributes(
        hierarchy,
        Names{"withHierarchies", "versionDependent", "timeDependency", "invervalsPermitted",
              "intervalsPermitted", "reverseSignForNodes"},
        d.extra, "hierarchyProperties@");

    const auto* access = FirstChildByLocalName(root, "masterDataAccess");
    d.master_data_access = Attr(access, "type");
    d.master_data_read_class = Attr(access, "readClass");
    bw_element::KeepUnknownAttributes(access, Names{"type", "readClass"}, d.extra,
                                      "masterDataAccess@");
}

// The child elements without a member. Left out on purpose: links, and the names
// of the tables SAP generates for the object, which say nothing about how it
// behaves and differ from system to system.
void KeepUnhandled(const Element* root, BwInfoObjectDetail& d) {
    bw_element::KeepUnknownChildren(
        root,
        Names{// read into members
              "infoObjectType", "dataElement", "dataType", "longDescription",
              "shortDescription", "texts", "tlogoProperties", "length", "precision", "scale",
              "attributeN", "compoundInfoObject", "compoundInfoObjects", "compounding",
              "compoundParent", "aggregationType", "exceptionAggregation",
              "unitCurrencyInfoObjectRef", "fixedUnit", "fixedCurrency", "inventoryContext",
              "stockCoverageProperties", "masterDataAccess", "constant",
              "authorizationRelevant", "documentProperty", "highCardinality",
              "referencedInfoObject", "ralDomainBusinessArea",
              // read in part, the rest is kept below
              "displayProperties", "masterDataProperties", "textProperties",
              "hierarchyProperties",
              "navigationParent", "runtimeProperties", "queryFilterValue", "bexMap",
              "hanaAttributeMapping", "elimination", "infoProviderNavigationAttribute",
              "externalSAPHANAView",
              // generated or navigation only
              "sidTable", "numberRangeObject", "link"},
        d.extra);
    bw_element::KeepUnknownChildren(FirstChildByLocalName(root, "displayProperties"),
                                    Names{"decimalPlaces"}, d.extra, "displayProperties.");
    bw_element::KeepUnknownChildren(FirstChildByLocalName(root, "textProperties"),
                                    Names{"textTable"}, d.extra, "textProperties.");
    bw_element::KeepUnknownChildren(
        FirstChildByLocalName(root, "hierarchyProperties"),
        Names{"hierarchyTable", "hierarchySidTable", "sidHierarchyStructureTable",
              "hierarchyIntervalTable"},
        d.extra, "hierarchyProperties.");
}

}  // namespace

Result<BwInfoObjectDetail, Error> ParseBwInfoObject(const std::string& xml,
                                                    const std::string& name,
                                                    const std::string& version) {
    tinyxml2::XMLDocument doc;
    if (auto parse_error = adt_utils::ParseXmlOrError(
            doc, xml, "BwReadInfoObjectDetail", "", "Failed to parse IOBJ XML")) {
        return Result<BwInfoObjectDetail, Error>::Err(std::move(*parse_error));
    }
    const auto* root = doc.RootElement();
    if (root == nullptr ||
        !(HasLocalName(root, "infoObject") || HasLocalName(root, "InfoObject"))) {
        return Result<BwInfoObjectDetail, Error>::Err(Error{
            "BwReadInfoObjectDetail", "", std::nullopt,
            "SAP's answer for " + name + " is not an <infoObject> document", std::nullopt,
            ErrorCategory::Internal});
    }

    BwInfoObjectDetail d;
    d.name = name;
    d.subtype = bw_element::XsiType(root);
    d.iobj_type = IobjType(root, d.subtype);
    d.description = ChildTextByLocalName(root, "longDescription");
    d.short_description = ChildTextByLocalName(root, "shortDescription");
    d.data_type = ChildTextByLocalName(root, "dataType");
    if (d.data_type.empty()) d.data_type = Attr(root, "objectSpecificDataType");
    d.length = ChildInt(root, "length");
    d.precision = ChildInt(root, "precision");
    d.scale = ChildInt(root, "scale");
    d.output_length = xml_utils::AttrIntOr(root, "outputLength", 0);
    d.conversion_routine = Attr(root, "conversionRoutine");
    d.field_name = Attr(root, "fieldName");
    d.data_element = ChildName(root, "dataElement");

    for (auto* child = root->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (HasLocalName(child, "texts")) {
            d.texts.push_back({Attr(child, "language"), Attr(child, "shortText"),
                               Attr(child, "longText")});
        } else if (HasLocalName(child, "attributeN")) {
            d.attributes.push_back(ParseAttribute(child));
        } else if (HasLocalName(child, "compoundInfoObject") ||
                   HasLocalName(child, "compoundInfoObjects") ||
                   HasLocalName(child, "compounding") ||
                   HasLocalName(child, "compoundParent")) {
            AddReferences(child, d.compounding);
        }
    }

    const auto* properties = FirstChildByLocalName(root, "tlogoProperties");
    d.info_area = ChildTextByLocalName(properties, "infoArea");
    d.package_name = bw_element::PackageName(root);
    d.created_by = atom_parser::AttrByLocalName(properties, "createdBy");
    d.created_at = atom_parser::AttrByLocalName(properties, "createdAt");
    d.changed_by = atom_parser::AttrByLocalName(properties, "changedBy");
    d.changed_at = atom_parser::AttrByLocalName(properties, "changedAt");
    // A generated InfoObject (1CUDIM) is stamped with the time of the request and
    // no user. Kept, it would differ on every read and count as a change.
    if (d.created_by.empty() && d.changed_by.empty()) {
        d.created_at.clear();
        d.changed_at.clear();
    }

    ParseKeyFigure(root, d);
    ParseCharacteristic(root, d);
    KeepUnhandled(root, d);
    bw_iobj::ReadOptions(root, d);

    bw_element::KeepUnknownAttributes(
        root,
        Names{"name", "fieldName", "conversionRoutine", "outputLength", "keyfigureType",
              "inventoryType", "baseInfoObjectName", "version", "applicationComponent",
              "authorizationField", "enhancedMasterDataUpdate", "fixedUnitOfMeasure",
              "systemAliasForOBN", "transferRoutineClassNameM", "transferRoutineCodeId",
              "objectSpecificDataType", "keyFigureSemantic", "unitType", "mimeType", "uuid",
              "metaObject", "sidConversionType", "technicalInfoObject", "attributeOnly",
              "readAccessLoggingEnabled", "shortDescriptionSet", "dataPrivacyPersonalData",
              "exportDataSource", "includeInitialValueinSortingSequence", "infoProvider",
              "infoSourceWithDirectUpdate", "inputable",
              "masterDataMaintenanceWithAuthorityCheck", "oDataGen", "pushIObj",
              "ralOutputLoggingEnabled", "realTimeDataAquisitionProcessPermitted",
              "withLowerCaseLetters", "withTransferRoutine"},
        d.extra);

    bw_element::FindUnknownParts(root, bw_element::BwDocument::InfoObject, d.unknown_parts,
                                 d.extra);

    if (bw_element::IsActiveVersion(version) && (d.iobj_type.empty() || d.data_type.empty())) {
        d.warnings.push_back("IOBJ " + name +
                             ": type or data type not recognised in SAP's answer");
    }
    return Result<BwInfoObjectDetail, Error>::Ok(std::move(d));
}

Result<BwInfoObjectDetail, Error> BwReadInfoObjectDetail(IAdtSession& session,
                                                         const std::string& name,
                                                         const std::string& version,
                                                         const std::string& content_type) {
    std::string media_type;
    auto xml = bw_read::GetXml(
        session, BwObjectPath("IOBJ", name, version),
        bw_read::Accepts(session, "IOBJ", content_type, {BwDefaultMediaType("IOBJ")}),
        "BwReadInfoObjectDetail", "BW object", "IOBJ " + name, &media_type);
    if (xml.IsErr()) {
        return Result<BwInfoObjectDetail, Error>::Err(std::move(xml).Error());
    }
    auto detail = ParseBwInfoObject(xml.Value(), name, version);
    if (detail.IsErr()) return detail;
    auto value = std::move(detail).Value();
    value.media_type = media_type;
    value.raw_xml = xml.Value();
    return Result<BwInfoObjectDetail, Error>::Ok(std::move(value));
}

}  // namespace erpl_adt

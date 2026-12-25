#include "bw_element.hpp"

#include <charconv>
#include <initializer_list>
#include <set>

namespace erpl_adt::bw_element {

namespace {

using Element = tinyxml2::XMLElement;
using atom_parser::FirstChildByLocalName;
using xml_utils::Attr;

std::string Text(const Element* parent, std::string_view child) {
    return atom_parser::ChildTextByLocalName(parent, child);
}

std::optional<BwInlineType> InlineType(const Element* parent, const std::string& prefix,
                                       std::map<std::string, std::string>& extra) {
    const auto* type = FirstChildByLocalName(parent, "inlineType");
    if (type == nullptr) return std::nullopt;
    BwInlineType t;
    t.name = Attr(type, "name");
    t.data_element_name = Text(type, "dataElementName");
    t.primitive_type = Attr(type, "primitiveType");
    t.global_element_name = Attr(type, "globalElementName");
    t.semantic_type = Attr(type, "semanticType");
    t.length = OptInt(Attr(type, "length"), prefix + "inlineType@length", extra);
    t.precision = OptInt(Attr(type, "precision"), prefix + "inlineType@precision", extra);
    t.scale = OptInt(Attr(type, "scale"), prefix + "inlineType@scale", extra);
    return t;
}

// The <localProperties> of an element. A document holds one; should there be
// several, each adds what it says.
std::optional<BwLocalProperties> LocalProperties(const Element* parent,
                                                 std::map<std::string, std::string>& extra) {
    std::optional<BwLocalProperties> result;
    for (auto* child = parent->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (!atom_parser::HasLocalName(child, "localProperties")) continue;
        if (!result) result.emplace();
        auto& p = *result;
        const auto text = [child](const char* tag, std::string& target) {
            const auto value = Text(child, tag);
            if (!value.empty()) target = value;
        };
        if (p.kind.empty()) p.kind = XsiType(child);
        if (!p.descriptions) p.descriptions = LocalizedText(child, "descriptions");
        if (!p.end_user_texts) p.end_user_texts = LocalizedText(child, "endUserTexts");
        if (!p.inline_type) p.inline_type = InlineType(child, "localProperties.", extra);
        text("documentProperty", p.document_property);
        text("display", p.display);
        text("selection", p.selection);
        text("filterValueSelectionMode", p.filter_value_selection_mode);
        text("authorizationRelevant", p.authorization_relevant);
        const auto integrity = OptBool(Text(child, "referentialIntegrity"),
                                    "localProperties.referentialIntegrity", extra);
        const auto digits = OptInt(Text(child, "digitsToDisplay"),
                                "localProperties.digitsToDisplay", extra);
        const auto places = OptInt(Text(child, "decimalPlaces"),
                                "localProperties.decimalPlaces", extra);
        if (integrity) p.referential_integrity = integrity;
        if (digits) p.digits_to_display = digits;
        if (places) p.decimal_places = places;
        KeepUnknownAttributes(child, std::initializer_list<std::string_view>{}, extra,
                              "localProperties@");
        KeepUnknownChildren(
            child,
            std::initializer_list<std::string_view>{
                "descriptions", "endUserTexts", "inlineType", "documentProperty", "display",
                "selection", "filterValueSelectionMode", "referentialIntegrity",
                "authorizationRelevant", "digitsToDisplay", "decimalPlaces"},
            extra, "localProperties.");
    }
    return result;
}

std::optional<BwElementParameter> Parameter(const Element* parent,
                                            std::map<std::string, std::string>& extra) {
    const auto* element = FirstChildByLocalName(parent, "Parameter");
    if (element == nullptr) return std::nullopt;
    BwElementParameter parameter;
    parameter.mandatory = OptBool(Attr(element, "mandatory"), "Parameter@mandatory", extra);
    parameter.multiple_selections =
        OptBool(Attr(element, "multipleSelections"), "Parameter@multipleSelections", extra);
    if (const auto* value = FirstChildByLocalName(element, "defaultValue")) {
        BwParameterValue v;
        v.value = value->GetText() != nullptr ? value->GetText() : "";
        v.value_int = Attr(value, "valueInt");
        parameter.default_value = std::move(v);
    }
    if (const auto* expression = FirstChildByLocalName(element, "defaultExpression")) {
        BwDefaultExpression x;
        x.nil = OptBool(atom_parser::AttrByLocalName(expression, "nil"),
                     "Parameter.defaultExpression@nil", extra);
        x.language = Attr(expression, "language");
        x.formula = Text(expression, "formula");
        parameter.default_expression = std::move(x);
    }
    return parameter;
}

std::optional<BwElementRestriction> Restriction(const Element* parent) {
    const auto* element = FirstChildByLocalName(parent, "restriction");
    if (element == nullptr) return std::nullopt;
    BwElementRestriction restriction;
    restriction.element = Attr(element, "element");
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (!atom_parser::HasLocalName(child, "valueFilter")) continue;
        BwValueFilter filter;
        filter.value = Attr(child, "value");
        filter.value_int = Attr(child, "valueInt");
        restriction.value_filters.push_back(std::move(filter));
    }
    return restriction;
}

std::optional<BwConsumptionViewProperties> ConsumptionView(
    const Element* parent, std::map<std::string, std::string>& extra) {
    const auto* element = FirstChildByLocalName(parent, "consumptionViewProperties");
    if (element == nullptr) return std::nullopt;
    const std::string prefix = "consumptionViewProperties@";
    BwConsumptionViewProperties view;
    view.value = element->GetText() != nullptr ? element->GetText() : "";
    view.object_type = Attr(element, "objectType");
    view.meta_object = Attr(element, "metaObject");
    view.field_name = Attr(element, "fieldName");
    view.sid_conversion_type = Attr(element, "sidConversionType");
    view.ods_only = OptBool(Attr(element, "odsOnly"), prefix + "odsOnly", extra);
    view.non_cumulative = OptBool(Attr(element, "nonCumulative"), prefix + "nonCumulative", extra);
    view.high_cardinality =
        OptBool(Attr(element, "highCardinality"), prefix + "highCardinality", extra);
    KeepUnknownAttributes(element,
                          std::initializer_list<std::string_view>{
                              "objectType", "metaObject", "fieldName", "sidConversionType",
                              "odsOnly", "nonCumulative", "highCardinality"},
                          extra, prefix);
    return view;
}

std::optional<BwElementFieldProperties> FieldProperties(
    const Element* parent, std::map<std::string, std::string>& extra) {
    const auto* element = FirstChildByLocalName(parent, "fieldProperties");
    if (element == nullptr) return std::nullopt;
    const std::string prefix = "fieldProperties@";
    const auto flag = [&](const char* name) {
        return OptBool(Attr(element, name), prefix + name, extra);
    };
    const auto number = [&](const char* name) {
        return OptInt(Attr(element, name), prefix + name, extra);
    };
    BwElementFieldProperties p;
    p.conversion_exit_source = Attr(element, "conversionExitSource");
    p.selection_direct = Attr(element, "selectionDirect");
    p.selection_options = Attr(element, "selectionOptions");
    p.selection_type = Attr(element, "selectionType");
    p.output_length = number("outputLength");
    p.position = number("position");
    p.transfer = flag("transfer");
    p.transfer_not_allowed = flag("transferNotAllowed");
    return p;
}

// Cubes name the attribute alone ("Y", with an <alias> "X__Y"),
// CompositeProviders name it with its characteristic ("X__Y", no alias).
BwNavigationAttribute NavigationAttribute(const Element* element, const std::string& owner,
                                          std::map<std::string, std::string>& extra) {
    BwNavigationAttribute attribute;
    auto name = Attr(element, "infoObjectName");
    const auto split = name.find("__");
    const auto qualified = split != std::string::npos ? name : owner + "__" + name;
    if (split != std::string::npos) name.erase(0, split + 2);
    attribute.info_object = name;
    attribute.alias = Text(element, "alias");
    if (attribute.alias.empty()) attribute.alias = qualified;
    attribute.description = Label(element, "descriptions");
    attribute.info_object_type = Attr(element, "infoObjectType");
    attribute.filter_value_selection = Text(element, "filterValueSelection");
    attribute.compounding_parent = Text(element, "compoundingParent");
    attribute.descriptions = LocalizedText(element, "descriptions");
    attribute.end_user_texts = LocalizedText(element, "endUserTexts");
    attribute.local_properties = LocalProperties(element, extra);
    attribute.display = attribute.local_properties ? attribute.local_properties->display : "";
    if (attribute.display.empty()) attribute.display = Text(element, "display");
    return attribute;
}

// The attributes and simple children of the element itself.
void ReadElementOptions(const Element* element, BwElementDetail& d) {
    const auto attr = [element](const char* name) { return Attr(element, name); };
    const auto flag = [&](const char* name) { return OptBool(Attr(element, name), name, d.extra); };
    const auto number = [&](const char* name) { return OptInt(Attr(element, name), name, d.extra); };
    d.conversion_type = attr("conversionType");
    d.sid_determination_mode = attr("sidDeterminationMode");
    d.sid_keyfigure = attr("sidKeyfigure");
    d.uuid = attr("uuid");
    d.association_last_changed = attr("associationLastChanged");
    d.semantic_description_type = attr("semanticDescriptionType");
    d.short_description = attr("shortDescription");
    d.hidden = flag("hidden");
    d.lower_case = flag("lowerCase");
    d.navigational_attribute = flag("navigationalAttribute");
    d.forced_group_by = flag("forcedGroupBy");
    d.staging_only_field = flag("stagingOnlyField");
    d.use_short_description = flag("useShortDescription");
    d.output_length = number("outputLength");
    d.aggregation_can_be_overwritten = flag("aggregationCanBeOverwritten");
    d.grouped_extraction = flag("groupedExtraction");
    d.perform_master_data_check = flag("performMasterDataCheck");
    d.aggregation_type = attr("aggregationType");
    d.default_aggregation_type = attr("defaultAggregationType");
    d.int_type = attr("intType");
    d.master_data_check_object_name = attr("masterDataCheckObjectName");
    d.master_data_check_object_type = attr("masterDataCheckObjectType");
    d.transfer_routine = attr("transferRoutine");
    d.posit = number("posit");

    d.association_type = Text(element, "associationType");
    d.association_valid = OptBool(Text(element, "associationValid"), "associationValid", d.extra);
    d.semantics = Text(element, "semantics");
    d.temporal_join_field = Text(element, "temporalJoinField");
    d.fixed_unit_int_value = Attr(FirstChildByLocalName(element, "fixedUnit"), "intValue");
    d.inline_type = InlineType(element, "", d.extra);
    d.description_text = LocalizedText(element, "description");
    d.descriptions = LocalizedText(element, "descriptions");
    d.end_user_texts = LocalizedText(element, "endUserTexts");
    d.local_properties = LocalProperties(element, d.extra);
    d.parameter = Parameter(element, d.extra);
    d.restriction = Restriction(element);
    d.consumption_view_properties = ConsumptionView(element, d.extra);
    d.field_properties = FieldProperties(element, d.extra);
}

// The role the field plays: what the consumption view says, else what kind of
// local properties it has.
std::string Role(const Element* element) {
    // "X__Y" is SAP's name for the navigation attribute Y of X.
    if (Attr(element, "infoObjectName").find("__") != std::string::npos) {
        return "navigation_attribute";
    }
    const auto type =
        Attr(FirstChildByLocalName(element, "consumptionViewProperties"), "objectType");
    if (type == "CHA") return "characteristic";
    if (type == "TIM") return "time_characteristic";
    if (type == "UNI") return "unit";
    if (type == "KYF") return "key_figure";
    if (type == "MTA") return "technical";  // meta characteristic, like 1CUDIM
    if (type == "DPA") return "technical";
    const auto local = XsiType(FirstChildByLocalName(element, "localProperties"));
    if (local == "LocalKeyfigureProperties") return "key_figure";
    if (local == "LocalCharacteristicProperties") return "characteristic";
    if (local == "LocalNavigationAttributeProperties") return "navigation_attribute";
    return "";
}

constexpr std::string_view kSchemaInstance = "http://www.w3.org/2001/XMLSchema-instance";

// The namespace prefixes declared on the way down to an element.
using Prefixes = std::map<std::string, std::string>;

Prefixes Declared(const Element* element, Prefixes prefixes) {
    for (auto* attr = element->FirstAttribute(); attr != nullptr; attr = attr->Next()) {
        const std::string_view name = attr->Name();
        if (name.rfind("xmlns:", 0) == 0) prefixes[std::string(name.substr(6))] = attr->Value();
    }
    return prefixes;
}

// Is `qualified` an attribute of XML Schema instance, such as xsi:type?
bool IsSchemaInstance(std::string_view qualified, const Prefixes& prefixes) {
    const auto colon = qualified.find(':');
    if (colon == std::string_view::npos) return false;
    const std::string prefix(qualified.substr(0, colon));
    const auto declared = prefixes.find(prefix);
    // A document may leave out the declaration of the customary prefix.
    return declared == prefixes.end() ? prefix == "xsi" : declared->second == kSchemaInstance;
}

// Walks a document and collects what KnownNames does not hold. A part is named
// by its path; the key of its value numbers repeats ("a.b[2]"), as Flatten does,
// so that every value is kept.
class UnknownFinder {
public:
    UnknownFinder(KnownNames known, BwUnknownParts& unknown,
                  std::map<std::string, std::string>& extra)
        : known_(known), unknown_(unknown), extra_(extra) {}

    void Visit(const Element* element, const std::string& path, const std::string& key,
               const Prefixes& outer) {
        const std::string tag(atom_parser::LocalName(element->Name()));
        const auto prefixes = Declared(element, outer);
        for (auto* attr = element->FirstAttribute(); attr != nullptr; attr = attr->Next()) {
            const std::string_view qualified = attr->Name();
            if (qualified == "xmlns" || qualified.rfind("xmlns:", 0) == 0) continue;
            const std::string name(atom_parser::LocalName(attr->Name()));
            if (IsSchemaInstance(qualified, prefixes)) {
                // A subclass of the element that the schema does not have.
                if (name != "type" ||
                    Knows(tag + "#" + std::string(atom_parser::LocalName(attr->Value())))) {
                    continue;
                }
            } else if (Knows(tag + "@" + name)) {
                continue;
            }
            Report(path.empty() ? name : path + "@" + name);
            extra_.emplace(key.empty() ? name : key + "@" + name, attr->Value());
        }
        if (Knows(tag + "/*")) return;
        std::map<std::string, int> seen;
        for (auto* child = element->FirstChildElement(); child != nullptr;
             child = child->NextSiblingElement()) {
            const std::string name(atom_parser::LocalName(child->Name()));
            const int n = ++seen[name];
            const auto below = path.empty() ? name : path + "." + name;
            const auto below_key = (key.empty() ? name : key + "." + name) +
                                   (n > 1 ? "[" + std::to_string(n) + "]" : "");
            if (Knows(tag + "/" + name)) {
                Visit(child, below, below_key, prefixes);
                continue;
            }
            Report(below);
            std::map<std::string, std::string> values;
            Flatten(child, below_key, values);
            extra_.insert(values.begin(), values.end());
        }
    }

private:
    bool Knows(const std::string& entry) const {
        return std::binary_search(known_.begin, known_.end, std::string_view(entry));
    }

    void Report(const std::string& path) {
        if (!seen_.insert(path).second) return;
        ++unknown_.count;
        if (unknown_.paths.size() < BwUnknownParts::kMaxPaths) unknown_.paths.push_back(path);
    }

    KnownNames known_;
    BwUnknownParts& unknown_;
    std::map<std::string, std::string>& extra_;
    std::set<std::string> seen_;
};

}  // namespace

std::optional<bool> OptBool(const std::string& value, const std::string& key,
                            std::map<std::string, std::string>& extra) {
    if (value == "true") return true;
    if (value == "false") return false;
    if (!value.empty()) extra[key] = value;
    return std::nullopt;
}

std::optional<int> OptInt(const std::string& value, const std::string& key,
                          std::map<std::string, std::string>& extra) {
    int number = 0;
    const char* end = value.data() + value.size();
    const auto result = std::from_chars(value.data(), end, number);
    if (result.ec == std::errc() && result.ptr == end) return number;
    if (!value.empty()) extra[key] = value;
    return std::nullopt;
}

std::optional<BwLocalizedText> LocalizedText(const tinyxml2::XMLElement* parent,
                                             std::string_view tag) {
    const auto* element = FirstChildByLocalName(parent, tag);
    if (element == nullptr) return std::nullopt;
    BwLocalizedText text;
    text.text_type = Attr(element, "textType");
    text.label = Attr(element, "label");
    text.quick_info = Attr(element, "quickInfo");
    return text;
}

BwAtomLink ParseAtomLink(const tinyxml2::XMLElement* element) {
    BwAtomLink link;
    link.href = Attr(element, "href");
    link.rel = Attr(element, "rel");
    link.hreflang = Attr(element, "hreflang");
    link.title = Attr(element, "title");
    link.length = Attr(element, "length");
    return link;
}

namespace {

std::optional<BwAdtObjectRef> ObjectRef(const Element* parent, std::string_view tag) {
    const auto* element = FirstChildByLocalName(parent, tag);
    if (element == nullptr) return std::nullopt;
    const auto attr = [element](const char* name) {
        return atom_parser::AttrByLocalName(element, name);
    };
    BwAdtObjectRef ref;
    ref.uri = attr("uri");
    ref.type = attr("type");
    ref.name = attr("name");
    ref.parent_uri = attr("parentUri");
    ref.package_name = attr("packageName");
    ref.description = attr("description");
    return ref;
}

}  // namespace

std::optional<BwTlogoProperties> ParseTlogo(const tinyxml2::XMLElement* parent) {
    const auto* element = FirstChildByLocalName(parent, "tlogoProperties");
    if (element == nullptr) return std::nullopt;
    const auto attr = [element](const char* name) {
        return atom_parser::AttrByLocalName(element, name);
    };
    BwTlogoProperties t;
    t.responsible = attr("responsible");
    t.master_language = attr("masterLanguage");
    t.master_system = attr("masterSystem");
    t.abap_language_version = attr("abapLanguageVersion");
    t.name = attr("name");
    t.changed_at = attr("changedAt");
    t.version = attr("version");
    t.created_at = attr("createdAt");
    t.changed_by = attr("changedBy");
    t.created_by = attr("createdBy");
    t.description = attr("description");
    t.description_text_limit = attr("descriptionTextLimit");
    t.language = attr("language");
    t.info_area = Text(element, "infoArea");
    t.application_component = Text(element, "applicationComponent");
    t.object_version = Text(element, "objectVersion");
    t.object_status = Text(element, "objectStatus");
    t.content_state = Text(element, "contentState");
    t.container_ref = ObjectRef(element, "containerRef");
    t.package_ref = ObjectRef(element, "packageRef");
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (atom_parser::HasLocalName(child, "link")) t.links.push_back(ParseAtomLink(child));
    }
    if (const auto* tmpl = FirstChildByLocalName(element, "adtTemplate")) {
        BwAdtTemplate out;
        out.name = atom_parser::AttrByLocalName(tmpl, "name");
        for (auto* child = tmpl->FirstChildElement(); child != nullptr;
             child = child->NextSiblingElement()) {
            if (!atom_parser::HasLocalName(child, "adtProperty")) continue;
            out.properties.push_back(
                {atom_parser::AttrByLocalName(child, "key"),
                 child->GetText() != nullptr ? child->GetText() : ""});
        }
        t.adt_template = std::move(out);
    }
    return t;
}

void FindUnknownParts(const tinyxml2::XMLElement* root, BwDocument document,
                      BwUnknownParts& unknown, std::map<std::string, std::string>& extra) {
    if (root == nullptr) return;
    UnknownFinder(KnownNamesOf(document), unknown, extra).Visit(root, "", "", {});
}

BwElementDetail ParseBwElement(const tinyxml2::XMLElement* element,
                               const tinyxml2::XMLElement* root) {
    BwElementDetail d;
    d.name = Attr(element, "name");
    d.info_object = Attr(element, "infoObjectName");
    d.description = Description(element);
    d.role = Role(element);
    // Data stores name their key in <keyElement>, structures mark the element.
    d.is_key = IsReferenced(root, "keyElement", d.name) || Attr(element, "key") == "true";
    d.aggregation = Attr(element, "aggregationBehavior");
    d.unit_element = NameFromReference(Text(element, "unitCurrencyElement"));
    d.fixed_unit = Text(element, "fixedUnit");
    d.fixed_currency = Text(element, "fixedCurrency");
    d.base_iobj = Attr(element, "baseInfoObjectName");
    d.time_dependent = Attr(element, "timeDependent") == "true";
    d.conversion_routine = Attr(element, "conversionRoutine");
    d.dimension = NameFromReference(Attr(element, "dimension"));

    const auto* type = FirstChildByLocalName(element, "inlineType");
    d.data_type = Attr(type, "name");
    d.length = xml_utils::AttrIntOr(type, "length", 0);
    d.precision = xml_utils::AttrIntOr(type, "precision", 0);
    d.scale = xml_utils::AttrIntOr(type, "scale", 0);
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (atom_parser::HasLocalName(child, "compoundInfoObject")) {
            if (child->GetText() != nullptr) {
                d.compounding.push_back(NameFromReference(child->GetText()));
            }
        } else if (atom_parser::HasLocalName(child, "link")) {
            d.links.push_back(ParseAtomLink(child));
        } else if (atom_parser::HasLocalName(child, "navigationAttribute")) {
            d.nav_attributes.push_back(NavigationAttribute(child, d.name, d.extra));
        }
    }

    ReadElementOptions(element, d);
    if (d.local_properties) d.decimals = d.local_properties->decimal_places;

    KeepUnknownAttributes(
        element,
        std::initializer_list<std::string_view>{
            "name", "infoObjectName", "aggregationBehavior", "baseInfoObjectName",
            "timeDependent", "conversionRoutine", "dimension", "conversionType",
            "sidDeterminationMode", "sidKeyfigure", "uuid", "associationLastChanged",
            "semanticDescriptionType", "shortDescription", "hidden", "lowerCase",
            "navigationalAttribute", "forcedGroupBy", "stagingOnlyField",
            "useShortDescription", "outputLength", "aggregationCanBeOverwritten",
            "groupedExtraction", "performMasterDataCheck", "aggregationType",
            "defaultAggregationType", "intType", "key", "masterDataCheckObjectName",
            "masterDataCheckObjectType", "transferRoutine", "posit"},
        d.extra);
    // Children read above.
    KeepUnknownChildren(
        element,
        std::initializer_list<std::string_view>{
            "inlineType", "compoundInfoObject", "navigationAttribute", "endUserTexts",
            "description", "descriptions", "unitCurrencyElement", "fixedUnit", "fixedCurrency",
            "associationType", "associationValid", "semantics", "temporalJoinField",
            "Parameter", "restriction", "fieldProperties",
            "localProperties", "consumptionViewProperties", "link"},
        d.extra);
    // Only a key figure can be non-cumulative. SAP also writes the flag on other
    // fields (the time characteristic a stock is rolled up along); what the view
    // says stays in consumption_view_properties.
    d.non_cumulative = d.role == "key_figure" && d.consumption_view_properties &&
                       d.consumption_view_properties->non_cumulative.value_or(false);
    return d;
}

}  // namespace erpl_adt::bw_element

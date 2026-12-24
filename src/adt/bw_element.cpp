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

// A value that is not a boolean or a number stays in `extra` under `key`.
std::optional<bool> Bool(const std::string& value, const std::string& key,
                         std::map<std::string, std::string>& extra) {
    if (value == "true") return true;
    if (value == "false") return false;
    if (!value.empty()) extra[key] = value;
    return std::nullopt;
}

std::optional<int> Int(const std::string& value, const std::string& key,
                       std::map<std::string, std::string>& extra) {
    int number = 0;
    const char* end = value.data() + value.size();
    const auto result = std::from_chars(value.data(), end, number);
    if (result.ec == std::errc() && result.ptr == end) return number;
    if (!value.empty()) extra[key] = value;
    return std::nullopt;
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
    t.length = Int(Attr(type, "length"), prefix + "inlineType@length", extra);
    t.precision = Int(Attr(type, "precision"), prefix + "inlineType@precision", extra);
    t.scale = Int(Attr(type, "scale"), prefix + "inlineType@scale", extra);
    return t;
}

std::optional<BwLocalizedText> LocalizedText(const Element* parent, std::string_view tag) {
    const auto* element = FirstChildByLocalName(parent, tag);
    if (element == nullptr) return std::nullopt;
    BwLocalizedText text;
    text.text_type = Attr(element, "textType");
    text.label = Attr(element, "label");
    text.quick_info = Attr(element, "quickInfo");
    return text;
}

BwAtomLink Link(const Element* element) {
    BwAtomLink link;
    link.href = Attr(element, "href");
    link.rel = Attr(element, "rel");
    link.hreflang = Attr(element, "hreflang");
    link.title = Attr(element, "title");
    link.length = Attr(element, "length");
    return link;
}

// The attributes and simple children of the element itself.
void ReadElementOptions(const Element* element, BwElementDetail& d) {
    const auto attr = [element](const char* name) { return Attr(element, name); };
    const auto flag = [&](const char* name) { return Bool(Attr(element, name), name, d.extra); };
    const auto number = [&](const char* name) { return Int(Attr(element, name), name, d.extra); };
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
    d.posit = attr("posit");

    d.association_type = Text(element, "associationType");
    d.association_valid = Bool(Text(element, "associationValid"), "associationValid", d.extra);
    d.semantics = Text(element, "semantics");
    d.temporal_join_field = Text(element, "temporalJoinField");
    d.fixed_unit_int_value = Attr(FirstChildByLocalName(element, "fixedUnit"), "intValue");
    d.inline_type = InlineType(element, "", d.extra);
    d.description_text = LocalizedText(element, "description");
    d.descriptions = LocalizedText(element, "descriptions");
    d.end_user_texts = LocalizedText(element, "endUserTexts");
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

// Cubes name the attribute alone ("Y", with an <alias> "X__Y"),
// CompositeProviders name it with its characteristic ("X__Y", no alias).
BwNavigationAttribute NavigationAttribute(const Element* element, const std::string& owner) {
    BwNavigationAttribute attribute;
    auto name = Attr(element, "infoObjectName");
    const auto split = name.find("__");
    const auto qualified = split != std::string::npos ? name : owner + "__" + name;
    if (split != std::string::npos) name.erase(0, split + 2);
    attribute.info_object = name;
    attribute.alias = Text(element, "alias");
    if (attribute.alias.empty()) attribute.alias = qualified;
    attribute.description = Label(element, "descriptions");
    attribute.display = Text(FirstChildByLocalName(element, "localProperties"), "display");
    return attribute;
}

// Walks a document and collects what KnownNames does not hold.
class UnknownFinder {
public:
    UnknownFinder(KnownNames known, BwUnknownParts& unknown,
                  std::map<std::string, std::string>& extra)
        : known_(known), unknown_(unknown), extra_(extra) {}

    void Visit(const Element* element, const std::string& path) {
        const std::string tag(atom_parser::LocalName(element->Name()));
        for (auto* attr = element->FirstAttribute(); attr != nullptr; attr = attr->Next()) {
            const std::string_view qualified = attr->Name();
            if (qualified.rfind("xmlns", 0) == 0 || qualified.rfind("xsi:", 0) == 0) continue;
            const std::string name(atom_parser::LocalName(attr->Name()));
            if (Knows(tag + "@" + name)) continue;
            const auto key = path.empty() ? name : path + "@" + name;
            Report(key);
            extra_.emplace(key, attr->Value());
        }
        if (Knows(tag + "/*")) return;
        for (auto* child = element->FirstChildElement(); child != nullptr;
             child = child->NextSiblingElement()) {
            const std::string name(atom_parser::LocalName(child->Name()));
            const auto below = path.empty() ? name : path + "." + name;
            if (Knows(tag + "/" + name)) {
                Visit(child, below);
                continue;
            }
            Report(below);
            std::map<std::string, std::string> values;
            Flatten(child, below, values);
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

void FindUnknownParts(const tinyxml2::XMLElement* root, BwDocument document,
                      BwUnknownParts& unknown, std::map<std::string, std::string>& extra) {
    if (root == nullptr) return;
    UnknownFinder(KnownNamesOf(document), unknown, extra).Visit(root, "");
}

BwElementDetail ParseBwElement(const tinyxml2::XMLElement* element,
                               const tinyxml2::XMLElement* root) {
    BwElementDetail d;
    d.name = Attr(element, "name");
    d.info_object = Attr(element, "infoObjectName");
    d.description = Description(element);
    d.role = Role(element);
    d.is_key = IsReferenced(root, "keyElement", d.name);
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
    const auto* places =
        FirstChildByLocalName(FirstChildByLocalName(element, "localProperties"), "decimalPlaces");
    if (places != nullptr) d.decimals = xml_utils::TextIntOr(places, 0);

    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (atom_parser::HasLocalName(child, "compoundInfoObject")) {
            if (child->GetText() != nullptr) {
                d.compounding.push_back(NameFromReference(child->GetText()));
            }
        } else if (atom_parser::HasLocalName(child, "link")) {
            d.links.push_back(Link(child));
        } else if (atom_parser::HasLocalName(child, "navigationAttribute")) {
            d.nav_attributes.push_back(NavigationAttribute(child, d.name));
        }
    }

    ReadElementOptions(element, d);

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
            "localProperties", "consumptionViewProperties", "link"},
        d.extra);
    const auto* local = FirstChildByLocalName(element, "localProperties");
    KeepUnknownAttributes(local, std::initializer_list<std::string_view>{}, d.extra,
                          "localProperties@");
    KeepUnknownChildren(local,
                        std::initializer_list<std::string_view>{"descriptions", "decimalPlaces"},
                        d.extra, "localProperties.");
    KeepUnknownAttributes(
        FirstChildByLocalName(element, "consumptionViewProperties"),
        std::initializer_list<std::string_view>{"objectType", "nonCumulative"}, d.extra,
        "consumptionViewProperties@");
    // Only a key figure can be non-cumulative. SAP also writes the flag on other
    // fields (the time characteristic a stock is rolled up along): kept raw.
    const auto non_cumulative =
        Attr(FirstChildByLocalName(element, "consumptionViewProperties"), "nonCumulative");
    if (d.role == "key_figure") {
        d.non_cumulative = non_cumulative == "true";
    } else if (!non_cumulative.empty()) {
        d.extra["nonCumulative"] = non_cumulative;
    }
    return d;
}

}  // namespace erpl_adt::bw_element

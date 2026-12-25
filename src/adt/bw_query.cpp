#include <erpl_adt/adt/bw_query.hpp>

#include "mermaid_comment.hpp"
#include "adt_utils.hpp"
#include "bw_element.hpp"
#include "bw_read.hpp"
#include "bw_tree.hpp"
#include "xml_utils.hpp"
#include <erpl_adt/adt/bw_object_path.hpp>
#include <tinyxml2.h>

#include <algorithm>
#include <cctype>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace erpl_adt {

namespace {

std::string ToLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string SanitizeId(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        if (std::isalnum(c) || c == '_' || c == '-') {
            return static_cast<char>(c);
        }
        return '_';
    });
    return value;
}

std::string NormalizeComponentType(const std::string& value) {
    auto upper = value;
    std::transform(upper.begin(), upper.end(), upper.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return upper;
}

bool IsQueryFamilyType(const std::string& type) {
    static const std::set<std::string> kAllowed = {
        "QUERY", "VARIABLE", "RKF", "CKF", "FILTER", "STRUCTURE"};
    return kAllowed.count(type) > 0;
}

std::string DefaultAccept(const std::string& component_type) {
    if (component_type == "QUERY") return "application/vnd.sap.bw.modeling.query-v1_11_0+xml";
    if (component_type == "VARIABLE") return "application/vnd.sap.bw.modeling.variable-v1_10_0+xml";
    if (component_type == "RKF") return "application/vnd.sap.bw.modeling.rkf-v1_10_0+xml";
    if (component_type == "CKF") return "application/vnd.sap.bw.modeling.ckf-v1_10_0+xml";
    if (component_type == "FILTER") return "application/vnd.sap.bw.modeling.filter-v1_9_0+xml";
    if (component_type == "STRUCTURE") return "application/vnd.sap.bw.modeling.structure-v1_9_0+xml";
    return "application/xml";
}

std::vector<std::string> AcceptCandidates(const std::string& component_type,
                                          const std::string& override_content_type) {
    if (!override_content_type.empty()) {
        return {override_content_type};
    }

    // Some BW systems lag one minor media version for query-family subcomponents.
    // Retry with a downgraded vendor media type before falling back to generic XML.
    if (component_type == "QUERY") {
        return {
            "application/vnd.sap.bw.modeling.query-v1_11_0+xml",
            "application/vnd.sap.bw.modeling.query-v1_10_0+xml",
            "application/xml",
        };
    }
    if (component_type == "VARIABLE") {
        return {
            "application/vnd.sap.bw.modeling.variable-v1_10_0+xml",
            "application/vnd.sap.bw.modeling.variable-v1_9_0+xml",
            "application/xml",
        };
    }
    if (component_type == "RKF") {
        return {
            "application/vnd.sap.bw.modeling.rkf-v1_10_0+xml",
            "application/vnd.sap.bw.modeling.rkf-v1_9_0+xml",
            "application/xml",
        };
    }
    if (component_type == "CKF") {
        return {
            "application/vnd.sap.bw.modeling.ckf-v1_10_0+xml",
            "application/vnd.sap.bw.modeling.ckf-v1_9_0+xml",
            "application/xml",
        };
    }
    if (component_type == "FILTER") {
        return {
            "application/vnd.sap.bw.modeling.filter-v1_9_0+xml",
            "application/vnd.sap.bw.modeling.filter-v1_8_0+xml",
            "application/xml",
        };
    }
    if (component_type == "STRUCTURE") {
        return {
            "application/vnd.sap.bw.modeling.structure-v1_9_0+xml",
            "application/vnd.sap.bw.modeling.structure-v1_8_0+xml",
            "application/xml",
        };
    }
    return {DefaultAccept(component_type), "application/xml"};
}

std::string LocalName(const char* name) {
    if (name == nullptr) return "";
    std::string n(name);
    auto pos = n.find(':');
    if (pos != std::string::npos && pos + 1 < n.size()) {
        return n.substr(pos + 1);
    }
    return n;
}

std::string AttrAny(const tinyxml2::XMLElement* element,
                    const char* a,
                    const char* b,
                    const char* c = nullptr) {
    auto value = xml_utils::Attr(element, a);
    if (!value.empty()) return value;
    value = xml_utils::Attr(element, b);
    if (!value.empty()) return value;
    if (c != nullptr) return xml_utils::Attr(element, c);
    return "";
}

const tinyxml2::XMLElement* FirstChildByLocalName(const tinyxml2::XMLElement* element,
                                                  const std::string& local_name) {
    if (element == nullptr) return nullptr;
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (LocalName(child->Name()) == local_name) {
            return child;
        }
    }
    return nullptr;
}

std::string ChildAttrByLocalName(const tinyxml2::XMLElement* element,
                                 const std::string& child_local_name,
                                 const char* attr_name) {
    auto* child = FirstChildByLocalName(element, child_local_name);
    if (!child) return "";
    return xml_utils::Attr(child, attr_name);
}

std::string ChildTextByLocalName(const tinyxml2::XMLElement* element,
                                 const std::string& child_local_name) {
    auto* child = FirstChildByLocalName(element, child_local_name);
    if (!child || child->GetText() == nullptr) return "";
    return child->GetText();
}

void CollectAttributes(const tinyxml2::XMLElement* element,
                       std::map<std::string, std::string>& out) {
    if (element == nullptr) return;
    for (auto* attr = element->FirstAttribute(); attr != nullptr; attr = attr->Next()) {
        if (attr->Name() == nullptr || attr->Value() == nullptr) continue;
        out[attr->Name()] = attr->Value();
    }
}

std::string NormalizeTypeToken(const std::string& raw) {
    auto token = raw;
    const auto pos = token.find(':');
    if (pos != std::string::npos && pos + 1 < token.size()) {
        token = token.substr(pos + 1);
    }
    std::transform(token.begin(), token.end(), token.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return token;
}

void AddReferenceDedup(std::vector<BwQueryComponentRef>& refs,
                       std::set<std::string>& seen,
                       BwQueryComponentRef ref) {
    if (ref.name.empty()) return;
    const auto key = ref.type + "|" + ref.role + "|" + ref.name;
    if (seen.count(key) > 0) return;
    seen.insert(key);
    refs.push_back(std::move(ref));
}

void CollectReferencesRecursive(const tinyxml2::XMLElement* element,
                                std::vector<BwQueryComponentRef>& refs) {
    if (element == nullptr) return;

    const auto local = LocalName(element->Name());
    if (local == "member" || local == "reference" || local == "component" ||
        local == "element") {
        BwQueryComponentRef ref;
        ref.name = AttrAny(element, "name", "objectName", "compid");
        ref.type = AttrAny(element, "type", "objectType", "subType");
        ref.role = AttrAny(element, "role", "usage", "kind");
        CollectAttributes(element, ref.attributes);
        if (!ref.name.empty()) {
            refs.push_back(std::move(ref));
        }
    }

    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        CollectReferencesRecursive(child, refs);
    }
}

// Builds a GUID -> readable-name index over the whole document (any element
// with an `id` attribute) so FormulaMemberOperand's `member="<guid>"` cross-
// references — which point at another subcomponent's own `id`, not a name —
// can be resolved to something human-readable. Best-effort: unresolvable
// GUIDs are rendered verbatim by the caller, not treated as an error.
void BuildIdIndex(const tinyxml2::XMLElement* element,
                  std::map<std::string, std::string>& out) {
    if (element == nullptr) return;
    const auto id = xml_utils::Attr(element, "id");
    if (!id.empty()) {
        auto name = AttrAny(element, "technicalName", "infoObjectName", "infoObject");
        if (name.empty()) {
            if (auto* desc = FirstChildByLocalName(element, "description")) {
                name = xml_utils::Attr(desc, "value");
            }
        }
        if (!name.empty()) {
            out.emplace(id, name);  // first occurrence wins
        }
    }
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        BuildIdIndex(child, out);
    }
}

// How tightly an infix operator binds. 0: an operator whose precedence is not
// known (e.g. "%A"), which is always bracketed when nested.
int Precedence(const std::string& code) {
    static const std::map<std::string, int> kPrecedence = {
        {"OR", 1}, {"XOR", 1}, {"AND", 2}, {"=", 3},  {"==", 3}, {"<>", 3},
        {"<", 3},  {">", 3},   {"<=", 3},  {">=", 3}, {"+", 4},  {"-", 4},
        {"*", 5},  {"/", 5},   {"**", 6}};
    const auto it = kPrecedence.find(code);
    return it == kPrecedence.end() ? 0 : it->second;
}

// Whether the infix operand `child` of the operator `parent` needs brackets to
// keep the grouping of the tree.
bool NeedsBrackets(const std::string& parent, const std::string& child, bool right) {
    const int outer = Precedence(parent);
    const int inner = Precedence(child);
    if (outer == 0 || inner == 0 || inner < outer) return true;
    if (inner > outer) return false;
    if (parent == "**" || outer == Precedence("=")) return true;
    // a - (b + c), a / (b * c); a + (b + c) reads the same without.
    return right && !(parent == child && (parent == "+" || parent == "*" ||
                                          parent == "AND" || parent == "OR"));
}

bool IsInfixToken(const tinyxml2::XMLElement* token) {
    return NormalizeTypeToken(AttrAny(token, "xsi:type", "type")) == "FORMULAINFIXOPERATOR";
}

// A sign binds less than **: without brackets -2 ** 2 reads as -(2 ** 2).
bool IsSigned(const tinyxml2::XMLElement* token, const std::string& rendered) {
    return NormalizeTypeToken(AttrAny(token, "xsi:type", "type")) == "FORMULASIGNOPERATOR" ||
           (!rendered.empty() && (rendered[0] == '-' || rendered[0] == '+'));
}

// Recursively renders a Qry:formulaToken/Qry:childToken operator tree (a
// calculated key figure's definition) into a human-readable infix string,
// e.g. "0TCTDURTION / 0TCTSTAUIK". Token vocabulary confirmed against real
// captured traffic (test/testdata/bw/bw_object_query_ckf.xml): infix binary
// operators, prefix/sign unary operators, InfoObject/member/constant leaves.
// An unrecognized token shape renders as its own type name rather than
// silently dropping data — this is a best-effort renderer, not a full
// formula-language parser.
std::string RenderFormulaToken(const tinyxml2::XMLElement* token,
                               const std::map<std::string, std::string>& id_index) {
    if (token == nullptr) return "";
    const auto type = NormalizeTypeToken(AttrAny(token, "xsi:type", "type"));

    if (type == "FORMULAIOBJECTOPERAND") {
        return xml_utils::Attr(token, "infoObject");
    }
    if (type == "FORMULACONSTANT") {
        return xml_utils::Attr(token, "value");
    }
    if (type == "FORMULAMEMBEROPERAND") {
        const auto member_id = xml_utils::Attr(token, "member");
        const auto it = id_index.find(member_id);
        return it != id_index.end() ? it->second : ("member:" + member_id);
    }

    std::vector<const tinyxml2::XMLElement*> children;
    for (auto* child = token->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (LocalName(child->Name()) == "childToken") children.push_back(child);
    }
    const auto code = xml_utils::Attr(token, "code");

    if (type == "FORMULAINFIXOPERATOR" && children.size() == 2) {
        std::string operands[2];
        for (size_t i = 0; i < 2; ++i) {
            operands[i] = RenderFormulaToken(children[i], id_index);
            if ((IsInfixToken(children[i]) &&
                 NeedsBrackets(code, xml_utils::Attr(children[i], "code"), i == 1)) ||
                (code == "**" && !IsInfixToken(children[i]) &&
                 IsSigned(children[i], operands[i]))) {
                operands[i] = "(" + operands[i] + ")";
            }
        }
        return operands[0] + " " + code + " " + operands[1];
    }
    if ((type == "FORMULAPREFIXOPERATOR" || type == "FORMULASIGNOPERATOR") &&
        !children.empty()) {
        std::string arguments;
        for (const auto* child : children) {
            if (!arguments.empty()) arguments += ", ";
            arguments += RenderFormulaToken(child, id_index);
        }
        return code + "(" + arguments + ")";
    }
    return type.empty() ? "?" : type;
}

// "0DAT" with fromShift="-2" means two days before the variable's value.
std::string WithShift(std::string text, const std::string& shift) {
    if (shift.empty() || shift == "0") return text;
    const bool negative = shift[0] == '-';
    const bool signed_value = negative || shift[0] == '+';
    return text + (negative ? " - " : " + ") + shift.substr(signed_value ? 1 : 0);
}

// The offset to a variable's value on one side of a token, "" if there is none.
// A variable token has `shift` for the lower bound; a range has `fromShift`.
std::string ShiftOf(const tinyxml2::XMLElement* token, const std::string& side) {
    auto shift = xml_utils::Attr(token, (side + "Shift").c_str());
    if (shift.empty() && side == "from") shift = xml_utils::Attr(token, "shift");
    return shift == "0" ? "" : shift;
}

// One side (from/to) of a Qry:SelectionRange token: the key. A variable is named
// by its technical name; some captures carry only its GUID in Qry:value.
std::string TokenValue(const tinyxml2::XMLElement* token, const std::string& side,
                       const std::map<std::string, std::string>& id_index) {
    auto* value_el = FirstChildByLocalName(token, (side + "Value").c_str());
    auto text = ChildTextByLocalName(value_el, "value");
    const auto variable = id_index.find(ChildTextByLocalName(value_el, "variable"));
    if (variable != id_index.end()) text = variable->second;
    return WithShift(std::move(text), ShiftOf(token, side));
}

// The text SAP shows for the key of one side of a token. Empty if it adds
// nothing, or if the side is a variable or a shifted value, which it would not
// describe.
std::string TokenText(const tinyxml2::XMLElement* token, const std::string& side) {
    auto* value_el = FirstChildByLocalName(token, (side + "Value").c_str());
    const auto shift = xml_utils::Attr(token, (side + "Shift").c_str());
    if (!ChildTextByLocalName(value_el, "variable").empty() ||
        (!shift.empty() && shift != "0")) {
        return "";
    }
    const auto text = xml_utils::Attr(token, (side + "ValueDesc").c_str());
    return text == ChildTextByLocalName(value_el, "value") ? "" : text;
}

// 1514 "Berlin"
std::string WithText(std::string key, const std::string& text) {
    if (!text.empty()) key += " \"" + text + "\"";
    return key;
}

// The two ends of an interval shifted differently, such as the last 12 months up
// to the variable's month: `toShift` differs from the offset of the lower end.
bool IsShiftedInterval(const tinyxml2::XMLElement* token) {
    const auto* from = FirstChildByLocalName(token, "fromValue");
    const bool variable = !xml_utils::Attr(token, "variable").empty() ||
                          !ChildTextByLocalName(from, "variable").empty();
    const auto op = xml_utils::Attr(token, "operator");
    return variable && (op.empty() || op == "Equal") && token->Attribute("toShift") != nullptr &&
           ShiftOf(token, "to") != ShiftOf(token, "from");
}

// An offset that is itself a variable.
std::string ShiftVariableNote(const tinyxml2::XMLElement* token,
                              const std::map<std::string, std::string>& id_index) {
    std::string note;
    for (const char* name : {"shiftVariable", "fromShiftVariable", "toShiftVariable"}) {
        const auto id = xml_utils::Attr(token, name);
        if (id.empty()) continue;
        const auto it = id_index.find(id);
        note += " shifted by " + (it != id_index.end() ? it->second : "variable:" + id);
    }
    return note;
}

struct RenderedSelection {
    std::string text;       // value, or comparison such as "> 10"
    bool is_value = false;  // plain value: needs "=" or "IN" in front
};

// Operators seen on a live system: Equal, Between, GreaterThan, GreaterEqual,
// LessThan, LessEqual. Any other one is printed by name — reading it as
// equality would invert or widen the selection.
RenderedSelection RenderSelectionToken(
    const tinyxml2::XMLElement* token,
    const std::map<std::string, std::string>& id_index) {
    std::string from;
    const auto variable_id = xml_utils::Attr(token, "variable");
    if (!variable_id.empty()) {  // Qry:SelectionVariable
        const auto it = id_index.find(variable_id);
        from = it != id_index.end() ? it->second : "variable:" + variable_id;
        from = WithShift(std::move(from), ShiftOf(token, "from"));
    } else {
        from = TokenValue(token, "from", id_index);
    }
    if (from.empty()) from = "''";
    if (variable_id.empty()) from = WithText(std::move(from), TokenText(token, "from"));
    if (xml_utils::Attr(token, "selectionType") == "nodes") from = "node " + from;
    from += ShiftVariableNote(token, id_index);

    const auto op = xml_utils::Attr(token, "operator");
    if (IsShiftedInterval(token)) {
        // The same variable at the other offset.
        const auto shift = ShiftOf(token, "from");
        auto name = from;
        if (!shift.empty()) {
            const auto offset = WithShift("", shift);
            const auto at = name.find(offset);
            if (at != std::string::npos) name.erase(at, offset.size());
        }
        return {"BETWEEN " + from + " AND " + WithShift(name, ShiftOf(token, "to")), false};
    }
    if (op.empty() || op == "Equal") return {from, true};
    if (op == "Between") {
        const auto to = TokenValue(token, "to", id_index);
        return {"BETWEEN " + from + " AND " +
                    (to.empty() ? from : WithText(to, TokenText(token, "to"))),
                false};
    }
    static const std::map<std::string, std::string> kSymbols = {
        {"GreaterThan", ">"}, {"GreaterEqual", ">="},
        {"LessThan", "<"},    {"LessEqual", "<="}};
    const auto symbol = kSymbols.find(op);
    return {(symbol != kSymbols.end() ? symbol->second : op) + " " + from, false};
}

std::string JoinSelections(const std::vector<RenderedSelection>& selections) {
    std::string out;
    for (const auto& selection : selections) {
        if (!out.empty()) out += ", ";
        out += selection.text;
    }
    return out;
}

// Renders all Qry:tokens of one characteristic. `field` is put in front of
// each condition ("0TCTBWOTYPE = AINX"); with an empty field a single value
// stands alone ("AINX"). Included tokens are alternatives, excluded ones are
// taken away from them. keyFigure tokens are no filter values and skipped.
std::string RenderSelections(const tinyxml2::XMLElement* parent,
                             const std::string& field,
                             const std::map<std::string, std::string>& id_index) {
    std::vector<RenderedSelection> included;
    std::vector<RenderedSelection> excluded;
    for (auto* token = parent->FirstChildElement(); token != nullptr;
         token = token->NextSiblingElement()) {
        if (LocalName(token->Name()) != "tokens") continue;
        if (xml_utils::Attr(token, "selectionType") == "keyFigure") continue;
        auto& list = xml_utils::Attr(token, "exclude") == "true" ? excluded : included;
        list.push_back(RenderSelectionToken(token, id_index));
    }

    const std::string prefix = field.empty() ? "" : field + " ";
    std::string out;
    if (included.size() == 1) {
        const bool needs_equals = included[0].is_value && !field.empty();
        out = prefix + (needs_equals ? "= " : "") + included[0].text;
    } else if (included.size() > 1) {
        out = prefix + "IN (" + JoinSelections(included) + ")";
    }
    if (!excluded.empty()) {
        if (!out.empty()) out += " AND ";
        out += prefix + "NOT IN (" + JoinSelections(excluded) + ")";
    }
    return out;
}

// Renders a Qry:member[xsi:type=MemberSelection] (a restricted key figure's
// definition) into a human-readable restriction string, e.g.
// "0TCTLPROOCC WHERE 0TCTBWOTYPE = AINX". The base key figure is a token with
// selectionType="keyFigure", or a SelectionTokenForComponent that points at
// another restricted/calculated key figure; every other group is a
// characteristic restriction. Shape confirmed against captured queries.
std::string RenderRestriction(const tinyxml2::XMLElement* member_selection,
                              const std::map<std::string, std::string>& id_index) {
    if (member_selection == nullptr) return "";
    std::string base_key_figure;
    std::vector<std::string> restrictions;
    for (auto* group = member_selection->FirstChildElement(); group != nullptr;
         group = group->NextSiblingElement()) {
        if (LocalName(group->Name()) != "groups") continue;
        auto* first = FirstChildByLocalName(group, "tokens");
        if (first == nullptr) continue;

        const auto component = xml_utils::Attr(first, "component");
        if (!component.empty()) {
            const auto it = id_index.find(component);
            base_key_figure = it != id_index.end() ? it->second : "component:" + component;
        } else if (xml_utils::Attr(first, "selectionType") == "keyFigure") {
            base_key_figure = TokenValue(first, "from", id_index);
        } else {
            auto restriction = RenderSelections(
                group, xml_utils::Attr(group, "infoObject"), id_index);
            if (!restriction.empty()) restrictions.push_back(std::move(restriction));
        }
    }
    if (base_key_figure.empty()) return "";
    if (restrictions.empty()) return base_key_figure;
    std::string out = base_key_figure + " WHERE ";
    for (size_t i = 0; i < restrictions.size(); ++i) {
        if (i > 0) out += " AND ";
        out += restrictions[i];
    }
    return out;
}

std::optional<BwExceptionAggregation> ReadExceptionAggregation(
    const tinyxml2::XMLElement* member) {
    const auto* element = FirstChildByLocalName(member, "exceptionAggregation");
    if (element == nullptr) return std::nullopt;
    BwExceptionAggregation aggregation;
    aggregation.type = xml_utils::Attr(element, "type");
    if (aggregation.type.empty()) return std::nullopt;
    aggregation.exclude = xml_utils::Attr(element, "exclude") == "true";
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (LocalName(child->Name()) != "referenceCharacteristic") continue;
        const std::string name = child->GetText() != nullptr ? child->GetText() : "";
        // "0" stands for no reference characteristic.
        if (!name.empty() && name != "0") aggregation.ref_characteristics.push_back(name);
    }
    if (!aggregation.ref_characteristics.empty()) {
        aggregation.ref_characteristic = aggregation.ref_characteristics.front();
    }
    return aggregation;
}

// The same conditions RenderSelections writes as text, as data.
std::vector<BwQuerySelection> ReadSelections(
    const tinyxml2::XMLElement* parent, const std::map<std::string, std::string>& id_index) {
    std::vector<BwQuerySelection> selections;
    for (auto* token = parent->FirstChildElement(); token != nullptr;
         token = token->NextSiblingElement()) {
        if (LocalName(token->Name()) != "tokens") continue;
        if (xml_utils::Attr(token, "selectionType") == "keyFigure") continue;
        BwQuerySelection selection;
        selection.op = xml_utils::Attr(token, "operator");
        if (selection.op.empty()) selection.op = "Equal";
        selection.exclude = xml_utils::Attr(token, "exclude") == "true";
        const auto variable_id = xml_utils::Attr(token, "variable");
        if (!variable_id.empty()) {
            const auto it = id_index.find(variable_id);
            selection.low = it != id_index.end() ? it->second : "variable:" + variable_id;
            selection.low = WithShift(std::move(selection.low), ShiftOf(token, "from"));
            selection.variable = true;
        } else {
            selection.low = TokenValue(token, "from", id_index);
            selection.low_text = TokenText(token, "from");
            selection.variable =
                !ChildTextByLocalName(FirstChildByLocalName(token, "fromValue"), "variable")
                     .empty();
        }
        selection.low_shift = ShiftOf(token, "from");
        if (selection.op == "Between") {
            selection.high = TokenValue(token, "to", id_index);
            selection.high_text = TokenText(token, "to");
            selection.high_shift = ShiftOf(token, "to");
        } else if (IsShiftedInterval(token)) {
            selection.op = "Between";
            auto name = selection.low;
            const auto offset = WithShift("", selection.low_shift);
            const auto at = offset.empty() ? std::string::npos : name.rfind(offset);
            if (at != std::string::npos) name.erase(at);
            selection.high = WithShift(std::move(name), ShiftOf(token, "to"));
            selection.high_shift = ShiftOf(token, "to");
        }
        selections.push_back(std::move(selection));
    }
    return selections;
}

// A Qry:member that defines a key figure: a formula or a restriction.
BwQueryMember ReadMember(const tinyxml2::XMLElement* member,
                         const std::map<std::string, std::string>& id_index) {
    BwQueryMember result;
    result.id = xml_utils::Attr(member, "id");
    result.name = xml_utils::Attr(member, "technicalName");
    if (result.name.empty()) {
        result.name =
            ChildTextByLocalName(FirstChildByLocalName(member, "defaultHint"), "value");
    }
    result.description = ChildAttrByLocalName(member, "description", "value");

    const auto type = NormalizeTypeToken(AttrAny(member, "xsi:type", "type"));
    if (type == "MEMBERFORMULA") {
        result.kind = "formula";
        if (auto* def = FirstChildByLocalName(member, "formulaDefinition")) {
            if (auto* token = FirstChildByLocalName(def, "formulaToken")) {
                result.formula = RenderFormulaToken(token, id_index);
            }
        }
    } else if (type == "MEMBERSELECTION") {
        result.kind = "selection";
        result.formula = RenderRestriction(member, id_index);
        for (auto* group = member->FirstChildElement(); group != nullptr;
             group = group->NextSiblingElement()) {
            if (LocalName(group->Name()) != "groups") continue;
            auto* first = FirstChildByLocalName(group, "tokens");
            if (first == nullptr) continue;
            const auto component = xml_utils::Attr(first, "component");
            if (!component.empty()) {
                const auto it = id_index.find(component);
                result.key_figure =
                    it != id_index.end() ? it->second : "component:" + component;
            } else if (xml_utils::Attr(first, "selectionType") == "keyFigure") {
                result.key_figure = TokenValue(first, "from", id_index);
            } else {
                BwQueryRestriction restriction;
                restriction.characteristic = xml_utils::Attr(group, "infoObject");
                restriction.selections = ReadSelections(group, id_index);
                if (!restriction.selections.empty()) {
                    result.restrictions.push_back(std::move(restriction));
                }
            }
        }
    } else {
        result.kind = ToLower(type);
    }

    if (const auto* calculation = FirstChildByLocalName(member, "calculation")) {
        bw_element::Flatten(calculation, "calculation", result.calculation);
    }
    for (const char* name : {"currencyConversion", "unitConversion", "currency", "unit"}) {
        if (const auto* conversion = FirstChildByLocalName(member, name)) {
            bw_element::Flatten(conversion, name, result.conversions);
        }
    }

    // Exception aggregation changes totals, so it is part of the readable form
    // too, although it is not part of the formula.
    result.exception_aggregation = ReadExceptionAggregation(member);
    if (result.exception_aggregation) {
        std::string suffix = " [exception: " + result.exception_aggregation->type;
        if (!result.exception_aggregation->ref_characteristic.empty()) {
            suffix += " by " + result.exception_aggregation->ref_characteristic;
        }
        result.formula += suffix + "]";
    }
    return result;
}

void AddExceptionAttributes(const std::optional<BwExceptionAggregation>& aggregation,
                            std::map<std::string, std::string>& attributes) {
    if (!aggregation) return;
    attributes["exception_aggregation"] = aggregation->type;
    if (!aggregation->ref_characteristic.empty()) {
        attributes["exception_ref_characteristic"] = aggregation->ref_characteristic;
    }
}

// Structure members defined in place, in document order.
void CollectMembers(const tinyxml2::XMLElement* element,
                    const std::map<std::string, std::string>& id_index,
                    std::vector<BwQueryMember>& members) {
    for (auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (LocalName(child->Name()) == "members") {
            members.push_back(ReadMember(child, id_index));
        }
        CollectMembers(child, id_index, members);
    }
}

bool IsKeyFigureComponent(const std::string& type) {
    return type == "CALCULATEDMEASURE" || type == "RESTRICTEDMEASURE";
}

// The element below `element` with this id, or null.
const tinyxml2::XMLElement* FindById(const tinyxml2::XMLElement* element,
                                     const std::string& id) {
    if (xml_utils::Attr(element, "id") == id) return element;
    for (const auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (const auto* found = FindById(child, id)) return found;
    }
    return nullptr;
}

// A structure element an exception is defined on.
BwQueryExceptionCell ReadExceptionCell(const tinyxml2::XMLElement* root, const std::string& id,
                                       const std::map<std::string, std::string>& id_index) {
    BwQueryExceptionCell cell;
    cell.id = id;
    if (const auto* element = FindById(root, id)) {
        const auto member = ReadMember(element, id_index);
        cell.name = member.description.empty() ? member.name : member.description;
        cell.key_figure = member.key_figure;
    }
    if (cell.name.empty()) {
        const auto it = id_index.find(id);
        if (it != id_index.end()) cell.name = it->second;
    }
    return cell;
}

// "Critical1" -> critical, 1. The alert levels of BEx are numbered 1 to 9:
// good 1-3, critical 4-6, bad 7-9.
void ReadAlertLevel(const std::string& level, BwQueryAlert& alert) {
    alert.level = level;
    const auto digit = level.find_first_of("0123456789");
    if (digit == std::string::npos || digit + 1 != level.size()) return;
    const auto name = ToLower(level.substr(0, digit));
    const int base = name == "good" ? 0 : name == "critical" ? 3 : name == "bad" ? 6 : -1;
    const int grade = level[digit] - '0';
    if (base < 0 || grade < 1 || grade > 3) return;
    alert.severity = name;
    alert.grade = grade;
    alert.rank = base + grade;
    alert.color = name == "good" ? "green" : name == "critical" ? "yellow" : "red";
}

BwQueryException ReadException(const tinyxml2::XMLElement* root,
                               const tinyxml2::XMLElement* element,
                               const std::map<std::string, std::string>& id_index) {
    BwQueryException result;
    result.id = xml_utils::Attr(element, "id");
    result.description = ChildAttrByLocalName(element, "description", "value");
    result.active = xml_utils::Attr(element, "active") != "false";
    result.affects_data_cells = xml_utils::Attr(element, "affectsDataCells") == "true";
    result.affects_characteristic_cells = xml_utils::Attr(element, "affectsChaCells") == "true";
    result.other_characteristics = xml_utils::Attr(element, "affectsChasNotListed");
    for (const auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        const auto name = LocalName(child->Name());
        if (name.rfind("definedCell", 0) == 0) {
            const auto id = ChildTextByLocalName(child, "member");
            if (!id.empty()) result.key_figures.push_back(ReadExceptionCell(root, id, id_index));
        } else if (name == "tokens") {
            BwQueryAlert alert;
            ReadAlertLevel(xml_utils::Attr(child, "alertLevel"), alert);
            alert.op = xml_utils::Attr(child, "operator");
            if (alert.op.empty()) alert.op = "Equal";
            alert.low = TokenValue(child, "from", id_index);
            // "#" stands for no bound.
            if (alert.op == "Between") {
                alert.high = TokenValue(child, "to", id_index);
                if (alert.high == "#") alert.high.clear();
            }
            if (alert.low == "#") alert.low.clear();
            result.levels.push_back(std::move(alert));
        }
    }
    return result;
}

void CollectQueryResourceReferences(const tinyxml2::XMLElement* root,
                                    BwQueryComponentDetail& detail) {
    if (root == nullptr) return;
    std::set<std::string> seen;
    for (const auto& ref : detail.references) {
        seen.insert(ref.type + "|" + ref.role + "|" + ref.name);
    }

    std::map<std::string, std::string> id_index;
    BuildIdIndex(root, id_index);

    // Subcomponents (variables/rkf/ckf/filter/structure etc.).
    for (auto* sub = root->FirstChildElement(); sub != nullptr;
         sub = sub->NextSiblingElement()) {
        if (LocalName(sub->Name()) != "subComponents") continue;
        BwQueryComponentRef ref;
        ref.name = AttrAny(sub, "technicalName", "adtCore:name", "name");
        ref.type = NormalizeTypeToken(AttrAny(sub, "xsi:type", "type"));
        ref.role = "subcomponent";
        CollectAttributes(sub, ref.attributes);
        if (IsKeyFigureComponent(ref.type)) {
            if (auto* member = FirstChildByLocalName(sub, "member")) {
                auto definition = ReadMember(member, id_index);
                if (!definition.formula.empty()) {
                    ref.attributes["formula"] = definition.formula;
                }
                AddExceptionAttributes(definition.exception_aggregation, ref.attributes);
                ref.key_figure = std::move(definition.key_figure);
                ref.restrictions = std::move(definition.restrictions);
                ref.exception_aggregation = std::move(definition.exception_aggregation);
                ref.calculation = std::move(definition.calculation);
                ref.conversions = std::move(definition.conversions);
            }
        } else if (ref.type.find("VARIABLE") != std::string::npos) {
            // Variable semantics (procType/inputType/represents/default) live
            // as child elements of the subComponents entry itself, not
            // attributes — CollectAttributes above only reads own-attributes
            // and misses all of these. Composed into the same reused
            // "formula" slot as the CKF/RKF branch above, e.g.
            // "SAPExit, optional". The default is what <defaultValues> selects;
            // <defaultHint> is SAP's type hint ("1", "0000") and no value of the
            // characteristic.
            std::vector<std::string> parts;
            auto proc_type = ChildTextByLocalName(sub, "procType");
            if (!proc_type.empty()) parts.push_back(proc_type);
            auto input_type = ChildTextByLocalName(sub, "inputType");
            if (!input_type.empty()) {
                std::string lower = input_type;
                std::transform(lower.begin(), lower.end(), lower.begin(),
                               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                parts.push_back(lower);
            }
            auto represents = ChildTextByLocalName(sub, "represents");
            if (!represents.empty()) parts.push_back(represents);
            if (auto* defaults = FirstChildByLocalName(sub, "defaultValues")) {
                std::string values;
                for (auto* selections = defaults->FirstChildElement(); selections != nullptr;
                     selections = selections->NextSiblingElement()) {
                    const auto one = RenderSelections(selections, "", id_index);
                    if (one.empty()) continue;
                    if (!values.empty()) values += ", ";
                    values += one;
                }
                if (!values.empty()) {
                    ref.attributes["default_values"] = values;
                    parts.push_back("default: " + values);
                }
            }
            const auto hint = ChildTextByLocalName(
                FirstChildByLocalName(sub, "defaultHint"), "value");
            if (!hint.empty()) ref.attributes["default_hint"] = hint;
            if (!parts.empty()) {
                std::string joined;
                for (size_t i = 0; i < parts.size(); ++i) {
                    if (i > 0) joined += ", ";
                    joined += parts[i];
                }
                ref.attributes["formula"] = joined;
            }
        }
        AddReferenceDedup(detail.references, seen, std::move(ref));
    }

    auto* main = FirstChildByLocalName(root, "mainComponent");
    if (!main) return;

    if (IsKeyFigureComponent(NormalizeTypeToken(AttrAny(main, "xsi:type", "type")))) {
        if (auto* member = FirstChildByLocalName(main, "member")) {
            auto definition = ReadMember(member, id_index);
            definition.name = detail.name;
            AddExceptionAttributes(definition.exception_aggregation, detail.attributes);
            detail.definition = std::move(definition);
        }
    }
    CollectMembers(main, id_index, detail.members);
    for (auto* child = main->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (LocalName(child->Name()) != "exceptions") continue;
        detail.exceptions.push_back(ReadException(root, child, id_index));
    }

    // Dimension-style nodes on rows/columns/free.
    for (auto* child = main->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        const auto lname = LocalName(child->Name());
        if (lname == "rows" || lname == "columns" || lname == "free") {
            BwQueryComponentRef ref;
            ref.name = AttrAny(child, "infoObjectName", "technicalName", "name");
            ref.type = "DIMENSION";
            ref.role = lname;
            CollectAttributes(child, ref.attributes);
            AddReferenceDedup(detail.references, seen, std::move(ref));
        }
    }

    // Filter selections + member hints.
    std::function<void(const tinyxml2::XMLElement*)> walk =
        [&](const tinyxml2::XMLElement* element) {
            if (!element) return;
            const auto lname = LocalName(element->Name());

            if (lname == "selections") {
                BwQueryComponentRef ref;
                ref.name = AttrAny(element, "infoObject", "infoObjectName", "name");
                ref.type = "FILTER_FIELD";
                ref.role = "filter";
                CollectAttributes(element, ref.attributes);
                auto values = RenderSelections(element, "", id_index);
                if (!values.empty()) ref.attributes["formula"] = values;
                AddReferenceDedup(detail.references, seen, std::move(ref));
            } else if (lname == "tokens") {
                // Key figure selections: <tokens selectionType="keyFigure">
                //   <fromValue><value>0D_NW_NETV</value></fromValue>
                const auto* sel_type_attr = element->Attribute("selectionType");
                const std::string sel_type = sel_type_attr ? sel_type_attr : "";
                if (sel_type == "keyFigure") {
                    auto* fv = FirstChildByLocalName(element, "fromValue");
                    BwQueryComponentRef ref;
                    ref.name = ChildTextByLocalName(fv, "value");
                    ref.type = "KEY_FIGURE";
                    ref.role = "key_figure";
                    CollectAttributes(element, ref.attributes);
                    AddReferenceDedup(detail.references, seen, std::move(ref));
                }
            } else if (lname == "members") {
                BwQueryComponentRef ref;
                auto* default_hint = FirstChildByLocalName(element, "defaultHint");
                ref.name = ChildTextByLocalName(default_hint, "value");
                ref.type = "MEMBER";
                ref.role = "member";
                CollectAttributes(element, ref.attributes);
                AddReferenceDedup(detail.references, seen, std::move(ref));
            }

            for (auto* child = element->FirstChildElement(); child != nullptr;
                 child = child->NextSiblingElement()) {
                walk(child);
            }
        };
    walk(main);
}

}  // namespace

namespace {

// The <entityProperties> that describe the component called `name`.
const tinyxml2::XMLElement* FindEntityProperties(const tinyxml2::XMLElement* element,
                                                 const std::string& name) {
    const std::string_view qualified = element->Name();
    const auto colon = qualified.rfind(':');
    const auto local = colon == std::string_view::npos ? qualified : qualified.substr(colon + 1);
    if (local == "entityProperties" &&
        atom_parser::AttrByLocalName(element, "name") == name) {
        return element;
    }
    for (const auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        if (const auto* found = FindEntityProperties(child, name)) return found;
    }
    return nullptr;
}

}  // namespace

Result<BwQueryComponentDetail, Error> BwReadQueryComponent(
    IAdtSession& session,
    const std::string& component_type_raw,
    const std::string& name,
    const std::string& version,
    const std::string& content_type) {
    const auto component_type = NormalizeComponentType(component_type_raw);
    if (!IsQueryFamilyType(component_type)) {
        return Result<BwQueryComponentDetail, Error>::Err(Error{
            "BwReadQueryComponent",
            "",
            std::nullopt,
            "Unsupported query component type: " + component_type_raw,
            std::nullopt,
            ErrorCategory::Validation});
    }
    if (name.empty()) {
        return Result<BwQueryComponentDetail, Error>::Err(Error{
            "BwReadQueryComponent",
            "",
            std::nullopt,
            "Component name must not be empty",
            std::nullopt,
            ErrorCategory::Validation});
    }

    // Each component type has its own route (/ckf/, /rkf/, /variable/, ...) and
    // media type. /query/ refuses the types of the others with HTTP 415.
    const auto path = BwObjectPath(component_type, name, version);
    std::string media_type;
    auto xml = bw_read::GetXml(session, path,
                               bw_read::Accepts(session, component_type, content_type,
                                                AcceptCandidates(component_type, "")),
                               "BwReadQueryComponent", "BW query component",
                               component_type + " " + name, &media_type);
    if (xml.IsErr()) {
        return Result<BwQueryComponentDetail, Error>::Err(std::move(xml).Error());
    }

    tinyxml2::XMLDocument doc;
    if (auto parse_error = adt_utils::ParseXmlOrError(
            doc, xml.Value(), "BwReadQueryComponent", path,
            "Failed to parse BW query component XML")) {
        return Result<BwQueryComponentDetail, Error>::Err(std::move(*parse_error));
    }

    auto* root = doc.RootElement();
    if (!root) {
        return Result<BwQueryComponentDetail, Error>::Err(Error{
            "BwReadQueryComponent", path, std::nullopt,
            "Empty query component response", std::nullopt, ErrorCategory::NotFound});
    }

    // After raw_xml is taken: SAP escapes the line breaks of its labels twice.
    adt_utils::DecodeEscapedReferences(root);

    BwQueryComponentDetail detail;
    detail.component_type = component_type;
    detail.media_type = media_type;
    detail.raw_xml = xml.Value();
    detail.header = bw_element::ReadHeader(root);
    detail.name = name;
    // A query document has no tlogoProperties: the component's own entity
    // properties say who created and changed it.
    if (detail.header.changed_by.empty()) {
        if (const auto* own = FindEntityProperties(root, name)) {
            detail.header.created_by = atom_parser::AttrByLocalName(own, "createdBy");
            detail.header.created_at = atom_parser::AttrByLocalName(own, "createdAt");
            detail.header.changed_by = atom_parser::AttrByLocalName(own, "changedBy");
            detail.header.changed_at = atom_parser::AttrByLocalName(own, "changedAt");
        }
    }
    detail.description = xml_utils::AttrAny(root, "description", "objectDesc");
    detail.info_provider = AttrAny(root, "infoProvider", "provider", "infoprovider");
    detail.info_provider_type = AttrAny(root, "infoProviderType", "providerType", "infoproviderType");
    CollectAttributes(root, detail.attributes);
    CollectReferencesRecursive(root, detail.references);

    // SAP query runtime shape: Qry:queryResource with mainComponent/subComponents.
    if (LocalName(root->Name()) == "queryResource") {
        auto* main = FirstChildByLocalName(root, "mainComponent");
        if (main != nullptr) {
            auto main_name = AttrAny(main, "technicalName", "name", "adtCore:name");
            if (!main_name.empty()) {
                detail.name = main_name;
            }
            auto main_desc = ChildAttrByLocalName(main, "description", "value");
            if (!main_desc.empty()) {
                detail.description = main_desc;
            }
            auto provider = AttrAny(main, "providerName", "provider", "infoProvider");
            if (!provider.empty()) {
                detail.info_provider = provider;
            }
        }
        CollectQueryResourceReferences(root, detail);
        detail.schema_version = ChildTextByLocalName(root, "schemaVersion");
        if (main != nullptr) {
            detail.main_component = bw_tree::ElementToJson(main);
        }
        for (auto* sub = root->FirstChildElement(); sub != nullptr;
             sub = sub->NextSiblingElement()) {
            if (LocalName(sub->Name()) != "subComponents") continue;
            detail.sub_components.push_back(bw_tree::ElementToJson(sub));
        }
    }
    bw_element::FindUnknownParts(root, bw_element::BwDocument::Query, detail.unknown_parts,
                                 detail.extra);

    return Result<BwQueryComponentDetail, Error>::Ok(std::move(detail));
}

BwQueryGraph BwBuildQueryGraph(const BwQueryComponentDetail& detail) {
    BwQueryGraph graph;
    graph.root_node_id = "Q_" + SanitizeId(detail.component_type) + "_" + SanitizeId(detail.name);
    graph.provenance.push_back("bw.read-query");
    graph.provenance.push_back("adt.bw.query-component");

    BwQueryGraphNode root;
    root.id = graph.root_node_id;
    root.type = detail.component_type;
    root.name = detail.name;
    root.role = "root";
    root.label = detail.name;
    if (!detail.description.empty()) {
        root.label += "\\n" + detail.description;
    }
    root.attributes = detail.attributes;
    if (!detail.description.empty()) root.attributes["description"] = detail.description;
    if (!detail.info_provider.empty()) root.attributes["info_provider"] = detail.info_provider;
    if (!detail.info_provider_type.empty()) root.attributes["info_provider_type"] = detail.info_provider_type;
    graph.nodes.push_back(std::move(root));

    for (size_t i = 0; i < detail.references.size(); ++i) {
        const auto& ref = detail.references[i];
        const auto ref_id = "R" + std::to_string(i + 1);

        BwQueryGraphNode node;
        node.id = ref_id;
        node.type = ref.type.empty() ? "REFERENCE" : ref.type;
        node.name = ref.name;
        node.role = ref.role;
        node.label = ref.type.empty() ? ref.name : (ref.type + ": " + ref.name);
        node.attributes = ref.attributes;
        graph.nodes.push_back(std::move(node));

        BwQueryGraphEdge edge;
        edge.id = "E" + std::to_string(i + 1);
        edge.from = graph.root_node_id;
        edge.to = ref_id;
        edge.type = "depends_on";
        edge.role = ref.role;
        graph.edges.push_back(std::move(edge));
    }

    if (detail.references.empty()) {
        graph.warnings.push_back("No references discovered");
    }
    return graph;
}

std::string BwRenderQueryGraphMermaid(const BwQueryGraph& graph,
                                      const BwQueryMermaidOptions& options) {
    auto esc = [](std::string s) {
        size_t pos = 0;
        while ((pos = s.find('\"', pos)) != std::string::npos) {
            s.replace(pos, 1, "\\\"");
            pos += 2;
        }
        return s;
    };

    const std::string direction =
        NormalizeComponentType(options.direction) == "LR" ? "LR" : "TD";
    const auto layout = ToLower(options.layout);

    std::vector<BwQueryGraphNode> nodes = graph.nodes;
    std::vector<BwQueryGraphEdge> edges = graph.edges;
    std::sort(nodes.begin(), nodes.end(),
              [](const BwQueryGraphNode& a, const BwQueryGraphNode& b) { return a.id < b.id; });
    std::sort(edges.begin(), edges.end(),
              [](const BwQueryGraphEdge& a, const BwQueryGraphEdge& b) { return a.id < b.id; });

    std::string out = "graph " + direction + "\n" + MermaidWarnings(graph.warnings);
    if (layout == "detailed") {
        out += "  classDef query fill:#f6f1d3,stroke:#333,stroke-width:2px;\n";
        out += "  classDef row fill:#e8f4ff,stroke:#4a90e2;\n";
        out += "  classDef col fill:#fff0e1,stroke:#e67e22;\n";
        out += "  classDef free fill:#eafaf1,stroke:#27ae60;\n";
        out += "  classDef filt fill:#fdecea,stroke:#c0392b;\n";
        out += "  classDef member fill:#f4ecf7,stroke:#8e44ad;\n";
        out += "  classDef subc fill:#f0f3f4,stroke:#7f8c8d;\n";
    }

    out += "  subgraph Query\n";
    for (const auto& n : nodes) {
        if (n.id != graph.root_node_id) continue;
        out += "    " + n.id + "[\"" + esc(n.label) + "\"]\n";
    }
    out += "  end\n";

    if (layout == "detailed") {
        const auto emit_group = [&](const std::string& title, const std::string& role,
                                    const std::string& class_name) {
            std::vector<std::string> ids;
            out += "  subgraph " + title + "\n";
            for (const auto& n : nodes) {
                if (n.id == graph.root_node_id || ToLower(n.role) != role) continue;
                out += "    " + n.id + "[\"" + esc(n.label) + "\"]\n";
                ids.push_back(n.id);
            }
            out += "  end\n";
            if (!ids.empty()) {
                out += "  class ";
                for (size_t i = 0; i < ids.size(); ++i) {
                    if (i > 0) out += ",";
                    out += ids[i];
                }
                out += " " + class_name + ";\n";
            }
        };

        emit_group("Rows", "rows", "row");
        emit_group("Columns", "columns", "col");
        emit_group("Free", "free", "free");
        emit_group("Filters", "filter", "filt");
        emit_group("Members", "member", "member");
        emit_group("Subcomponents", "subcomponent", "subc");

        std::vector<std::string> other_ids;
        out += "  subgraph References\n";
        for (const auto& n : nodes) {
            if (n.id == graph.root_node_id) continue;
            const auto role = ToLower(n.role);
            if (role == "rows" || role == "columns" || role == "free" ||
                role == "filter" || role == "member" || role == "subcomponent") {
                continue;
            }
            out += "    " + n.id + "[\"" + esc(n.label) + "\"]\n";
            other_ids.push_back(n.id);
        }
        out += "  end\n";
        if (!other_ids.empty()) {
            out += "  class ";
            for (size_t i = 0; i < other_ids.size(); ++i) {
                if (i > 0) out += ",";
                out += other_ids[i];
            }
            out += " subc;\n";
        }
        if (!graph.root_node_id.empty()) {
            out += "  class " + graph.root_node_id + " query;\n";
        }
    } else {
        out += "  subgraph References\n";
        for (const auto& n : nodes) {
            if (n.id == graph.root_node_id) continue;
            out += "    " + n.id + "[\"" + esc(n.label) + "\"]\n";
        }
        out += "  end\n";
    }

    for (const auto& e : edges) {
        if (!e.role.empty()) {
            out += "  " + e.from + " -- \"" + esc(e.role) + "\" --> " + e.to + "\n";
        } else {
            out += "  " + e.from + " --> " + e.to + "\n";
        }
    }
    if (edges.empty() && !graph.root_node_id.empty()) {
        out += "  " + graph.root_node_id + " --> NOREF[\"No references discovered\"]\n";
    }
    out += "\n";
    return out;
}

std::pair<BwQueryGraph, BwQueryGraphReduction> BwReduceQueryGraph(
    const BwQueryGraph& graph,
    const BwQueryGraphReduceOptions& options) {
    BwQueryGraphReduction reduction;
    reduction.focus_role = options.focus_role;
    reduction.max_nodes_per_role = options.max_nodes_per_role;

    if (options.max_nodes_per_role == 0) {
        return {graph, reduction};
    }

    const auto focus_role = options.focus_role.has_value()
        ? std::optional<std::string>(ToLower(*options.focus_role))
        : std::nullopt;

    std::map<std::string, std::vector<std::string>> role_nodes;
    std::set<std::string> existing_node_ids;
    for (const auto& node : graph.nodes) {
        existing_node_ids.insert(node.id);
        if (node.id == graph.root_node_id) continue;
        const auto role = ToLower(node.role);
        if (role.empty()) continue;
        role_nodes[role].push_back(node.id);
    }

    std::map<std::string, std::string> omitted_to_summary_id;
    std::set<std::string> omitted_ids;
    std::vector<BwQueryGraphNode> synthetic_nodes;

    for (auto& [role, ids] : role_nodes) {
        if (focus_role.has_value() && role != *focus_role) continue;
        std::sort(ids.begin(), ids.end());
        if (ids.size() <= options.max_nodes_per_role) continue;

        BwQueryGraphReduceSummary summary;
        summary.role = role;
        summary.kept_node_ids.assign(ids.begin(), ids.begin() + options.max_nodes_per_role);
        summary.omitted_node_ids.assign(ids.begin() + options.max_nodes_per_role, ids.end());

        std::string summary_id = "S_" + SanitizeId(NormalizeComponentType(role)) + "_MORE";
        if (existing_node_ids.count(summary_id) > 0) {
            size_t suffix = 2;
            while (existing_node_ids.count(summary_id + "_" + std::to_string(suffix)) > 0) {
                ++suffix;
            }
            summary_id += "_" + std::to_string(suffix);
        }
        existing_node_ids.insert(summary_id);
        summary.summary_node_id = summary_id;

        const auto omitted_count = summary.omitted_node_ids.size();
        BwQueryGraphNode summary_node;
        summary_node.id = summary_id;
        summary_node.type = "SUMMARY";
        summary_node.name = "+" + std::to_string(omitted_count) + " more " + role;
        summary_node.role = role;
        summary_node.label = "SUMMARY: +" + std::to_string(omitted_count) + " more " + role;
        summary_node.attributes["synthetic"] = "true";
        summary_node.attributes["summary_role"] = role;
        summary_node.attributes["summary_count"] = std::to_string(omitted_count);
        synthetic_nodes.push_back(std::move(summary_node));

        for (const auto& omitted_id : summary.omitted_node_ids) {
            omitted_ids.insert(omitted_id);
            omitted_to_summary_id[omitted_id] = summary_id;
        }
        reduction.summaries.push_back(std::move(summary));
    }

    if (reduction.summaries.empty()) {
        return {graph, reduction};
    }
    reduction.applied = true;

    BwQueryGraph reduced = graph;
    reduced.nodes.clear();
    for (const auto& node : graph.nodes) {
        if (omitted_ids.count(node.id) == 0) {
            reduced.nodes.push_back(node);
        }
    }
    reduced.nodes.insert(reduced.nodes.end(), synthetic_nodes.begin(), synthetic_nodes.end());
    std::sort(reduced.nodes.begin(), reduced.nodes.end(),
              [](const BwQueryGraphNode& a, const BwQueryGraphNode& b) { return a.id < b.id; });

    reduced.edges.clear();
    std::set<std::string> edge_keys;
    for (const auto& edge : graph.edges) {
        const auto from_it = omitted_to_summary_id.find(edge.from);
        const auto to_it = omitted_to_summary_id.find(edge.to);
        const auto from = from_it != omitted_to_summary_id.end() ? from_it->second : edge.from;
        const auto to = to_it != omitted_to_summary_id.end() ? to_it->second : edge.to;
        if (from == to) continue;

        const auto edge_key = from + "|" + to + "|" + edge.type + "|" + edge.role;
        if (edge_keys.count(edge_key) > 0) continue;
        edge_keys.insert(edge_key);

        BwQueryGraphEdge out_edge = edge;
        out_edge.id = "E" + std::to_string(reduced.edges.size() + 1);
        out_edge.from = from;
        out_edge.to = to;
        reduced.edges.push_back(std::move(out_edge));
    }
    return {reduced, reduction};
}

BwQueryGraph BwMergeQueryAndLineageGraphs(
    const BwQueryGraph& query_graph,
    const BwQueryComponentDetail& query_detail,
    const BwLineageGraph& lineage_graph) {
    BwQueryGraph merged = query_graph;
    merged.provenance.push_back("bw.lineage.compose");
    for (const auto& p : lineage_graph.provenance) {
        merged.provenance.push_back(
            "lineage:" + p.operation + ":" + p.status + ":" + p.endpoint);
    }

    std::set<std::string> node_ids;
    std::set<std::string> edge_keys;
    for (const auto& n : merged.nodes) node_ids.insert(n.id);
    for (const auto& e : merged.edges) {
        edge_keys.insert(e.from + "|" + e.to + "|" + e.type + "|" + e.role);
    }

    std::string provider_id;
    if (!query_detail.info_provider.empty()) {
        provider_id = "N_PROVIDER_" + SanitizeId(query_detail.info_provider);
        if (node_ids.count(provider_id) == 0) {
            BwQueryGraphNode provider_node;
            provider_node.id = provider_id;
            provider_node.type = query_detail.info_provider_type.empty()
                ? "INFOPROVIDER"
                : query_detail.info_provider_type;
            provider_node.name = query_detail.info_provider;
            provider_node.role = "provider";
            provider_node.label = provider_node.type + ": " + provider_node.name;
            provider_node.attributes["composed"] = "true";
            merged.nodes.push_back(std::move(provider_node));
            node_ids.insert(provider_id);
        }
        const auto provider_edge_key =
            merged.root_node_id + "|" + provider_id + "|depends_on|provider";
        if (edge_keys.count(provider_edge_key) == 0) {
            BwQueryGraphEdge edge;
            edge.id = "E" + std::to_string(merged.edges.size() + 1);
            edge.from = merged.root_node_id;
            edge.to = provider_id;
            edge.type = "depends_on";
            edge.role = "provider";
            merged.edges.push_back(std::move(edge));
            edge_keys.insert(provider_edge_key);
        }
    }

    std::map<std::string, std::string> lineage_id_map;
    std::string lineage_root_id;
    for (const auto& ln : lineage_graph.nodes) {
        auto mapped_id = "L_" + SanitizeId(ln.id.empty() ? (ln.type + "_" + ln.name) : ln.id);
        if (node_ids.count(mapped_id) > 0) {
            bool reusable = false;
            for (const auto& existing : merged.nodes) {
                if (existing.id == mapped_id && existing.type == ln.type &&
                    existing.name == ln.name) {
                    reusable = true;
                    break;
                }
            }
            if (!reusable) {
                size_t suffix = 2;
                while (node_ids.count(mapped_id + "_" + std::to_string(suffix)) > 0) ++suffix;
                mapped_id += "_" + std::to_string(suffix);
                node_ids.insert(mapped_id);
            }
        } else {
            node_ids.insert(mapped_id);
        }
        lineage_id_map[ln.id] = mapped_id;

        bool exists = false;
        for (const auto& existing : merged.nodes) {
            if (existing.id == mapped_id) {
                exists = true;
                break;
            }
        }
        if (!exists) {
            BwQueryGraphNode node;
            node.id = mapped_id;
            node.type = ln.type;
            node.name = ln.name;
            node.role = "upstream_" + (ln.role.empty() ? "lineage" : ln.role);
            node.label = ln.type + ": " + ln.name;
            node.attributes = ln.attributes;
            node.attributes["uri"] = ln.uri;
            node.attributes["version"] = ln.version;
            node.attributes["composed"] = "true";
            merged.nodes.push_back(std::move(node));
        }

        if (NormalizeComponentType(ln.type) == NormalizeComponentType(lineage_graph.root_type) &&
            ln.name == lineage_graph.root_name) {
            lineage_root_id = mapped_id;
        }
    }

    for (const auto& le : lineage_graph.edges) {
        if (lineage_id_map.count(le.from) == 0 || lineage_id_map.count(le.to) == 0) continue;
        const auto from = lineage_id_map[le.from];
        const auto to = lineage_id_map[le.to];
        const auto key = from + "|" + to + "|upstream_lineage|" + le.type;
        if (edge_keys.count(key) > 0) continue;

        BwQueryGraphEdge edge;
        edge.id = "E" + std::to_string(merged.edges.size() + 1);
        edge.from = from;
        edge.to = to;
        edge.type = "upstream_lineage";
        edge.role = le.type;
        edge.attributes = le.attributes;
        edge.attributes["source_lineage_root"] = lineage_graph.root_name;
        merged.edges.push_back(std::move(edge));
        edge_keys.insert(key);
    }

    if (!lineage_root_id.empty()) {
        const auto from = provider_id.empty() ? merged.root_node_id : provider_id;
        const auto key = from + "|" + lineage_root_id + "|upstream_bridge|lineage_root";
        if (edge_keys.count(key) == 0) {
            BwQueryGraphEdge edge;
            edge.id = "E" + std::to_string(merged.edges.size() + 1);
            edge.from = from;
            edge.to = lineage_root_id;
            edge.type = "upstream_bridge";
            edge.role = "lineage_root";
            edge.attributes["source_lineage_root"] = lineage_graph.root_name;
            merged.edges.push_back(std::move(edge));
            edge_keys.insert(key);
        }
    }

    for (const auto& warning : lineage_graph.warnings) {
        merged.warnings.push_back("upstream lineage: " + warning);
    }
    return merged;
}

BwQueryGraphMetrics BwAnalyzeQueryGraph(const BwQueryGraph& graph) {
    BwQueryGraphMetrics metrics;
    metrics.node_count = graph.nodes.size();
    metrics.edge_count = graph.edges.size();

    std::map<std::string, size_t> out_degree;
    for (const auto& edge : graph.edges) {
        out_degree[edge.from] += 1;
    }
    for (const auto& [node_id, degree] : out_degree) {
        if (degree > metrics.max_out_degree) metrics.max_out_degree = degree;
        if (degree > 20) {
            metrics.high_fanout_node_ids.push_back(node_id);
        }
    }
    for (const auto& node : graph.nodes) {
        if (node.type == "SUMMARY") {
            metrics.summary_node_count += 1;
        }
    }
    if (metrics.node_count > 120) {
        metrics.ergonomics_flags.push_back("very_large_graph");
    }
    if (metrics.max_out_degree > 20) {
        metrics.ergonomics_flags.push_back("high_fanout");
    }
    if (metrics.summary_node_count > 0) {
        metrics.ergonomics_flags.push_back("summary_nodes_present");
    }
    if (metrics.ergonomics_flags.empty()) {
        metrics.ergonomics_flags.push_back("ok");
    }
    return metrics;
}

Result<BwQueryGraph, Error> BwAssembleQueryGraph(
    IAdtSession& session,
    const std::string& component_type,
    const std::string& name,
    const std::string& version,
    const std::string& content_type) {
    const auto root_result = BwReadQueryComponent(session, component_type, name, version, content_type);
    if (root_result.IsErr()) {
        return Result<BwQueryGraph, Error>::Err(root_result.Error());
    }
    return BwAssembleQueryGraph(session, root_result.Value(), version);
}

Result<BwQueryGraph, Error> BwAssembleQueryGraph(
    IAdtSession& session,
    const BwQueryComponentDetail& root_detail,
    const std::string& version) {
    const auto node_key = [](const std::string& type, const std::string& obj_name) {
        return NormalizeComponentType(type) + "|" + obj_name;
    };
    const auto node_id = [](const std::string& type, const std::string& obj_name) {
        return "N_" + SanitizeId(NormalizeComponentType(type)) + "_" + SanitizeId(obj_name);
    };

    BwQueryGraph graph;
    graph.schema_version = "1.0";
    graph.root_node_id = node_id(root_detail.component_type, root_detail.name);
    graph.provenance.push_back("bw.read-query");
    graph.provenance.push_back("adt.bw.query-graph-assembler");

    std::map<std::string, size_t> node_index;
    std::set<std::string> visited_components;
    std::set<std::string> edge_seen;

    struct Pending {
        std::string type;
        std::string name;
        std::optional<BwQueryComponentDetail> detail;
    };
    std::vector<Pending> pending;
    pending.push_back(Pending{root_detail.component_type, root_detail.name, root_detail});

    while (!pending.empty()) {
        auto item = pending.back();
        pending.pop_back();
        const auto key = node_key(item.type, item.name);
        if (visited_components.count(key) > 0) continue;
        visited_components.insert(key);

        BwQueryComponentDetail detail;
        if (item.detail.has_value()) {
            detail = *item.detail;
        } else {
            const auto current_result = BwReadQueryComponent(
                session, item.type, item.name, version, "");
            if (current_result.IsErr()) {
                graph.warnings.push_back(
                    "Failed to resolve " + NormalizeComponentType(item.type) + " " + item.name +
                    ": " + current_result.Error().message);
                continue;
            }
            detail = current_result.Value();
        }

        const auto current_node_id = node_id(detail.component_type, detail.name);
        auto it = node_index.find(current_node_id);
        if (it == node_index.end()) {
            BwQueryGraphNode node;
            node.id = current_node_id;
            node.type = detail.component_type;
            node.name = detail.name;
            node.role = (current_node_id == graph.root_node_id) ? "root" : "component";
            node.label = detail.name;
            if (!detail.description.empty()) {
                node.label += "\\n" + detail.description;
            }
            node.attributes = detail.attributes;
            if (!detail.description.empty()) node.attributes["description"] = detail.description;
            if (!detail.info_provider.empty()) node.attributes["info_provider"] = detail.info_provider;
            if (!detail.info_provider_type.empty()) {
                node.attributes["info_provider_type"] = detail.info_provider_type;
            }
            node_index[current_node_id] = graph.nodes.size();
            graph.nodes.push_back(std::move(node));
        } else {
            auto& node = graph.nodes[it->second];
            if (!detail.description.empty()) {
                node.label = detail.name + "\\n" + detail.description;
                node.attributes["description"] = detail.description;
            }
            if (!detail.info_provider.empty()) node.attributes["info_provider"] = detail.info_provider;
            if (!detail.info_provider_type.empty()) {
                node.attributes["info_provider_type"] = detail.info_provider_type;
            }
        }

        graph.provenance.push_back("component:" + NormalizeComponentType(detail.component_type) +
                                   ":" + detail.name);

        for (size_t i = 0; i < detail.references.size(); ++i) {
            const auto& ref = detail.references[i];
            if (ref.name.empty()) continue;
            const auto ref_type = ref.type.empty() ? "REFERENCE" : NormalizeComponentType(ref.type);
            const auto ref_node_id = node_id(ref_type, ref.name);
            if (node_index.count(ref_node_id) == 0) {
                BwQueryGraphNode node;
                node.id = ref_node_id;
                node.type = ref_type;
                node.name = ref.name;
                node.role = ref.role;
                node.label = ref_type + ": " + ref.name;
                node.attributes = ref.attributes;
                node_index[ref_node_id] = graph.nodes.size();
                graph.nodes.push_back(std::move(node));
            }

            const auto edge_key = current_node_id + "|" + ref_node_id + "|" + ref.role + "|" + ref_type;
            if (edge_seen.count(edge_key) == 0) {
                BwQueryGraphEdge edge;
                edge.id = "E" + std::to_string(graph.edges.size() + 1);
                edge.from = current_node_id;
                edge.to = ref_node_id;
                edge.type = "depends_on";
                edge.role = ref.role;
                graph.edges.push_back(std::move(edge));
                edge_seen.insert(edge_key);
            }

            if (IsQueryFamilyType(ref_type)) {
                const auto ref_key = node_key(ref_type, ref.name);
                if (visited_components.count(ref_key) == 0) {
                    pending.push_back(Pending{ref_type, ref.name, std::nullopt});
                }
            }
        }
    }

    if (graph.edges.empty()) {
        graph.warnings.push_back("No references discovered");
    }
    return Result<BwQueryGraph, Error>::Ok(std::move(graph));
}

}  // namespace erpl_adt

#include "bw_tree.hpp"

#include "atom_parser.hpp"

#include <cctype>
#include <charconv>
#include <map>
#include <string_view>
#include <utility>

namespace erpl_adt::bw_tree {

namespace {

using nlohmann::json;

// Elements a document holds many of: "parent/child", or "*/child" under any.
const std::set<std::string_view>& Lists() {
    static const std::set<std::string_view> lists = {
        "*/assignedCharacteristics", "*/cells", "*/childMembers", "*/childToken", "*/children",
        "*/columns", "*/conditions", "*/exceptions", "*/free", "*/gridCells", "*/groups",
        "*/helpCells", "*/keyValuePairs", "*/languageToText", "*/link", "*/members",
        "*/referenceCharacteristic", "*/rows", "*/selections", "*/subComponents", "*/tokens",
        "description/variables",
        // DTP
        "*/genericProperty", "*/fieldMapping", "*/globalCodeLine", "*/groupField",
        "*/operators", "*/processChain", "*/routineCodeLine", "*/segmentMapping",
        "admissibleAttributes/value", "fields/selection", "filter/fields", "programFlow/node",
        "semanticGroup/field", "temporaryStorage/storage"};
    return lists;
}

// Attributes and simple elements that are booleans or numbers.
const std::set<std::string_view>& Booleans() {
    static const std::set<std::string_view> names = {
        // Query elements
        "active", "adjustFormatting", "affectsChaCells", "affectsDataCells", "applyToResult",
        "asBoolean", "calculateBeforeNonCum", "calculateWithHighPrecision", "columns",
        "constSelection", "constantSelection", "default", "documentSupport", "dynamic",
        "easyQuery", "emphasize", "evaluateBeforeListCalc", "exclude", "forceCacheUsage",
        "formulaCalcAfterAggregation", "generationLog", "hanaView", "hidden", "ignoreNulls",
        "infoProviderSupport", "inputMode", "invert", "masterData",
        "materializeIntermediateQueryResult", "metaData", "newLines", "nodeExpanded",
        "noParallelProcessing", "odataSupport", "onLeft", "onTop", "readChildMembers",
        "readPosted", "readyForInput", "reusable", "rfcEnabled", "rows", "show", "showCumulated",
        "showScalingFactor", "startView", "supportFormulaMode", "suppress",
        "suppressRepeatedKeyValues", "suppressZeros", "symmetrical", "up",
        "updateCacheByDeltaProcess", "useSelectionOfStructureElements",
        // DTP
        "activateHierarchy", "allowed", "automaticallyRepeatRedRequestsInProcessChain",
        "background", "cubeLike", "currencyConversion", "currentlyUsed", "defaultSetting",
        "deleted", "deltaInitWithoutData", "dummy", "excluding", "extractAllGreenRequests",
        "field", "filterPossible", "fixddic", "flexibleHierarchy", "genericDelta",
        "getAllNewDataRequestByRequest", "green", "handleDuplicateRecords",
        "historicalTransactions", "including", "insertPossible", "insertSet",
        "intervalsPermitted", "inversion", "keyField", "keyfield", "keyfigure",
        "keyfigurePossible", "newRecordsOnly", "nullable", "onlyGetDeltaOnce",
        "onlyRetrieveLastRequest", "openingBalance", "packagingInformationAvailable",
        "parallelExtraction", "partitioning", "partitioningPossible", "realtime",
        "referentialIntegrity", "requestStateSetExternally", "retrieveUntilNoMoreNewData",
        "reverseSign", "selectable", "selected", "selectionBetween", "selectionEqual",
        "selectionMandatory", "selectionNonDefault", "selectionOnly", "selectionPattern",
        "setDontResetSubscr", "simulation", "sortedHierarchy", "suppressDatabaseAggregation",
        "synchronous", "trackRecords", "transfer", "transferNonDefault", "triggerDatabaseMerge",
        "upsertPossible", "upsertSet", "useAggregates", "versionDependent",
        "virtualProvidersAvailable", "zeroDowntime"};
    return names;
}

const std::set<std::string_view>& Numbers() {
    static const std::set<std::string_view> names = {
        // Query elements
        "cacheDelay", "cacheUsageMode", "componentVersion", "dataIntegrity", "exponent",
        "flatPosition", "forceDBPushDown", "fromShift", "hanaOptimizations",
        "infoProviderGrouping", "inputLength", "level", "nlsUsage", "number", "offsetLength",
        "offsetStart", "olapEffort", "optimizationMode", "optimizationPeriods", "priority",
        "profile", "shift", "skip", "statisticDetails", "toShift", "top",
        // DTP
        "allowedExtractionModes", "archive", "decimals", "deltaSettingStatus", "dtisRecords",
        "hanaType", "ignoreLines", "interval", "length", "levelOfDetail", "node",
        "numberOfErrorsPerPackage", "packageSize", "parallelProcesses", "parent",
        "processingMode", "recordsForProposal", "reqCloseHours", "reqMaxNumberDPs", "scale"};
    return names;
}

// A value that is not what its name usually holds stays the text it is.
json Typed(std::string_view name, std::string_view value) {
    if (Booleans().count(name) != 0) {
        if (value == "true") return true;
        if (value == "false") return false;
    }
    if (Numbers().count(name) != 0) {
        // The priorities of a query element are written as "11 ".
        const auto digits = value.substr(0, value.find_last_not_of(' ') + 1);
        long long number = 0;
        const auto* end = digits.data() + digits.size();
        const auto result = std::from_chars(digits.data(), end, number);
        // "007" is a name, not the number 7.
        if (result.ec == std::errc() && result.ptr == end && std::to_string(number) == digits) {
            return number;
        }
    }
    return std::string(value);
}

bool IsXmlPlumbing(std::string_view qualified) {
    return qualified == "xmlns" || qualified.rfind("xmlns:", 0) == 0 ||
           qualified.rfind("xsi:", 0) == 0;
}

json Convert(const tinyxml2::XMLElement* element) {
    const std::string tag(atom_parser::LocalName(element->Name()));
    json object = json::object();
    std::string kind;
    for (const auto* a = element->FirstAttribute(); a != nullptr; a = a->Next()) {
        const std::string_view qualified = a->Name();
        const auto local = atom_parser::LocalName(qualified);
        if (local == "type" && qualified != "type" && qualified.rfind("xsi:", 0) == 0) {
            kind = std::string(atom_parser::LocalName(a->Value()));
        }
        if (IsXmlPlumbing(qualified)) continue;
        object[SnakeName(local)] = Typed(local, a->Value());
    }
    if (!kind.empty()) object[object.contains("kind") ? "xsi_kind" : "kind"] = kind;

    std::map<std::string, int> count;
    for (const auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        ++count[std::string(atom_parser::LocalName(child->Name()))];
    }
    for (const auto& [name, n] : count) {
        const auto key = SnakeName(name);
        if (object.contains(key)) {
            auto attribute = std::move(object[key]);
            object.erase(key);
            object[key + "_attribute"] = std::move(attribute);
        }
        const bool list = n > 1 || Lists().count("*/" + name) != 0 ||
                          Lists().count(tag + "/" + name) != 0;
        if (list) object[key] = json::array();
    }
    for (const auto* child = element->FirstChildElement(); child != nullptr;
         child = child->NextSiblingElement()) {
        const std::string name(atom_parser::LocalName(child->Name()));
        const auto key = SnakeName(name);
        auto value = Convert(child);
        if (object.contains(key) && object[key].is_array()) {
            object[key].push_back(std::move(value));
        } else {
            object[key] = std::move(value);
        }
    }

    const char* text = element->GetText();
    if (object.empty()) return Typed(tag, text != nullptr ? text : "");
    if (text != nullptr) object["text"] = text;
    return object;
}

}  // namespace

std::string SnakeName(std::string_view name) {
    std::string snake;
    bool lower_before = false;
    for (const char c : name) {
        const auto u = static_cast<unsigned char>(c);
        if (std::isupper(u) != 0 && lower_before) snake += '_';
        lower_before = std::islower(u) != 0 || std::isdigit(u) != 0;
        snake += static_cast<char>(std::tolower(u));
    }
    return snake;
}

nlohmann::json ElementToJson(const tinyxml2::XMLElement* element) {
    if (element == nullptr) return json::object();
    return Convert(element);
}

void AddMissing(nlohmann::json& into, const nlohmann::json& add) {
    if (into.is_object() && add.is_object()) {
        for (const auto& item : add.items()) {
            if (!into.contains(item.key())) {
                into[item.key()] = item.value();
            } else {
                AddMissing(into[item.key()], item.value());
            }
        }
    } else if (into.is_array() && add.is_array()) {
        for (std::size_t i = 0; i < into.size() && i < add.size(); ++i) AddMissing(into[i], add[i]);
    }
}

}  // namespace erpl_adt::bw_tree

#pragma once

#include <erpl_adt/adt/bw_adso_detail.hpp>
#include <erpl_adt/adt/bw_element_detail.hpp>
#include <erpl_adt/adt/bw_tlogo.hpp>
#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>
#include <nlohmann/json.hpp>

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// TRFN (Transformation) — field mapping rules for lineage.
// ---------------------------------------------------------------------------

struct BwTransformationField {
    std::string name;
    std::string type;            // intType attribute (ABAP type)
    std::string aggregation;
    bool key = false;
    int posit = 0;
    std::string default_aggregation;
    std::map<std::string, std::string> extra;  // what the element does not know
    BwElementDetail element;                   // the field as a BW element
};

// <input>/<output> of a step: a parameter and the end it is wired to.
struct BwTransformationParameter {
    std::string id;
    std::string reference;  // <output> of an input, <input> of an output
};

// <source>/<target> of a rule: a parameter bound to a structure element.
struct BwTransformationRuleEnd {
    std::string id;
    std::string reference;  // <input> of a source, <output> of a target
    std::string element_ref;
    std::optional<bool> execute_transfer_routine;  // targets
    std::string perform_conversion_exit;           // targets
};

struct BwTransformationGroup {
    std::string id;
    std::string description;
    std::string type;
    std::string source_segment;
    std::string target_segment;
};

// What a rule does with its source fields.
struct BwTransformationStep {
    std::string kind;  // direct, constant, formula, conversion, routine, read, time,
                       // initial, noupdate, expert, ...; the step type in lower case
    std::string type;  // as SAP names it, e.g. StepRead
    std::string formula;
    std::string constant;
    std::string lookup_object;  // read
    std::string lookup_type;
    std::string error_handling;
    std::string time_dependency;
    std::string routine_class;  // routine
    std::string routine_method;
    std::string conversion_tlogo;  // conversion
    std::string conversion_type;
    std::map<std::string, std::string> attributes;  // everything, as sent
    std::vector<BwElementDetail> input_elements;    // <input><element>
    std::vector<BwElementDetail> output_elements;
    std::string id;
    std::string rank;
    std::string step_type;  // @type
    std::string time_dependency_value;
    std::optional<bool> hana_runtime;
    std::vector<BwTransformationParameter> inputs;
    std::vector<BwTransformationParameter> outputs;
};

struct BwTransformationRule {
    std::string id;
    std::string group_id;
    std::string group_description;
    std::string group_type;
    std::string source_field;
    std::string target_field;
    std::string rule_type;       // "StepDirect", "StepFormula", "StepConstant", etc.
    std::string formula;         // For StepFormula
    std::string constant;        // For StepConstant
    std::vector<std::string> source_fields;
    std::vector<std::string> target_fields;
    std::map<std::string, std::string> step_attributes;
    BwTransformationStep step;  // the first step
    std::vector<BwTransformationStep> further_steps;
    std::map<std::string, std::string> extra;
    std::string description;
    std::string conversion_type;
    std::string routine_type;
    std::optional<bool> read_only;
    std::string ref_rule;
    std::vector<BwTransformationRuleEnd> sources;
    std::vector<BwTransformationRuleEnd> targets;
};

// A routine of a transformation and, if it was asked for, its ABAP source.
struct BwTrfnRoutine {
    std::string kind;        // start, end, expert, field, global (code shared by the others)
    std::string class_name;  // empty if the document names none
    std::string method;
    std::string field;    // field routines: the target field
    std::string rule_id;  // field routines
    std::string source;
    std::string source_uri;   // where the source was read from
    bool extracted = false;  // true: `source` is just this routine
    std::string language;    // abap or sqlscript (an AMDP); empty while the source is unknown
};

// The language of a routine's source: "sqlscript" for a method implemented BY
// DATABASE PROCEDURE, else "abap"; empty without a source.
[[nodiscard]] std::string BwRoutineLanguage(const std::string& source);

struct BwTransformationDimension {
    std::string name;
    std::vector<std::string> child;  // the fields of the dimension
};

struct BwTransformationSegment {
    std::string id;
    std::string name;
    std::vector<BwTransformationDimension> dimensions;
};

// <source>/<target>: the structure on one side. Its elements are the detail's
// source_fields and target_fields.
struct BwTransformationStructure {
    std::string name;
    std::string type;
    std::string description;
    std::string id;
    std::string object_status;
    std::string sub_type;
    std::vector<BwTransformationSegment> segments;
};

struct BwTransformationDetail {
    BwObjectHeader header;
    std::string raw_xml;  // the document as served
    std::string name;
    std::string description;
    std::string start_routine;
    std::string end_routine;
    std::string expert_routine;
    bool hana_runtime = false;
    std::string source_name;
    std::string source_type;
    std::string target_name;
    std::string target_type;
    std::vector<BwTransformationField> source_fields;
    std::vector<BwTransformationField> target_fields;
    std::vector<BwTransformationGroup> groups;
    std::vector<BwTransformationRule> rules;
    std::string media_type;  // the document format that was served
    std::vector<std::string> warnings;  // what the answer should have held but did not
    bool code_refused = false;          // among them one with the code of routines
    std::vector<std::string> unread;    // BW tables SAP does not let be read, and so their part
    // Every attribute of the root but the name, in document order.
    std::vector<std::pair<std::string, std::string>> settings;
    std::string abap_program;
    std::string class_name_a;
    std::string class_name_m;
    std::vector<BwTrfnRoutine> routines;
    std::optional<BwTransformationStructure> source;
    std::optional<BwTransformationStructure> target;
    std::optional<BwTlogoProperties> tlogo_properties;
    // Root flags, typed (`settings` holds every root attribute as written).
    std::optional<bool> abap_endroutine_disabled;
    std::optional<bool> allow_currency_and_unit_conversion;
    std::optional<bool> check_units_for_consistency;
    std::optional<bool> enable_currency_and_unit_conversion;
    std::optional<bool> enable_error_handling_in_routines;
    std::optional<bool> enable_inverse_routines;
    std::optional<bool> initialize_null_values;
    std::optional<bool> unsupported_transformation;
    std::string hap_program;
    std::string sap_hana_execution_possible;  // MUST_BE, MUST_NOT, COULD, INVALID
    BwUnknownParts unknown_parts;
    std::map<std::string, std::string> extra;  // unknown parts and their values
};

// Parse a transformation document already read.
[[nodiscard]] Result<BwTransformationDetail, Error> ParseBwTransformation(
    const std::string& xml, const std::string& name, const std::string& version = "a");

// Fetch the ABAP source of the routines in `detail.routines`. A source that
// cannot be read leaves a warning; the others are still read.
void BwReadTrfnRoutineSources(IAdtSession& session, BwTransformationDetail& detail);

[[nodiscard]] Result<BwTransformationDetail, Error> BwReadTransformation(
    IAdtSession& session,
    const std::string& name,
    const std::string& version = "a",
    const std::string& content_type = "");

// ---------------------------------------------------------------------------
// ADSO — field list for lineage.
// ---------------------------------------------------------------------------

struct BwAdsoField {
    std::string name;
    std::string description;
    std::string info_object;     // Referenced InfoObject
    std::string data_type;       // CHAR, DEC, CURR, etc.
    int length = 0;
    int decimals = 0;
    bool key = false;
    BwElementDetail element;
};

struct BwAdsoDetail {
    BwObjectHeader header;
    std::string raw_xml;  // the document as served
    std::string name;
    std::string description;
    std::string package_name;
    std::string media_type;      // the document format that was served
    std::vector<BwAdsoField> fields;
    std::map<std::string, std::string> settings;  // the flags of <dataStore>
    std::string model_type;  // standard, data_mart, staging, direct_update; empty if unclear
    std::vector<std::string> warnings;
    BwUnknownParts unknown_parts;
    std::map<std::string, std::string> extra;  // unknown parts and their values
    BwAdsoOptions options;
};

[[nodiscard]] Result<BwAdsoDetail, Error> BwReadAdsoDetail(
    IAdtSession& session,
    const std::string& name,
    const std::string& version = "a",
    const std::string& content_type = "");

// ---------------------------------------------------------------------------
// InfoProvider — generic dimensional structure (characteristics + key
// figures) for CUBE/MPRO/HCPR/ODSO/HYBR. Unlike ADSO, these types don't
// have their own per-type detail endpoint that exposes fields — but
// /sap/bw/modeling/infoprov/{name} works uniformly across all of them.
// ---------------------------------------------------------------------------

struct BwInfoProviderField {
    std::string name;
    std::string description;
    std::string info_object;   // Referenced InfoObject (characteristic/key figure)
    std::string data_type;     // CHAR, NUMC, CURR, etc. (from <inlineType name=...>)
    int length = 0;
    int precision = 0;
    int decimals = 0;          // scale
    bool key = false;
    BwElementDetail element;
};

struct BwInfoProviderDetail {
    BwObjectHeader header;
    std::string raw_xml;  // the document as served
    std::string type;          // CUBE, MPRO, HCPR, ODSO, ADSO, ...
    std::string description;   // from endUserTexts/@label
    std::string media_type;    // the document format that was served
    std::vector<BwInfoProviderField> fields;
    std::map<std::string, std::string> properties;  // the root's attributes
};

[[nodiscard]] Result<BwInfoProviderDetail, Error> BwReadInfoProviderDetail(
    IAdtSession& session,
    const std::string& name,
    const std::string& version = "a");

// ---------------------------------------------------------------------------
// DTP — source/target connections for lineage.
// ---------------------------------------------------------------------------

struct BwDtpDetail {
    BwObjectHeader header;
    std::string raw_xml;  // the document as served
    std::string name;
    std::string description;
    std::string type;
    std::string source_name;
    std::string source_type;     // "RSDS", "ADSO"
    std::string target_name;
    std::string target_type;     // "ADSO", "DEST"
    std::string source_system;   // For RSDS sources
    std::string request_selection_mode;
    std::map<std::string, std::string> extraction_settings;
    std::map<std::string, std::string> execution_settings;
    std::map<std::string, std::string> runtime_properties;
    std::map<std::string, std::string> error_handling;
    std::map<std::string, std::string> dtp_execution;
    std::vector<std::string> semantic_group_fields;
    struct FilterSelection {
        std::string low;
        std::string high;
        std::string op;
        bool excluding = false;
    };
    struct FilterField {
        std::string name;
        std::string field;
        bool selected = false;
        std::string filter_selection;
        std::string selection_type;
        std::vector<FilterSelection> selections;
        std::string routine;  // code that determines the selection
        std::map<std::string, std::string> extra;
    };
    struct ProgramFlowNode {
        std::string id;
        std::string type;
        std::string name;
        std::string next;
    };
    std::vector<FilterField> filter_fields;
    std::vector<ProgramFlowNode> program_flow;
    // The whole document element by element, see bw_tree::ElementToJson.
    nlohmann::json document;
    std::string media_type;  // the document format that was served
    std::vector<std::string> unread;  // BW tables SAP does not let be read
    std::vector<std::string> warnings;
    std::map<std::string, std::string> settings;  // the root's attributes
    std::map<std::string, std::string> request_selection;
    std::map<std::string, std::string> filter_attributes;
    std::string filter_routine;  // code that restricts the whole request
    BwUnknownParts unknown_parts;
    std::map<std::string, std::string> extra;  // unknown parts and their values
};

// Parse a DTP document already read.
[[nodiscard]] Result<BwDtpDetail, Error> ParseBwDtp(
    const std::string& xml, const std::string& name, const std::string& version = "a");

[[nodiscard]] Result<BwDtpDetail, Error> BwReadDtpDetail(
    IAdtSession& session,
    const std::string& name,
    const std::string& version = "a",
    const std::string& content_type = "");

} // namespace erpl_adt

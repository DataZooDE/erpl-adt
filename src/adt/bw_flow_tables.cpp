#include <erpl_adt/adt/bw_flow_tables.hpp>

#include "bw_tables.hpp"

#include <algorithm>
#include <cctype>
#include <optional>
#include <set>
#include <sstream>

namespace erpl_adt {

using namespace bw_tables;

namespace {

// Leading zeros off, so that a rule id reads like the document's ("1", not "0001").
std::string Id(const std::string& text) { return std::to_string(Number(text)); }

// "ZSALES                        ZFILE": a DataSource is named with its source system.
std::pair<std::string, std::string> SplitSourceSystem(const std::string& name) {
    const auto gap = name.find(' ');
    if (gap == std::string::npos) return {name, ""};
    return {name.substr(0, gap), Trim(name.substr(gap))};
}

// The step type of RSTRANRULESTEP as the document names it, and its kind.
struct StepName {
    const char* type;
    const char* kind;
};

StepName NameOfStep(const std::string& steptype) {
    static const std::map<std::string, StepName> kNames = {
        {"DIRECT", {"StepDirect", "direct"}},       {"CONSTANT", {"StepConstant", "constant"}},
        {"FORMULA", {"StepFormula", "formula"}},    {"ROUTINE", {"StepRoutine", "routine"}},
        {"MASTER", {"StepRead", "read"}},           {"ADSO", {"StepRead", "read"}},
        {"ODSO", {"StepRead", "read"}},             {"TIME", {"StepTime", "time"}},
        {"CONVERT", {"StepConversion", "conversion"}},
        {"CURRENCY", {"StepConversion", "conversion"}},
        {"UNIT", {"StepConversion", "conversion"}}, {"INITIAL", {"StepInitial", "initial"}},
        {"NO_UPDATE", {"StepNoUpdate", "noupdate"}}, {"IOBJ", {"StepDirect", "direct"}},
        {"IOBJ_ROUT", {"StepRoutine", "routine"}},  {"HIERARCHY", {"StepHierarchy", "hierarchy"}},
        {"HIER_SPLIT", {"StepHierarchySplit", "hierarchy_split"}},
        {"ODQ_MODE", {"StepOdqMode", "odq_mode"}},  {"SID", {"StepSid", "sid"}},
    };
    const auto it = kNames.find(steptype);
    return it != kNames.end() ? it->second : StepName{nullptr, nullptr};
}

std::string Lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// Every non-empty column of a row but the keys.
std::map<std::string, std::string> Attributes(const std::map<std::string, std::string>& row) {
    static const std::set<std::string> kKeys = {"TRANID", "OBJVERS", "RULEID", "STEPID", "DTP"};
    std::map<std::string, std::string> out;
    for (const auto& [column, value] : row) {
        if (value.empty() || kKeys.count(column) != 0) continue;
        out.emplace(column, value);
    }
    return out;
}

const std::map<std::string, std::string>* Find(const BwTableRows& rows, int rule, int step) {
    for (const auto& row : rows) {
        if (Number(Get(row, "RULEID")) == rule && Number(Get(row, "STEPID")) == step) return &row;
    }
    return nullptr;
}

std::string Join(const std::vector<std::string>& lines) {
    std::string out;
    for (const auto& line : lines) out += line + "\n";
    return out;
}

BwTransformationStep MakeStep(const BwTrfnTables& t, const std::map<std::string, std::string>& row,
                              int rule, std::vector<std::string>& warnings) {
    BwTransformationStep step;
    const auto steptype = Get(row, "STEPTYPE");
    const auto name = NameOfStep(steptype);
    step.type = name.type != nullptr ? name.type : steptype;
    step.kind = name.kind != nullptr ? name.kind : Lower(steptype);
    step.id = Id(Get(row, "STEPID"));
    step.step_type = steptype;
    step.attributes = Attributes(row);
    const int stepid = Number(Get(row, "STEPID"));
    const auto merge = [&](const std::map<std::string, std::string>* detail) {
        if (detail == nullptr) return;
        for (auto& [k, v] : Attributes(*detail)) step.attributes.emplace(k, v);
    };
    if (step.kind == "constant") {
        const auto* c = Find(t.constants, rule, stepid);
        merge(c);
        if (c != nullptr) step.constant = Get(*c, "VALUE");
    } else if (steptype == "FORMULA" || step.kind == "routine") {
        const auto* r = Find(t.routines, rule, stepid);
        merge(r);
        const auto codeid = r != nullptr ? Get(*r, "CODEID") : std::string();
        if (steptype == "FORMULA") {
            const auto it = t.formulas.find(codeid);
            if (it != t.formulas.end()) {
                step.formula = it->second;
            } else {
                warnings.push_back("rule " + std::to_string(rule) + ": formula " + codeid +
                                   " not found in RSFOBUEV001");
            }
        }
    } else if (steptype == "MASTER") {
        const auto* m = Find(t.master_reads, rule, stepid);
        merge(m);
        if (m != nullptr) {
            step.lookup_object = Get(*m, "IOBJNM");
            step.lookup_type = "IOBJ";
            step.time_dependency = Get(*m, "MPER");
        }
    } else if (steptype == "ADSO" || steptype == "ODSO") {
        const auto* dso = Find(t.dso_reads, rule, stepid);
        merge(dso);
        if (dso != nullptr) {
            step.lookup_object = Get(*dso, steptype == "ADSO" ? "ADSONM" : "ODSOBJECT");
            step.lookup_type = steptype;
            // What to do if no record is found: "C" gives CONSTANT, blank is an error.
            step.error_handling = Get(*dso, "BEHAVIOR");
            step.constant = Get(*dso, "CONSTANT");
        }
    } else if (steptype == "CURRENCY" || steptype == "UNIT") {
        const auto* conversion = Find(t.conversions, rule, stepid);
        merge(conversion);
        step.conversion_tlogo = steptype == "CURRENCY" ? "CTRT" : "UOMT";
        if (conversion != nullptr) {
            const auto tlogo = Get(*conversion, "CONV_TLOGO");
            if (!tlogo.empty()) step.conversion_tlogo = tlogo;
            step.conversion_type = Get(*conversion, "CONVERSION");
        }
    } else {
        merge(Find(t.other_steps, rule, stepid));
    }
    if ((steptype == "ADSO" || steptype == "ODSO" || steptype == "MASTER") &&
        step.lookup_object.empty()) {
        warnings.push_back("rule " + std::to_string(rule) + ": the " + steptype +
                           " step names no object it reads from");
    }
    if ((steptype == "CURRENCY" || steptype == "UNIT") && step.conversion_type.empty()) {
        warnings.push_back("rule " + std::to_string(rule) + ": the " + steptype +
                           " step names no conversion type");
    }
    if (Get(row, "SET_CONV") == "X" && step.conversion_type.empty()) {
        step.conversion_type = "conversion_exit";
    }
    return step;
}

// The fields of one side of the rules (PARAMTYPE 0: source, 1: target), by their
// position in the structure.
std::vector<BwTransformationField> SideFields(const BwTableRows& fields, const char* paramtype) {
    std::map<std::string, BwTransformationField> by_name;
    for (const auto& row : fields) {
        if (Get(row, "PARAMTYPE") != paramtype || Number(Get(row, "STEPID")) != 0) continue;
        const auto name = Get(row, "FIELDNM");
        if (name.empty() || by_name.count(name) != 0) continue;
        BwTransformationField field;
        field.name = name;
        field.key = Get(row, "KEYFLAG") == "X";
        field.posit = Number(Get(row, "RULEPOSIT"));
        field.aggregation = Get(row, "AGGR");
        const auto type = Get(row, "FIELDTYPE");
        if (!type.empty()) field.extra["field_type"] = type == "I" ? "infoobject" : type == "F" ? "field" : type;
        if (Get(row, "SEGID").size() > 0) field.extra["segment"] = Id(Get(row, "SEGID"));
        field.element.name = name;
        field.element.is_key = field.key;
        if (type == "I") field.element.info_object = name;
        by_name.emplace(name, std::move(field));
    }
    std::vector<BwTransformationField> out;
    for (auto& [_, field] : by_name) out.push_back(std::move(field));
    std::stable_sort(out.begin(), out.end(), [](const auto& a, const auto& b) {
        return a.posit < b.posit;
    });
    return out;
}

const std::map<std::string, std::string>* FindScript(const BwTableRows& scripts,
                                                     const std::string& codeid) {
    for (const auto& row : scripts) {
        if (Get(row, "CODEID") == codeid && !Get(row, "SCRIPT").empty()) return &row;
    }
    return nullptr;
}

std::string WithoutCarriageReturns(std::string text) {
    text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
    return text;
}

// A routine whose code is not found is one, too: its stored source is kept, and
// the run says that it was not read.
void AddRoutine(BwTransformationDetail& d, const BwTrfnTables& t, const char* kind,
                const std::string& codeid, const char* method) {
    BwTrfnRoutine routine;
    routine.kind = kind;
    routine.method = method;
    routine.class_name = d.class_name_a;
    const auto it = t.code.find(codeid);
    if (it != t.code.end()) {
        routine.source = Join(it->second);
        routine.extracted = true;
        routine.source_uri = "table:RSAABAP?CODEID=" + codeid;
        routine.language = "abap";
    } else if (const auto* script = FindScript(t.scripts, codeid)) {
        routine.source = WithoutCarriageReturns(Get(*script, "SCRIPT")) + "\n";
        routine.extracted = true;
        routine.source_uri = "table:RSTRANSTEPSCRIPT?CODEID=" + codeid;
        routine.language = "sqlscript";
    } else {
        d.warnings.push_back(std::string(kind) + " routine: " +
                             (codeid.empty() ? "names no code"
                                             : "code " + codeid + " found neither in RSAABAP nor "
                                               "in RSTRANSTEPSCRIPT"));
    }
    d.routines.push_back(std::move(routine));
}

void AddCodeRoutine(BwTransformationDetail& d, const BwTrfnTables& t, const char* kind,
                    const std::string& codeid, const char* method) {
    if (!codeid.empty()) AddRoutine(d, t, kind, codeid, method);
}

Error NotFound(const char* operation, const std::string& what) {
    return Error::NotFound(operation, "", what + " not found in the BW tables", "");
}

}  // namespace

Result<BwTransformationDetail, Error> BuildBwTransformationFromTables(const BwTrfnTables& tables,
                                                                      const std::string& name,
                                                                      const std::string& version) {
    using R = Result<BwTransformationDetail, Error>;
    const auto objvers = Upper(version.empty() ? "a" : version);
    const auto header_rows = OfVersion(tables.rstran, objvers);
    if (header_rows.empty()) {
        return R::Err(NotFound("BwReadTransformationFromTables", "TRFN " + Upper(name)));
    }
    const auto& h = header_rows.front();
    BwTransformationDetail d;
    d.warnings = tables.unread;
    d.unread = tables.unread;
    d.code_refused = tables.code_refused;
    d.name = Upper(name);
    d.media_type = kBwTrfnTablesMediaType;
    d.description = Text(OfVersion(tables.texts, objvers));
    const auto [source, source_system] = SplitSourceSystem(Get(h, "SOURCENAME"));
    d.source_name = source;
    d.source_type = Get(h, "SOURCETYPE");
    d.target_name = SplitSourceSystem(Get(h, "TARGETNAME")).first;
    d.target_type = Get(h, "TARGETTYPE");
    if (!source_system.empty()) d.extra["source_system"] = source_system;
    for (const auto& [column, value] : Attributes(h)) d.settings.emplace_back(column, value);
    const auto program = Get(h, "TRANPROG");
    if (!program.empty()) d.abap_program = "GP" + program;
    d.header.changed_by = Get(h, "TSTPNM");
    d.header.changed_at = Timestamp(Get(h, "TIMESTMP"));
    d.header.created_by = Get(h, "OWNER");
    d.extra["read_from"] =
        "BW tables RSTRAN* over the ADT data preview: this system has no BW Modeling REST "
        "resource for transformations";

    d.source_fields = SideFields(OfVersion(tables.fields, objvers), "0");
    d.target_fields = SideFields(OfVersion(tables.fields, objvers), "1");
    BwTransformationStructure src;
    src.name = d.source_name;
    src.type = d.source_type;
    d.source = src;
    BwTransformationStructure tgt;
    tgt.name = d.target_name;
    tgt.type = d.target_type;
    d.target = tgt;

    const auto fields = OfVersion(tables.fields, objvers);
    const auto steps = OfVersion(tables.steps, objvers);
    const auto rule_texts = OfVersion(tables.rule_texts, objvers);
    const auto group_texts = OfVersion(tables.group_texts, objvers);
    BwTrfnTables of_version = tables;
    of_version.constants = OfVersion(tables.constants, objvers);
    of_version.routines = OfVersion(tables.routines, objvers);
    of_version.master_reads = OfVersion(tables.master_reads, objvers);
    of_version.dso_reads = OfVersion(tables.dso_reads, objvers);
    of_version.conversions = OfVersion(tables.conversions, objvers);
    of_version.other_steps = OfVersion(tables.other_steps, objvers);
    of_version.scripts = OfVersion(tables.scripts, objvers);

    auto rules = OfVersion(tables.rules, objvers);
    std::stable_sort(rules.begin(), rules.end(), [](const auto& a, const auto& b) {
        return Number(Get(a, "RULEID")) < Number(Get(b, "RULEID"));
    });
    std::set<std::string> groups;
    for (const auto& row : rules) {
        const int ruleid = Number(Get(row, "RULEID"));
        BwTransformationRule rule;
        rule.id = std::to_string(ruleid);
        rule.group_id = Id(Get(row, "GROUPID"));
        rule.group_type = Get(row, "GROUPTYPE") == "T" ? "technical"
                          : Get(row, "GROUPTYPE") == "S" ? "standard"
                                                          : Get(row, "GROUPTYPE");
        BwTableRows texts_of_group;
        for (const auto& text : group_texts) {
            if (Id(Get(text, "GROUPID")) == rule.group_id) texts_of_group.push_back(text);
        }
        rule.group_description = Text(texts_of_group, "TXT");
        if (groups.insert(rule.group_id).second) {
            d.groups.push_back({rule.group_id, rule.group_description, rule.group_type, "", ""});
        }
        BwTableRows texts;
        for (const auto& text : rule_texts) {
            if (Number(Get(text, "RULEID")) == ruleid) texts.push_back(text);
        }
        rule.description = Text(texts);
        rule.ref_rule = Number(Get(row, "REF_RULE")) != 0 ? Id(Get(row, "REF_RULE")) : "";
        for (const auto& [column, value] : Attributes(row)) rule.extra.emplace(column, value);
        // The fields of the rule itself are those of step 0, by position.
        std::vector<std::pair<int, std::string>> src_fields;
        std::vector<std::pair<int, std::string>> tgt_fields;
        for (const auto& f : fields) {
            if (Number(Get(f, "RULEID")) != ruleid || Number(Get(f, "STEPID")) != 0) continue;
            auto& side = Get(f, "PARAMTYPE") == "0" ? src_fields : tgt_fields;
            side.emplace_back(Number(Get(f, "RULEPOSIT")), Get(f, "FIELDNM"));
        }
        std::stable_sort(src_fields.begin(), src_fields.end());
        std::stable_sort(tgt_fields.begin(), tgt_fields.end());
        for (const auto& [_, f] : src_fields) rule.source_fields.push_back(f);
        for (const auto& [_, f] : tgt_fields) rule.target_fields.push_back(f);
        if (!rule.source_fields.empty()) rule.source_field = rule.source_fields.front();
        if (!rule.target_fields.empty()) rule.target_field = rule.target_fields.front();

        std::vector<const std::map<std::string, std::string>*> rule_steps;
        for (const auto& s : steps) {
            if (Number(Get(s, "RULEID")) == ruleid) rule_steps.push_back(&s);
        }
        std::stable_sort(rule_steps.begin(), rule_steps.end(), [](const auto* a, const auto* b) {
            return Number(Get(*a, "STEPID")) < Number(Get(*b, "STEPID"));
        });
        for (const auto* s : rule_steps) {
            auto step = MakeStep(of_version, *s, ruleid, d.warnings);
            if (rule.step.type.empty()) {
                rule.rule_type = step.type;
                rule.formula = step.formula;
                rule.constant = step.constant;
                rule.step_attributes = step.attributes;
                rule.conversion_type = step.conversion_type;
                rule.step = std::move(step);
            } else {
                rule.further_steps.push_back(std::move(step));
            }
        }
        if (rule.step.type.empty()) {
            // A rule without steps is one of its type alone.
            const auto name_of = NameOfStep(Get(row, "RULETYPE"));
            rule.rule_type = name_of.type != nullptr ? name_of.type : Get(row, "RULETYPE");
            rule.step.type = rule.rule_type;
            rule.step.kind = name_of.kind != nullptr ? name_of.kind : Lower(Get(row, "RULETYPE"));
        }
        d.rules.push_back(std::move(rule));
    }

    // Declarations and methods the other routines use.
    AddCodeRoutine(d, of_version, "global", Get(h, "GLBCODE"), "GLOBAL_CODE");
    AddCodeRoutine(d, of_version, "global", Get(h, "GLBCODE2"), "GLOBAL_CODE_2");
    AddCodeRoutine(d, of_version, "start", Get(h, "STARTROUTINE"), "START_ROUTINE");
    AddCodeRoutine(d, of_version, "end", Get(h, "ENDROUTINE"), "END_ROUTINE");
    AddCodeRoutine(d, of_version, "expert", Get(h, "EXPERT"), "EXPERT_ROUTINE");
    for (const auto& rule : d.rules) {
        std::vector<const BwTransformationStep*> all{&rule.step};
        for (const auto& s : rule.further_steps) all.push_back(&s);
        for (const auto* s : all) {
            if (s->kind != "routine") continue;
            const auto* r = Find(of_version.routines, Number(rule.id), Number(s->id));
            auto codeid = r != nullptr ? Get(*r, "CODEID") : std::string();
            if (codeid.empty()) {
                r = Find(of_version.scripts, Number(rule.id), Number(s->id));
                if (r != nullptr) codeid = Get(*r, "CODEID");
            }
            AddRoutine(d, of_version, "field", codeid, "");
            auto& routine = d.routines.back();
            routine.field = rule.target_field;
            routine.rule_id = rule.id;
            routine.method = rule.target_field.empty() ? "" : "COMPUTE_" + rule.target_field;
        }
    }
    if (objvers == "A" && (d.rules.empty() || d.target_fields.empty())) {
        d.warnings.push_back("TRFN " + d.name +
                             ": the tables hold no rules or target fields, although an active "
                             "transformation has some");
    }
    return R::Ok(std::move(d));
}

Result<BwDtpDetail, Error> BuildBwDtpFromTables(const BwDtpTables& tables, const std::string& name,
                                                const std::string& version) {
    using R = Result<BwDtpDetail, Error>;
    const auto objvers = Upper(version.empty() ? "a" : version);
    const auto rows = OfVersion(tables.dtp, objvers);
    if (rows.empty()) return R::Err(NotFound("BwReadDtpFromTables", "DTP " + Upper(name)));
    const auto& r = rows.front();
    BwDtpDetail d;
    d.name = Upper(name);
    d.media_type = kBwDtpTablesMediaType;
    d.description = Text(OfVersion(tables.texts, objvers));
    const auto [source, source_system] = SplitSourceSystem(Get(r, "SRC"));
    d.source_name = source;
    d.source_system = source_system;
    d.source_type = Get(r, "SRCTLOGO");
    d.target_name = SplitSourceSystem(Get(r, "TGT")).first;
    d.target_type = Get(r, "TGTTLOGO");
    const auto dtptype = Get(r, "DTPTYPE");
    d.type = dtptype.empty() ? "standard" : dtptype;
    d.settings = Attributes(r);
    d.header.changed_by = Get(r, "TSTPNM");
    d.header.changed_at = Timestamp(Get(r, "TIMESTMP"));
    d.header.created_by = Get(r, "OWNER");

    const auto put = [](std::map<std::string, std::string>& into, const char* key,
                        const std::string& value) {
        if (!value.empty()) into[key] = value;
    };
    const auto updmode = Get(r, "UPDMODE");
    const auto mode = updmode == "D" ? "delta" : updmode == "F" ? "full" : updmode;
    put(d.extraction_settings, "extraction_mode", mode);
    put(d.extraction_settings, "delta_only_once", Get(r, "DELTAONLYONCE"));
    put(d.extraction_settings, "init_simulation", Get(r, "INITSIMU"));
    put(d.extraction_settings, "no_aggregation", Get(r, "NOAGGR"));
    put(d.extraction_settings, "source_subtype", Get(r, "SRCTP"));
    d.request_selection_mode = mode;
    put(d.request_selection, "extraction_mode", mode);
    put(d.request_selection, "delta_only_once", Get(r, "DELTAONLYONCE"));
    put(d.execution_settings, "processing_mode", Get(r, "PROCESSMODE"));
    put(d.execution_settings, "auto_set_ok", Get(r, "AUTOQUALOK"));
    put(d.execution_settings, "auto_restart", Get(r, "AUTORESTART"));
    put(d.execution_settings, "warning_status", Get(r, "WARNINGTSTATE"));
    put(d.execution_settings, "buffer_level", Get(r, "BUFFERLEVEL"));
    put(d.error_handling, "mode", Get(r, "ERRORHANDLING"));
    put(d.error_handling, "max_errors", Get(r, "NUMBER_AT_ERR"));
    d.extra["read_from"] =
        "BW table RSBKDTP over the ADT data preview: this system has no BW Modeling REST "
        "resource for DTPs";
    d.extra["filter"] =
        "not read: the DTP keeps its filter in the compressed cluster RSBKCMD, which the data "
        "preview cannot read";
    return R::Ok(std::move(d));
}

std::string BwFormulaFromTokens(BwTableRows tokens) {
    std::stable_sort(tokens.begin(), tokens.end(), [](const auto& a, const auto& b) {
        return Number(Get(a, "LINE")) < Number(Get(b, "LINE"));
    });
    std::string formula;
    for (const auto& token : tokens) {
        const auto symbol = Get(token, "FSYM");
        if (symbol.empty()) continue;
        const bool tight =
            symbol == ")" || symbol == "," || formula.empty() || formula.back() == '(';
        formula += (tight ? "" : " ") + symbol;
    }
    return formula;
}

Result<BwTransformationDetail, Error> BwReadTransformationFromTables(IAdtSession& session,
                                                                     const std::string& name,
                                                                     const std::string& version) {
    using R = Result<BwTransformationDetail, Error>;
    const auto id = Upper(name);
    BwTrfnTables t;
    struct Read {
        const char* table;
        BwTableRows* into;
        std::vector<std::string> page_by;
    };
    const auto objvers = Upper(version.empty() ? "a" : version);
    const auto read = [&](const Read& r) -> Result<BwTableRows, Error> {
        PreviewQuery query;
        query.table = r.table;
        query.where = {{"TRANID", id}, {"OBJVERS", objvers}};
        return ReadRows(session, query, r.page_by);
    };
    const std::vector<Read> reads = {
        {"RSTRAN", &t.rstran, {}},
        {"RSTRANT", &t.texts, {}},
        {"RSTRANRULE", &t.rules, {"RULEID"}},
        {"RSTRANRULET", &t.rule_texts, {"RULEID"}},
        {"RSTRANFIELD", &t.fields, {"RULEID", "FIELDNM"}},
        {"RSTRANRULESTEP", &t.steps, {"RULEID"}},
        {"RSTRANSTEPCNST", &t.constants, {"RULEID"}},
        {"RSTRANSTEPROUT", &t.routines, {"RULEID"}},
        {"RSTRANSTEPMASTER", &t.master_reads, {"RULEID"}},
        {"RSTRANGROUPT", &t.group_texts, {"GROUPID"}},
    };
    for (const auto& r : reads) {
        auto rows = read(r);
        if (rows.IsErr()) {
            // The header and the rules are the transformation; without a text it is
            // still one. What failed is read again rather than left out.
            if (IsTransient(rows.Error()) || r.into == &t.rstran || r.into == &t.rules || r.into == &t.fields ||
                r.into == &t.steps) {
                return R::Err(std::move(rows).Error());
            }
            t.unread.push_back(std::string(r.table) + " not read: " + rows.Error().message);
            continue;
        }
        *r.into = std::move(rows).Value();
        if (r.into == &t.rstran && t.rstran.empty()) {
            return R::Err(NotFound("BwReadTransformationFromTables", "TRFN " + id));
        }
    }
    std::optional<Error> failed;
    // Tables of steps few transformations have: read only if this one has such a step.
    std::set<std::string> steptypes;
    for (const auto& step : OfVersion(t.steps, objvers)) steptypes.insert(Get(step, "STEPTYPE"));
    const auto read_details = [&](const char* table, BwTableRows& into) {
        auto rows = read({table, &into, {"RULEID"}});
        if (rows.IsErr()) {
            if (IsTransient(rows.Error())) failed = rows.Error();
            t.unread.push_back(std::string(table) + " not read: " + rows.Error().message);
            if (&into == &t.scripts) t.code_refused = true;
            return;
        }
        into.insert(into.end(), rows.Value().begin(), rows.Value().end());
    };
    if (steptypes.count("ODSO") != 0) read_details("RSTRANSTEPODSO", t.dso_reads);
    if (steptypes.count("ADSO") != 0) read_details("RSTRANSTEPADSO", t.dso_reads);
    if (steptypes.count("CURRENCY") + steptypes.count("UNIT") != 0) {
        read_details("RSTRANSTEPUNIT", t.conversions);
    }
    if (steptypes.count("IOBJ") != 0) read_details("RSTRANSTEPIOBJ", t.other_steps);

    std::set<std::string> code_ids;
    for (const auto& h : OfVersion(t.rstran, objvers)) {
        for (const char* c : {"STARTROUTINE", "ENDROUTINE", "EXPERT", "GLBCODE", "GLBCODE2"}) {
            if (!Get(h, c).empty()) code_ids.insert(Get(h, c));
        }
    }
    std::set<std::string> formula_ids;
    std::size_t routines_with_code = 0;
    for (const auto& r : OfVersion(t.routines, objvers)) {
        const auto codeid = Get(r, "CODEID");
        if (codeid.empty()) continue;
        if (Get(r, "KIND") == "FORMULA") {
            formula_ids.insert(codeid);
        } else {
            code_ids.insert(codeid);
            ++routines_with_code;
        }
    }
    const auto lines_of = [&](const char* table, const char* key, const std::string& value,
                              const char* line) {
        PreviewQuery query;
        query.table = table;
        query.where = {{key, value}, {"OBJVERS", objvers}};
        auto rows = ReadRows(session, query, {line});
        if (rows.IsErr()) {
            if (IsTransient(rows.Error())) failed = rows.Error();
            t.unread.push_back(std::string(table) + " not read for " + value + ": " +
                               rows.Error().message);
            if (std::string(table) == "RSAABAP") t.code_refused = true;
            return BwTableRows{};
        }
        return std::move(rows).Value();
    };
    for (const auto& codeid : code_ids) {
        auto lines = lines_of("RSAABAP", "CODEID", codeid, "LINE_NO");
        if (lines.empty()) continue;  // perhaps SQLScript, below; else the routine says so
        std::stable_sort(lines.begin(), lines.end(), [](const auto& a, const auto& b) {
            return Number(Get(a, "LINE_NO")) < Number(Get(b, "LINE_NO"));
        });
        auto& code = t.code[codeid];
        for (const auto& line : lines) code.push_back(Get(line, "LINE"));
    }
    const auto routine_steps = static_cast<std::size_t>(
        std::count_if(t.steps.begin(), t.steps.end(), [&](const auto& step) {
            return Get(step, "OBJVERS") == objvers && Get(step, "STEPTYPE") == "ROUTINE";
        }));
    if (t.code.size() < code_ids.size() || routine_steps > routines_with_code) {
        read_details("RSTRANSTEPSCRIPT", t.scripts);
    }
    for (const auto& formid : formula_ids) {
        const auto formula = BwFormulaFromTokens(lines_of("RSFOBUEV001", "FORMID", formid, "LINE"));
        if (!formula.empty()) t.formulas[formid] = formula;
    }
    if (failed) return R::Err(std::move(*failed));
    return BuildBwTransformationFromTables(t, id, version);
}

Result<BwDtpDetail, Error> BwReadDtpFromTables(IAdtSession& session, const std::string& name,
                                               const std::string& version) {
    using R = Result<BwDtpDetail, Error>;
    const auto id = Upper(name);
    BwDtpTables t;
    const auto read = [&](const char* table) {
        PreviewQuery query;
        query.table = table;
        query.where = {{"DTP", id}};
        return ReadRows(session, query);
    };
    auto dtp = read("RSBKDTP");
    if (dtp.IsErr()) return R::Err(std::move(dtp).Error());
    t.dtp = std::move(dtp).Value();
    if (t.dtp.empty()) return R::Err(NotFound("BwReadDtpFromTables", "DTP " + id));
    auto texts = read("RSBKDTPT");
    if (texts.IsErr() && IsTransient(texts.Error())) return R::Err(std::move(texts).Error());
    std::vector<std::string> unread;
    if (texts.IsOk()) {
        t.texts = std::move(texts).Value();
    } else {
        unread.push_back("DTPA " + id + ": RSBKDTPT not read: " + texts.Error().message);
    }
    auto detail = BuildBwDtpFromTables(t, id, version);
    if (detail.IsErr()) return detail;
    auto d = std::move(detail).Value();
    d.warnings.insert(d.warnings.end(), unread.begin(), unread.end());
    d.unread = std::move(unread);
    return R::Ok(std::move(d));
}

}  // namespace erpl_adt

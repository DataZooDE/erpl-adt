#include <erpl_adt/adt/bw_flow_tables.hpp>

#include <erpl_adt/adt/data_preview.hpp>

#include <algorithm>
#include <cctype>
#include <set>
#include <sstream>

namespace erpl_adt {

namespace {

std::string Upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

std::string Trim(const std::string& s) {
    const auto first = s.find_first_not_of(' ');
    if (first == std::string::npos) return "";
    return s.substr(first, s.find_last_not_of(' ') - first + 1);
}

std::string Get(const std::map<std::string, std::string>& row, const char* column) {
    const auto it = row.find(column);
    return it != row.end() ? it->second : std::string();
}

// A number as BW stores it ("0001", "1 "); 0 if it is none.
int Number(const std::string& text) {
    int n = 0;
    for (const char c : text) {
        if (!std::isdigit(static_cast<unsigned char>(c))) break;
        n = n * 10 + (c - '0');
    }
    return n;
}

// Leading zeros off, so that a rule id reads like the document's ("1", not "0001").
std::string Id(const std::string& text) { return std::to_string(Number(text)); }

BwTableRows OfVersion(const BwTableRows& rows, const std::string& objvers) {
    BwTableRows out;
    for (const auto& row : rows) {
        if (Get(row, "OBJVERS") == objvers) out.push_back(row);
    }
    return out;
}

// The text of the logon language if there is one, else English, else any.
std::string Text(const BwTableRows& rows, const char* column = "TXTLG") {
    std::string any;
    std::string english;
    for (const auto& row : rows) {
        auto text = Get(row, column);
        if (text.empty()) text = Get(row, "TXTMD");
        if (text.empty()) text = Get(row, "TXTSH");
        if (text.empty()) continue;
        if (Get(row, "LANGU") == "E") english = text;
        if (any.empty()) any = text;
    }
    return !english.empty() ? english : any;
}

// "ZSALES                        ZFILE": a DataSource is named with its source system.
std::pair<std::string, std::string> SplitSourceSystem(const std::string& name) {
    const auto gap = name.find(' ');
    if (gap == std::string::npos) return {name, ""};
    return {name.substr(0, gap), Trim(name.substr(gap))};
}

// "20261224145546" -> "2026-12-24T14:55:46Z" (BW keeps UTC time stamps).
std::string Timestamp(const std::string& text) {
    if (text.size() < 14 || text.find_first_not_of("0123456789") < 14) return "";
    if (text.compare(0, 4, "0000") == 0) return "";
    return text.substr(0, 4) + "-" + text.substr(4, 2) + "-" + text.substr(6, 2) + "T" +
           text.substr(8, 2) + ":" + text.substr(10, 2) + ":" + text.substr(12, 2) + "Z";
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
    }
    if (const auto conv = Get(row, "SET_CONV"); conv == "X") {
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

void AddCodeRoutine(BwTransformationDetail& d, const BwTrfnTables& t, const char* kind,
                    const std::string& codeid, const char* method) {
    if (codeid.empty()) return;
    BwTrfnRoutine routine;
    routine.kind = kind;
    routine.method = method;
    routine.class_name = d.class_name_a;
    const auto it = t.code.find(codeid);
    if (it != t.code.end()) {
        routine.source = Join(it->second);
        routine.extracted = true;
        routine.source_uri = "table:RSAABAP?CODEID=" + codeid;
    } else {
        d.warnings.push_back(std::string(kind) + " routine: code " + codeid +
                             " not found in RSAABAP");
    }
    d.routines.push_back(std::move(routine));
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
        for (const auto& text : group_texts) {
            if (Id(Get(text, "GROUPID")) == rule.group_id && !Get(text, "TXT").empty()) {
                rule.group_description = Get(text, "TXT");
            }
        }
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

    AddCodeRoutine(d, tables, "start", Get(h, "STARTROUTINE"), "START_ROUTINE");
    AddCodeRoutine(d, tables, "end", Get(h, "ENDROUTINE"), "END_ROUTINE");
    AddCodeRoutine(d, tables, "expert", Get(h, "EXPERT"), "EXPERT_ROUTINE");
    for (const auto& rule : d.rules) {
        std::vector<const BwTransformationStep*> all{&rule.step};
        for (const auto& s : rule.further_steps) all.push_back(&s);
        for (const auto* s : all) {
            if (s->kind != "routine") continue;
            const auto* r = Find(of_version.routines, Number(rule.id), Number(s->id));
            const auto codeid = r != nullptr ? Get(*r, "CODEID") : std::string();
            const auto before = d.routines.size();
            AddCodeRoutine(d, tables, "field", codeid, "");
            if (d.routines.size() == before) {
                d.warnings.push_back("rule " + rule.id + ": its routine names no code");
                continue;
            }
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

namespace {

Result<BwTableRows, Error> ReadRows(IAdtSession& session, const char* table,
                                    std::vector<PreviewFilter> where) {
    using R = Result<BwTableRows, Error>;
    PreviewQuery query;
    query.table = table;
    query.where = std::move(where);
    query.rows = kMaxPreviewRows;
    auto preview = ReadDataPreview(session, query);
    if (preview.IsErr()) return R::Err(std::move(preview).Error());
    BwTableRows rows;
    const auto& p = preview.Value();
    for (const auto& values : p.rows) {
        std::map<std::string, std::string> row;
        for (std::size_t i = 0; i < p.columns.size() && i < values.size(); ++i) {
            row[p.columns[i].name] = Trim(values[i]);
        }
        rows.push_back(std::move(row));
    }
    return R::Ok(std::move(rows));
}

}  // namespace

Result<BwTransformationDetail, Error> BwReadTransformationFromTables(IAdtSession& session,
                                                                     const std::string& name,
                                                                     const std::string& version) {
    using R = Result<BwTransformationDetail, Error>;
    const auto id = Upper(name);
    const PreviewFilter by_id{"TRANID", id};
    BwTrfnTables t;
    const std::vector<std::pair<const char*, BwTableRows*>> reads = {
        {"RSTRAN", &t.rstran},          {"RSTRANT", &t.texts},
        {"RSTRANRULE", &t.rules},       {"RSTRANRULET", &t.rule_texts},
        {"RSTRANFIELD", &t.fields},     {"RSTRANRULESTEP", &t.steps},
        {"RSTRANSTEPCNST", &t.constants}, {"RSTRANSTEPROUT", &t.routines},
        {"RSTRANSTEPMASTER", &t.master_reads}, {"RSTRANGROUPT", &t.group_texts},
    };
    for (const auto& [table, into] : reads) {
        auto rows = ReadRows(session, table, {by_id});
        if (rows.IsErr()) {
            // The header and the rules are the transformation; without a text it is still one.
            if (into == &t.rstran || into == &t.rules || into == &t.fields || into == &t.steps) {
                return R::Err(std::move(rows).Error());
            }
            continue;
        }
        *into = std::move(rows).Value();
        if (into == &t.rstran && t.rstran.empty()) {
            return R::Err(NotFound("BwReadTransformationFromTables", "TRFN " + id));
        }
    }
    const auto objvers = Upper(version.empty() ? "a" : version);
    std::set<std::string> code_ids;
    for (const auto& h : OfVersion(t.rstran, objvers)) {
        for (const char* c : {"STARTROUTINE", "ENDROUTINE", "EXPERT"}) {
            if (!Get(h, c).empty()) code_ids.insert(Get(h, c));
        }
    }
    std::set<std::string> formula_ids;
    for (const auto& r : OfVersion(t.routines, objvers)) {
        const auto codeid = Get(r, "CODEID");
        if (codeid.empty()) continue;
        if (Get(r, "KIND") == "FORMULA") {
            formula_ids.insert(codeid);
        } else {
            code_ids.insert(codeid);
        }
    }
    for (const auto& codeid : code_ids) {
        auto rows = ReadRows(session, "RSAABAP", {{"CODEID", codeid}, {"OBJVERS", objvers}});
        if (rows.IsErr()) continue;  // the routine says so
        auto lines = std::move(rows).Value();
        std::stable_sort(lines.begin(), lines.end(), [](const auto& a, const auto& b) {
            return Number(Get(a, "LINE_NO")) < Number(Get(b, "LINE_NO"));
        });
        auto& code = t.code[codeid];
        for (const auto& line : lines) code.push_back(Get(line, "LINE"));
    }
    for (const auto& formid : formula_ids) {
        auto rows = ReadRows(session, "RSFOBUEV001", {{"FORMID", formid}, {"OBJVERS", objvers}});
        if (rows.IsErr()) continue;
        const auto formula = BwFormulaFromTokens(std::move(rows).Value());
        if (!formula.empty()) t.formulas[formid] = formula;
    }
    return BuildBwTransformationFromTables(t, id, version);
}

Result<BwDtpDetail, Error> BwReadDtpFromTables(IAdtSession& session, const std::string& name,
                                               const std::string& version) {
    using R = Result<BwDtpDetail, Error>;
    const auto id = Upper(name);
    BwDtpTables t;
    auto dtp = ReadRows(session, "RSBKDTP", {{"DTP", id}});
    if (dtp.IsErr()) return R::Err(std::move(dtp).Error());
    t.dtp = std::move(dtp).Value();
    if (t.dtp.empty()) return R::Err(NotFound("BwReadDtpFromTables", "DTP " + id));
    auto texts = ReadRows(session, "RSBKDTPT", {{"DTP", id}});
    if (texts.IsOk()) t.texts = std::move(texts).Value();
    return BuildBwDtpFromTables(t, id, version);
}

}  // namespace erpl_adt

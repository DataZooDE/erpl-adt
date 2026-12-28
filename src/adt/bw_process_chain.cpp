#include <erpl_adt/adt/bw_process_chain.hpp>

#include "bw_tables.hpp"

#include <algorithm>
#include <tuple>

namespace erpl_adt {

using namespace bw_tables;

namespace {

using Row = std::map<std::string, std::string>;

PreviewQuery Active(const char* table) {
    PreviewQuery query;
    query.table = table;
    query.where = {{"OBJVERS", "A"}};
    return query;
}

std::vector<std::string> List(const std::set<std::string>& names) {
    return {names.begin(), names.end()};
}

// The chains with a process of the type `type` for one of `variants`.
Result<std::set<std::string>, Error> ChainsRunning(IAdtSession& session, const char* type,
                                                   const std::set<std::string>& variants) {
    using R = Result<std::set<std::string>, Error>;
    auto query = Active("RSPCCHAIN");
    query.columns = {"CHAIN_ID", "TYPE", "VARIANTE"};
    query.where.push_back({"TYPE", type});
    auto rows = ReadRowsOf(session, query, "VARIANTE", List(variants), "CHAIN_ID");
    if (rows.IsErr()) return R::Err(std::move(rows).Error());
    std::set<std::string> chains;
    for (const auto& row : rows.Value()) chains.insert(Get(row, "CHAIN_ID"));
    return R::Ok(std::move(chains));
}

std::set<std::string> Subchains(const BwTableRows& processes) {
    std::set<std::string> names;
    for (const auto& row : processes) {
        if (Get(row, "TYPE") == "CHAIN") names.insert(Get(row, "VARIANTE"));
    }
    return names;
}

bool Loads(const BwTableRows& processes) {
    return std::any_of(processes.begin(), processes.end(), [](const Row& row) {
        const auto type = Get(row, "TYPE");
        return type == "DTP_LOAD" || type == "LOADING";
    });
}

using ChainRows = std::map<std::string, BwTableRows>;  // chain -> its processes

// Reads the processes of `names` into `all`, those that are not in it yet.
Result<void, Error> ReadProcesses(IAdtSession& session, const std::set<std::string>& names,
                                  ChainRows& all) {
    std::set<std::string> missing;
    for (const auto& name : names) {
        if (all.emplace(name, BwTableRows{}).second) missing.insert(name);
    }
    auto rows = ReadRowsOf(session, Active("RSPCCHAIN"), "CHAIN_ID", List(missing), "VARIANTE");
    if (rows.IsErr()) return Result<void, Error>::Err(std::move(rows).Error());
    for (const auto& row : rows.Value()) all[Get(row, "CHAIN_ID")].push_back(row);
    return Result<void, Error>::Ok();
}

// Adds the subchains of `chains` that load nothing, at any depth.
Result<void, Error> AddSubchains(IAdtSession& session, std::set<std::string>& chains,
                                 ChainRows& processes) {
    // Down to the first load on each way: what lies below one is of no interest.
    for (auto level = chains; !level.empty();) {
        auto read = ReadProcesses(session, level, processes);
        if (read.IsErr()) return read;
        std::set<std::string> next;
        for (const auto& chain : level) {
            if (chains.count(chain) == 0 && Loads(processes[chain])) continue;
            for (const auto& sub : Subchains(processes[chain])) {
                if (processes.count(sub) == 0) next.insert(sub);
            }
        }
        level = std::move(next);
    }
    // A chain above a load loads, too.
    std::set<std::string> loading;
    for (const auto& [chain, rows] : processes) {
        if (Loads(rows)) loading.insert(chain);
    }
    for (bool more = true; more;) {
        more = false;
        for (const auto& [chain, rows] : processes) {
            if (loading.count(chain) != 0) continue;
            for (const auto& sub : Subchains(rows)) {
                if (loading.count(sub) == 0) continue;
                more = loading.insert(chain).second;
                break;
            }
        }
    }
    for (std::vector<std::string> open(chains.begin(), chains.end()); !open.empty();) {
        const auto chain = open.back();
        open.pop_back();
        for (const auto& sub : Subchains(processes[chain])) {
            if (loading.count(sub) != 0 || processes[sub].empty()) continue;
            if (chains.insert(sub).second) open.push_back(sub);
        }
    }
    return Result<void, Error>::Ok();
}

std::string Event(const Row& row, const std::string& which) {
    const auto event = Get(row, ("EVENT_" + which).c_str());
    return event.empty() ? "" : event + "|" + Get(row, ("EVENTP_" + which).c_str());
}

BwChainStepRef RefOf(const Row& row) {
    return {Get(row, "TYPE"), Get(row, "VARIANTE"), Number(Get(row, "LNR"))};
}

// The processes in the order they run. A process starts on an event that
// another one raises when it ends well (green) or fails (red).
std::vector<BwChainStep> OrderedSteps(const BwTableRows& rows) {
    std::vector<BwChainStep> steps;
    std::vector<std::vector<std::size_t>> waits_for(rows.size());
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const auto ref = RefOf(rows[i]);
        BwChainStep step;
        step.type = ref.type;
        step.variant = ref.variant;
        step.number = ref.number;
        step.position = 1;
        const auto starts_on = Event(rows[i], "START");
        for (std::size_t j = 0; j < rows.size() && !starts_on.empty(); ++j) {
            const auto green = Event(rows[j], "GREEN");
            const auto red = Get(rows[j], "GREEN_EQ_RED") == "X" ? green : Event(rows[j], "RED");
            if (green == starts_on) step.after_success.push_back(RefOf(rows[j]));
            if (red == starts_on) step.after_failure.push_back(RefOf(rows[j]));
            if (green == starts_on || red == starts_on) waits_for[i].push_back(j);
        }
        for (auto* refs : {&step.after_success, &step.after_failure}) {
            std::sort(refs->begin(), refs->end(), [](const auto& a, const auto& b) {
                return std::tie(a.type, a.variant, a.number) <
                       std::tie(b.type, b.variant, b.number);
            });
        }
        steps.push_back(std::move(step));
    }
    // The longest way from a start; the number of rounds ends one in a circle.
    for (std::size_t round = 1; round < steps.size(); ++round) {
        bool moved = false;
        for (std::size_t i = 0; i < steps.size(); ++i) {
            for (const auto j : waits_for[i]) {
                const auto after = std::min(steps[j].position + 1, static_cast<int>(steps.size()));
                if (after <= steps[i].position) continue;
                steps[i].position = after;
                moved = true;
            }
        }
        if (!moved) break;
    }
    std::stable_sort(steps.begin(), steps.end(), [](const auto& a, const auto& b) {
        return std::tie(a.position, a.type, a.variant, a.number) <
               std::tie(b.position, b.type, b.variant, b.number);
    });
    return steps;
}

std::vector<BwChainObject> ObjectsOf(const BwChainStep& step) {
    if (step.type == "DTP_LOAD") return {{"DTPA", step.variant}};
    if (step.type == "CHAIN") return {{"RSPC", step.variant}};
    static const std::map<std::string, std::string> kTypes = {
        {"DTA_ADSO", "ADSO"}, {"INFOOBJECT", "IOBJ"}, {"PROGRAM", "PROG"}};
    std::vector<BwChainObject> objects;
    for (const auto& parameter : step.parameters) {
        const auto type = kTypes.find(parameter.name);
        if (type == kTypes.end() || parameter.low.empty() || parameter.sign == "E" ||
            parameter.option != "EQ") {
            continue;
        }
        objects.push_back({type->second, parameter.low});
    }
    return objects;
}

// "20261228" -> "2026-12-28", "063000" -> "06:30:00"; empty for none.
std::string Date(const std::string& text) {
    if (text.size() != 8 || Number(text) == 0) return "";
    return text.substr(0, 4) + "-" + text.substr(4, 2) + "-" + text.substr(6, 2);
}
std::string Time(const std::string& text) {
    if (text.size() != 6) return "";
    return text.substr(0, 2) + ":" + text.substr(2, 2) + ":" + text.substr(4, 2);
}

// Every column with a value, but the keys and zeros.
void AddSettings(const Row& row, std::map<std::string, std::string>& settings) {
    static const std::set<std::string> kNot = {"CHAIN_ID", "OBJVERS", "VARIANTE", "TSTPNM",
                                               "TIMESTMP", "CREATED"};
    for (const auto& [column, value] : row) {
        if (kNot.count(column) != 0 || value.find_first_not_of('0') == std::string::npos) continue;
        settings.emplace(column, value);
    }
}

void AddStart(const Row& trigger, BwProcessChain& chain) {
    AddSettings(trigger, chain.settings);
    const auto type = Get(trigger, "STARTDTTYP");
    if (Get(trigger, "META") == "X") {
        chain.start_type = "by_chain_or_program";
        return;
    }
    chain.start_event = Get(trigger, "EVENTID");
    if (!chain.start_event.empty()) {
        chain.start_type = "event";
    } else if (type == "I") {
        chain.start_type = "immediate";
    } else if (type == "D") {
        chain.start_type = "scheduled";
        chain.start_date = Date(Get(trigger, "SDLSTRTDT"));
        chain.start_time = Time(Get(trigger, "SDLSTRTTM"));
    } else {
        chain.start_type = "other";
    }
    if (Get(trigger, "PERIODIC") != "X") return;
    for (const auto& [column, unit] :
         {std::pair{"PRDMONTHS", "months"}, std::pair{"PRDWEEKS", "weeks"},
          std::pair{"PRDDAYS", "days"}, std::pair{"PRDHOURS", "hours"},
          std::pair{"PRDMINS", "minutes"}}) {
        const auto n = Number(Get(trigger, column));
        if (n == 0) continue;
        chain.repeats_every += (chain.repeats_every.empty() ? "" : ", ") + std::to_string(n) +
                               " " + unit;
    }
}

// "ZSALES                        ZFILE": without the source system.
std::string FirstWord(const std::string& name) { return name.substr(0, name.find(' ')); }

// The rows by the value of `column`.
std::map<std::string, BwTableRows> By(const char* column, BwTableRows rows) {
    std::map<std::string, BwTableRows> found;
    for (auto& row : rows) found[Get(row, column)].push_back(std::move(row));
    return found;
}

}  // namespace

Result<std::vector<BwProcessChain>, Error> BwReadProcessChains(IAdtSession& session,
                                                               const std::set<std::string>& dtps,
                                                               const std::set<std::string>& known) {
    using R = Result<std::vector<BwProcessChain>, Error>;
    auto found = ChainsRunning(session, "DTP_LOAD", dtps);
    if (found.IsErr()) return R::Err(std::move(found).Error());
    std::set<std::string> chains;
    for (auto level = std::move(found).Value(); !level.empty();) {
        std::set<std::string> added;
        for (const auto& chain : level) {
            if (chains.insert(chain).second) added.insert(chain);
        }
        if (added.empty()) break;
        auto above = ChainsRunning(session, "CHAIN", added);
        if (above.IsErr()) return R::Err(std::move(above).Error());
        level = std::move(above).Value();
    }
    chains.insert(known.begin(), known.end());
    if (chains.empty()) return R::Ok({});

    ChainRows processes;
    auto added = AddSubchains(session, chains, processes);
    if (added.IsErr()) return R::Err(std::move(added).Error());
    for (const auto& name : known) {
        if (processes[name].empty()) chains.erase(name);  // deleted
    }

    const auto ids = List(chains);
    auto texts = ReadRowsOf(session, Active("RSPCCHAINT"), "CHAIN_ID", ids);
    if (texts.IsErr()) return R::Err(std::move(texts).Error());
    auto attributes = ReadRowsOf(session, Active("RSPCCHAINATTR"), "CHAIN_ID", ids);
    if (attributes.IsErr()) return R::Err(std::move(attributes).Error());

    std::set<std::string> triggers;
    std::set<std::string> variants;
    std::set<std::string> loads;
    for (const auto& id : ids) {
        for (const auto& row : processes[id]) {
            const auto type = Get(row, "TYPE");
            (type == "TRIGGER"    ? triggers
             : type == "DTP_LOAD" ? loads
                                  : variants)
                .insert(Get(row, "VARIANTE"));
        }
    }
    auto starts = ReadRowsOf(session, Active("RSPCTRIGGER"), "VARIANTE", List(triggers));
    if (starts.IsErr()) return R::Err(std::move(starts).Error());
    auto parameters = ReadRowsOf(session, Active("RSPCVARIANT"), "VARIANTE", List(variants), "LNR");
    if (parameters.IsErr()) return R::Err(std::move(parameters).Error());
    auto query = Active("RSBKDTP");
    query.columns = {"DTP", "SRC", "SRCTLOGO", "TGT", "TGTTLOGO"};
    auto ends = ReadRowsOf(session, query, "DTP", List(loads));
    if (ends.IsErr()) return R::Err(std::move(ends).Error());

    const auto texts_of = By("CHAIN_ID", std::move(texts).Value());
    const auto attributes_of = By("CHAIN_ID", std::move(attributes).Value());
    const auto starts_of = By("VARIANTE", std::move(starts).Value());
    const auto ends_of = By("DTP", std::move(ends).Value());
    auto parameters_of = By("VARIANTE", std::move(parameters).Value());
    for (auto& [_, rows] : parameters_of) {
        std::stable_sort(rows.begin(), rows.end(), [](const Row& x, const Row& y) {
            return Number(Get(x, "LNR")) < Number(Get(y, "LNR"));
        });
    }
    const auto rows_of = [](const std::map<std::string, BwTableRows>& rows,
                            const std::string& key) -> const BwTableRows& {
        static const BwTableRows kNone;
        const auto it = rows.find(key);
        return it != rows.end() ? it->second : kNone;
    };
    std::vector<BwProcessChain> result;
    for (const auto& id : ids) {
        BwProcessChain chain;
        chain.name = id;
        chain.media_type = kBwChainTablesMediaType;
        chain.description = Text(rows_of(texts_of, id));
        for (const auto& row : rows_of(attributes_of, id)) {
            chain.header.changed_by = Get(row, "TSTPNM");
            chain.header.changed_at = Timestamp(Get(row, "TIMESTMP"));
            chain.header.created_at = Timestamp(Get(row, "CREATED"));
            AddSettings(row, chain.settings);
        }
        chain.steps = OrderedSteps(processes[id]);
        for (auto& step : chain.steps) {
            if (step.type == "TRIGGER") {
                for (const auto& row : rows_of(starts_of, step.variant)) AddStart(row, chain);
            }
            for (const auto& row : rows_of(ends_of, step.variant)) {
                if (step.type != "DTP_LOAD") break;
                step.load_source = FirstWord(Get(row, "SRC"));
                step.load_source_type = Get(row, "SRCTLOGO");
                step.load_target = FirstWord(Get(row, "TGT"));
                step.load_target_type = Get(row, "TGTTLOGO");
            }
            for (const auto& row : rows_of(parameters_of, step.variant)) {
                if (Get(row, "TYPE") != step.type) continue;
                step.parameters.push_back({Get(row, "FNAM"), Get(row, "SIGN"), Get(row, "OPT"),
                                           Get(row, "LOW"), Get(row, "HIGH")});
            }
            step.objects = ObjectsOf(step);
        }
        result.push_back(std::move(chain));
    }
    return R::Ok(std::move(result));
}

}  // namespace erpl_adt

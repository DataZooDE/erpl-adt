#include "bw_field_pairs.hpp"

#include <algorithm>
#include <cctype>

namespace erpl_adt {

namespace {

std::vector<std::string> Fields(const std::vector<std::string>& all, const std::string& one) {
    return !all.empty() || one.empty() ? all : std::vector<std::string>{one};
}

std::string Upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

// The names in a formula; what stands in quotes is a value.
std::set<std::string> NamesIn(const std::string& formula) {
    std::set<std::string> names;
    std::string name;
    bool quoted = false;
    for (const char c : formula + " ") {
        if (c == '\'') quoted = !quoted;
        if (!quoted && (std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '/')) {
            name += c;
            continue;
        }
        if (!name.empty()) names.insert(Upper(name));
        name.clear();
    }
    return names;
}

// CALDAY and 0CALDAY are the same field.
bool SameName(const std::string& a, const std::string& b) {
    const auto bare = [](const std::string& s) { return !s.empty() && s[0] == '0' ? s.substr(1) : s; };
    return Upper(bare(a)) == Upper(bare(b));
}

std::vector<const BwTransformationStep*> Steps(const BwTransformationRule& rule) {
    std::vector<const BwTransformationStep*> steps{&rule.step};
    for (const auto& step : rule.further_steps) steps.push_back(&step);
    return steps;
}

}  // namespace

void BwFieldRoles::Learn(const std::string& name, const BwElementDetail& element) {
    const auto type = Upper(element.data_type);
    if (element.role == "unit" || type == "CUKY" || type == "UNIT") units.insert(name);
    if (!element.unit_element.empty()) units.insert(element.unit_element);
    if (!element.unit_element.empty() || !element.fixed_currency.empty() ||
        !element.fixed_unit.empty() || element.role == "key_figure" || type == "CURR" ||
        type == "QUAN") {
        measures.insert(name);
    }
}

bool BwFieldRoles::IsUnit(const std::string& name) const {
    return units.count(name) != 0 || name == "0CURRENCY" || name == "0UNIT";
}

bool BwFieldRoles::IsMeasure(const std::string& name) const {
    return measures.count(name) != 0 && !IsUnit(name);
}

std::vector<BwFieldPair> PairRuleFields(const BwTransformationRule& rule,
                                        const BwFieldRoles& sources,
                                        const BwFieldRoles& targets) {
    const auto from = Fields(rule.source_fields, rule.source_field);
    const auto to = Fields(rule.target_fields, rule.target_field);
    std::vector<BwFieldPair> pairs;
    if (from.empty()) {
        for (const auto& t : to) pairs.push_back({"", t, false});
        return pairs;
    }

    std::vector<std::string> units;
    std::vector<std::string> values;
    for (const auto& s : from) (sources.IsUnit(s) ? units : values).push_back(s);
    const bool unit_written =
        std::any_of(to.begin(), to.end(), [&](const auto& t) { return targets.IsUnit(t); });

    bool any_code = false;    // code may use any field for any other
    bool only_copies = true;  // direct assignments and formulas say what they use
    std::set<std::string> in_formula;
    for (const auto* step : Steps(rule)) {
        any_code |= step->kind == "routine" || step->kind == "expert";
        only_copies &= step->kind == "direct" || step->kind == "formula" || step->kind == "time" ||
                       step->kind == "noupdate" || step->conversion_type == "conversion_exit";
        in_formula.merge(NamesIn(step->formula));
    }
    in_formula.merge(NamesIn(rule.formula));

    for (const auto& t : to) {
        std::vector<BwFieldPair> of_target;
        if (targets.IsUnit(t) && !units.empty()) {
            for (const auto& u : units) of_target.push_back({u, t, false});
            if (any_code) {
                for (const auto& v : values) of_target.push_back({v, t, false});
            }
            std::stable_partition(of_target.begin(), of_target.end(),
                                  [&](const auto& p) { return SameName(p.from, t); });
        } else {
            for (const auto& v : values) of_target.push_back({v, t, false});
            const auto rank = [&](const BwFieldPair& p) {
                if (SameName(p.from, t)) return 0;
                return targets.IsMeasure(t) && sources.IsMeasure(p.from) ? 1 : 2;
            };
            std::stable_sort(of_target.begin(), of_target.end(),
                             [&](const auto& a, const auto& b) { return rank(a) < rank(b); });
            for (const auto& u : units) {
                if (in_formula.count(Upper(u)) != 0) {
                    of_target.push_back({u, t, false});  // the value depends on it
                } else if (!unit_written || !only_copies || values.empty()) {
                    of_target.push_back({u, t, !values.empty()});
                }
            }
        }
        pairs.insert(pairs.end(), of_target.begin(), of_target.end());
    }
    return pairs;
}

}  // namespace erpl_adt

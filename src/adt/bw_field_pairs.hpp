#pragma once

#include <erpl_adt/adt/bw_lineage.hpp>

#include <set>
#include <string>
#include <vector>

// Which source field of a transformation rule a target field comes from. BW
// stores the fields a rule reads and the fields it writes, but not which
// belongs to which: a rule for an amount has the amount and its currency on
// both sides.
namespace erpl_adt {

// What is known of the fields of one side.
struct BwFieldRoles {
    std::set<std::string> units;     // hold a currency or a unit of measure
    std::set<std::string> measures;  // hold an amount, a quantity or a number

    // From the description of a field; of what it does not say nothing is assumed.
    void Learn(const std::string& name, const BwElementDetail& element);
    [[nodiscard]] bool IsUnit(const std::string& name) const;
    [[nodiscard]] bool IsMeasure(const std::string& name) const;
};

struct BwFieldPair {
    std::string from;  // empty: the rule reads no field
    std::string to;
    bool unit = false;  // `from` only gives the unit of the value in `to`
};

// The pairs of a rule, for each target field in the rule's order; the field the
// value comes from is the first of its target. If the roles do not tell the
// fields apart, every source field is paired with every target field.
[[nodiscard]] std::vector<BwFieldPair> PairRuleFields(const BwTransformationRule& rule,
                                                      const BwFieldRoles& sources,
                                                      const BwFieldRoles& targets);

}  // namespace erpl_adt

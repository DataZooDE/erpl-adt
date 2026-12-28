#include <catch2/catch_test_macros.hpp>

#include "../../src/adt/bw_field_pairs.hpp"

#include <string>
#include <vector>

using namespace erpl_adt;

namespace {

BwTransformationRule Rule(std::vector<std::string> from, std::vector<std::string> to,
                          const std::string& kind = "direct", const std::string& formula = "") {
    BwTransformationRule rule;
    rule.source_fields = std::move(from);
    rule.target_fields = std::move(to);
    rule.step.kind = kind;
    rule.step.formula = formula;
    return rule;
}

BwFieldRoles Roles(std::set<std::string> units, std::set<std::string> measures) {
    return {std::move(units), std::move(measures)};
}

// "NETWR>ZORDVAL WAERK>0CURRENCY"; a unit of a value is marked with *.
std::string Text(const std::vector<BwFieldPair>& pairs) {
    std::string text;
    for (const auto& p : pairs) {
        text += (text.empty() ? "" : " ") + p.from + (p.unit ? "*" : "") + ">" + p.to;
    }
    return text;
}

}  // namespace

TEST_CASE("Field pairs: an amount comes from the amount, its currency from the currency",
          "[adt][bw][fieldpairs]") {
    // As A4H stores the rule: the currency stands first on both sides.
    CHECK(Text(PairRuleFields(Rule({"0CURRENCY", "ZORDVAL"}, {"0CURRENCY", "ZORDVAL"}), {}, {})) ==
          "0CURRENCY>0CURRENCY ZORDVAL>ZORDVAL");
    CHECK(Text(PairRuleFields(Rule({"NETWR", "WAERK"}, {"0CURRENCY", "ZORDVAL"}),
                              Roles({"WAERK"}, {"NETWR"}), Roles({}, {"ZORDVAL"}))) ==
          "WAERK>0CURRENCY NETWR>ZORDVAL");
}

TEST_CASE("Field pairs: a formula takes what it names", "[adt][bw][fieldpairs]") {
    const auto sources = Roles({"MEINS"}, {"BUCHM"});
    const auto targets = Roles({}, {"ZBOOKQTY"});
    // The amount first, although a flag stands before it in the rule.
    CHECK(Text(PairRuleFields(Rule({"XLOEK", "BUCHM", "MEINS"}, {"0UNIT", "ZBOOKQTY"}, "formula",
                                   "IF (XLOEK <> '', 0, BUCHM)"),
                              sources, targets)) ==
          "MEINS>0UNIT BUCHM>ZBOOKQTY XLOEK>ZBOOKQTY");
    // A unit the formula reads decides the value; in quotes it is only a text.
    CHECK(Text(PairRuleFields(Rule({"BUCHM", "MEINS"}, {"0UNIT", "ZBOOKQTY"}, "formula",
                                   "IF (MEINS = 'KG', BUCHM, 0)"),
                              sources, targets)) == "MEINS>0UNIT BUCHM>ZBOOKQTY MEINS>ZBOOKQTY");
    CHECK(Text(PairRuleFields(Rule({"BUCHM", "MEINS"}, {"0UNIT", "ZBOOKQTY"}, "formula",
                                   "IF (BUCHM = 'MEINS', BUCHM, 0)"),
                              sources, targets)) == "MEINS>0UNIT BUCHM>ZBOOKQTY");
}

TEST_CASE("Field pairs: code and translations also read the unit", "[adt][bw][fieldpairs]") {
    CHECK(Text(PairRuleFields(Rule({"0CURRENCY", "ZBILVAL"}, {"ZBILUSD"}, "routine"), {},
                              Roles({}, {"ZBILUSD"}))) == "ZBILVAL>ZBILUSD 0CURRENCY*>ZBILUSD");
    CHECK(Text(PairRuleFields(Rule({"0CURRENCY", "ZBILVAL"}, {"0CURRENCY", "ZBILVAL"}, "conversion"),
                              {}, {})) == "0CURRENCY>0CURRENCY ZBILVAL>ZBILVAL 0CURRENCY*>ZBILVAL");
    auto rule = Rule({"0CURRENCY", "ZBILVAL"}, {"0CURRENCY", "ZBILVAL"});
    BwTransformationStep translate;
    translate.kind = "conversion";
    translate.conversion_type = "ZRATE";
    rule.further_steps.push_back(translate);
    CHECK(Text(PairRuleFields(rule, {}, {})) ==
          "0CURRENCY>0CURRENCY ZBILVAL>ZBILVAL 0CURRENCY*>ZBILVAL");
}

TEST_CASE("Field pairs: without a way to tell the fields apart every pair stays",
          "[adt][bw][fieldpairs]") {
    CHECK(Text(PairRuleFields(Rule({"A", "B"}, {"C", "D"}), {}, {})) == "A>C B>C A>D B>D");
    CHECK(Text(PairRuleFields(Rule({"CALDAY", "D"}, {"0CALDAY"}), {}, {})) ==
          "CALDAY>0CALDAY D>0CALDAY");
    // Only one side known: nothing is dropped.
    CHECK(Text(PairRuleFields(Rule({"NETWR", "WAERK"}, {"0CURRENCY", "ZORDVAL"}), {}, {})) ==
          "NETWR>0CURRENCY WAERK>0CURRENCY NETWR>ZORDVAL WAERK>ZORDVAL");
    // A unit read, no unit written: the value keeps the hint.
    CHECK(Text(PairRuleFields(Rule({"NETWR", "WAERK"}, {"ZORDVAL"}), Roles({"WAERK"}, {}), {})) ==
          "NETWR>ZORDVAL WAERK*>ZORDVAL");
}

TEST_CASE("Field pairs: a constant has no source field", "[adt][bw][fieldpairs]") {
    CHECK(Text(PairRuleFields(Rule({}, {"ZPLANT"}, "constant"), {}, {})) == ">ZPLANT");
}

TEST_CASE("Field roles: what a field's description says", "[adt][bw][fieldpairs]") {
    BwFieldRoles roles;
    BwElementDetail amount;
    amount.unit_element = "WAERK";
    roles.Learn("NETWR", amount);
    BwElementDetail unit;
    unit.data_type = "UNIT";
    roles.Learn("VRKME", unit);
    roles.Learn("ABGRU", {});
    CHECK(roles.IsMeasure("NETWR"));
    CHECK(roles.IsUnit("WAERK"));
    CHECK(roles.IsUnit("VRKME"));
    CHECK_FALSE(roles.IsUnit("ABGRU"));
    CHECK_FALSE(roles.IsMeasure("ABGRU"));
}

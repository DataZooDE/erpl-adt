#include <catch2/catch_test_macros.hpp>

#include "../../src/adt/ddic_ddl_parser.hpp"

#include <fstream>
#include <sstream>
#include <string>
#include <variant>

using namespace erpl_adt;
using namespace erpl_adt::ddic_ddl;

namespace {

std::string LoadFixture(const std::string& filename) {
    const std::string this_file = __FILE__;
    const auto test_dir = this_file.substr(0, this_file.find_last_of("/\\"));
    std::ifstream in(test_dir.substr(0, test_dir.find_last_of("/\\")) + "/testdata/" + filename,
                     std::ios::binary);
    REQUIRE(in.good());
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

const TableField& Field(const DdlDefinition& ddl, std::size_t i) {
    REQUIRE(i < ddl.components.size());
    REQUIRE(std::holds_alternative<TableField>(ddl.components[i]));
    return std::get<TableField>(ddl.components[i]);
}

const Include& Included(const DdlDefinition& ddl, std::size_t i) {
    REQUIRE(i < ddl.components.size());
    REQUIRE(std::holds_alternative<Include>(ddl.components[i]));
    return std::get<Include>(ddl.components[i]);
}

DdlDefinition Body(const std::string& components) {
    auto ddl = ParseDdl("define table t {\n" + components + "\n}");
    REQUIRE(ddl.is_definition);
    return ddl;
}

}  // namespace

// The DDL an old ECC system returns for T001, from GitHub issue #133.
TEST_CASE("ParseDdl: ECC `define type` of a transparent table", "[adt][ddic][ddl]") {
    const auto ddl = ParseDdl(R"(@EndUserText.label : 'Company Codes'
@AbapCatalog.enhancementCategory : #EXTENSIBLE_ANY
define type t001 {
  key mandt : mandt not null
    with foreign key [0..*,1] t000
      where mandt = t001.mandt;
  key bukrs : bukrs not null;
  butxt     : butxt;
  land1     : land1
    with foreign key [0..*,1] t005
      where mandt = t001.mandt
        and land1 = t001.land1;
  xbbsc     : /srmerp/xbbsc;
  include si_t001;
}
)");
    REQUIRE(ddl.is_definition);
    CHECK(ddl.unparsed.empty());
    CHECK(ddl.label == "Company Codes");
    CHECK(ddl.delivery_class.empty());
    CHECK_FALSE(ddl.not_extensible);
    REQUIRE(ddl.components.size() == 6);
    CHECK(Field(ddl, 0).name == "mandt");
    CHECK(Field(ddl, 0).type == "mandt");
    CHECK(Field(ddl, 0).key_field);
    CHECK(Field(ddl, 0).check_table == "T000");
    CHECK(Field(ddl, 3).check_table == "T005");
    CHECK_FALSE(Field(ddl, 3).key_field);
    CHECK(Field(ddl, 4).type == "/srmerp/xbbsc");
    CHECK(Included(ddl, 5).structure == "SI_T001");
}

TEST_CASE("ParseDdl: types in a namespace", "[adt][ddic][ddl]") {
    const auto ddl = ParseDdl(LoadFixture("ddic/table_bi0_atct_o4100_source.abap"));
    REQUIRE(ddl.is_definition);
    CHECK(ddl.unparsed.empty());
    CHECK(ddl.delivery_class == "A");
    CHECK(ddl.not_extensible);
    REQUIRE(ddl.components.size() == 13);
    CHECK(Field(ddl, 0).name == "tctdmuid");
    CHECK(Field(ddl, 0).type == "/bi0/oitctdmuid");
    CHECK(Field(ddl, 12).type == "/bi0/oitctbwotype");
}

TEST_CASE("ParseDdl: includes keep their place, key flag and overrides", "[adt][ddic][ddl]") {
    const auto ddl = ParseDdl(LoadFixture("ddic/table_seoclassdf_source.abap"));
    REQUIRE(ddl.is_definition);
    CHECK(ddl.unparsed.empty());
    REQUIRE(ddl.components.size() == 24);
    CHECK(Included(ddl, 0).structure == "SEOCLSKEY");
    CHECK(Included(ddl, 0).key);
    CHECK(Field(ddl, 1).name == "version");
    CHECK(Included(ddl, 6).structure == "SEOCHANGE");
    CHECK_FALSE(Included(ddl, 6).key);
    const auto& with_override = Included(ddl, 9);
    CHECK(with_override.structure == "SEOCLSAPX");
    REQUIRE(with_override.foreign_keys.size() == 1);
    CHECK(with_override.foreign_keys[0].field == "refclsname");
    CHECK(with_override.foreign_keys[0].check_table.empty());
}

TEST_CASE("ParseDdl: every include form SAP writes", "[adt][ddic][ddl]") {
    const auto ddl = Body(R"(
  key include /aif/ifkeys not null;
  key ifkeys : include /aif/ifkeys not null;
  key key : include fdt_inc_key_0002 not null;
  "%admin" : include sych_bdl_draft_admin_inc;
  parent : include /iwbep/s_sbdm_node_ref with suffix _pa;
  include bus000_dat
    @AbapCatalog.foreignKey.screenCheck : true
    extend augrp :
      with foreign key [0..*,1] tb037
        where client = but000.client
          and auobj = 'BUPA'
    extend cntax :
      remove foreign key
    extend source :
      with value help h_source
        where client = but000.client;)");
    CHECK(ddl.unparsed.empty());
    REQUIRE(ddl.components.size() == 6);
    CHECK(Included(ddl, 0).structure == "/AIF/IFKEYS");
    CHECK(Included(ddl, 0).key);
    CHECK(Included(ddl, 1).structure == "/AIF/IFKEYS");
    CHECK(Included(ddl, 1).key);
    CHECK(Included(ddl, 2).structure == "FDT_INC_KEY_0002");
    CHECK(Included(ddl, 3).structure == "SYCH_BDL_DRAFT_ADMIN_INC");
    CHECK_FALSE(Included(ddl, 3).key);
    CHECK(Included(ddl, 4).suffix == "_pa");
    const auto& overrides = Included(ddl, 5).foreign_keys;
    REQUIRE(overrides.size() == 2);  // a value help does not touch the foreign key
    CHECK(overrides[0].field == "augrp");
    CHECK(overrides[0].check_table == "TB037");
    CHECK(overrides[1].field == "cntax");
    CHECK(overrides[1].check_table.empty());
}

TEST_CASE("ParseDdl: names that look like keywords are fields", "[adt][ddic][ddl]") {
    const auto ddl = Body(R"(
  key key : char10 not null;
  key : char10;
  include : char1;
  with : char1;
  "System Alias" : char1;)");
    CHECK(ddl.unparsed.empty());
    REQUIRE(ddl.components.size() == 5);
    CHECK(Field(ddl, 0).name == "key");
    CHECK(Field(ddl, 0).key_field);
    CHECK(Field(ddl, 1).name == "key");
    CHECK_FALSE(Field(ddl, 1).key_field);
    CHECK(Field(ddl, 2).name == "include");
    CHECK(Field(ddl, 3).name == "with");
    CHECK(Field(ddl, 4).name == "System Alias");
}

TEST_CASE("ParseDdl: type spellings", "[adt][ddic][ddl]") {
    const auto ddl = Body(R"(
  amount : abap.curr(15,2) not null;
  spaced : abap.curr( 15, 2 );
  ref    : reference to data;
  tab    : /ns/tt_x
    with foreign key /ns/check
      where a = t.b;)");
    CHECK(ddl.unparsed.empty());
    CHECK(Field(ddl, 0).type == "abap.curr(15,2)");
    CHECK(Field(ddl, 1).type == "abap.curr(15,2)");
    CHECK(Field(ddl, 2).type == "reference to data");
    CHECK(Field(ddl, 3).type == "/ns/tt_x");
    CHECK(Field(ddl, 3).check_table == "/NS/CHECK");
}

TEST_CASE("ParseDdl: annotations and comments never end a statement", "[adt][ddic][ddl]") {
    const auto ddl = ParseDdl(R"(@EndUserText.label : 'Suchhilfe ''a; b: c { d'''
@Header.list : [ { a : 'x;' }, { b : 1 } ]
define structure s { // trailing ; comment
  @EndUserText.label : 'List (Separator = ; Range = :)'
  a : char1; /* b : char2;
  */ @Semantics.currencyCode : true c : char3;
  d : char4
})");
    REQUIRE(ddl.is_definition);
    CHECK(ddl.unparsed.empty());
    CHECK(ddl.label == "Suchhilfe 'a; b: c { d'");
    REQUIRE(ddl.components.size() == 3);
    CHECK(Field(ddl, 0).name == "a");
    CHECK(Field(ddl, 1).name == "c");
    CHECK(Field(ddl, 2).name == "d");
}

TEST_CASE("ParseDdl: an append structure", "[adt][ddic][ddl]") {
    const auto ddl = ParseDdl("extend type but000 with app_but000_tax {\n"
                              "  natpers : bu_natural_person;\n}");
    REQUIRE(ddl.is_definition);
    REQUIRE(ddl.components.size() == 1);
    CHECK(Field(ddl, 0).name == "natpers");
}

TEST_CASE("ParseDdl: what it does not understand is reported, never dropped",
          "[adt][ddic][ddl]") {
    const auto ddl = Body("  a : char1;\n  something new here;\n  b : char1;");
    CHECK(ddl.components.size() == 2);
    REQUIRE(ddl.unparsed.size() == 1);
    CHECK(ddl.unparsed[0] == "something new here");

    const auto cut_off = ParseDdl("define table t {\n  a : char1;\n  b : ch");
    CHECK(cut_off.is_definition);
    CHECK(cut_off.components.size() == 1);
    REQUIRE(cut_off.unparsed.size() == 1);
    CHECK(cut_off.unparsed[0] == "b : ch");

    CHECK(ParseDdl("define table t { a : char1;").unparsed.size() == 1);
}

TEST_CASE("ParseDdl: text without a definition is not an empty table", "[adt][ddic][ddl]") {
    CHECK_FALSE(ParseDdl("").is_definition);
    CHECK_FALSE(ParseDdl("<html><body>Logon { }</body></html>").is_definition);
    CHECK_FALSE(ParseDdl("@").is_definition);
    CHECK_FALSE(ParseDdl("@a : [").is_definition);
    CHECK_FALSE(ParseDdl("define table t").is_definition);
}

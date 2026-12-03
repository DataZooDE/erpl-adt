#pragma once

#include <erpl_adt/adt/ddic.hpp>

#include <string>
#include <string_view>
#include <variant>
#include <vector>

// ---------------------------------------------------------------------------
// Parser for the DDL source of dictionary tables and structures:
//   define table | structure | type <name> { <component>; ... }
//   extend type <name> with <append> { <component>; ... }
//
// It works on statements, not lines: SAP breaks one component over many lines
// and puts annotations into the middle of it. Whatever it does not understand
// ends up in DdlDefinition::unparsed. It must never be dropped (GitHub #133).
// ---------------------------------------------------------------------------
namespace erpl_adt::ddic_ddl {

// `extend <field> : with foreign key T ...` or `remove foreign key` behind an
// include: the including table changes the foreign key of an included field.
struct ForeignKeyOverride {
    std::string field;
    std::string check_table;  // empty: `remove foreign key`
};

// `[key] [group :] include <structure> [with suffix <s>] [extend ...]`
struct Include {
    std::string structure;  // upper case
    std::string suffix;     // appended to every included field name
    bool key = false;
    std::vector<ForeignKeyOverride> foreign_keys;
};

using Component = std::variant<TableField, Include>;

struct DdlDefinition {
    bool is_definition = false;  // false: the text holds no `define ... { }`
    std::string label;           // @EndUserText.label of the object itself
    std::string delivery_class;  // upper case, empty when not annotated
    bool not_extensible = false;  // enhancement category: no append can add fields
    std::vector<Component> components;  // in source order
    std::vector<std::string> unparsed;  // statements not understood
};

[[nodiscard]] DdlDefinition ParseDdl(std::string_view source);

}  // namespace erpl_adt::ddic_ddl

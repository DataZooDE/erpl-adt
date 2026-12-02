#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <optional>
#include <string>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// CdsField — one exposed element of a CDS view (a real field or an exposed
// association). Associations appear as a field entry with no `as` alias;
// `is_association` distinguishes them.
// ---------------------------------------------------------------------------
struct CdsField {
    std::string name;              // exposed alias, or the association identifier
    std::string source_expression; // the raw expression before `as`, e.g. "devclass"
    std::string type;              // as declared (`name : type`), empty in a plain view
    bool is_key = false;
    bool is_association = false;
    std::vector<std::string> annotations;  // raw "@Foo.bar: value" lines attached to this field
    // Extracted from this field's @EndUserText.label annotation, if present
    // — the only per-field metadata resolvable from DDL text alone (data
    // type needs the CDS compiler, which isn't reachable over ADT's REST
    // API — see ParseCdsSource's doc comment).
    std::optional<std::string> description;
};

// ---------------------------------------------------------------------------
// CdsAssociation — an `association ... to <Target> as <Alias> on <cond>` or
// `composition ... of <Target> as <Alias>` clause, in the header or as an
// element, or an association that a projection redirects to another target.
// ---------------------------------------------------------------------------
struct CdsAssociation {
    std::string alias;
    std::string target;
    std::string cardinality;   // as written: "[0..1]", "of many to one" — empty if unspecified
    std::string on_condition;  // empty for composition (no `on` clause)
    bool is_composition = false;
    bool to_parent = false;
};

// ---------------------------------------------------------------------------
// CdsViewInfo — structural parse of a CDS view's DDL source.
// ---------------------------------------------------------------------------
struct CdsViewInfo {
    bool is_definition = false;  // false: the text defines or extends nothing
    std::string entity_name;   // name after "define view entity", or the extended entity
    std::string source_table;  // table/view after "as select from", the first of a join
    std::vector<CdsField> fields;
    std::vector<CdsAssociation> associations;
    // What was not understood, and elements that are defined elsewhere
    // ($extension.*). A caller that shows the fields must show this too.
    std::vector<std::string> unparsed;
};

// ---------------------------------------------------------------------------
// ParseCdsSource — structural parse of ABAP CDS DDL source text.
//
// Text-based parse (no ABAP CDS compiler available over ADT) — extracts
// entity name, source table, association/composition declarations, and the
// field list (with `key` flag and `@`-annotations), but does not resolve
// field data types (that requires the CDS compiler, which erpl-adt cannot
// invoke over the REST API). Covers views, view entities, projections,
// hierarchies, table functions, the entities that declare their elements
// (abstract, custom, table, external) and extensions of them. Of a union it
// returns the first branch, which names the elements. Malformed/unsupported
// source returns a partial CdsViewInfo whose `unparsed` says what is missing.
// ---------------------------------------------------------------------------
[[nodiscard]] CdsViewInfo ParseCdsSource(const std::string& ddl_source);

// ---------------------------------------------------------------------------
// GetCdsStructure — fetch and structurally parse a CDS view's DDL source.
//
// Endpoint: GET /sap/bc/adt/ddic/ddl/sources/{cdsName}/source/main
// ---------------------------------------------------------------------------
[[nodiscard]] Result<CdsViewInfo, Error> GetCdsStructure(
    IAdtSession& session,
    const std::string& cds_name);

} // namespace erpl_adt

#pragma once

#include <erpl_adt/adt/ddic_domain.hpp>
#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <nlohmann/json_fwd.hpp>

#include <optional>
#include <string>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// PackageEntry — a single item inside a package (from node structure).
// ---------------------------------------------------------------------------
struct PackageEntry {
    std::string object_type;    // e.g. "CLAS/OC", "PROG/P"
    std::string object_name;
    std::string object_uri;
    std::string description;
    bool expandable = false;
    std::string package_name;   // set by ListPackageTree to track provenance
};

// ---------------------------------------------------------------------------
// ListPackageContents — list objects inside a package.
//
// Endpoint: POST /sap/bc/adt/repository/nodestructure
//           ?parent_type=DEVC/K&parent_name={pkg}&withShortDescriptions=true
//
// SAP answers 200 with an empty body for both "package is empty" and "package
// does not exist". When `verify_existence` is set, an empty body triggers a
// separate existence check so the two states can be told apart; pass false for
// packages already known to exist (e.g. discovered from a parent listing) to
// skip that round trip. A check that fails is an error: an empty list claims an
// empty package. `gaps` gets the nodes SAP could not render.
// ---------------------------------------------------------------------------
struct PackageTreeGap;

[[nodiscard]] Result<std::vector<PackageEntry>, Error> ListPackageContents(
    IAdtSession& session,
    const std::string& package_name,
    bool verify_existence = true,
    std::vector<PackageTreeGap>* gaps = nullptr);

// ---------------------------------------------------------------------------
// ListPackageTree — recursively list all objects in a package hierarchy.
//
// BFS traversal: lists root package contents, then sub-packages (DEVC/K),
// collecting all non-package entries. Optional type filter.
// ---------------------------------------------------------------------------
struct PackageTreeOptions {
    std::string root_package;
    std::optional<std::string> type_filter;  // e.g. "TABL", "CLAS"
    int max_depth = 50;                       // safety limit
    bool fail_on_subpackage_error = false;    // even when the caller takes gaps
};

// A package whose objects are missing from the tree, or may be.
struct PackageTreeGap {
    enum class Kind {
        BelowMaxDepth,  // not read because the caller limited the depth
        Unrendered,     // SAP could not render some of its nodes
        Unreadable,     // its read failed
    };
    std::string package;
    std::string reason;
    Kind kind = Kind::Unreadable;
};

// "package X: reason" for each gap.
[[nodiscard]] std::vector<std::string> DescribePackageGaps(
    const std::vector<PackageTreeGap>& gaps);

// With `gaps`, a sub-package that cannot be read does not fail the whole walk
// but is recorded there, and so are packages below max_depth and packages with
// nodes SAP could not render. Without it, a failing sub-package is an error.
// `listed` receives the packages whose objects are all in the result: an object
// of theirs that is not there does not exist.
[[nodiscard]] Result<std::vector<PackageEntry>, Error> ListPackageTree(
    IAdtSession& session,
    const PackageTreeOptions& options,
    std::vector<PackageTreeGap>* gaps = nullptr,
    std::vector<std::string>* listed = nullptr);

// ---------------------------------------------------------------------------
// TableField — a field in a database table.
// ---------------------------------------------------------------------------
struct TableField {
    std::string name;
    std::string type;          // data element or built-in type
    std::string abap_type;     // ABAP primitive: CHAR, CLNT, NUMC, DATS, CURR, CUKY, INT4…
    std::string check_table;   // FK target table, e.g. "T000", "SCARR" (empty if none)
    std::string description;
    bool key_field = false;
    std::optional<int> length;    // field length (chars/bytes depending on type)
    std::optional<int> decimals;  // decimal places (for P/F/currency types)
    // Populated only when resolve_types=true and the field's data element
    // is typed against a domain with fixed values (e.g. a status field's
    // enumerated valid codes) — see EnrichFieldsFromDataElements.
    std::vector<DomainFixValue> fixed_values;
};

// Which ADT route answered. Old releases have no tables route (GitHub #133).
enum class TableResolution { TableResource, StructureResource };

[[nodiscard]] const char* ToString(TableResolution resolution);

// ---------------------------------------------------------------------------
// TableInfo — metadata about a database table or structure.
//
// The lists at the end say what is missing. A caller that shows `fields`
// must show them too: an incomplete column list must not look complete.
// ---------------------------------------------------------------------------
struct TableInfo {
    std::string name;
    std::string description;
    std::string delivery_class;  // not annotated on old releases: empty
    std::vector<TableField> fields;
    TableResolution resolved_via = TableResolution::TableResource;

    std::vector<std::string> unresolved_includes;  // their fields are NOT in `fields`
    std::vector<std::string> unconfirmed_includes; // CI_* includes SAP answers an unclear 404 for
    std::vector<std::string> unchecked_appends;    // objects whose appends were not looked up
    std::vector<std::string> unparsed_statements;  // DDL this client does not understand
    std::vector<std::string> unresolved_types;     // no length/description for these
    std::vector<std::string> unresolved_domains;   // their fixed values were not read
    // Of the objects above, those whose read failed and can work next time, in
    // contrast to what this release does not serve. Not in the JSON.
    std::vector<std::string> failed_lookups;
};

// ---------------------------------------------------------------------------
// GetTableDefinition — fetch table or structure definition metadata.
//
// Endpoint: GET /sap/bc/adt/ddic/tables/{name}, and on any 404
//           GET /sap/bc/adt/ddic/structures/{name}/source/main
//
// When resolve_types is true (default), includes are expanded in place and
// append structures are added. Both are objects of their own: one request per
// structure, and one per extensible object to ask for its appends
// (/ddic/structures/{name}/enhancement/elements). Fields are enriched with length and
// description by fetching each referenced data element from
// /sap/bc/adt/ddic/dataelements/{name}. Built-in abap.* types (e.g.
// abap.curr(15,2)) have their length/decimals extracted from the type string
// without any extra request. Pass resolve_types=false to skip all of this: the
// includes are then named in TableInfo::unresolved_includes, and an extensible
// object in TableInfo::unchecked_appends.
// ---------------------------------------------------------------------------
[[nodiscard]] Result<TableInfo, Error> GetTableDefinition(
    IAdtSession& session,
    const std::string& table_name,
    bool resolve_types = true);

// The JSON both `ddic table --json` and the adt_read_table tool return.
[[nodiscard]] nlohmann::json TableInfoToJson(const TableInfo& table);

// [{"low":..., "high":..., "text":...}]; high (of a range) and text are optional.
[[nodiscard]] nlohmann::json FixedValuesToJson(const std::vector<DomainFixValue>& values);

// One sentence per kind of missing information, empty when nothing is missing.
[[nodiscard]] std::vector<std::string> DescribeTableGaps(const TableInfo& table);

// GetTableRaw — the XML SAP returns for the table or structure, same routes.
[[nodiscard]] Result<std::string, Error> GetTableRaw(
    IAdtSession& session,
    const std::string& table_name);

// ---------------------------------------------------------------------------
// GetCdsSource — read CDS view source code.
//
// Endpoint: GET /sap/bc/adt/ddic/ddl/sources/{cdsName}/source/main
// ---------------------------------------------------------------------------
[[nodiscard]] Result<std::string, Error> GetCdsSource(
    IAdtSession& session,
    const std::string& cds_name);

} // namespace erpl_adt

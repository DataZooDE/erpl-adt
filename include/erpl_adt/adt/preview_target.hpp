#pragma once

#include <erpl_adt/adt/data_preview.hpp>

#include <nlohmann/json_fwd.hpp>

#include <string>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// Which table holds the data of a BW or DDIC object. The one place that knows.
//
//   ADSO        /BIC/A<name>2 (active data), 1 inbound, 3 change log
//   InfoObject  /BIC/P<name> attributes (OBJVERS = 'A'), Q time dependent,
//               T<name> texts
//   0-objects   /BI0/ and the name without its leading 0 (0CUSTOMER ->
//               /BI0/PCUSTOMER); /NS/NAME -> /NS/PNAME
//   DataSource  the PSA table listed in RSTSODS, where the system has one
//               (BW/4HANA has no PSA)
//   table/view  its own name
// ---------------------------------------------------------------------------
enum class PreviewKind { Table, Adso, InfoObject, DataSource };

// "ADSO", "IOBJ", "RSDS", "TABL/DT", "DDLS/DF", ... and the CLI words
// "table", "view", "cds", "adso", "iobj", "infoobject", "datasource".
// Empty: unknown (the caller has a name only).
[[nodiscard]] Result<std::optional<PreviewKind>, Error> ParsePreviewKind(const std::string& type);

struct PreviewTable {
    std::string table;
    std::string what;  // "active data", "texts", ...
    std::vector<PreviewFilter> filters;  // that the table needs
};

// The tables to try, best first. `part` empty is the usual one:
// ADSO active|inbound|changelog, InfoObject attributes|time-dependent|texts.
// Not for DataSources, whose PSA table only the system knows.
[[nodiscard]] Result<std::vector<PreviewTable>, Error> PreviewTables(PreviewKind kind,
                                                                     const std::string& name,
                                                                     const std::string& part = "");

struct PreviewRequest {
    std::string object;
    std::string type;  // as ParsePreviewKind; empty: a table, else looked up
    std::string part;
    std::vector<std::string> columns;
    std::vector<PreviewFilter> where;
    int rows = kDefaultPreviewRows;
};

struct ObjectPreview {
    std::string object;
    std::string what;
    DataPreview data;
    std::vector<std::string> notes;  // what a reader must know about the rows
};

[[nodiscard]] Result<ObjectPreview, Error> PreviewObject(IAdtSession& session,
                                                         const PreviewRequest& request);

// {object, table, what, columns: [{name,type,description,key}], rows: [[..]],
//  row_count, total_rows?, limit_reached, notes, statement}
[[nodiscard]] nlohmann::json ObjectPreviewToJson(const ObjectPreview& preview, int rows_asked);

// A fixed-width table for a model: cells cut at 60 characters, rows cut so the
// whole stays under `max_chars`, and every cut said.
[[nodiscard]] std::string RenderPreviewText(const ObjectPreview& preview, int rows_asked,
                                            std::size_t max_chars = 60000);

}  // namespace erpl_adt

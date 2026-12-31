#pragma once

#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <nlohmann/json_fwd.hpp>

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// Data preview: read the first rows of a table or view, over the endpoints
// Eclipse's "Data Preview" uses (POST /sap/bc/adt/datapreview/freestyle, and
// /datapreview/ddic where a release has no freestyle route). Read only.
//
// There is deliberately no way to pass SQL in: the statement is built here from
// validated identifiers and quoted values.
// ---------------------------------------------------------------------------
inline constexpr int kDefaultPreviewRows = 100;
inline constexpr int kMaxPreviewRows = 1000;
// For the log readers only. Measured: 17,491 rows of 12 columns in 1.5 s.
inline constexpr int kMaxBulkPreviewRows = 20000;

// FIELD = VALUE; several filters are joined with AND.
struct PreviewFilter {
    std::string field;
    std::string value;
};

// FIELD IN (values).
struct PreviewChoice {
    std::string field;
    std::vector<std::string> values;
};

// FIELD >= / <= / <> VALUE.
enum class PreviewCompare { AtLeast, AtMost, Not };
struct PreviewRange {
    std::string field;
    PreviewCompare compare;
    std::string value;
};

// A date and a time column of the time zone `zone` as one more column `name`,
// a UTC time stamp; empty where there is no valid date.
struct PreviewUtc {
    std::string date;
    std::string time;
    std::string zone;
    std::string name;
};

struct PreviewQuery {
    std::string table;
    std::vector<std::string> columns;  // empty: all
    std::vector<PreviewFilter> where;
    int rows = kDefaultPreviewRows;    // 1 .. kMaxPreviewRows, or kMaxBulkPreviewRows with bulk
    // FIELD LIKE 'VALUE%', for looking things up; not offered to callers of the
    // tool or the CLI. '_' and '%' in the value match as wildcards.
    std::optional<PreviewFilter> starts_with{};
    // For reading more than kMaxPreviewRows in pages, and many keys at once
    // (bw_tables.hpp); not offered to callers either.
    std::optional<PreviewFilter> after{};  // FIELD > 'VALUE'
    std::optional<PreviewChoice> one_of{};
    std::string order_by{};
    // For the log tables, whose newest rows are wanted; not offered to callers.
    bool bulk = false;
    std::vector<PreviewRange> ranges{};
    std::vector<PreviewUtc> utc{};            // needs `columns`; not on old releases
    std::vector<std::string> newest_first{};  // descending; not with order_by
};

struct PreviewColumn {
    std::string name;
    std::string type;  // ABAP type letter as SAP sends it
    std::string description;
    bool key = false;
};

struct DataPreview {
    std::string table;
    std::vector<PreviewColumn> columns;
    std::vector<std::vector<std::string>> rows;  // one per row, a cell per column
    std::optional<long long> total_rows;         // as SAP reports it
    std::string statement;                       // what was sent
};

// Split "FIELD=VALUE" at the first '='.
[[nodiscard]] Result<PreviewFilter, Error> ParsePreviewFilter(const std::string& text);

// The ABAP SQL for `query`; names are upper-cased. A name that is no ABAP name,
// a value with control characters and a row count out of range are errors.
[[nodiscard]] Result<std::string, Error> BuildPreviewStatement(const PreviewQuery& query);

[[nodiscard]] Result<DataPreview, Error> ParseDataPreview(const std::string& xml);

[[nodiscard]] Result<DataPreview, Error> ReadDataPreview(IAdtSession& session,
                                                         const PreviewQuery& query);

}  // namespace erpl_adt

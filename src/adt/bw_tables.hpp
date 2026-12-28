#pragma once

#include <erpl_adt/adt/bw_flow_tables.hpp>
#include <erpl_adt/adt/data_preview.hpp>

#include <map>
#include <string>
#include <vector>

// Reading BW's own metadata tables over the ADT data preview, and the formats
// their columns have.
namespace erpl_adt::bw_tables {

std::string Upper(std::string s);
std::string Trim(const std::string& s);

// The value of a column; empty if the row has none.
std::string Get(const std::map<std::string, std::string>& row, const char* column);

// A number as BW stores it ("0001", "1 "); 0 if it is none.
int Number(const std::string& text);

BwTableRows OfVersion(const BwTableRows& rows, const std::string& objvers);

// The text of the rows of one object: English if there is one, else any.
std::string Text(const BwTableRows& rows, const char* column = "TXTLG");

// "20261224145546" -> "2026-12-24T14:55:46Z" (BW keeps UTC time stamps).
std::string Timestamp(const std::string& text);

// All rows of `query`. The data preview gives at most kMaxPreviewRows at once:
// more are read page by page along the column `page_by`. Never a part: without
// `page_by`, or with more rows than that for one value of it, it is an error.
[[nodiscard]] Result<BwTableRows, Error> ReadRows(IAdtSession& session, PreviewQuery query,
                                                  const std::string& page_by = "");

// The rows of `query` whose `field` is one of `values`, many values per request.
[[nodiscard]] Result<BwTableRows, Error> ReadRowsOf(IAdtSession& session,
                                                    const PreviewQuery& query,
                                                    const std::string& field,
                                                    const std::vector<std::string>& values);

}  // namespace erpl_adt::bw_tables

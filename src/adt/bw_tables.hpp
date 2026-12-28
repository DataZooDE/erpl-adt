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

// The text of the rows of one object: English if there is one, else the first.
std::string Text(const BwTableRows& rows, const char* column = "TXTLG");

// "20261224145546" -> "2026-12-24T14:55:46Z" (BW keeps UTC time stamps).
std::string Timestamp(const std::string& text);

// True if asking again can help. Not for what SAP refuses, does not have, or
// what is too large to be read whole.
bool IsTransient(const Error& error);

// True if a BW table is there and cannot be read: SAP refuses it, or it is too
// large to be read whole. Set by ReadRows, so not true for other requests.
bool IsRefused(const Error& error);

// All rows of `query`. The data preview gives at most kMaxPreviewRows at once:
// more are read page by page along the first of the columns `page_by`, and the
// rows of one value of it, if they are more than that, along the next. Never a
// part: if that does not suffice it is an error.
//
// By the first column; the order of rows with the same value does not depend on
// the database.
[[nodiscard]] Result<BwTableRows, Error> ReadRows(IAdtSession& session, PreviewQuery query,
                                                  const std::vector<std::string>& page_by = {});

// The rows of `query` whose `field` is one of `values`, many values per request;
// `then_by` pages the rows of one value.
[[nodiscard]] Result<BwTableRows, Error> ReadRowsOf(IAdtSession& session,
                                                    const PreviewQuery& query,
                                                    const std::string& field,
                                                    const std::vector<std::string>& values,
                                                    const std::string& then_by = "");

}  // namespace erpl_adt::bw_tables

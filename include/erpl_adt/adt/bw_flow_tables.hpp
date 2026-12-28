#pragma once

#include <erpl_adt/adt/bw_lineage.hpp>
#include <erpl_adt/adt/i_adt_session.hpp>
#include <erpl_adt/core/result.hpp>

#include <map>
#include <string>
#include <vector>

namespace erpl_adt {

// ---------------------------------------------------------------------------
// Transformations and DTPs from the BW metadata tables.
//
// NetWeaver based BW (SAP_BW 7.5x, the ABAP platform's embedded BW) registers
// no BW Modeling REST resource for TRFN and DTPA documents: the route answers
// 404 "Resource ... does not exist", whatever name, version or media type is
// asked for. BW/4HANA has the resources. The definitions are in the tables
// BW itself reads (RSTRAN*, RSBKDTP*), and the ADT data preview reads tables,
// so the readers fall back to them on a 404.
//
// Read only. What cannot be had from plain tables: the filter of a DTP (kept
// in the compressed cluster RSBKCMD) and the source and target structures of
// a transformation beyond the fields its rules use.
// ---------------------------------------------------------------------------

// The media type the details read from the tables carry.
inline constexpr const char* kBwTrfnTablesMediaType = "bw-tables:RSTRAN";
inline constexpr const char* kBwDtpTablesMediaType = "bw-tables:RSBKDTP";

// The rows of one table, a map from column name to value per row; values are
// trimmed. A table without rows has none.
using BwTableRows = std::vector<std::map<std::string, std::string>>;

struct BwTrfnTables {
    BwTableRows rstran;            // the header, one row per version
    BwTableRows texts;             // RSTRANT
    BwTableRows rules;             // RSTRANRULE
    BwTableRows rule_texts;        // RSTRANRULET
    BwTableRows fields;            // RSTRANFIELD
    BwTableRows steps;             // RSTRANRULESTEP
    BwTableRows constants;         // RSTRANSTEPCNST
    BwTableRows routines;          // RSTRANSTEPROUT (routines and formulas)
    BwTableRows master_reads;      // RSTRANSTEPMASTER
    BwTableRows dso_reads;         // RSTRANSTEPODSO and RSTRANSTEPADSO
    BwTableRows conversions;       // RSTRANSTEPUNIT (currency and unit translation)
    BwTableRows other_steps;       // RSTRANSTEPIOBJ
    BwTableRows scripts;           // RSTRANSTEPSCRIPT: routines written in SQLScript
    BwTableRows group_texts;       // RSTRANGROUPT
    // CODEID -> the lines of the code (RSAABAP), for routines.
    std::map<std::string, std::vector<std::string>> code;
    // CODEID -> the formula, its tokens joined (RSFOBUEV001).
    std::map<std::string, std::string> formulas;
    // What could not be read, for the warnings of the detail.
    std::vector<std::string> unread;
    bool code_refused = false;  // RSAABAP or RSTRANSTEPSCRIPT is one of them
};

struct BwDtpTables {
    BwTableRows dtp;    // RSBKDTP
    BwTableRows texts;  // RSBKDTPT
};

// Build the details from table rows already read. NotFound if there is no
// header row of that version.
[[nodiscard]] Result<BwTransformationDetail, Error> BuildBwTransformationFromTables(
    const BwTrfnTables& tables, const std::string& name, const std::string& version = "a");

[[nodiscard]] Result<BwDtpDetail, Error> BuildBwDtpFromTables(
    const BwDtpTables& tables, const std::string& name, const std::string& version = "a");

// A formula of the formula builder from its tokens (RSFOBUEV001 rows: LINE, FSYM),
// as one line: "IF (LOEKZ <> '', 0, MENGE)".
[[nodiscard]] std::string BwFormulaFromTokens(BwTableRows tokens);

// Read the tables over the data preview and build the details.
[[nodiscard]] Result<BwTransformationDetail, Error> BwReadTransformationFromTables(
    IAdtSession& session, const std::string& name, const std::string& version = "a");

[[nodiscard]] Result<BwDtpDetail, Error> BwReadDtpFromTables(
    IAdtSession& session, const std::string& name, const std::string& version = "a");

}  // namespace erpl_adt

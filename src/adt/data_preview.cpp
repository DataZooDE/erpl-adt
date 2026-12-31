#include <erpl_adt/adt/data_preview.hpp>

#include <erpl_adt/core/url.hpp>

#include "xml_utils.hpp"

#include <tinyxml2.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <regex>

namespace erpl_adt {

namespace {

constexpr const char* kFreestyle = "/sap/bc/adt/datapreview/freestyle";
constexpr const char* kDdic = "/sap/bc/adt/datapreview/ddic";
// SAP cuts a source line after 255 characters (measured: it then answers "Only one SELECT
// statement is allowed"), so a quoted literal, which has a line to itself, may not be longer.
constexpr std::size_t kMaxLiteral = 255;

Error Invalid(const std::string& message) {
    Error error{"DataPreview", "", std::nullopt, message, std::nullopt, ErrorCategory::Validation};
    return error;
}

Error Broken(const std::string& message) {
    return Error{"DataPreview", "", std::nullopt, message, std::nullopt, ErrorCategory::Internal};
}

std::string Upper(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return text;
}

// A table or column name, upper-cased. Names like 0CALDAY's column exist
// without a leading letter, so the shared object pattern is too narrow here.
std::optional<std::string> Identifier(const std::string& name) {
    // adt-pattern-ok: column names may start with a digit
    static const std::regex pattern(R"((?:/[A-Z0-9_]+/)?[A-Z0-9_]+)");
    auto upper = Upper(name);
    if (upper.size() > 61 || !std::regex_match(upper, pattern)) return std::nullopt;
    return upper;
}

// Local name of an element or attribute: the namespace prefix is SAP's choice.
const char* Local(const char* name) {
    const char* colon = std::strrchr(name, ':');
    return colon ? colon + 1 : name;
}

std::string LocalAttr(const tinyxml2::XMLElement& element, const char* name) {
    for (auto* a = element.FirstAttribute(); a; a = a->Next()) {
        if (std::strcmp(Local(a->Name()), name) == 0) return a->Value();
    }
    return {};
}

const tinyxml2::XMLElement* Child(const tinyxml2::XMLElement& parent, const char* name) {
    for (auto* e = parent.FirstChildElement(); e; e = e->NextSiblingElement()) {
        if (std::strcmp(Local(e->Name()), name) == 0) return e;
    }
    return nullptr;
}

// 'value', for the column `field`.
Result<std::string, Error> Literal(const std::string& field, const std::string& value) {
    using R = Result<std::string, Error>;
    std::string quoted = "'";
    for (char c : value) {
        quoted += c;
        if (c == '\'') quoted += c;
    }
    quoted += "'";
    if (quoted.size() > kMaxLiteral ||
        std::any_of(value.begin(), value.end(),
                    [](unsigned char c) { return c < 0x20 || c == 0x7f; })) {
        return R::Err(Invalid("The value for " + field +
                              " is longer than 253 characters or has control characters"));
    }
    // Measured: the data preview collapses runs of blanks, inside literals too.
    if (value.find("  ") != std::string::npos) {
        return R::Err(Invalid("The value for " + field +
                              " has several blanks in a row, which SAP's data preview collapses; "
                              "it cannot be filtered on"));
    }
    return R::Ok(quoted);
}

// "FIELD = 'value'", the literal on a line of its own.
Result<std::string, Error> Condition(const std::string& name, const std::string& comparison,
                                     const std::string& value) {
    using R = Result<std::string, Error>;
    const auto field = Identifier(name);
    if (!field) return R::Err(Invalid("Not a column name: '" + name + "'"));
    auto literal = Literal(*field, value);
    if (literal.IsErr()) return literal;
    return R::Ok(*field + " " + comparison + "\n" + literal.Value());
}

// "FIELD IN ('a', 'b')", each literal on a line of its own.
Result<std::string, Error> Condition(const PreviewChoice& choice) {
    using R = Result<std::string, Error>;
    const auto field = Identifier(choice.field);
    if (!field) return R::Err(Invalid("Not a column name: '" + choice.field + "'"));
    if (choice.values.empty()) return R::Err(Invalid("No values for " + *field));
    std::string text = *field + " IN (";
    for (std::size_t i = 0; i < choice.values.size(); ++i) {
        auto literal = Literal(*field, choice.values[i]);
        if (literal.IsErr()) return literal;
        text += (i ? ",\n" : "\n") + literal.Value();
    }
    return R::Ok(text + "\n)");
}

const char* Operator(PreviewCompare compare) {
    switch (compare) {
        case PreviewCompare::AtLeast: return ">=";
        case PreviewCompare::AtMost: return "<=";
        case PreviewCompare::Not: break;
    }
    return "<>";
}

}  // namespace

Result<PreviewFilter, Error> ParsePreviewFilter(const std::string& text) {
    const auto eq = text.find('=');
    if (eq == std::string::npos || eq == 0) {
        return Result<PreviewFilter, Error>::Err(
            Invalid("A filter is FIELD=VALUE, not '" + text + "'"));
    }
    return Result<PreviewFilter, Error>::Ok({text.substr(0, eq), text.substr(eq + 1)});
}

Result<std::string, Error> BuildPreviewStatement(const PreviewQuery& query) {
    using R = Result<std::string, Error>;
    const int most = query.bulk ? kMaxBulkPreviewRows : kMaxPreviewRows;
    if (query.rows < 1 || query.rows > most) {
        return R::Err(Invalid("The row count must be 1 to " + std::to_string(most) +
                              ", not " + std::to_string(query.rows)));
    }
    const auto table = Identifier(query.table);
    if (!table) return R::Err(Invalid("Not a table or view name: '" + query.table + "'"));

    // One item per line: ABAP limits the length of a source line.
    std::string sql = "SELECT ";
    if (query.columns.empty()) {
        sql += "*";
    } else {
        for (std::size_t i = 0; i < query.columns.size(); ++i) {
            const auto column = Identifier(query.columns[i]);
            if (!column) return R::Err(Invalid("Not a column name: '" + query.columns[i] + "'"));
            sql += (i ? ",\n  " : "") + *column;
        }
    }
    for (const auto& utc : query.utc) {
        const auto date = Identifier(utc.date);
        const auto time = Identifier(utc.time);
        const auto name = Identifier(utc.name);
        if (!date || !time || !name || query.columns.empty()) {
            return R::Err(Invalid("Not a column for a UTC time: '" + utc.name + "'"));
        }
        auto zone = Literal("the time zone", utc.zone);
        if (zone.IsErr()) return zone;
        // A literal alone is refused: the zone has a type of its own. Without
        // on_error, one row without a date fails the whole statement.
        sql += ",\n  dats_tims_to_tstmp( date = " + *date + ", time = " + *time +
               ",\n  tzone = CAST(\n" + zone.Value() +
               "\n AS CHAR( 6 ) ),\n  on_error = @sql_dats_tims_to_tstmp=>set_to_null ) AS " +
               *name;
    }
    sql += "\n  FROM " + *table;
    std::vector<Result<std::string, Error>> conditions;
    for (const auto& filter : query.where) {
        conditions.push_back(Condition(filter.field, "=", filter.value));
    }
    if (query.starts_with) {
        conditions.push_back(
            Condition(query.starts_with->field, "LIKE", query.starts_with->value + "%"));
    }
    if (query.one_of) conditions.push_back(Condition(*query.one_of));
    if (query.after) conditions.push_back(Condition(query.after->field, ">", query.after->value));
    for (const auto& range : query.ranges) {
        conditions.push_back(Condition(range.field, Operator(range.compare), range.value));
    }
    for (std::size_t i = 0; i < conditions.size(); ++i) {
        if (conditions[i].IsErr()) return R::Err(std::move(conditions[i]).Error());
        sql += (i ? "\n  AND " : "\n  WHERE ") + conditions[i].Value();
    }
    if (!query.order_by.empty() && !query.newest_first.empty()) {
        return R::Err(Invalid("A preview has one order, not two"));
    }
    for (std::size_t i = 0; i < query.newest_first.size(); ++i) {
        const auto column = Identifier(query.newest_first[i]);
        if (!column) {
            return R::Err(Invalid("Not a column name: '" + query.newest_first[i] + "'"));
        }
        sql += (i ? ",\n  " : "\n  ORDER BY ") + *column + " DESCENDING";
    }
    if (!query.order_by.empty()) {
        const auto column = Identifier(query.order_by);
        if (!column) return R::Err(Invalid("Not a column name: '" + query.order_by + "'"));
        sql += "\n  ORDER BY " + *column;
    }
    return R::Ok(sql);
}

Result<DataPreview, Error> ParseDataPreview(const std::string& xml) {
    using R = Result<DataPreview, Error>;
    tinyxml2::XMLDocument doc;
    const auto parse = doc.Parse(xml.c_str(), xml.size());
    const auto* root = doc.RootElement();
    if (parse != tinyxml2::XML_SUCCESS || !root ||
        std::strcmp(Local(root->Name()), "tableData") != 0) {
        return R::Err(Broken("The answer is no data preview document"));
    }
    DataPreview preview;
    std::vector<std::vector<std::string>> by_column;
    for (auto* e = root->FirstChildElement(); e; e = e->NextSiblingElement()) {
        const std::string name = Local(e->Name());
        if (name == "totalRows" && e->GetText()) {
            char* end = nullptr;
            const long long total = std::strtoll(e->GetText(), &end, 10);
            if (end != e->GetText()) preview.total_rows = total;
        }
        if (name != "columns") continue;
        const auto* meta = Child(*e, "metadata");
        if (!meta) return R::Err(Broken("A column of the answer has no metadata"));
        PreviewColumn column;
        column.name = LocalAttr(*meta, "name");
        column.type = LocalAttr(*meta, "type");
        column.description = LocalAttr(*meta, "description");
        column.key = LocalAttr(*meta, "keyAttribute") == "true";
        preview.columns.push_back(std::move(column));
        std::vector<std::string> values;
        if (const auto* set = Child(*e, "dataSet")) {
            for (auto* d = set->FirstChildElement(); d; d = d->NextSiblingElement()) {
                values.emplace_back(d->GetText() ? d->GetText() : "");
            }
        }
        by_column.push_back(std::move(values));
    }
    const std::size_t count = by_column.empty() ? 0 : by_column.front().size();
    for (const auto& values : by_column) {
        if (values.size() != count) {
            return R::Err(Broken("The columns of the answer have different lengths"));
        }
    }
    // The ddic route answers totalRows 0: a total below the rows is none.
    if (preview.total_rows && *preview.total_rows < static_cast<long long>(count)) {
        preview.total_rows.reset();
    }
    preview.rows.resize(count);
    for (std::size_t row = 0; row < count; ++row) {
        preview.rows[row].reserve(by_column.size());
        for (auto& values : by_column) preview.rows[row].push_back(std::move(values[row]));
    }
    return R::Ok(std::move(preview));
}

Result<DataPreview, Error> ReadDataPreview(IAdtSession& session, const PreviewQuery& query) {
    using R = Result<DataPreview, Error>;
    auto statement = BuildPreviewStatement(query);
    if (statement.IsErr()) return R::Err(std::move(statement).Error());
    const auto table = Upper(query.table);
    const HttpHeaders headers{{"Accept", "application/*"}};
    const std::string rows = "?rowNumber=" + std::to_string(query.rows);

    std::string endpoint = kFreestyle + rows;
    auto response = session.Post(endpoint, statement.Value(), "text/plain", headers);
    if (response.IsOk() && response.Value().status_code == 404) {
        // Another route serves the same data.
        endpoint = kDdic + rows + "&ddicEntityName=" + UrlEncode(table);
        response = session.Post(endpoint, statement.Value(), "text/plain", headers);
    }
    if (response.IsErr()) return R::Err(std::move(response).Error());
    const auto& http = response.Value();
    if (http.status_code != 200) {
        auto error = Error::FromHttpStatus("DataPreview", endpoint, http.status_code, http.body);
        // "Cannot find '<table>'", recognised by its message number in any logon language.
        if (http.status_code == 400 &&
            http.body.find("\"T100KEY-ID\">ADT_DATAPREVIEW_MSG<") != std::string::npos &&
            http.body.find("\"T100KEY-NO\">022<") != std::string::npos) {
            error.category = ErrorCategory::NotFound;
        }
        return R::Err(std::move(error));
    }
    auto parsed = ParseDataPreview(http.body);
    if (parsed.IsErr()) return parsed;
    auto preview = std::move(parsed).Value();
    preview.table = table;
    preview.statement = std::move(statement).Value();
    // Never more than asked for, whatever came back.
    if (preview.rows.size() > static_cast<std::size_t>(query.rows)) {
        preview.rows.resize(static_cast<std::size_t>(query.rows));
    }
    return R::Ok(std::move(preview));
}

}  // namespace erpl_adt

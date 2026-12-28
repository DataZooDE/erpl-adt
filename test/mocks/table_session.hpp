#pragma once

#include "mock_adt_session.hpp"

#include <algorithm>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace erpl_adt::testing {

// A session whose data preview answers from tables held here. It understands the
// statements BuildPreviewStatement writes: "=", "IN", ">", ORDER BY and the row
// limit. A table it does not have is HTTP 400, as SAP answers.
class TableSession : public MockAdtSession {
public:
    using Row = std::map<std::string, std::string>;
    std::map<std::string, std::vector<Row>> tables;
    std::map<std::string, int> refused;  // table -> HTTP status
    std::vector<std::string> statements;
    bool reversed = false;  // rows ORDER BY does not tell apart: the other way round

    [[nodiscard]] int Reads(const std::string& table) const {
        return static_cast<int>(std::count_if(
            statements.begin(), statements.end(), [&](const std::string& s) {
                return std::regex_search(s, std::regex("FROM " + table + "(\\s|$)"));
            }));
    }

    Result<HttpResponse, Error> Post(std::string_view path, std::string_view body,
                                     std::string_view content_type,
                                     const HttpHeaders& headers) override {
        if (path.find("/sap/bc/adt/datapreview/freestyle") != 0) {
            return MockAdtSession::Post(path, body, content_type, headers);
        }
        const std::string sql(body);
        statements.push_back(sql);
        std::smatch m;
        std::regex_search(sql, m, std::regex(R"(FROM (\S+))"));
        const auto table = m[1].str();
        if (refused.count(table) != 0) return Answer(refused.at(table), "refused");
        if (tables.count(table) == 0) return Answer(400, "unknown table " + table);
        auto rows = tables.at(table);
        if (reversed) std::reverse(rows.begin(), rows.end());

        // The values are scanned by hand: std::regex runs out of stack on the
        // long lists on Windows.
        static const std::regex kCondition(R"((\S+) (=|>|IN \()\s*(?='))");
        for (std::sregex_iterator it(sql.begin(), sql.end(), kCondition), end; it != end; ++it) {
            const auto field = (*it)[1].str();
            const auto op = (*it)[2].str();
            const auto values =
                Values(sql, static_cast<std::size_t>(it->position() + it->length()));
            rows.erase(std::remove_if(rows.begin(), rows.end(),
                                      [&](const Row& row) {
                                          const auto cell = row.count(field) ? row.at(field) : "";
                                          if (op == ">") return !Less(*values.begin(), cell);
                                          return values.count(cell) == 0;
                                      }),
                       rows.end());
        }
        if (std::regex_search(sql, m, std::regex(R"(ORDER BY (\S+))"))) {
            const auto by = m[1].str();
            std::stable_sort(rows.begin(), rows.end(), [&](const Row& a, const Row& b) {
                return Less(a.count(by) ? a.at(by) : "", b.count(by) ? b.at(by) : "");
            });
        }
        const std::string where(path);
        if (std::regex_search(where, m, std::regex(R"(rowNumber=(\d+))"))) {
            const auto limit = static_cast<std::size_t>(std::stoi(m[1].str()));
            if (rows.size() > limit) rows.resize(limit);
        }
        return Answer(200, Xml(rows));
    }

private:
    // The quoted values from `at` on, with commas and white space between them.
    static std::set<std::string> Values(const std::string& sql, std::size_t at) {
        std::set<std::string> values;
        while (at < sql.size() && sql[at] == '\'') {
            std::string value;
            for (++at; at < sql.size(); ++at) {
                if (sql[at] == '\'') {
                    ++at;  // the end, unless it is doubled
                    if (at >= sql.size() || sql[at] != '\'') break;
                }
                value += sql[at];
            }
            values.insert(value);
            at = std::min(sql.find_first_not_of(", \r\n", at), sql.size());
        }
        return values;
    }

    static bool Less(const std::string& a, const std::string& b) {
        const auto number = [](const std::string& s) {
            return !s.empty() && s.size() < 10 && s.find_first_not_of("0123456789") == std::string::npos;
        };
        return number(a) && number(b) ? std::stol(a) < std::stol(b) : a < b;
    }

    static Result<HttpResponse, Error> Answer(int status, const std::string& body) {
        return Result<HttpResponse, Error>::Ok({status, {}, body});
    }

    static std::string Escaped(const std::string& s) {
        std::string out;
        for (const char c : s) {
            if (c == '&') out += "&amp;";
            else if (c == '<') out += "&lt;";
            else if (c == '>') out += "&gt;";
            else if (c == '\r') out += "&#13;";
            else out += c;
        }
        return out;
    }

    static std::string Xml(const std::vector<Row>& rows) {
        std::set<std::string> columns;
        for (const auto& row : rows) {
            for (const auto& [name, _] : row) columns.insert(name);
        }
        std::ostringstream xml;
        xml << R"(<?xml version="1.0" encoding="utf-8"?><dataPreview:tableData xmlns:dataPreview="http://www.sap.com/adt/dataPreview"><dataPreview:totalRows>)"
            << rows.size() << "</dataPreview:totalRows>";
        for (const auto& column : columns) {
            xml << R"(<dataPreview:columns><dataPreview:metadata dataPreview:name=")" << column
                << R"(" dataPreview:type="C" dataPreview:description=""/><dataPreview:dataSet>)";
            for (const auto& row : rows) {
                const auto it = row.find(column);
                xml << "<dataPreview:data>" << (it != row.end() ? Escaped(it->second) : "")
                    << "</dataPreview:data>";
            }
            xml << "</dataPreview:dataSet></dataPreview:columns>";
        }
        xml << "</dataPreview:tableData>";
        return xml.str();
    }
};

}  // namespace erpl_adt::testing

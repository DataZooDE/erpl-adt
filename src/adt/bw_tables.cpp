#include "bw_tables.hpp"

#include <algorithm>
#include <cctype>
#include <iterator>

namespace erpl_adt::bw_tables {

namespace {

// Lines of code keep their indentation.
bool IsCode(const std::string& column) { return column == "LINE" || column == "SCRIPT"; }

BwTableRows ToRows(const DataPreview& preview) {
    BwTableRows rows;
    for (const auto& values : preview.rows) {
        std::map<std::string, std::string> row;
        for (std::size_t i = 0; i < preview.columns.size() && i < values.size(); ++i) {
            const auto& name = preview.columns[i].name;
            if (IsCode(name)) {
                row[name] = values[i].substr(0, values[i].find_last_not_of(' ') + 1);
            } else {
                row[name] = Trim(values[i]);
            }
        }
        rows.push_back(std::move(row));
    }
    return rows;
}

}  // namespace

std::string Upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

std::string Trim(const std::string& s) {
    const auto first = s.find_first_not_of(' ');
    if (first == std::string::npos) return "";
    return s.substr(first, s.find_last_not_of(' ') - first + 1);
}

std::string Get(const std::map<std::string, std::string>& row, const char* column) {
    const auto it = row.find(column);
    return it != row.end() ? it->second : std::string();
}

// A number as BW stores it ("0001", "1 "); 0 if it is none.
int Number(const std::string& text) {
    int n = 0;
    for (const char c : text) {
        if (!std::isdigit(static_cast<unsigned char>(c))) break;
        n = n * 10 + (c - '0');
    }
    return n;
}

BwTableRows OfVersion(const BwTableRows& rows, const std::string& objvers) {
    BwTableRows out;
    for (const auto& row : rows) {
        if (Get(row, "OBJVERS") == objvers) out.push_back(row);
    }
    return out;
}

std::string Text(const BwTableRows& rows, const char* column) {
    std::string any;
    std::string english;
    for (const auto& row : rows) {
        auto text = Get(row, column);
        if (text.empty()) text = Get(row, "TXTMD");
        if (text.empty()) text = Get(row, "TXTSH");
        if (text.empty()) continue;
        if (Get(row, "LANGU") == "E") english = text;
        if (any.empty()) any = text;
    }
    return !english.empty() ? english : any;
}

// "20261224145546" -> "2026-12-24T14:55:46Z" (BW keeps UTC time stamps).
std::string Timestamp(const std::string& text) {
    if (text.size() < 14 || text.find_first_not_of("0123456789") < 14) return "";
    if (text.compare(0, 4, "0000") == 0) return "";
    return text.substr(0, 4) + "-" + text.substr(4, 2) + "-" + text.substr(6, 2) + "T" +
           text.substr(8, 2) + ":" + text.substr(10, 2) + ":" + text.substr(12, 2) + "Z";
}

Result<BwTableRows, Error> ReadRows(IAdtSession& session, PreviewQuery query,
                                    const std::string& page_by) {
    using R = Result<BwTableRows, Error>;
    query.rows = kMaxPreviewRows;
    query.order_by = page_by;
    BwTableRows all;
    while (true) {
        auto preview = ReadDataPreview(session, query);
        if (preview.IsErr()) return R::Err(std::move(preview).Error());
        auto rows = ToRows(preview.Value());
        const bool full = rows.size() >= static_cast<std::size_t>(kMaxPreviewRows);
        if (full) {
            // The last key may go on after the cut: the next page starts with it.
            const auto last = page_by.empty() ? std::string() : Get(rows.back(), page_by.c_str());
            while (!rows.empty() && !page_by.empty() &&
                   Get(rows.back(), page_by.c_str()) == last) {
                rows.pop_back();
            }
            if (page_by.empty() || rows.empty()) {
                return R::Err(Error{"BwReadTables", "", std::nullopt,
                                    query.table + " has more than " +
                                        std::to_string(kMaxPreviewRows) +
                                        " rows for one key; not read, because it would be cut",
                                    std::nullopt});
            }
            query.after = PreviewFilter{page_by, Get(rows.back(), page_by.c_str())};
        }
        all.insert(all.end(), std::make_move_iterator(rows.begin()),
                   std::make_move_iterator(rows.end()));
        if (!full) return R::Ok(std::move(all));
    }
}

Result<BwTableRows, Error> ReadRowsOf(IAdtSession& session, const PreviewQuery& query,
                                      const std::string& field,
                                      const std::vector<std::string>& values) {
    using R = Result<BwTableRows, Error>;
    constexpr std::size_t kAtOnce = 50;
    BwTableRows all;
    for (std::size_t i = 0; i < values.size(); i += kAtOnce) {
        auto part = query;
        const auto from = values.begin() + static_cast<std::ptrdiff_t>(i);
        const auto to = values.begin() +
                        static_cast<std::ptrdiff_t>(std::min(i + kAtOnce, values.size()));
        part.one_of = PreviewChoice{field, {from, to}};
        auto rows = ReadRows(session, part, field);
        if (rows.IsErr()) return rows;
        all.insert(all.end(), rows.Value().begin(), rows.Value().end());
    }
    return R::Ok(std::move(all));
}

}  // namespace erpl_adt::bw_tables

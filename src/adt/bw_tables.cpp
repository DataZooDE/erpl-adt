#include "bw_tables.hpp"

#include <algorithm>
#include <cctype>
#include <iterator>

namespace erpl_adt::bw_tables {

namespace {

constexpr const char* kTableRefused = "BwReadTables";

// Lines of code keep their indentation.
bool IsCode(const std::string& table, const std::string& column) {
    return (table == "RSAABAP" && column == "LINE") ||
           (table == "RSTRANSTEPSCRIPT" && column == "SCRIPT");
}

BwTableRows ToRows(const std::string& table, const DataPreview& preview) {
    BwTableRows rows;
    for (const auto& values : preview.rows) {
        std::map<std::string, std::string> row;
        for (std::size_t i = 0; i < preview.columns.size() && i < values.size(); ++i) {
            const auto& name = preview.columns[i].name;
            if (IsCode(table, name)) {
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

bool IsTransient(const Error& error) {
    const auto status = error.http_status.value_or(0);
    return status != 400 && status != 403 && status != 404 && error.operation != kTableRefused;
}

bool IsRefused(const Error& error) {
    return error.operation == kTableRefused;
}

Result<BwTableRows, Error> ReadRows(IAdtSession& session, PreviewQuery query,
                                    const std::vector<std::string>& page_by) {
    using R = Result<BwTableRows, Error>;
    const auto by = page_by.empty() ? std::string() : page_by.front();
    const auto key = [&](const std::map<std::string, std::string>& row) {
        return Get(row, by.c_str());
    };
    query.rows = kMaxPreviewRows;
    query.order_by = by;
    BwTableRows all;
    for (bool full = true; full;) {
        auto preview = ReadDataPreview(session, query);
        if (preview.IsErr()) {
            auto error = std::move(preview).Error();
            if (error.http_status == 400 || error.http_status == 403) {
                error.operation = kTableRefused;
                error.message = query.table + ": " + error.message;
            }
            return R::Err(std::move(error));
        }
        auto rows = ToRows(query.table, preview.Value());
        full = rows.size() >= static_cast<std::size_t>(kMaxPreviewRows);
        if (full) {
            // The last key may go on after the cut: the next page starts with it.
            const auto last = key(rows.back());
            while (!rows.empty() && key(rows.back()) == last) rows.pop_back();
            if (rows.empty()) {
                if (page_by.size() < 2) {
                    return R::Err(Error{kTableRefused, "", std::nullopt,
                                        query.table + " has more than " +
                                            std::to_string(kMaxPreviewRows) +
                                            " rows for one key; not read, because it would be cut",
                                        std::nullopt});
                }
                auto one = query;
                one.after.reset();
                one.one_of.reset();
                if (query.one_of && query.one_of->field != by) one.one_of = query.one_of;
                one.where.push_back({by, last});
                auto part = ReadRows(session, one, {page_by.begin() + 1, page_by.end()});
                if (part.IsErr()) return part;
                rows = std::move(part).Value();
                query.after = PreviewFilter{by, last};
            } else {
                query.after = PreviewFilter{by, key(rows.back())};
            }
        }
        all.insert(all.end(), std::make_move_iterator(rows.begin()),
                   std::make_move_iterator(rows.end()));
    }
    for (auto from = all.begin(); from != all.end();) {
        const auto to = std::find_if(
            from, all.end(), [&, value = key(*from)](const auto& row) { return key(row) != value; });
        std::sort(from, to);
        from = to;
    }
    return R::Ok(std::move(all));
}

Result<BwTableRows, Error> ReadRowsOf(IAdtSession& session, const PreviewQuery& query,
                                      const std::string& field,
                                      const std::vector<std::string>& values,
                                      const std::string& then_by) {
    using R = Result<BwTableRows, Error>;
    constexpr std::size_t kAtOnce = 50;
    std::vector<std::string> page_by = {field};
    if (!then_by.empty()) page_by.push_back(then_by);
    BwTableRows all;
    for (std::size_t i = 0; i < values.size(); i += kAtOnce) {
        auto part = query;
        const auto from = values.begin() + static_cast<std::ptrdiff_t>(i);
        const auto to = values.begin() +
                        static_cast<std::ptrdiff_t>(std::min(i + kAtOnce, values.size()));
        part.one_of = PreviewChoice{field, {from, to}};
        auto rows = ReadRows(session, part, page_by);
        if (rows.IsErr()) return rows;
        all.insert(all.end(), rows.Value().begin(), rows.Value().end());
    }
    return R::Ok(std::move(all));
}

}  // namespace erpl_adt::bw_tables

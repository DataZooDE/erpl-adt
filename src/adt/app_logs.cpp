#include <erpl_adt/adt/app_logs.hpp>

#include <erpl_adt/adt/bw_hints.hpp>
#include <erpl_adt/adt/data_preview.hpp>
#include <erpl_adt/adt/log_time.hpp>

#include "adt_utils.hpp"
#include "atom_parser.hpp"
#include "xml_utils.hpp"

#include <nlohmann/json.hpp>
#include <tinyxml2.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iterator>
#include <map>
#include <optional>
#include <tuple>

namespace erpl_adt {

namespace {

constexpr const char* kTable = "BALHDR";
constexpr const char* kMessagesPath = "/sap/bw/modeling/repo/is/applicationlog/";
constexpr std::size_t kNumberLength = 20;
constexpr const char* kNoCount = "000000";  // the count columns are NUMC 6

std::string Trim(const std::string& text) {
    const auto end = text.find_last_not_of(" \t\r\n");
    return end == std::string::npos ? "" : text.substr(0, end + 1);
}

std::string Upper(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return text;
}

Error Fail(const char* operation, const std::string& message, ErrorCategory category) {
    return Error{operation, "", std::nullopt, message, std::nullopt, category};
}

PreviewQuery HeaderQuery() {
    PreviewQuery query;
    query.table = kTable;
    query.columns = {"LOGNUMBER", "OBJECT",  "SUBOBJECT",  "EXTNUMBER", "ALUSER",    "ALPROG",
                     "ALTCODE",   "TIM_STMP", "MSG_CNT_AL", "MSG_CNT_A", "MSG_CNT_E", "MSG_CNT_W"};
    return query;
}

std::vector<AppLogHeader> ToHeaders(const DataPreview& preview) {
    std::vector<AppLogHeader> headers;
    for (const auto& cells : preview.rows) {
        std::map<std::string, std::string> row;
        for (std::size_t i = 0; i < preview.columns.size(); ++i) {
            row[preview.columns[i].name] = Trim(cells[i]);
        }
        const auto count = [&](const char* column) { return std::atoi(row[column].c_str()); };
        AppLogHeader header;
        header.number = row["LOGNUMBER"];
        header.time = FromSapTimestamp(row["TIM_STMP"]);
        header.object = row["OBJECT"];
        header.subobject = row["SUBOBJECT"];
        header.external_id = row["EXTNUMBER"];
        header.user = row["ALUSER"];
        header.program = row["ALPROG"];
        header.transaction = row["ALTCODE"];
        header.message_count = count("MSG_CNT_AL");
        header.error_count = count("MSG_CNT_A") + count("MSG_CNT_E");
        header.warning_count = count("MSG_CNT_W");
        headers.push_back(std::move(header));
    }
    return headers;
}

// The counters that make a log one of `severity`; the preview has no OR, so
// each one is a query of its own.
std::vector<std::string> Counters(LogSeverity severity) {
    switch (severity) {
        case LogSeverity::Error: return {"MSG_CNT_E", "MSG_CNT_A"};
        case LogSeverity::Warning: return {"MSG_CNT_E", "MSG_CNT_A", "MSG_CNT_W"};
        case LogSeverity::All: break;
    }
    return {""};
}

// The text of a message as it was written. A free text is kept in four parts of
// 50 characters; the service joins them with blanks, so that a long one reads
// "is blocke d". Each unused part leaves a blank at the end, which tells such a
// text from an ordinary message. One that does not fit the shape stays as it is.
std::string JoinFreeText(const std::string& raw) {
    constexpr std::size_t kPart = 50;
    constexpr std::size_t kJoins = 3;
    const auto text = Trim(raw);
    std::vector<std::string> chars;  // UTF-8 characters
    for (const char c : text) {
        if (chars.empty() || (static_cast<unsigned char>(c) & 0xC0U) != 0x80U) chars.emplace_back();
        chars.back() += c;
    }
    const auto unused = raw.size() - text.size();
    if (unused >= kJoins || chars.size() <= kPart) return text;

    std::vector<std::size_t> drop;
    std::size_t start = 0;
    for (std::size_t join = unused; join < kJoins; ++join) {
        const auto end = start + kPart;
        if (end >= chars.size()) return text;
        if (chars[end] == " ") {
            drop.push_back(end);
            start = end + 1;
        } else if (chars[end - 1] == " ") {
            start = end;  // the part ended with a blank, which SAP does not keep
        } else {
            return text;
        }
    }
    if (chars.size() - start > kPart) return text;
    std::string joined;
    for (std::size_t i = 0; i < chars.size(); ++i) {
        if (std::find(drop.begin(), drop.end(), i) == drop.end()) joined += chars[i];
    }
    return joined;
}

std::string SeverityWord(const std::string& type) {
    // SAP sends these words in every logon language.
    if (type == "Information") return "information";
    if (type == "Warning") return "warning";
    if (type == "Error") return "error";
    return type;
}

}  // namespace

std::string ShortLogNumber(const std::string& number) {
    const auto first = number.find_first_not_of('0');
    return first == std::string::npos ? "0" : number.substr(first);
}

Result<std::string, Error> NormalizeLogNumber(const std::string& number) {
    using R = Result<std::string, Error>;
    const bool digits = !number.empty() && number.size() <= kNumberLength &&
                        std::all_of(number.begin(), number.end(),
                                    [](char c) { return c >= '0' && c <= '9'; });
    if (!digits) {
        return R::Err(Fail("GetAppLog",
                           "'" + number + "' is not a log number",
                           ErrorCategory::Validation));
    }
    return R::Ok(std::string(kNumberLength - number.size(), '0') + number);
}

Result<AppLogList, Error> ReadAppLogsFrom(IAdtSession& session, const std::string& since,
                                          const std::optional<std::string>& until, int rows) {
    using R = Result<AppLogList, Error>;
    auto query = HeaderQuery();
    query.bulk = true;
    query.rows = rows;
    query.order_by = "TIM_STMP";
    query.ranges.push_back({"TIM_STMP", PreviewCompare::AtLeast, ToSapTimestamp(since)});
    if (until) query.ranges.push_back({"TIM_STMP", PreviewCompare::AtMost, ToSapTimestamp(*until)});
    auto preview = ReadDataPreview(session, query);
    if (preview.IsErr()) return R::Err(std::move(preview).Error());
    AppLogList list;
    const auto got = static_cast<long long>(preview.Value().rows.size());
    list.truncated = preview.Value().total_rows ? *preview.Value().total_rows > got : got >= rows;
    list.logs = ToHeaders(preview.Value());
    std::sort(list.logs.begin(), list.logs.end(), [](const auto& a, const auto& b) {
        return std::tie(a.time, a.number) < std::tie(b.time, b.number);
    });
    return R::Ok(std::move(list));
}

Result<AppLogList, Error> ListAppLogs(IAdtSession& session, const AppLogQuery& query) {
    using R = Result<AppLogList, Error>;
    if (query.max < 1 || query.max > kMaxPreviewRows) {
        return R::Err(Fail("ListAppLogs", "The maximum must be 1 to 1000",
                           ErrorCategory::Validation));
    }
    auto preview_query = HeaderQuery();
    preview_query.rows = std::min(query.max + 1, kMaxPreviewRows);
    const auto equals = [&](const char* column, const std::optional<std::string>& value,
                            bool upper) {
        if (value) preview_query.where.push_back({column, upper ? Upper(*value) : *value});
    };
    equals("OBJECT", query.object, true);
    equals("SUBOBJECT", query.subobject, true);
    equals("EXTNUMBER", query.external_id, false);  // free text, in the case it was written
    equals("ALUSER", query.owner, true);
    preview_query.ranges.push_back(
        {"TIM_STMP", PreviewCompare::AtLeast, ToSapTimestamp(query.since)});
    if (query.until) {
        preview_query.ranges.push_back(
            {"TIM_STMP", PreviewCompare::AtMost, ToSapTimestamp(*query.until)});
    }
    preview_query.newest_first = {"TIM_STMP", "LOGNUMBER"};

    AppLogList list;
    for (const auto& counter : Counters(query.severity)) {
        auto one = preview_query;
        if (!counter.empty()) one.ranges.push_back({counter, PreviewCompare::Not, kNoCount});
        auto preview = ReadDataPreview(session, one);
        if (preview.IsErr()) return R::Err(std::move(preview).Error());
        const auto& read = preview.Value();
        const auto rows = static_cast<long long>(read.rows.size());
        if (read.total_rows ? *read.total_rows > rows : rows >= one.rows) list.truncated = true;
        auto headers = ToHeaders(read);
        std::move(headers.begin(), headers.end(), std::back_inserter(list.logs));
    }
    // A log can have both errors and aborts, and then came twice.
    std::sort(list.logs.begin(), list.logs.end(), [](const auto& a, const auto& b) {
        return std::tie(a.time, a.number) > std::tie(b.time, b.number);
    });
    list.logs.erase(std::unique(list.logs.begin(), list.logs.end(),
                                [](const auto& a, const auto& b) { return a.number == b.number; }),
                    list.logs.end());
    if (list.logs.size() > static_cast<std::size_t>(query.max)) {
        list.logs.resize(static_cast<std::size_t>(query.max));
        list.truncated = true;
    }
    return R::Ok(std::move(list));
}

Result<AppLogHeader, Error> GetAppLogHeader(IAdtSession& session, const std::string& number) {
    using R = Result<AppLogHeader, Error>;
    auto normalized = NormalizeLogNumber(number);
    if (normalized.IsErr()) return R::Err(std::move(normalized).Error());
    auto query = HeaderQuery();
    query.where = {{"LOGNUMBER", normalized.Value()}};
    query.rows = 1;
    auto preview = ReadDataPreview(session, query);
    if (preview.IsErr()) return R::Err(std::move(preview).Error());
    auto headers = ToHeaders(preview.Value());
    if (headers.empty()) {
        return R::Err(Fail("GetAppLog",
                           "There is no application log " +
                               normalized.Value().substr(std::min(
                                   normalized.Value().find_first_not_of('0'), kNumberLength - 1)) +
                               " in this client",
                           ErrorCategory::NotFound));
    }
    return R::Ok(std::move(headers.front()));
}

Result<std::vector<AppLogMessage>, Error> GetAppLogMessages(IAdtSession& session,
                                                            const std::string& number) {
    using R = Result<std::vector<AppLogMessage>, Error>;
    auto normalized = NormalizeLogNumber(number);
    if (normalized.IsErr()) return R::Err(std::move(normalized).Error());
    // adt-pattern-ok: twenty digits, checked above
    const auto path = kMessagesPath + normalized.Value();
    auto response = session.Get(path, HttpHeaders{{"Accept", "application/atom+xml;type=feed"}});
    if (response.IsErr()) return R::Err(std::move(response).Error());
    const auto& http = response.Value();
    if (http.status_code != 200) {
        auto error = Error::FromHttpStatus("GetAppLogMessages", path, http.status_code, http.body);
        AddBwHint(error);
        return R::Err(std::move(error));
    }
    return adt_utils::ParseXmlWithRoot<std::vector<AppLogMessage>>(
        http.body, "GetAppLogMessages", path, "Failed to parse the messages of the log",
        [](const tinyxml2::XMLElement* root) {
            std::vector<AppLogMessage> messages;
            for (auto* entry = root->FirstChildElement(); entry;
                 entry = entry->NextSiblingElement()) {
                if (!atom_parser::HasLocalName(entry, "entry")) continue;
                AppLogMessage message;
                message.text = JoinFreeText(atom_parser::ChildTextByLocalName(entry, "title"));
                if (const auto* details = atom_parser::FirstChildByLocalName(
                        atom_parser::FirstChildByLocalName(entry, "content"), "messagedetails")) {
                    message.severity = SeverityWord(xml_utils::Attr(details, "messagetype"));
                }
                messages.push_back(std::move(message));
            }
            return R::Ok(std::move(messages));
        });
}

nlohmann::json AppLogHeaderToJson(const AppLogHeader& h) {
    return {{"number", h.number},
            {"time", h.time},
            {"object", h.object},
            {"subobject", h.subobject},
            {"external_id", h.external_id},
            {"user", h.user},
            {"program", h.program},
            {"transaction", h.transaction},
            {"message_count", h.message_count},
            {"error_count", h.error_count},
            {"warning_count", h.warning_count}};
}

}  // namespace erpl_adt

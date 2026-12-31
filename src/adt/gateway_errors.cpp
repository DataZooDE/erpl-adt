#include <erpl_adt/adt/gateway_errors.hpp>

#include <erpl_adt/core/url.hpp>

#include "adt_utils.hpp"
#include "atom_parser.hpp"

#include <nlohmann/json.hpp>
#include <tinyxml2.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <optional>
#include <string_view>
#include <utility>

namespace erpl_adt {

namespace {

constexpr const char* kFeedPath = "/sap/bc/adt/gw/errorlog";
constexpr int kMaxEntries = 1000;  // an entry has about 20 KB
constexpr int kFirstPage = 50;
constexpr std::size_t kIdLength = 32;

Error Invalid(const std::string& message) {
    return Error{"ListGatewayErrors", "", std::nullopt, message, std::nullopt,
                 ErrorCategory::Validation};
}

bool IsUserName(std::string_view s) {
    return !s.empty() && s.size() <= 12 && std::all_of(s.begin(), s.end(), [](char c) {
        return std::isalnum(static_cast<unsigned char>(c)) ||
               std::string_view("_.-@*&/").find(c) != std::string_view::npos;
    });
}

std::string Upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

struct Cell {
    std::string text;
    int indent = 0;  // leading &nbsp;
};

// The text of an HTML fragment: no tags, entities decoded, blanks collapsed.
// Control characters are dropped: they would reach a terminal.
Cell ToText(std::string_view html) {
    constexpr std::array<std::pair<std::string_view, std::string_view>, 8> kEntities = {{
        {"nbsp", "\xC2\xA0"}, {"ndash", "-"}, {"amp", "&"}, {"lt", "<"}, {"gt", ">"},
        {"quot", "\""}, {"apos", "'"}, {"#39", "'"}}};
    Cell cell;
    bool blank = false;
    const auto add = [&](std::string_view text) {
        for (const char c : text) {
            const auto u = static_cast<unsigned char>(c);
            if (u <= 0x20 || u == 0x7F) {
                blank = true;
                continue;
            }
            if (blank && !cell.text.empty()) cell.text += ' ';
            blank = false;
            cell.text += c;
        }
    };
    for (std::size_t i = 0; i < html.size();) {
        if (html[i] == '<') {
            const auto end = html.find('>', i);
            if (end == std::string_view::npos) break;
            i = end + 1;
            continue;
        }
        if (html[i] == '&') {
            const auto end = html.find(';', i);
            if (end != std::string_view::npos && end - i <= 8) {
                const auto name = html.substr(i + 1, end - i - 1);
                const auto known =
                    std::find_if(kEntities.begin(), kEntities.end(),
                                 [&](const auto& entity) { return entity.first == name; });
                if (known != kEntities.end()) {
                    if (name == "nbsp") {
                        if (cell.text.empty()) ++cell.indent;
                        blank = true;
                    } else {
                        add(known->second);
                    }
                    i = end + 1;
                    continue;
                }
            }
        }
        add(html.substr(i, 1));
        ++i;
    }
    return cell;
}

// The part of the page under <h4 id="NAME">, up to the next heading. The ids
// are the same in every language.
std::string_view Section(std::string_view html, const std::string& name) {
    const auto at = html.find("<h4 id=\"" + name + "\"");
    if (at == std::string_view::npos) return {};
    const auto end = html.find("<h4 id=\"", at + 1);
    return html.substr(at, end == std::string_view::npos ? end : end - at);
}

// The cells of every table row.
std::vector<std::vector<Cell>> Rows(std::string_view html) {
    std::vector<std::vector<Cell>> rows;
    for (auto at = html.find("<tr"); at != std::string_view::npos;) {
        const auto next = html.find("<tr", at + 3);
        const auto row = html.substr(at, next == std::string_view::npos ? next : next - at);
        std::vector<Cell> cells;
        for (std::size_t i = 0; (i = row.find("<t", i)) != std::string_view::npos;) {
            const char kind = i + 2 < row.size() ? row[i + 2] : ' ';
            const auto open = row.find('>', i);
            if (open == std::string_view::npos) break;
            i = open + 1;
            if (kind != 'd' && kind != 'h') continue;
            const auto close = row.find(kind == 'd' ? "</td>" : "</th>", i);
            const auto size = close == std::string_view::npos ? close : close - i;
            cells.push_back(ToText(row.substr(i, size)));
            if (close == std::string_view::npos) break;
            i = close;
        }
        rows.push_back(std::move(cells));
        at = next;
    }
    return rows;
}

std::vector<GatewayField> Fields(std::string_view section) {
    std::vector<GatewayField> fields;
    for (auto& cells : Rows(section)) {
        if (cells.empty()) continue;
        GatewayField field;
        field.name = std::move(cells[0].text);
        field.level = cells[0].indent;
        if (cells.size() > 1) field.value = std::move(cells[1].text);
        // A heading: "&ndash;SYSTEM_INFO".
        if (field.name.size() > 1 && field.name[0] == '-') field.name.erase(0, 1);
        if (!field.name.empty()) fields.push_back(std::move(field));
    }
    return fields;
}

// Fills everything that the HTML knows.
void ReadDetail(std::string_view html, GatewayError& error) {
    error.header = Fields(Section(html, "HEADER"));
    error.service = Fields(Section(html, "SERVICE"));
    error.context = Fields(Section(html, "CONTEXT"));
    for (const auto& field : error.context) {
        if (field.name == "REQUEST_URI" && error.request_uri.empty()) {
            error.request_uri = field.value;
        }
        if (field.name == "ERROR_INFO" && error.text.empty()) error.text = field.value;
    }
    for (const auto& cells : Rows(Section(html, "STACK"))) {
        // The heading row has no numbers.
        if (cells.size() < 5 || std::atoi(cells[0].text.c_str()) < 1) continue;
        GatewayCall call;
        call.level = std::atoi(cells[0].text.c_str());
        call.event = cells[1].text;
        call.program = cells[2].text;
        call.name = cells[3].text;
        call.line = std::atoi(cells[4].text.c_str());
        error.call_stack.push_back(std::move(call));
    }
}

GatewayError ToError(const tinyxml2::XMLElement* entry) {
    GatewayError error;
    const auto id = atom_parser::ChildTextByLocalName(entry, "id");
    const auto slash = id.rfind('/');
    if (slash != std::string::npos) error.type = id.substr(0, slash);
    error.id = slash == std::string::npos ? id : id.substr(slash + 1);
    error.time = atom_parser::ChildTextByLocalName(entry, "updated");
    // "DEVELOPER (John Doe)"
    error.user =
        atom_parser::ChildTextByLocalName(atom_parser::FirstChildByLocalName(entry, "author"), "name");
    error.user = error.user.substr(0, error.user.find(" ("));
    // "Frontend Error: <text>"; the type is a field of its own.
    error.text = ToText(atom_parser::ChildTextByLocalName(entry, "title")).text;
    if (const auto colon = error.text.find(": "); colon != std::string::npos) {
        auto prefix = error.text.substr(0, colon);
        prefix.erase(std::remove(prefix.begin(), prefix.end(), ' '), prefix.end());
        if (prefix == error.type) error.text.erase(0, colon + 2);
    }
    ReadDetail(atom_parser::ChildTextByLocalName(entry, "summary"), error);
    return error;
}

// The newest `top` errors, newest first.
Result<std::vector<GatewayError>, Error> ReadFeed(IAdtSession& session, int top,
                                                  const std::optional<std::string>& owner) {
    using R = Result<std::vector<GatewayError>, Error>;
    std::string path = std::string(kFeedPath) + "?$top=" + std::to_string(top);
    if (owner) path += "&$query=and%28equals%28username%2c" + UrlEncode(Upper(*owner)) + "%29%29";
    auto response = session.Get(path, HttpHeaders{{"Accept", "application/atom+xml;type=feed"}});
    if (response.IsErr()) return R::Err(std::move(response).Error());
    const auto& http = response.Value();
    if (http.status_code != 200) {
        return R::Err(Error::FromHttpStatus("ListGatewayErrors", path, http.status_code, http.body));
    }
    return adt_utils::ParseXmlWithRoot<std::vector<GatewayError>>(
        http.body, "ListGatewayErrors", path, "Failed to parse the Gateway error log",
        [](const tinyxml2::XMLElement* root) {
            std::vector<GatewayError> errors;
            for (auto* entry = root->FirstChildElement(); entry;
                 entry = entry->NextSiblingElement()) {
                if (atom_parser::HasLocalName(entry, "entry")) errors.push_back(ToError(entry));
            }
            std::stable_sort(errors.begin(), errors.end(),
                             [](const auto& a, const auto& b) { return a.time > b.time; });
            return R::Ok(std::move(errors));
        });
}

}  // namespace

std::optional<std::string> ParseGatewayErrorId(const std::string& text) {
    constexpr std::string_view kPrefix = "gateway:";
    auto id = text.rfind(kPrefix, 0) == 0 ? text.substr(kPrefix.size()) : text;
    id = Upper(id.substr(id.rfind('/') + 1));  // npos + 1 is 0
    const bool hex = id.size() == kIdLength &&
                     id.find_first_not_of("0123456789ABCDEF") == std::string::npos;
    return hex ? std::optional<std::string>(id) : std::nullopt;
}

Result<GatewayErrorList, Error> ListGatewayErrors(IAdtSession& session,
                                                  const GatewayErrorQuery& query) {
    using R = Result<GatewayErrorList, Error>;
    if (query.max < 1 || query.max > kMaxEntries) {
        return R::Err(Invalid("The maximum must be 1 to 1000"));
    }
    if (query.owner && !IsUserName(*query.owner)) {
        return R::Err(Invalid("--owner '" + *query.owner + "' is not a user name"));
    }
    // The feed ignores a time ("from"), so ask for more until it reaches back
    // far enough.
    for (int top = std::min(query.max, query.first_page) + 1;; top = std::min(top * 4, kMaxEntries)) {
        auto read = ReadFeed(session, top, query.owner);
        if (read.IsErr()) return R::Err(std::move(read).Error());
        auto errors = std::move(read).Value();
        const bool all = errors.size() < static_cast<std::size_t>(top) ||
                         errors.back().time < query.since;
        GatewayErrorList list;
        for (auto& error : errors) {
            if (error.time < query.since || (query.until && error.time > *query.until)) continue;
            if (list.errors.size() == static_cast<std::size_t>(query.max)) {
                list.truncated = true;
                break;
            }
            list.errors.push_back(std::move(error));
        }
        if (all || list.truncated) return R::Ok(std::move(list));
        if (top == kMaxEntries) {
            list.truncated = true;
            return R::Ok(std::move(list));
        }
    }
}

Result<GatewayError, Error> GetGatewayError(IAdtSession& session, const std::string& id) {
    using R = Result<GatewayError, Error>;
    const auto wanted = ParseGatewayErrorId(id);
    if (!wanted) return R::Err(Invalid("'" + id + "' is not the id of a Gateway error"));
    for (int top = kFirstPage;; top = std::min(top * 5, kMaxEntries)) {
        auto read = ReadFeed(session, top, std::nullopt);
        if (read.IsErr()) return R::Err(std::move(read).Error());
        for (auto& error : read.Value()) {
            if (error.id == *wanted) return R::Ok(error);
        }
        if (read.Value().size() < static_cast<std::size_t>(top) || top == kMaxEntries) break;
    }
    // The type in the path is not checked by SAP.
    const auto path = std::string(kFeedPath) + "/FrontendError/" + UrlEncode(*wanted);
    auto response = session.Get(path, HttpHeaders{{"Accept", "text/html"}});
    if (response.IsErr()) return R::Err(std::move(response).Error());
    const auto& http = response.Value();
    if (http.status_code != 200) {
        return R::Err(Error::FromHttpStatus("GetGatewayError", path, http.status_code, http.body));
    }
    GatewayError error;
    error.id = *wanted;
    ReadDetail(http.body, error);
    if (error.context.empty() && error.call_stack.empty()) {
        return R::Err(Error{"GetGatewayError", path, std::nullopt,
                            "There is no Gateway error " + *wanted +
                                "; SAP deletes old ones (list: erpl-adt log gateway)",
                            std::nullopt, ErrorCategory::NotFound});
    }
    return R::Ok(std::move(error));
}

nlohmann::json GatewayErrorToJson(const GatewayError& error, bool detail) {
    nlohmann::json json = {{"id", error.id},
                           {"type", error.type},
                           {"time", nullptr},
                           {"user", error.user},
                           {"text", error.text},
                           {"request_uri", error.request_uri}};
    if (!error.time.empty()) json["time"] = error.time;
    if (!detail) return json;
    const auto fields = [](const std::vector<GatewayField>& list) {
        auto array = nlohmann::json::array();
        for (const auto& f : list) {
            array.push_back({{"name", f.name}, {"value", f.value}, {"level", f.level}});
        }
        return array;
    };
    json["header"] = fields(error.header);
    json["service"] = fields(error.service);
    json["context"] = fields(error.context);
    json["call_stack"] = nlohmann::json::array();
    for (const auto& call : error.call_stack) {
        json["call_stack"].push_back({{"level", call.level},
                                      {"event", call.event},
                                      {"program", call.program},
                                      {"name", call.name},
                                      {"line", call.line}});
    }
    return json;
}

}  // namespace erpl_adt

#include <erpl_adt/adt/preview_target.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>

namespace erpl_adt {

namespace {

constexpr std::size_t kMaxCell = 60;

Error Invalid(const std::string& message) {
    return Error{"DataPreview", "", std::nullopt, message, std::nullopt,
                 ErrorCategory::Validation};
}

std::string Upper(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return text;
}

// The generated table of a BW object: "/BIC/A" + name + suffix and so on.
std::string Generated(const std::string& name, char letter, const std::string& suffix) {
    if (name.size() > 1 && name.front() == '/') {
        const auto slash = name.find('/', 1);
        if (slash != std::string::npos) {
            return name.substr(0, slash + 1) + letter + name.substr(slash + 1) + suffix;
        }
    }
    if (!name.empty() && name.front() == '0') {
        return std::string("/BI0/") + letter + name.substr(1) + suffix;
    }
    return std::string("/BIC/") + letter + name + suffix;
}

bool IsDenied(const Error& error) {
    return error.category == ErrorCategory::Authorization ||
           error.category == ErrorCategory::Authentication ||
           error.category == ErrorCategory::Connection ||
           error.category == ErrorCategory::Timeout;
}

// The first of `tables` that can be read. A table that is not there answers
// with an error, so the next is tried; being refused or unreachable is final.
Result<ObjectPreview, Error> ReadFirst(IAdtSession& session, const PreviewRequest& request,
                                       const std::vector<PreviewTable>& tables) {
    using R = Result<ObjectPreview, Error>;
    std::optional<Error> first;
    for (std::size_t i = 0; i < tables.size(); ++i) {
        PreviewQuery query;
        query.table = tables[i].table;
        query.columns = request.columns;
        query.where = request.where;
        query.rows = request.rows;
        for (const auto& filter : tables[i].filters) {
            const bool given = std::any_of(
                request.where.begin(), request.where.end(),
                [&](const PreviewFilter& f) { return Upper(f.field) == filter.field; });
            if (!given) query.where.push_back(filter);
        }
        auto read = ReadDataPreview(session, query);
        if (read.IsOk()) {
            ObjectPreview preview;
            preview.object = Upper(request.object);
            preview.what = tables[i].what;
            preview.data = std::move(read).Value();
            if (i > 0) {
                preview.notes.push_back(tables.front().table + " could not be read; these rows are " +
                                        tables[i].what + " of " + tables[i].table + ".");
            }
            for (const auto& filter : tables[i].filters) {
                preview.notes.push_back("Filtered to " + filter.field + " = '" + filter.value + "'.");
            }
            return R::Ok(std::move(preview));
        }
        auto error = std::move(read).Error();
        if (error.category == ErrorCategory::Validation || IsDenied(error)) {
            return R::Err(std::move(error));
        }
        if (!first) first = std::move(error);
    }
    return R::Err(first ? std::move(*first) : Invalid("Nothing to read"));
}

// The PSA table of a DataSource, where the system keeps one (classic BW).
Result<ObjectPreview, Error> ReadPsa(IAdtSession& session, const PreviewRequest& request) {
    using R = Result<ObjectPreview, Error>;
    const auto name = Upper(request.object);
    const Error none{"DataPreview", name, std::nullopt,
                     "No PSA table found for DataSource " + name +
                         ". BW/4HANA keeps no PSA: preview the source table or view, or the "
                         "object it loads.",
                     std::nullopt, ErrorCategory::NotFound};
    // ODSNAME is the DataSource padded to 30 characters, then the source system.
    PreviewQuery lookup;
    lookup.table = "RSTSODS";
    lookup.columns = {"ODSNAME", "ODSNAME_TECH"};
    std::string padded = name;
    if (padded.size() >= 30 || request.part.size() > 10) return R::Err(none);
    if (request.part.empty()) {
        return R::Err(Invalid("A DataSource needs its source system: give it as the part"));
    }
    padded.resize(30, ' ');
    lookup.where = {{"ODSNAME", padded + Upper(request.part)}};
    lookup.rows = 1;
    auto found = ReadDataPreview(session, lookup);
    if (found.IsErr()) {
        if (IsDenied(found.Error())) return R::Err(std::move(found).Error());
        return R::Err(none);
    }
    const auto& rows = found.Value().rows;
    if (rows.empty() || rows.front().size() < 2 || rows.front()[1].empty()) return R::Err(none);
    return ReadFirst(session, request, {{rows.front()[1], "PSA data", {}}});
}

}  // namespace

Result<std::optional<PreviewKind>, Error> ParsePreviewKind(const std::string& type) {
    using R = Result<std::optional<PreviewKind>, Error>;
    auto upper = Upper(type);
    upper = upper.substr(0, upper.find('/'));
    if (upper.empty()) return R::Ok(std::nullopt);
    if (upper == "ADSO") return R::Ok(PreviewKind::Adso);
    if (upper == "IOBJ" || upper == "INFOOBJECT") return R::Ok(PreviewKind::InfoObject);
    if (upper == "RSDS" || upper == "DATASOURCE") return R::Ok(PreviewKind::DataSource);
    if (upper == "TABL" || upper == "DDLS" || upper == "VIEW" || upper == "TABLE" ||
        upper == "CDS") {
        return R::Ok(PreviewKind::Table);
    }
    return R::Err(Invalid("No data preview for objects of type " + type +
                          "; use table, view, adso, infoobject or datasource"));
}

Result<std::vector<PreviewTable>, Error> PreviewTables(PreviewKind kind, const std::string& name,
                                                       const std::string& part) {
    using R = Result<std::vector<PreviewTable>, Error>;
    const auto object = Upper(name);
    std::string wanted = part;
    std::transform(wanted.begin(), wanted.end(), wanted.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const auto unknown = [&](const std::string& allowed) {
        return R::Err(Invalid("Unknown part '" + part + "'; " + allowed));
    };
    switch (kind) {
        case PreviewKind::Table:
            if (!wanted.empty()) return unknown("a table has no parts");
            return R::Ok({{object, "rows", {}}});
        case PreviewKind::Adso: {
            const PreviewTable active{Generated(object, 'A', "2"), "active data", {}};
            const PreviewTable inbound{Generated(object, 'A', "1"), "inbound data", {}};
            const PreviewTable log{Generated(object, 'A', "3"), "change log", {}};
            // Without a part: an ADSO without an active table has its data inbound.
            if (wanted.empty()) return R::Ok({active, inbound});
            if (wanted == "active") return R::Ok({active});
            if (wanted == "inbound") return R::Ok({inbound});
            if (wanted == "changelog") return R::Ok({log});
            return unknown("an ADSO has active, inbound and changelog");
        }
        case PreviewKind::InfoObject: {
            const PreviewTable attributes{Generated(object, 'P', ""), "attributes",
                                          {{"OBJVERS", "A"}}};
            const PreviewTable dependent{Generated(object, 'Q', ""), "time-dependent attributes",
                                         {{"OBJVERS", "A"}}};
            const PreviewTable texts{Generated(object, 'T', ""), "texts", {}};
            if (wanted.empty() || wanted == "attributes") return R::Ok({attributes});
            if (wanted == "time-dependent") return R::Ok({dependent});
            if (wanted == "texts") return R::Ok({texts});
            return unknown("an InfoObject has attributes, time-dependent and texts");
        }
        case PreviewKind::DataSource:
            break;
    }
    return R::Err(Invalid("The PSA table of a DataSource is looked up in the system"));
}

Result<ObjectPreview, Error> PreviewObject(IAdtSession& session, const PreviewRequest& request) {
    using R = Result<ObjectPreview, Error>;
    auto kind = ParsePreviewKind(request.type);
    if (kind.IsErr()) return R::Err(std::move(kind).Error());
    if (request.object.empty()) return R::Err(Invalid("Name the object to preview"));

    if (kind.Value() == PreviewKind::DataSource) return ReadPsa(session, request);
    if (kind.Value().has_value()) {
        auto tables = PreviewTables(*kind.Value(), request.object, request.part);
        if (tables.IsErr()) return R::Err(std::move(tables).Error());
        auto preview = ReadFirst(session, request, tables.Value());
        if (preview.IsErr() && *kind.Value() == PreviewKind::InfoObject) {
            auto error = std::move(preview).Error();
            if (!IsDenied(error) && !error.hint.has_value()) {
                error.hint = "Only characteristics with master data have these tables; "
                             "key figures and units have none.";
            }
            return R::Err(std::move(error));
        }
        return preview;
    }

    // A name only: a table or view of that name, else the ADSO or InfoObject.
    auto direct = ReadFirst(session, request, {{Upper(request.object), "rows", {}}});
    if (direct.IsOk() || IsDenied(direct.Error()) ||
        direct.Error().category == ErrorCategory::Validation) {
        return direct;
    }
    for (const auto guess : {PreviewKind::Adso, PreviewKind::InfoObject}) {
        auto tables = PreviewTables(guess, request.object, request.part);
        if (tables.IsErr()) continue;
        auto preview = ReadFirst(session, request, tables.Value());
        if (preview.IsOk()) return preview;
    }
    auto error = std::move(direct).Error();
    error.hint = "No table, ADSO or InfoObject of this name could be read; say what it is "
                 "with the type (table, adso, infoobject, datasource).";
    return R::Err(std::move(error));
}

nlohmann::json ObjectPreviewToJson(const ObjectPreview& preview, int rows_asked) {
    nlohmann::json columns = nlohmann::json::array();
    for (const auto& c : preview.data.columns) {
        columns.push_back({{"name", c.name},
                           {"type", c.type},
                           {"description", c.description},
                           {"key", c.key}});
    }
    nlohmann::json out = {
        {"object", preview.object},
        {"table", preview.data.table},
        {"what", preview.what},
        {"columns", std::move(columns)},
        {"rows", preview.data.rows},
        {"row_count", preview.data.rows.size()},
        {"limit_reached", preview.data.rows.size() >= static_cast<std::size_t>(rows_asked)},
        {"notes", preview.notes},
        {"statement", preview.data.statement},
    };
    if (preview.data.total_rows) out["total_rows"] = *preview.data.total_rows;
    return out;
}

std::string RenderPreviewText(const ObjectPreview& preview, int rows_asked,
                              std::size_t max_chars) {
    bool cut_cells = false;
    // Control characters would break the table.
    const auto cell = [&](const std::string& value) {
        std::string out;
        std::size_t shown = 0;
        for (std::size_t i = 0; i < value.size(); ++i) {
            const auto c = static_cast<unsigned char>(value[i]);
            if ((c & 0xC0) != 0x80 && ++shown > kMaxCell) {  // a new UTF-8 character
                cut_cells = true;
                return out + "…";
            }
            out += c < 0x20 ? ' ' : (c == '|' ? '/' : value[i]);
        }
        return out;
    };
    const auto& data = preview.data;
    std::string out = preview.object + ": " + preview.what + " (" + data.table + "), " +
                      std::to_string(data.rows.size()) + " rows";
    if (data.rows.size() >= static_cast<std::size_t>(rows_asked)) {
        out += " (the limit; there may be more)";
    }
    out += "\n";
    for (const auto& note : preview.notes) out += note + "\n";

    std::string header;
    for (const auto& c : data.columns) header += (header.empty() ? "" : " | ") + c.name;
    out += header + "\n";
    std::size_t written = 0;
    for (const auto& row : data.rows) {
        std::string line;
        for (std::size_t i = 0; i < row.size(); ++i) line += (i ? " | " : "") + cell(row[i]);
        if (out.size() + line.size() + 200 > max_chars) break;
        out += line + "\n";
        ++written;
    }
    if (written < data.rows.size()) {
        out += "Only " + std::to_string(written) + " of " + std::to_string(data.rows.size()) +
               " rows fit; select fewer columns or rows.\n";
    }
    if (cut_cells) out += "Values longer than 60 characters are cut.\n";
    // A very wide table: not even the header fits.
    if (out.size() > max_chars) out.resize(max_chars);
    return out;
}

}  // namespace erpl_adt

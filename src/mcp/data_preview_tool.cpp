#include <erpl_adt/mcp/data_preview_tool.hpp>

#include <erpl_adt/adt/preview_target.hpp>

#include <nlohmann/json.hpp>

namespace erpl_adt {

namespace {

ToolResult Text(bool is_error, const std::string& text,
                nlohmann::json structured = nlohmann::json()) {
    return ToolResult{is_error, nlohmann::json::array({{{"type", "text"}, {"text", text}}}),
                      std::move(structured)};
}

ToolResult Bad(const std::string& message) {
    return Text(true, Error{"DataPreview", "", std::nullopt, message, std::nullopt,
                            ErrorCategory::Validation}
                          .ToJson());
}

// The arguments as a request; the message of the first wrong one.
std::optional<std::string> Read(const nlohmann::json& params, PreviewRequest& request) {
    const auto text = [&](const char* name, std::string& into) -> std::optional<std::string> {
        const auto it = params.find(name);
        if (it == params.end() || it->is_null()) return std::nullopt;
        if (!it->is_string()) return std::string(name) + " must be a string";
        into = it->get<std::string>();
        return std::nullopt;
    };
    for (auto [name, into] : {std::pair<const char*, std::string*>{"object", &request.object},
                              {"object_type", &request.type},
                              {"part", &request.part}}) {
        if (auto wrong = text(name, *into)) return wrong;
    }
    if (request.object.empty()) return "Missing required parameter: object";
    if (const auto it = params.find("columns"); it != params.end() && !it->is_null()) {
        if (!it->is_array()) return "columns must be an array of names";
        for (const auto& c : *it) {
            if (!c.is_string()) return "columns must be an array of names";
            request.columns.push_back(c.get<std::string>());
        }
    }
    if (const auto it = params.find("where"); it != params.end() && !it->is_null()) {
        const auto shape = "where must be an array of {\"field\": ..., \"value\": ...}";
        if (!it->is_array()) return shape;
        for (const auto& f : *it) {
            if (!f.is_object() || !f.contains("field") || !f["field"].is_string() ||
                !f.contains("value") || !f["value"].is_string()) {
                return shape;
            }
            request.where.push_back(
                {f["field"].get<std::string>(), f["value"].get<std::string>()});
        }
    }
    if (const auto it = params.find("rows"); it != params.end() && !it->is_null()) {
        if (!it->is_number_integer()) return "rows must be a whole number";
        const auto rows = it->get<long long>();
        if (rows < 1 || rows > kMaxPreviewRows) {
            return "rows must be 1 to " + std::to_string(kMaxPreviewRows);
        }
        request.rows = static_cast<int>(rows);
    }
    return std::nullopt;
}

}  // namespace

void RegisterDataPreviewTool(ToolRegistry& registry, IAdtSession& session,
                             const std::string& system) {
    const auto typed = [](const char* type, const char* description) {
        return nlohmann::json{{"type", type}, {"description", description}};
    };
    const nlohmann::json string_type = {{"type", "string"}};
    nlohmann::json filter = {{"type", "object"}, {"required", {"field", "value"}}};
    filter["properties"] = {{"field", string_type}, {"value", string_type}};

    nlohmann::json properties;
    properties["object"] =
        typed("string", "Technical name: table, CDS view, ADSO, InfoObject or DataSource");
    properties["object_type"] = typed(
        "string", "table, view, adso, infoobject or datasource (or a catalog type such as "
                  "TABL/DT, ADSO, IOBJ, RSDS). Say it for BW objects.");
    properties["part"] = typed(
        "string", "ADSO: active (default), inbound, changelog. InfoObject: attributes (default), "
                  "time-dependent, texts. DataSource: its source system.");
    properties["columns"] = {{"type", "array"}, {"items", string_type}};
    properties["where"] = typed("array", "Equality filters, joined with AND. No SQL.");
    properties["where"]["items"] = filter;
    properties["rows"] = typed("integer", "Rows to read, default 100");
    properties["rows"]["minimum"] = 1;
    properties["rows"]["maximum"] = kMaxPreviewRows;
    properties["format"] =
        typed("string", "text (default): a compact table. json: columns and rows as data.");
    properties["format"]["enum"] = {"text", "json"};

    nlohmann::json schema = {{"type", "object"}, {"required", {"object"}}};
    schema["properties"] = std::move(properties);
    registry.Register(
        "adt_data_preview",
        "Read the first rows of a table, CDS view, ADSO, InfoObject master data or DataSource "
        "PSA from the SAP system (read only, default 100 rows, at most 1000). Returns real "
        "business data: ask only for what the task needs.",
        schema, [&session, system](const nlohmann::json& params) -> ToolResult {
            if (!params.is_object()) return Bad("The arguments must be an object");
            PreviewRequest request;
            if (const auto wrong = Read(params, request)) return Bad(*wrong);
            const auto format = params.value("format", nlohmann::json("text"));
            if (format != "text" && format != "json") return Bad("format is text or json");
            auto preview = PreviewObject(session, request);
            if (preview.IsErr()) return Text(true, preview.Error().ToJson());
            if (format == "text") {
                return Text(false, RenderPreviewText(preview.Value(), request.rows));
            }
            auto data = ObjectPreviewToJson(preview.Value(), request.rows);
            if (!system.empty()) data["system"] = system;
            const auto text = data.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
            return Text(false, text, std::move(data));
        });
}

}  // namespace erpl_adt

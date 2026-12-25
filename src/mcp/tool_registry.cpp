#include <erpl_adt/mcp/tool_registry.hpp>

#include <algorithm>

namespace erpl_adt {

std::string CheckArguments(const nlohmann::json& input_schema,
                           const nlohmann::json& arguments) {
    const auto properties = input_schema.value("properties", nlohmann::json::object());
    std::string valid;
    for (const auto& [name, unused] : properties.items()) {
        valid += (valid.empty() ? "" : ", ") + name;
    }
    const auto wrong = [&valid](const std::string& what) {
        return what + ". Valid arguments: " + (valid.empty() ? "none" : valid) + ".";
    };
    for (const auto& [name, value] : arguments.items()) {
        const auto property = properties.find(name);
        if (property == properties.end()) return wrong("Unknown argument '" + name + "'");
        if (value.is_null()) continue;
        const auto type = property->value("type", std::string());
        const bool fits = type == "string"    ? value.is_string()
                          : type == "integer" ? value.is_number_integer()
                          : type == "number"  ? value.is_number()
                          : type == "boolean" ? value.is_boolean()
                          : type == "array"   ? value.is_array()
                          : type == "object"  ? value.is_object()
                                              : true;
        if (!fits) return wrong("Argument '" + name + "' must be of type " + type);
        if (property->contains("minimum") && value.is_number() &&
            value.get<double>() < (*property)["minimum"].get<double>()) {
            return wrong("Argument '" + name + "' must be at least " +
                         (*property)["minimum"].dump());
        }
        if (property->contains("enum")) {
            const auto& values = (*property)["enum"];
            if (std::find(values.begin(), values.end(), value) == values.end()) {
                return wrong("Argument '" + name + "' must be one of " + values.dump());
            }
        }
    }
    return {};
}

void ToolRegistry::Register(const std::string& name,
                            const std::string& description,
                            const nlohmann::json& input_schema,
                            ToolHandler handler) {
    Register(name, description, input_schema, ToolAnnotations{}, "",
             std::move(handler));
}

void ToolRegistry::Register(const std::string& name,
                            const std::string& description,
                            const nlohmann::json& input_schema,
                            ToolAnnotations annotations,
                            const std::string& title,
                            ToolHandler handler,
                            const nlohmann::json& output_schema) {
    ToolSchema schema;
    schema.name = name;
    schema.description = description;
    schema.input_schema = input_schema;
    schema.title = title;
    schema.annotations = annotations;
    schema.output_schema = output_schema;
    // One tool per name: clients refuse a list with duplicates.
    const auto same = std::find_if(schemas_.begin(), schemas_.end(),
                                   [&](const ToolSchema& s) { return s.name == name; });
    if (same != schemas_.end()) {
        *same = std::move(schema);
    } else {
        schemas_.push_back(std::move(schema));
    }
    handlers_[name] = std::move(handler);
    prepares_.erase(name);
}

bool ToolRegistry::Annotate(const std::string& name, ToolAnnotations annotations,
                            const std::string& title) {
    for (auto& schema : schemas_) {
        if (schema.name == name) {
            schema.annotations = annotations;
            schema.title = title;
            return true;
        }
    }
    return false;
}

bool ToolRegistry::SetOutputSchema(const std::string& name,
                                   const nlohmann::json& output_schema) {
    for (auto& schema : schemas_) {
        if (schema.name == name) {
            schema.output_schema = output_schema;
            return true;
        }
    }
    return false;
}

std::string ToolRegistry::FamilyOf(const std::string& tool_name) {
    const auto underscore = tool_name.find('_');
    return underscore == std::string::npos ? tool_name
                                           : tool_name.substr(0, underscore);
}

size_t ToolRegistry::RetainFamilies(const std::vector<std::string>& families) {
    if (families.empty()) {
        return 0;
    }
    const auto wanted = [&](const std::string& name) {
        const auto family = FamilyOf(name);
        for (const auto& f : families) {
            if (f == family) return true;
        }
        return false;
    };

    size_t removed = 0;
    std::vector<ToolSchema> kept;
    kept.reserve(schemas_.size());
    for (auto& schema : schemas_) {
        if (wanted(schema.name)) {
            kept.push_back(std::move(schema));
        } else {
            handlers_.erase(schema.name);
            prepares_.erase(schema.name);
            ++removed;
        }
    }
    schemas_ = std::move(kept);
    return removed;
}

void ToolRegistry::Wrap(const std::string& name,
                        const std::function<ToolHandler(ToolHandler)>& wrap) {
    const auto found = handlers_.find(name);
    if (found != handlers_.end()) found->second = wrap(std::move(found->second));
}

void ToolRegistry::SetPrepare(const std::string& name, std::function<void()> prepare) {
    prepares_[name] = std::move(prepare);
}

void ToolRegistry::Prepare(const std::string& name) const {
    const auto found = prepares_.find(name);
    if (found != prepares_.end()) found->second();
}

ToolHandler ToolRegistry::Take(const std::string& name) {
    const auto found = handlers_.find(name);
    if (found == handlers_.end()) return {};
    auto handler = std::move(found->second);
    handlers_.erase(found);
    prepares_.erase(name);
    for (auto it = schemas_.begin(); it != schemas_.end(); ++it) {
        if (it->name == name) {
            schemas_.erase(it);
            break;
        }
    }
    return handler;
}

bool ToolRegistry::HasTool(const std::string& name) const {
    return handlers_.count(name) > 0;
}

ToolResult ToolRegistry::Execute(const std::string& name,
                                  const nlohmann::json& params) const {
    auto it = handlers_.find(name);
    if (it == handlers_.end()) {
        ToolResult unknown;
        unknown.is_error = true;
        unknown.content = nlohmann::json::array(
            {{{"type", "text"}, {"text", "Unknown tool: " + name}}});
        return unknown;
    }

    try {
        if (before_execute_) before_execute_();
        return it->second(params);
    } catch (const std::exception& e) {
        ToolResult failed;
        failed.is_error = true;
        failed.content = nlohmann::json::array(
            {{{"type", "text"}, {"text", std::string("Tool error: ") + e.what()}}});
        return failed;
    }
}

} // namespace erpl_adt

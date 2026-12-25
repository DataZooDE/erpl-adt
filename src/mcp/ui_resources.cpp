#include <erpl_adt/mcp/ui_resources.hpp>

#include <cmrc/cmrc.hpp>

#include <array>
#include <string_view>
#include <utility>

CMRC_DECLARE(mcp_apps);

namespace erpl_adt {

namespace {

constexpr std::string_view kSearchUri = "ui://erpl-adt/search";
constexpr std::string_view kEntityUri = "ui://erpl-adt/entity";
constexpr std::string_view kLineageUri = "ui://erpl-adt/lineage";
constexpr std::string_view kSyncUri = "ui://erpl-adt/sync";

struct UiResource {
    std::string_view uri;
    std::string_view name;
    std::string_view description;
    std::string_view file;  // file name in dist/mcp-apps
};

constexpr std::array<UiResource, 4> kResources{{
    {kSearchUri, "erpl-adt Catalog Search",
     "Search the catalog and browse its object types.", "search.html"},
    {kEntityUri, "erpl-adt Entity View",
     "Inspect a catalog entity: context, BW definition, fields and usage.",
     "entity.html"},
    {kLineageUri, "erpl-adt Lineage",
     "Follow where an entity is used, its data flow and its drivers.",
     "lineage.html"},
    {kSyncUri, "erpl-adt Sync Status",
     "See what the last catalog syncs changed.", "sync.html"},
}};

constexpr std::array<std::pair<std::string_view, std::string_view>, 11> kToolViews{{
    {"catalog_search", kSearchUri},
    {"catalog_object_types", kSearchUri},
    {"catalog_object_subtypes", kSearchUri},
    {"catalog_get", kEntityUri},
    {"catalog_where_used", kLineageUri},
    {"catalog_edges", kLineageUri},
    {"catalog_lineage", kLineageUri},
    {"catalog_lineage_diagram", kLineageUri},
    {"catalog_driver_tree", kLineageUri},
    {"catalog_sync_status", kSyncUri},
    {"catalog_stats", kSyncUri},
}};

bool IsOffered(const ToolRegistry& registry, std::string_view uri) {
    for (const auto& [tool, view] : kToolViews) {
        if (view == uri && registry.HasTool(std::string(tool))) {
            return true;
        }
    }
    return false;
}

}  // namespace

std::optional<std::string> UiResourceUriForTool(const std::string& tool_name) {
    for (const auto& [tool, view] : kToolViews) {
        if (tool == tool_name) {
            return std::string(view);
        }
    }
    return std::nullopt;
}

nlohmann::json ListUiResources(const ToolRegistry& registry) {
    auto resources = nlohmann::json::array();
    for (const auto& resource : kResources) {
        if (!IsOffered(registry, resource.uri)) {
            continue;
        }
        resources.push_back({{"uri", std::string(resource.uri)},
                             {"name", std::string(resource.name)},
                             {"description", std::string(resource.description)},
                             {"mimeType", kMcpAppMimeType}});
    }
    return resources;
}

std::optional<nlohmann::json> ReadUiResource(const ToolRegistry& registry,
                                             const std::string& uri) {
    for (const auto& resource : kResources) {
        if (resource.uri != uri || !IsOffered(registry, resource.uri)) {
            continue;
        }
        const auto file = cmrc::mcp_apps::get_filesystem().open(
            std::string(resource.file));
        // Empty domain lists: the view may load nothing from anywhere.
        const nlohmann::json ui_meta = {
            {"csp",
             {{"connectDomains", nlohmann::json::array()},
              {"resourceDomains", nlohmann::json::array()}}},
            {"prefersBorder", true}};
        nlohmann::json content = {{"uri", uri},
                                  {"mimeType", kMcpAppMimeType},
                                  {"text", std::string(file.begin(), file.end())},
                                  {"_meta", {{"ui", ui_meta}}}};
        return nlohmann::json{
            {"contents", nlohmann::json::array({std::move(content)})}};
    }
    return std::nullopt;
}

}  // namespace erpl_adt

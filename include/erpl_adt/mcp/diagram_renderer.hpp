#pragma once

#include <erpl_adt/core/result.hpp>
#include <erpl_adt/mcp/catalog_lineage_graph.hpp>

#include <chrono>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace erpl_adt {

enum class DiagramVariant { Light, Dark };

// Draws a lineage graph. The error is the reason why there is no picture.
class IDiagramRenderer {
public:
    virtual ~IDiagramRenderer() = default;
    // Fetches what the first picture needs, which can take as long as a
    // download. RenderSvg does it too; a server calls this ahead of it, outside
    // the lock its requests share. Safe to call beside RenderSvg.
    virtual void Prepare() {}
    [[nodiscard]] virtual Result<std::string, std::string> RenderSvg(const LineageGraph& graph,
                                                                     DiagramVariant variant) = 0;
};

struct DiagramColors {
    std::string accent;  // data flow, and the frame of the entity asked about
    std::string muted;   // `uses`, and the display name under a technical name
};

// What anofox_plot_diagram has no argument for, applied to its SVG: data flow
// in the accent colour and `uses`-only links muted, the entity asked about
// (depth 0) framed and marked data-current="true", the display name in the
// muted colour under the technical name, and the width of an edge that names
// one (the extension's releases before EDGES `width` ignore it).
[[nodiscard]] std::string StyleLineageSvg(const std::string& svg, const LineageGraph& graph,
                                          const DiagramColors& colors);

// The box label handed to anofox: the technical name and the display name,
// padded with zero-width spaces (StyleLineageSvg removes them) so that the
// display name starts on a line of its own.
[[nodiscard]] std::string LineageNodeLabel(const LineageNode& node);

struct AnofoxRendererOptions {
    // true (the default): an extension that is not on disk is installed from
    // the DuckDB community repository when the first picture is asked for.
    // false: only LOAD an extension that is already on disk (offline).
    bool allow_install = true;
    // Where DuckDB keeps extensions; its default when empty.
    std::optional<std::string> extension_directory;
    // Told "LOAD" or "INSTALL" before each such statement.
    std::function<void(const std::string&)> on_extension_statement;
    // How long a failure to get the extension is remembered.
    std::chrono::seconds retry_after{600};

    // ERPL_ADT_NO_EXTENSION_INSTALL=1 and ERPL_ADT_DUCKDB_EXTENSION_DIR.
    [[nodiscard]] static AnofoxRendererOptions FromEnvironment();
};

// anofox_plot_diagram of the anofox_visualization community extension, loaded
// at runtime into an in-memory DuckDB of its own. The extension is BSL-1.1:
// it is never linked or shipped with erpl-adt.
[[nodiscard]] std::unique_ptr<IDiagramRenderer> MakeAnofoxDiagramRenderer(
    AnofoxRendererOptions options = AnofoxRendererOptions::FromEnvironment());

} // namespace erpl_adt

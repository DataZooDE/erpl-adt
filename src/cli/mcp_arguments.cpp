#include <erpl_adt/cli/mcp_arguments.hpp>
#include <string_view>
namespace erpl_adt {
std::map<std::string, std::string> ParseMcpFlags(int argc, const char* const* argv) {
    // Parse flags manually — "mcp" is a single-word command, not group+action.
    std::map<std::string, std::string> flags;
    for (int i = 1; i < argc; ++i) {
        std::string_view arg{argv[i]};
        if (arg == "mcp" || arg == "-v" || arg == "-vv") {
            continue;
        }
        if (arg == "-h" || arg == "--help") {
            flags["help"] = "true";
            return flags;
        }
        // -c is the only short flag that takes a value here; the long form
        // falls through to the generic branch below.
        if (arg == "-c" && i + 1 < argc) {
            flags["config"] = argv[i + 1];
            ++i;
            continue;
        }
        if (arg.substr(0, 2) == "--") {
            auto eq = arg.find('=');
            if (eq != std::string_view::npos) {
                flags[std::string(arg.substr(2, eq - 2))] =
                    std::string(arg.substr(eq + 1));
            } else {
                auto key = std::string(arg.substr(2));
                // Boolean flags don't consume next arg.
                if (key == "https" || key == "insecure" ||
                    key == "json" || key == "color" || key == "no-color" ||
                    key == "http") {
                    flags[key] = "true";
                } else if (i + 1 < argc &&
                    std::string_view{argv[i + 1]}.substr(0, 2) != "--") {
                    flags[key] = argv[i + 1];
                    ++i;
                } else {
                    flags[key] = "true";
                }
            }
        }
    }

    return flags;
}
}

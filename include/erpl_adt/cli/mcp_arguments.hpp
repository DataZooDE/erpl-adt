#pragma once
#include <map>
#include <string>
namespace erpl_adt {
// Shared by MCP startup and the server; preserves the single-word MCP syntax.
[[nodiscard]] std::map<std::string, std::string> ParseMcpFlags(int argc, const char* const* argv);
}
